#include "SweptSourceDigitizer.h"
#include "PrintVar.h"
#include "math.h"
#include <QDebug>
#include <QMessageBox>
#include "NIDAQmx.h"
#include "niimaq.h"
#include "Global.h"
#include <QThread>
#include "AlazarApi.h"
#include "IoBuffer.h"
#include <QElapsedTimer>
#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutexLocker>
#include <QTextStream>
#include <vector>

/*
 * Swept-source acquisition pipeline
 * ---------------------------------
 * SetScanInfo() translates UI dimensions/FOV into sample counts and galvo
 * voltage limits. DoStartUp() then creates the X/Y analog waveform and B-line
 * trigger waveform, configures synchronized NI-DAQ tasks, and prepares a ring
 * of Alazar DMA buffers. DoRun() continuously waits for filled DMA buffers,
 * normalizes the selected channel(s), emits DataAvailable, and reposts each
 * buffer. DoStop() and DisposeCameraBuffer() unwind those hardware resources.
 *
 * The file-scope handles and buffers are shared vendor-API state. Only one
 * SweptSourceDigitizer instance may safely own the hardware at a time.
 */

// #define TELESTO2

// Store an NI/IMAQ-style error and jump to the function's common Error label.
#define errChk(fCall) if (error = (fCall), error < 0) {goto Error;} else

// Number of application-owned output buffers inherited from DataSource.
#define NUM_RING_BUFFERS 1024

//define if DAQ is installed
#define DAQ_INSTALLED     1
#define EXTERNAL_TRIGGER  1

#ifndef PI
#define PI	3.1415926535
#endif

#define DAQmxErrChk(functionCall) if( DAQmxFailed(error=(functionCall)) ) goto Error; else

#define BUFFER_COUNT 16
U16 *BufferArray[BUFFER_COUNT] = { NULL }; // DMA buffers cycled through Alazar.


// Requested samples in the fast (A-line) and slow (B-line) scan directions.
static int A_line = 512;
static int B_line = 512;

// Total samples include flyback/settling samples that are not emitted as image data.
static int A_line_total, B_line_total;

// Analog output endpoints for the X and Y galvo ramps, in volts.
static double Max_VX = 5;
static double Min_VX = -5;
static double Max_VY = 5;
static double Min_VY = -5;

//uInt8 data_sldon[8]={1,1,1,1,1,1,1,1};  // added by BL
//uInt8 data_sldoff[8]={0,0,0,0,0,0,0,0}; // added by BL

// Legacy survey-scan limits retained for compatibility with older scan logic.
static double Max_V_survey = 3;
static double Min_V_survey = -3;
static int Line_survey = 200;

// NI-DAQ task handles: scan outputs, TTL timestamp inputs, and stage handshake lines.
static TaskHandle gMasterAOtaskHandle = 0, gSlaveChtaskHandle = 0, DOHandle4SLD = 0;
static TaskHandle gTimeStampCh1 = 0, gTimeStampCh2 = 0, gArmTTL = 0;
static TaskHandle stageReady = 0, RunStrip = 0;
// Acquisition geometry and legacy buffer counters shared with the run loop.
static Int32        AcqWinWidth;
static Int32        AcqWinHeight;
static uInt32		BufNum0, BufNum1;
static unsigned int plotFlag; // Legacy display flag; not read in this implementation.
static unsigned int scan2D_Y=1; // Legacy scan-direction flag; not read here.
static float64* aoBuffer = NULL; // Interleaved X,Y voltages: X0,Y0,X1,Y1,...
static uInt8* bLineTrigBuffer = NULL; // One digital trigger sample per galvo sample.

// Alazar board selection and DMA transfer state.
static U32 systemId = 1;
static U32 boardId = 1;
static HANDLE boardHandle = NULL;
static U32 bytesPerBuffer = 0;

static const double TTL_TIMEBASE_HZ = 100e6;
static const double TTL_INV_TIMEBASE = 1.0 / TTL_TIMEBASE_HZ;
static const int MOVEMENT_RESET_TIMEOUT_MS = 30000;
static const int MOVEMENT_RESPONSE_MIN_HIGH_MS = 100;

// Owns one timestamp CSV. DAQ callbacks append rows while an external scan runs.
struct TimeStampWriter
{
    QFile file;
    QTextStream out;
    quint64 index;

    TimeStampWriter() : index(1)
    {
    }

    bool open(const QString& filePath)
    {
        QDir().mkpath(QFileInfo(filePath).absolutePath());
        file.setFileName(filePath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append))
            return false;

        out.setDevice(&file);
        out.setCodec("UTF-8");
        out.setRealNumberNotation(QTextStream::ScientificNotation);
        out.setRealNumberPrecision(9);
        index = 1;
        out << "index (pulse #), clock (tick #), time since strip start (sec)\n";
        out.flush();
        return true;
    }

    void writeRow(quint32 tick, double seconds)
    {
        out << index << ',' << tick << ',' << seconds << '\n';
        ++index;
    }

    void close()
    {
        if (out.device())
            out.flush();
        out.setDevice(NULL);
        if (file.isOpen())
        {
            file.flush();
            file.close();
        }
    }
};

// Legacy stimulus timing values; currently not consumed by the active setup path.
static float64 initialDelay = 1;
static float64 highTime = 0.0002;
static float64 lowTime = 0.33 - highTime;
static int Stim_FREQ = 10000; // 25000; 32500; max: 62500; fast camera, max rate 141000
static float64 Stim_Duration = 3; // unit: seconds
static int N_Stim = round(Stim_Duration / Stim_FREQ);
static int N_high = round(highTime * Stim_FREQ);
static int N_low = round(lowTime * Stim_FREQ);
static int N_cycle = N_high + N_low;


// static int32 GetTerminalNameWithDevPrefix(TaskHandle taskHandle, const char terminalName[], char triggerName[]);

SweptSourceDigitizer::SweptSourceDigitizer(QObject *parent) :
    DataSource("Swept Source Digitizer", parent),
    m_nErrorCode(0),
    m_buffer(NULL),
    m_bPhaseCorrection(false),
    m_invHz(TTL_INV_TIMEBASE),
    m_tick0(0),
    m_haveT0(false),
    m_ttlConfigured(false),
    m_externalVolumeCompleted(false),
    m_cancelExternalResetWait(false)
{
    // Start with both digitizer channels disabled; the UI enables channel A,
    // channel B, or both before startup.
    m_bActiveSource[1] = false;
    m_bActiveSource[0] = false;

    m_nZSize = 1152; // Samples per A-line returned to downstream processing.
    m_dZFov = 2.2;
    m_nALineExtra = 50;
    m_nBLineExtra = 50;

    m_prevOpt.aline_total = 0;
    m_prevOpt.bline_total = 0;
    m_prevOpt.x_size = 0;
    m_prevOpt.z_size = 0;
    m_prevOpt.active_source0 = false;
    m_prevOpt.active_source1 = false;

    m_ttlLogPath = QDir::cleanPath(
        QCoreApplication::applicationDirPath() + "/../../../resource/logs_TTLpulses");
    qInfo().noquote() << "TTL log path:" << m_ttlLogPath;

    InitBoardHandle(); // Resolve the configured ATS board once for later API calls.
}
SweptSourceDigitizer::~SweptSourceDigitizer()
{
    // Hardware shutdown is handled by DoStop(); these commented calls belong to
    // the older NI-IMAQ camera implementation and are intentionally inactive.
    // if (Iid0 != 0)
    //     imgClose (Iid0, TRUE);
    // if (Iid1 != 0)
    //     imgClose (Iid1, TRUE);
}

void SweptSourceDigitizer::InitBoardHandle()
{
    // systemId/boardId are 1-based identifiers assigned by the Alazar driver.
    boardHandle = AlazarGetBoardBySystemID(systemId, boardId);
    if (boardHandle == NULL)
    {
        printf("Error: Unable to open board system Id %u board Id %u\n", systemId, boardId);
        fflush(0);
    }
}

void SweptSourceDigitizer::ReleaseDataBuffers()
{
    // Release DataSource image buffers first, then the waveforms owned here.
    DataSource::ReleaseDataBuffers();

    if (aoBuffer)
        delete[] aoBuffer;
    aoBuffer =  NULL;

    if (bLineTrigBuffer)
        delete[] bLineTrigBuffer;
    bLineTrigBuffer = NULL;
}

QString SweptSourceDigitizer::GetErrorMessage()
{
    // m_nErrorCode belongs to the former NI-IMAQ path. Error text lookup is
    // disabled, so negative codes currently produce an empty 256-byte string.
    if (m_nErrorCode < 0)
    {
        Int8 ErrorMessage[256];
        memset(ErrorMessage, 0x00, sizeof(ErrorMessage));

    //    imgShowError(m_nErrorCode, ErrorMessage);
        return QString((char*)ErrorMessage);
    }
    else
        return "";
}

bool SweptSourceDigitizer::SetScanInfo(const QVariantMap &info)
{
    // Let DataSource load common fields such as X/Y sizes, repeats, and scan ID.
    DataSource::SetScanInfo(info);

    // Extra samples give the galvos time to fly back without entering image data.
    int A_line_extra = m_nALineExtra;
    int B_line_extra = m_nBLineExtra;
    A_line_total = m_nXSize + A_line_extra;
    A_line = m_nXSize;
    B_line = 1;
    B_line_total = 1;

    // qDebug() << info;
    // Objective calibration converts requested millimetres into half-range volts.
    m_bPhaseCorrection = info["PhaseCorrection"].toBool();
    int nObjective = info["Objective"].toInt();
    QVariantMap map = Global::mObjectives[nObjective].toMap();
    double fov_x = info["FovX"].toDouble();
    double fov_y = info["FovY"].toDouble();
    double scale_x = map["volt_x"].toDouble();
    double scale_y = map["volt_y"].toDouble();
    double volt_x = fov_x*1000/scale_x/2;
    double volt_y =  fov_y*1000/scale_y/2;
    //double volt_x = 1.25 ;
    //double volt_y = 1.25 ;
    double offset_x = info["OffsetX"].toDouble()*1000/scale_x/2;
    double offset_y = info["OffsetY"].toDouble()*1000/scale_y/2;

    int nScanMode = Global::ptr()->GetScanMode(); // Authoritative application mode.

    m_bPhaseCorrection = (nScanMode == Global::PhaseCorrection);

    if (volt_x > 9.99 || volt_y > 9.99)
    {
        emit Error("Voltage will be over 9.99 because FOV was set too large.");
        return false;
    }

    // Select active axes and output dimensions for each acquisition mode.
    switch (nScanMode)
    {
    case Global::Mode1D:
        Max_VX = Min_VX = 0;
        Max_VY = Min_VY = 0;
        A_line = 1;
        A_line_total = A_line + m_nALineExtra;
        break;
    case Global::Mode2D:
    case Global::Calibration:
        if (!m_bScanY){
            Max_VX = offset_x+volt_x;
            Min_VX = offset_x-volt_x;
            Max_VY = Min_VY = offset_y;
        }
        else{
            Max_VY = offset_y+volt_y;
            Min_VY = offset_y-volt_y;
            Max_VX = Min_VX = offset_x;
        }
        break;
    case Global::Mode3D:
        Max_VX = offset_x+volt_x;
        Min_VX = offset_x-volt_x;
        Max_VY = offset_y+volt_y;
        Min_VY = offset_y-volt_y;
        B_line = m_nYSize;
        B_line_total = B_line + B_line_extra;
        //        if (m_nBScanRepeats > 1)
        //        {
        //            A_line_total = A_line + A_line_extra*m_nBScanRepeats;
        //        }
        break;
    case Global::PhaseCorrection:
        Max_VX = offset_x+volt_x;
        Min_VX = offset_x-volt_x;
        Max_VY = offset_y+volt_y;
        Min_VY = offset_y-volt_y;
        A_line_total = A_line + A_line_extra*2;
        B_line_total = 1;
        m_nBLineExtra = 0;
        break;
    }

    // Protect the galvo/DAQ interface from commands outside the configured range.
    if (Max_VX > 9.9 || Max_VY > 9.9 || Min_VX < -9.9 || Min_VY < -9.9)
    {
        emit Error("Voltage will be over 9.99 because offset was set too large.");
        return false;
    }
    qDebug() << Max_VX << Min_VX << Max_VY << Min_VY << A_line << A_line_total;
    return true;
}

void SweptSourceDigitizer::ReallocateBuffers()
{
    // DataSource owns processed-frame buffers; this class owns only the two
    // synchronized hardware waveforms. There are two AO values per sample.
    DataSource::ReallocateBuffers();

    aoBuffer = new float64[A_line_total*B_line_total*2];
    bLineTrigBuffer = new uInt8[A_line_total*B_line_total];

}

void SweptSourceDigitizer::DoStartUp()
{
    // This method prepares hardware but does not start acquisition; DoRun()
    // starts the slave trigger task, master AO task, and Alazar capture.
    QElapsedTimer et;
    et.start();
    // Avoid reallocating large buffers when the effective scan geometry is unchanged.
    if (m_prevOpt.x_size != m_nXSize || m_prevOpt.z_size != m_nZSize ||
        m_prevOpt.aline_total != A_line_total || m_prevOpt.bline_total != B_line_total ||
        m_prevOpt.active_source0 != m_bActiveSource[0] || m_prevOpt.active_source1 != m_bActiveSource[1])
    {
        ReallocateBuffers();
        m_prevOpt.x_size = m_nXSize;
        m_prevOpt.z_size = m_nZSize;
        m_prevOpt.aline_total = A_line_total;
        m_prevOpt.bline_total = B_line_total;
    }
    qDebug() << "Time taken to reallocate data buffer" << et.elapsed();

    //    ReallocateBuffers();    // safer to call it here

    int error = 0; // DAQmx status consumed by DAQmxErrChk and Error.
    unsigned int bytesPerPixel; // Used to size one Alazar acquisition frame.
    char errBuff[2048] = { '\0' }; // Reserved for extended DAQ error text.
    char startTrigger[1024]; // Legacy trigger-route buffer; currently unused.
    int32 numMasterWritten; // AO samples accepted per channel.
    int32 doWritten = 0; // Digital trigger samples accepted.
    int nAO = 2; // X and Y are interleaved in aoBuffer.
    int j = 0; // Linear waveform sample index.
    int A_line_actual, nx, ny, nxa; // Active width and derived X/Y/repeat indices.
    int A_line_extra = m_nALineExtra, B_line_extra = m_nBLineExtra;
    const bool external = m_bExternalTriggerEnabled && m_bExternalTrigger;


    // reset ToStop flag
    m_bToStop = false;
    m_ttlConfigured = false;
    m_externalVolumeCompleted = false;
    m_cancelExternalResetWait = false;
    m_responseHighTimer.invalidate();

    if (m_bPhaseCorrection)
    {
        /********** survey mirror scan sequence **********/
        // asuming x&y GMs are at the bottom of the cross-lines before starting this sequence

        // scan y from bottom to top; x is fixed at 0
        A_line_actual = A_line/2;
        for (j=0; j<A_line_actual; j++)
        {
            aoBuffer[nAO*j] = 0;
            aoBuffer[nAO*j+1] = Min_VY + (double)j/((double)A_line_actual-1.0)*(Max_VY - Min_VY);
        }

        // move x&y GMs from top to left
        for (j=0; j<A_line_extra; j++)
        {
            aoBuffer[A_line + nAO*j] = (double)j/((double)A_line_extra-1.0)*Min_VX;
            aoBuffer[A_line + nAO*j+1] = Max_VY + (double)j/((double)A_line_extra-1.0)*Min_VY;
        }

        // scan x from left to right; y is fixed at 0
        for (j=0; j<A_line_actual; j++)
        {
            aoBuffer[A_line_total + nAO*j] = Min_VX + (double)j/((double)A_line_actual-1.0)*(Max_VX - Min_VX);
            aoBuffer[A_line_total + nAO*j+1] = 0;
        }

        // return x&y GMs from right to bottom
        for (j=0; j<A_line_extra; j++)
        {
            aoBuffer[A_line_total + A_line + nAO*j] = Max_VX + (double)j/((double)A_line_extra-1.0)*Min_VX;
            aoBuffer[A_line_total + A_line + nAO*j+1] = (double)j/((double)A_line_extra-1.0)*Min_VY;;
        }
        /******* survey mirror scan sequence complete *******/
    }
    else if (m_nBScanRepeats > 1)
    {
        // Repeat each full B-scan while retaining smooth X/Y flyback segments.
        int A_line_total_actual, A_line_extra_actual;
        A_line_actual = A_line;
        A_line_total_actual = A_line_total;
        A_line_extra_actual = A_line_extra;
        for (; j<A_line_total*B_line_total*m_nBScanRepeats; j++)
        {
            nx=j%(A_line_total*m_nBScanRepeats);
            ny=j/(A_line_total*m_nBScanRepeats);
            nxa=nx%A_line_total_actual;
            if (Min_VX == Max_VX)
                aoBuffer[nAO*j] = Max_VX;
            else{
                if (nxa < A_line_actual){
                    aoBuffer[nAO*j] = Min_VX+(double)nxa/((double)A_line_actual-1.0)*(Max_VX-Min_VX);
                }
                else{
                    aoBuffer[nAO*j] = (Max_VX+Min_VX)/2+cos(((double)nxa-(double)A_line_actual)/((double)A_line_extra_actual-1.0)*PI)*((Max_VX-Min_VX)/2);
                }
            }

            if (Min_VY == Max_VY)
                aoBuffer[nAO*j+1] = Max_VY;
            else{
                if (ny < B_line)
                    aoBuffer[nAO*j+1] = Min_VY+(double)ny/((double)B_line-1.0)*(Max_VY-Min_VY);
                else
                    aoBuffer[nAO*j+1] = (Max_VY+Min_VY)/2+cos(((double)ny-(double)B_line)/((double)B_line_extra-1.0)*PI)*((Max_VY-Min_VY)/2);
            }
        }
    }
    else if (m_nAScanRepeats > 1)
    {
        // For multiple A-scan repeats.
        int flow_avg = m_nAScanRepeats;
        A_line_actual = A_line/flow_avg;
        for (; j<A_line_total*B_line_total; j++)
        {
            nx=j%A_line_total;
            ny=j/A_line_total;
            nxa=nx/flow_avg;
            if (Min_VX == Max_VX)
                aoBuffer[nAO*j] = Max_VX;
            else{
                if (nx < A_line){
                    aoBuffer[nAO*j] = Min_VX+(double)nxa/((double)A_line_actual-1.0)*(Max_VX-Min_VX);
                }
                else{
                    aoBuffer[nAO*j] = (Max_VX+Min_VX)/2+cos(((double)nx-(double)A_line)/((double)A_line_extra-1.0)*PI)*((Max_VX-Min_VX)/2);
                }
            }

            if (Min_VY == Max_VY)
                aoBuffer[nAO*j+1] = Max_VY;
            else{
                if (ny < B_line)
                    aoBuffer[nAO*j+1] = Min_VY+(double)ny/((double)B_line-1.0)*(Max_VY-Min_VY);
                else
                    aoBuffer[nAO*j+1] = (Max_VY+Min_VY)/2+cos(((double)ny-(double)B_line)/((double)B_line_extra-1.0)*PI)*((Max_VY-Min_VY)/2);
            }
        }
        //printf("data[0]: %f, data[2]: %f, data[4]: %f, data[6]: %f, data[2048]: %f, data[2050]: %f,\n", data[0], data[2], data[4], data[6], data[2048], data[2050]);
    }
    else
    {
        // Standard raster: X advances within each line; Y advances between lines.
        for (; j<A_line_total*B_line_total; j++)
        {
            nx=j%A_line_total;
            ny=j/A_line_total;
            if (Min_VX == Max_VX)
                //--- Static ---
                aoBuffer[nAO*j] = Max_VX;
            else{
                if (nx < A_line){
                     //--- Forward sawtooth ---
                    aoBuffer[nAO*j] = Min_VX+(double)nx/((double)A_line-1.0)*(Max_VX-Min_VX);

                }
                else{
                    //--- Reverse flyback ---
                    aoBuffer[nAO*j] = (Max_VX+Min_VX)/2+cos(((double)nx-(double)A_line)/((double)A_line_extra-1.0)*PI)*((Max_VX-Min_VX)/2);

                }
            }
            //--- Define Y galvo output (odd indices) ---
            if (Min_VY == Max_VY)
                //--- Static ---
                aoBuffer[nAO*j+1] = Max_VY;
            else{
                if (m_bScanY && Global::ptr()->GetScanMode() == Global::Mode2D)
                //--- 2D Mode: Old code for B Scan with Y galvo (fast sawtooth) ---
                {
                    if (nx < A_line)
                        //--- Forward sawtooth ---
                        aoBuffer[nAO*j+1] = Min_VY+(double)nx/((double)A_line-1.0)*(Max_VY-Min_VY);
                    else
                        //--- Reverse flyback ---
                        aoBuffer[nAO*j+1] = (Max_VY+Min_VY)/2+cos(((double)nx-(double)A_line)/((double)A_line_extra-1.0)*PI)*((Max_VY-Min_VY)/2);
                }
                else
                {
                 //--- 3D Mode: Old code for B scan with Y galvo (slow sawtooth) ---
                    if (ny < B_line)
                        //--- Forward sawtooth ---
                        aoBuffer[nAO*j+1] = Min_VY+(double)ny/((double)B_line-1.0)*(Max_VY-Min_VY);
                    else
                        //--- Reverse flyback ---
                        aoBuffer[nAO*j+1] = (Max_VY+Min_VY)/2+cos(((double)ny-(double)B_line)/((double)B_line_extra-1.0)*PI)*((Max_VY-Min_VY)/2);
                }
            }
        }
    }
    // Generate a short, sample-synchronous digital pulse at every B-line start.
    int totalSamples = A_line_total * B_line_total;
    int triggerWidth = 5; // samples, adjust as needed
    for (int j = 0; j < totalSamples; j++)
    {
        int nx = j % A_line_total;

        // Short trigger pulse at beginning of each B-line
        if (nx < triggerWidth)
            bLineTrigBuffer[j] = 1;
        else
            bLineTrigBuffer[j] = 0;
    }
    qDebug() << "Buffers configured";
    int32 samplesPerChan = (int32)(A_line_total * B_line_total);
    qDebug() << "Samples Per Channel:" << samplesPerChan;
    /*********************************************/
    /* Create Tasks                              */
    /*********************************************/

    DAQmxErrChk(DAQmxCreateTask("Master AO task", &gMasterAOtaskHandle));
    DAQmxErrChk(DAQmxCreateTask("Slave DO task", &gSlaveChtaskHandle));

    /*********************************************/
    /* Master AO task: galvos                    */
    /*********************************************/

    DAQmxErrChk(DAQmxCreateAOVoltageChan(
        gMasterAOtaskHandle,
        "Dev2/ao0",
        "",
        -9.9,
        9.9,
        DAQmx_Val_Volts,
        NULL));

    DAQmxErrChk(DAQmxCreateAOVoltageChan(
        gMasterAOtaskHandle,
        "Dev2/ao1",
        "",
        -9.9,
        9.9,
        DAQmx_Val_Volts,
        NULL));

    qDebug() << "AO channels created";

    /*********************************************/
    /* Slave DO task: B-line trigger             */
    /*********************************************/

    // IMPORTANT:
    // Use the digital port/line name

    DAQmxErrChk(DAQmxCreateDOChan(
        gSlaveChtaskHandle,
        "Dev2/port0/line0",
        "",
        DAQmx_Val_ChanPerLine));

    qDebug() << "DO channel created";

    /*********************************************/
    /* Configure AO timing                       */
    /*********************************************/

    DAQmxErrChk(DAQmxCfgSampClkTiming(
        gMasterAOtaskHandle,
        "",                       // AO uses onboard clock
        m_nALineFrequency,
        DAQmx_Val_Rising,
        DAQmx_Val_ContSamps,
        samplesPerChan));

    DAQmxErrChk(DAQmxCfgOutputBuffer(
        gMasterAOtaskHandle,
        samplesPerChan));

    qDebug() << "AO timing configured";

    /*********************************************/
    /* Configure DO timing synced to AO clock    */
    /*********************************************/

    // The DO task is clocked by the AO sample clock.
    // This is the key part that makes AO and DO sample-synchronous.
    DAQmxErrChk(DAQmxCfgSampClkTiming(
        gSlaveChtaskHandle,
        "/Dev2/ao/SampleClock",
        m_nALineFrequency,
        DAQmx_Val_Rising,
        DAQmx_Val_ContSamps,
        samplesPerChan));

    DAQmxErrChk(DAQmxCfgOutputBuffer(
        gSlaveChtaskHandle,
        samplesPerChan));

    qDebug() << "DO timing configured from AO sample clock";

    /*********************************************/
    /* Configure DO start trigger from AO start  */
    /*********************************************/

    // Do not export to PFI1 and then listen on PFI2.
    // Use the internal AO start trigger directly.
    DAQmxErrChk(DAQmxCfgDigEdgeStartTrig(
        gSlaveChtaskHandle,
        "/Dev2/ao/StartTrigger",
        DAQmx_Val_Rising));

    qDebug() << "DO task configured to start from AO StartTrigger";

    /*********************************************/
    /* Write AO buffer                           */
    /*********************************************/

    // For DAQmxWriteAnalogF64, numSampsPerChan is samples per AO channel.
    // You have 2 AO channels, so aoBuffer must contain:
    // [X0, Y0, X1, Y1, X2, Y2, ...]
    // Length = samplesPerChan * 2.
    DAQmxErrChk(DAQmxWriteAnalogF64(
        gMasterAOtaskHandle,
        samplesPerChan,
        0,                         // AutoStart = false
        10.0,
        DAQmx_Val_GroupByScanNumber,
        aoBuffer,
        &numMasterWritten,
        NULL));

    qDebug() << "AO samples written per channel:" << numMasterWritten;

    /*********************************************/
    /* Write DO buffer                           */
    /*********************************************/

    // bLineTrigBuffer must be uInt8*, length = samplesPerChan.
    // Values should be 0 or 1.
    DAQmxErrChk(DAQmxWriteDigitalLines(
        gSlaveChtaskHandle,
        samplesPerChan,
        0,                         // AutoStart = false
        10.0,
        DAQmx_Val_GroupByChannel,
        bLineTrigBuffer,
        &doWritten,
        NULL));

    qDebug() << "DO samples written per channel:" << doWritten;

    qDebug() << "DAQ tasks configured";

    if (external)
    {
        const char* counterCh1 = "Dev2/ctr1";
        const char* counterCh2 = "Dev2/ctr2";
        const char* counterArmInput = "/Dev2/PFI10";
        const char* counterArmOutput = "Dev2/port2/line2";
        const char* timebase = "/Dev2/100MHzTimebase";
        const char* timestampInputCh1 = "/Dev2/PFI1";
        const char* timestampInputCh2 = "/Dev2/PFI4";
        const char* stageReadyLine = "Dev2/port0/line6"; // Active-LOW movement request input.
        const char* runStripLine = "Dev2/port0/line7";   // Acquisition response output.
        const uInt64 bufferSamples = 100000;
        const uInt32 writeEveryN = 1000;
        uInt8 low = 0;

        DAQmxErrChk(DAQmxCreateTask("TTL timestamps Ch1", &gTimeStampCh1));
        DAQmxErrChk(DAQmxCreateTask("TTL timestamps Ch2", &gTimeStampCh2));
        DAQmxErrChk(DAQmxCreateCICountEdgesChan(
            gTimeStampCh1, counterCh1, "", DAQmx_Val_Rising, 0, DAQmx_Val_CountUp));
        DAQmxErrChk(DAQmxCreateCICountEdgesChan(
            gTimeStampCh2, counterCh2, "", DAQmx_Val_Rising, 0, DAQmx_Val_CountUp));
        DAQmxErrChk(DAQmxSetCICountEdgesInitialCnt(gTimeStampCh1, counterCh1, 0));
        DAQmxErrChk(DAQmxSetCICountEdgesInitialCnt(gTimeStampCh2, counterCh2, 0));

        DAQmxErrChk(DAQmxCreateTask("Arm TTL timestamp counters", &gArmTTL));
        DAQmxErrChk(DAQmxCreateDOChan(
            gArmTTL, counterArmOutput, "", DAQmx_Val_ChanForAllLines));
        DAQmxErrChk(DAQmxWriteDigitalLines(
            gArmTTL, 1, 1, 10.0, DAQmx_Val_GroupByChannel, &low, NULL, NULL));

        DAQmxErrChk(DAQmxSetArmStartTrigType(gTimeStampCh1, DAQmx_Val_DigEdge));
        DAQmxErrChk(DAQmxSetDigEdgeArmStartTrigSrc(gTimeStampCh1, counterArmInput));
        DAQmxErrChk(DAQmxSetDigEdgeArmStartTrigEdge(gTimeStampCh1, DAQmx_Val_Rising));
        DAQmxErrChk(DAQmxSetArmStartTrigType(gTimeStampCh2, DAQmx_Val_DigEdge));
        DAQmxErrChk(DAQmxSetDigEdgeArmStartTrigSrc(gTimeStampCh2, counterArmInput));
        DAQmxErrChk(DAQmxSetDigEdgeArmStartTrigEdge(gTimeStampCh2, DAQmx_Val_Rising));

        DAQmxErrChk(DAQmxSetCICountEdgesTerm(gTimeStampCh1, counterCh1, timebase));
        DAQmxErrChk(DAQmxSetCICountEdgesTerm(gTimeStampCh2, counterCh2, timebase));
        DAQmxErrChk(DAQmxCfgSampClkTiming(
            gTimeStampCh1, timestampInputCh1, 1.0, DAQmx_Val_Rising,
            DAQmx_Val_ContSamps, bufferSamples));
        DAQmxErrChk(DAQmxCfgSampClkTiming(
            gTimeStampCh2, timestampInputCh2, 1.0, DAQmx_Val_Rising,
            DAQmx_Val_ContSamps, bufferSamples));

        DAQmxErrChk(DAQmxRegisterEveryNSamplesEvent(
            gTimeStampCh1, DAQmx_Val_Acquired_Into_Buffer, writeEveryN, 0,
            &SweptSourceDigitizer::OnTTLBatchCh1, this));
        DAQmxErrChk(DAQmxRegisterEveryNSamplesEvent(
            gTimeStampCh2, DAQmx_Val_Acquired_Into_Buffer, writeEveryN, 0,
            &SweptSourceDigitizer::OnTTLBatchCh2, this));

        DAQmxErrChk(DAQmxCreateTask("Read movement request", &stageReady));
        DAQmxErrChk(DAQmxCreateDIChan(
            stageReady, stageReadyLine, "", DAQmx_Val_ChanForAllLines));
        DAQmxErrChk(DAQmxCreateTask("Drive acquisition response", &RunStrip));
        DAQmxErrChk(DAQmxCreateDOChan(
            RunStrip, runStripLine, "", DAQmx_Val_ChanForAllLines));
        DAQmxErrChk(DAQmxWriteDigitalLines(
            RunStrip, 1, 1, 10.0, DAQmx_Val_GroupByChannel, &low, NULL, NULL));

        m_ttlConfigured = true;
        qDebug() << "TTL timestamp and movement-handshake tasks configured";
    }

    /*********************************************/
    // Initialization of Alazar Digitizer Board
    /*********************************************/

    // Each Alazar DMA record contains one complete A-line including flyback samples.
    AcqWinWidth = this->m_nZSize;
    AcqWinHeight = A_line_total;

    bytesPerPixel = sizeof(Int16);
    m_bufAddrSize = AcqWinWidth * AcqWinHeight * bytesPerPixel;

    RETURN_CODE retCode; // Status returned by ATS SDK calls.
    double samplesPerSec = m_nALineFrequency; // Informational; clock is configured below.

    // TODO: Select clock parameters as required to generate this sample rate.
    //
    // For example:
    // - For internal clocking, if sample rate is 100.e6 (100 MS/s), then: select clock source
    // INTERNAL_CLOCK and sample rate SAMPLE_RATE_100MSPS
    //
    // - For external clocking, where the sampling speed is the same as external clock frequency
    // [K-clock] select clock source FAST_EXTERNAL_CLOCK, sample rate SAMPLE_RATE_USER_DEF, and
    // connect the external clock signal to the EXT CLK BNC connector.
    //
    // - For locking the digitizer clock to an external 10 MHz reference clock, select clock source
    // EXTERNAL_CLOCK_10MHZ_REF, pass the value of the sample clock to generate in Hertz (for
    // example 100000000 for 100 MS/s), and connect the 10 MHz external clock signal to the EXT CLK
    // BNC connector.

    // retCode = AlazarSetCaptureClock(boardHandle,
    //                                INTERNAL_CLOCK,
    //                                 SAMPLE_RATE_200MSPS,
    //                                 CLOCK_EDGE_RISING,
    //                                 0);
    retCode = AlazarSetCaptureClock(boardHandle,
                                  EXTERNAL_CLOCK_AC,
                                    SAMPLE_RATE_300MSPS,
                                    CLOCK_EDGE_RISING,
                                    0);
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarSetCaptureClock failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
    }


    // TODO: Select channel A input parameters as required

    retCode = AlazarInputControlEx(boardHandle,
                                   CHANNEL_A,
                                   DC_COUPLING,
                                   INPUT_RANGE_PM_400_MV,
                                   IMPEDANCE_50_OHM);
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarInputControlEx failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
    }

    // TODO: Select channel B input parameters as required

    retCode = AlazarInputControlEx(boardHandle,
                                   CHANNEL_B,
                                   DC_COUPLING,
                                   INPUT_RANGE_PM_400_MV,
                                   IMPEDANCE_50_OHM);
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarInputControlEx failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
    }

    // TODO: Select trigger inputs and levels as required.
    //
    // NOTE: CS (Continuous Streaming) mode does not wait for a trigger event before acquiring
    // a record, therefore trigger-related parameters have no effect.

    retCode = AlazarSetTriggerOperation(boardHandle,
                                        TRIG_ENGINE_OP_J,
                                        TRIG_ENGINE_J,
                                        TRIG_EXTERNAL,
                                        TRIGGER_SLOPE_POSITIVE,
                                        192,
                                        TRIG_ENGINE_K,
                                        TRIG_DISABLE,
                                        TRIGGER_SLOPE_POSITIVE,
                                        128);
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarSetTriggerOperation failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
    }

    // TODO: Select external trigger parameters as required. AlazarSetExternalTrigger has no effect
    // unless AlazarSetTriggerOperation is configured with TRIG_EXTERNAL as Source.
    // JG-Changing Ex Trigger to 50Ohm input and 2.5V range to match A-line trigger output of Axsun Source
    retCode = AlazarSetExternalTrigger(boardHandle,
                                       DC_COUPLING,
                                       ETR_2V5_50OHM);

    // TODO: Set trigger delay as required. Set the time, in sample clocks, to wait after receiving
    // a trigger event before capturing a record for the trigger.

    // NOTE:
    //
    // The trigger delay has a board-specific alignment requirement. Please review the
    // Board-Specific information section of the ATS-SDK guide
    // (https://docs.alazartech.com/ats-sdk-user-guide/latest/board-specific-info.html).

    U32 triggerDelay_samples = 0;
    retCode = AlazarSetTriggerDelay(boardHandle, triggerDelay_samples);
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarSetTriggerDelay failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
    }

    // TODO: Set trigger timeout as required.

    // NOTE:
    //
    // The board will wait for this amount of time for a trigger event. If a trigger event does not
    // arrive, then the board will generate a software trigger. Set the trigger timeout value to 0
    // to force the board to wait forever for a trigger event.
    //
    // IMPORTANT:
    //
    // The trigger timeout value should be set to zero after appropriate trigger parameters have
    // been determined, otherwise the board may trigger if the timeout interval expires before a
    // hardware trigger event arrives.

    retCode = AlazarSetTriggerTimeOut(boardHandle, 0);
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarSetTriggerTimeOut failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
    }

    // TODO: Configure AUX I/O connector as required. This sample program configures the AUX I/O to
    // be a trigger output. AUX I/O can also be configured as a frame trigger
    // (AUX_IN_TRIGGER_ENABLE) for imaging applications. Refer to ATS-SDK manual
    // (https://docs.alazartech.com/ats-sdk-user-guide/latest/reference/AlazarConfigureAuxIO.html)
    //retCode = AlazarConfigureAuxIO(boardHandle, AUX_OUT_TRIGGER, 0);
    retCode = AlazarConfigureAuxIO(boardHandle, AUX_IN_TRIGGER_ENABLE,TRIGGER_SLOPE_POSITIVE );
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarConfigureAuxIO failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
    }

    //U32 samplesPerBuffer = AcqWinWidth * AcqWinHeight;
    //qDebug() << "samples per buffer:" << samplesPerBuffer;
    qDebug() << "AcqWinWidth per buffer:" << AcqWinWidth;

    // TODO: Select which channels to capture (A, B, or both). Channels to capture should be
    // combined using a bitwise OR.
    U32 channelMask = CHANNEL_A; // ATS bit mask of enabled input channels.
    int channelCount = 1; // Used when calculating interleaved DMA byte size.
    if (m_bActiveSource[0] && m_bActiveSource[1])
    {
        channelMask = (CHANNEL_A | CHANNEL_B);
        channelCount = 2;
    }
    else if (m_bActiveSource[1])
        channelMask = CHANNEL_B;

    // Get the sample size in bits, and the on-board memory size in samples per channel
    U8 bitsPerSample; // ADC storage resolution reported by the board.
    U32 maxSamplesPerChannel; // Board capacity returned for diagnostics/future checks.
    retCode = AlazarGetChannelInfo(boardHandle, &maxSamplesPerChannel, &bitsPerSample);
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarGetChannelInfo failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
    }

    // Calculate the size of each DMA buffer in bytes
    float bytesPerSample = (float)((bitsPerSample + 7) / 8);
    bytesPerBuffer = (U32)(bytesPerSample * AcqWinWidth *AcqWinHeight * channelCount + 0.5);

    // Calculate the number of buffers in the acquisition
    U32 buffersPerAcquisition = B_line_total; // Expected records; stream is configured infinite.

    U32 bufferIndex;
    BOOL success = TRUE; // Tracks ATS setup independently of DAQmx's error value.
    for (bufferIndex = 0; (bufferIndex < BUFFER_COUNT) && success; bufferIndex++)
    {
        BufferArray[bufferIndex] = (U16 *)AlazarAllocBufferU16(boardHandle, bytesPerBuffer);
        if (BufferArray[bufferIndex] == NULL)
        {
            printf("Error: Alloc %u bytes failed\n", bytesPerBuffer); fflush(0);
            success = FALSE;
        }
    }

    if (success)
    {
        U32 admaFlags = ADMA_EXTERNAL_STARTCAPTURE | ADMA_NPT | ADMA_FIFO_ONLY_STREAMING;
        //if (channelCount > 1)

        retCode = AlazarBeforeAsyncRead(boardHandle, channelMask,
                                        0, //No preTriggerSamples
                                        AcqWinWidth,
                                        AcqWinHeight,
                                        0x7FFFFFFF, // Ignored. Behave as if infinite acquisition
                                        admaFlags);
        if (retCode != ApiSuccess)
        {
            printf("Error: AlazarBeforeAsyncRead failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
            success = FALSE;
        }
    }

    // Add the buffers to a list of buffers available to be filled by the board

    for (bufferIndex = 0; (bufferIndex < BUFFER_COUNT) && (success == TRUE); bufferIndex++)
    {
        U16 *pBuffer = BufferArray[bufferIndex];
        retCode = AlazarPostAsyncBuffer(boardHandle, pBuffer, bytesPerBuffer);
        if (retCode != ApiSuccess)
        {
            printf("Error: AlazarPostAsyncBuffer %u failed -- %s\n", bufferIndex,
                   AlazarErrorToText(retCode));
            success = FALSE;
        }
    }


    // Record enabled-channel state so future startups can detect configuration changes.
    if (m_bActiveSource[0])
    {
        if (!m_prevOpt.active_source0)
        {
        }
        m_prevOpt.active_source0 = true;
    }


    /*********************************************/
    // Initialization of camera-2
    /*********************************************/
    if (m_bActiveSource[1])
    {
        if (!m_prevOpt.active_source1)
        {
        }
        m_prevOpt.active_source1 = true;
    }

    qDebug() << "Time taken to start up" << et.elapsed();

//}

Error:
    // DAQmxErrChk jumps here. ATS failures use success/console diagnostics and
    // currently do not assign error, so they do not enter this cleanup branch.
    if (error)
    {
        DAQmxGetExtendedErrorInfo(errBuff, sizeof(errBuff));
        QString msg = "Error occurred while starting up. ";
        msg += errBuff;

        m_bToStop = true;
        DoStop();
        qDebug() << msg;
        emit Error(msg);
    }
}

bool SweptSourceDigitizer::WaitForMovementRequestLevel(
    uInt8 expectedLevel,
    int timeoutMs,
    const QString& description,
    QString& errorMessage)
{
    // Poll the static digital level so Stop remains responsive during either handshake wait.
    QElapsedTimer timer;
    timer.start();
    while (!m_bToStop)
    {
        int32 samplesRead = 0;
        uInt8 pinValue = expectedLevel == 0 ? 1 : 0;
        const int32 readError = DAQmxReadDigitalLines(
            stageReady,
            1,
            0.1,
            DAQmx_Val_GroupByChannel,
            &pinValue,
            1,
            &samplesRead,
            NULL,
            NULL);
        if (DAQmxFailed(readError))
        {
            char errorBuffer[2048] = { '\0' };
            DAQmxGetExtendedErrorInfo(errorBuffer, sizeof(errorBuffer));
            errorMessage = QString("Unable to read movement request while waiting for %1: %2")
                .arg(description, QString::fromLocal8Bit(errorBuffer));
            return false;
        }
        if (samplesRead == 1 && pinValue == expectedLevel)
            return true;
        if (timeoutMs >= 0 && timer.elapsed() >= timeoutMs)
        {
            errorMessage = QString("Timed out waiting for %1.").arg(description);
            return false;
        }
        QThread::msleep(5);
    }
    return false;
}

void SweptSourceDigitizer::DoRun()
{
    // Select the next reusable DataSource output buffer across successive runs.
    static qlonglong buffer_index = 0;

    if (m_bToStop)
        return;

    int error = 0; // DAQmx status for the shared Error label.
    uInt32 currBufNum0 = 0, currBufNum1 = 0;
    //Int16* bufAddr0 = NULL;
   //Int16* bufAddr1 = NULL;
    U16* bufAddr0 = NULL; // Start of channel A samples in the completed DMA buffer.
    U16* bufAddr1 = NULL; // Start of channel B samples (or same buffer if B-only).
    char    errBuff[2048] = { '\0' };
    int bytesPerPixel = sizeof(Int16);
    int counter = 0; // Frame number emitted with DataAvailable.
    const bool external = m_bExternalTriggerEnabled && m_bExternalTrigger;
    const int tileFrameTarget = m_nTargetFrame > 0 ? m_nTargetFrame : 1;
    uInt8 low = 0;
    uInt8 high = 1;
    QString runError;
    // Set the Buffer index to zero
    BufNum0 = 0;
    BufNum1 = 0;
    //    printf("A_line_total: %d:\n", A_line_total);
    //    printf("A_LINE_FREQ: %d:\n", m_nALineFrequency);

    BOOL success = TRUE;
    RETURN_CODE retCode;
    int nDataSizeInBytes = m_nZSize*A_line*sizeof(Int16); // Useful image bytes/channel.
    int nDataExtraInBytes = m_nZSize*m_nALineExtra*sizeof(Int16); // Flyback bytes to skip.
    int nDataSize = m_nZSize*A_line; // Useful samples/channel.

    if (external)
    {
        if (!m_ttlConfigured || !gTimeStampCh1 || !gTimeStampCh2 ||
            !gArmTTL || !stageReady || !RunStrip)
        {
            runError = "External TTL tasks were not configured during startup.";
            goto Error;
        }

        m_invHz = TTL_INV_TIMEBASE;
        m_tick0 = 0;
        m_haveT0 = false;
        m_pendingTicksCh2.clear();

        QDir logDirectory(m_ttlLogPath);
        if (!logDirectory.exists() && !logDirectory.mkpath("."))
        {
            runError = QString("Unable to create TTL log directory: %1").arg(m_ttlLogPath);
            goto Error;
        }

        const QString day = QDate::currentDate().toString("yyyy_MM_dd");
        if (!logDirectory.mkpath(day) || !logDirectory.cd(day))
        {
            runError = QString("Unable to create TTL date directory below: %1").arg(m_ttlLogPath);
            goto Error;
        }

        const QString timestamp = QDateTime::currentDateTime().toString("yyyy_MM_dd__HH_mm_ss_zzz");
        const QString filePathCh1 = logDirectory.absoluteFilePath(
            QString("TTL_strip_%1_Ch1.csv").arg(timestamp));
        const QString filePathCh2 = logDirectory.absoluteFilePath(
            QString("TTL_strip_%1_Ch2.csv").arg(timestamp));

        {
            QMutexLocker locker(&m_ttlMutex);
            m_ttlWriterCh1.reset(new TimeStampWriter());
            m_ttlWriterCh2.reset(new TimeStampWriter());
            if (!m_ttlWriterCh1->open(filePathCh1))
            {
                runError = QString("Unable to open TTL log: %1").arg(filePathCh1);
            }
            else if (!m_ttlWriterCh2->open(filePathCh2))
            {
                runError = QString("Unable to open TTL log: %1").arg(filePathCh2);
            }
        }
        if (!runError.isEmpty())
            goto Error;

        qInfo().noquote() << "[TTL] Logging channel 1 to" << QDir::toNativeSeparators(filePathCh1);
        qInfo().noquote() << "[TTL] Logging channel 2 to" << QDir::toNativeSeparators(filePathCh2);

    }
    else
    {
        QMutexLocker locker(&m_ttlMutex);
        if (m_ttlWriterCh1)
        {
            m_ttlWriterCh1->close();
            m_ttlWriterCh1.reset();
        }
        if (m_ttlWriterCh2)
        {
            m_ttlWriterCh2->close();
            m_ttlWriterCh2.reset();
        }
        m_pendingTicksCh2.clear();
    }

    if (success)
    {
        U32 buffersCompleted = 0; // Drives the circular DMA slot selection.
        INT64 bytesTransferred = 0; // Running transfer metric retained for diagnostics.
        U32 buffersPerAcquisition = B_line_total; // Legacy finite-run count; loop is stop-driven.
        U32 bufferIndex;

        if (external)
        {
            DAQmxErrChk(DAQmxStartTask(stageReady));

            // LOW is a latched request, so accept it even if it arrived while
            // MainWindow was closing the previous file and rebuilding tasks.
            qDebug() << "Waiting for active-low movement request";
            if (!WaitForMovementRequestLevel(
                    low,
                    -1,
                    "active-low movement request",
                    runError))
            {
                if (m_bToStop)
                    return;
                goto Error;
            }

            qDebug() << "Movement request received; arming swept-source acquisition";

            // Arm timestamp capture only after accepting this tile request so
            // pre-request pulses cannot enter the tile's CSV files.
            DAQmxErrChk(DAQmxStartTask(gTimeStampCh1));
            DAQmxErrChk(DAQmxStartTask(gTimeStampCh2));
            DAQmxErrChk(DAQmxWriteDigitalLines(
                gArmTTL, 1, 1, 10.0, DAQmx_Val_GroupByChannel, &high, NULL, NULL));
            QThread::msleep(1);
            DAQmxErrChk(DAQmxWriteDigitalLines(
                gArmTTL, 1, 1, 10.0, DAQmx_Val_GroupByChannel, &low, NULL, NULL));
            qDebug() << "[TTL] Timestamp counters armed";
        }

        // Arm the digitizer only after the external stage handshake completes,
        // so its DMA ring cannot fill while the software is still waiting.
        retCode = AlazarStartCapture(boardHandle);
        if (retCode != ApiSuccess)
        {
            runError = QString("AlazarStartCapture failed: %1")
                .arg(AlazarErrorToText(retCode));
            goto Error;
        }

        // Arm the slave first so it is ready when starting AO emits its start trigger.
        DAQmxErrChk(DAQmxStartTask(gSlaveChtaskHandle));
        DAQmxErrChk(DAQmxStartTask(gMasterAOtaskHandle));

        if (external)
        {
            DAQmxErrChk(DAQmxWriteDigitalLines(
                RunStrip, 1, 1, 10.0, DAQmx_Val_GroupByChannel, &high, NULL, NULL));
            m_responseHighTimer.start();
            qDebug() << "Digitizer and scan outputs started; acquisition response HIGH";
        }

        while(!m_bToStop) // && buffersCompleted < buffersPerAcquisition)
        {
            // Hold the buffer whose index is BufNum. This is a cumulative buffer
            // index, if the buffer has not been acquired yet this function will block
            // until it is available. If the buffer has been overwritten this function
            // will return the last available buffer. Once the buffer is hold the buffer
            // won't be overwritten until it is released with imgSessionReleaseBuffer.

        // if ((counter != currBufNum0 && currBufNum0 != 0) || (counter != currBufNum1 && currBufNum1 != 0))
            // {
            //     qDebug() << "overwritten buffer" << counter << currBufNum0;
            //     if (!m_bIgnoreOverwrite)
            //     {
            //         m_bErrorOccurred = true;
            //         break;
            //     }
            // }
            //        //if(currBufNum1 - BufNum1)
            //        printf("BufNum0: %d; currBufNum0: %d; currBufNum1: %d bufAddr0: %x bufAddr1 %x\n",BufNum0, currBufNum0, currBufNum1, bufAddr0, bufAddr1); fflush(0);

            // TODO: Set a buffer timeout that is longer than the time
            //       required to capture all the records in one buffer.
            U32 timeout_ms = 5000;

            // Wait for the buffer at the head of the list of available buffers
            // to be filled by the board.
            bufferIndex = buffersCompleted % BUFFER_COUNT;
            U16 *pBuffer = BufferArray[bufferIndex];

            retCode = AlazarWaitAsyncBufferComplete(boardHandle, pBuffer, timeout_ms);
            if (retCode != ApiSuccess)
            {
                printf("Error: AlazarWaitAsyncBufferComplete failed -- %s\n",
                       AlazarErrorToText(retCode));
                success = FALSE;
            }

            if (success)
            {
                // The buffer is full and has been removed from the list
                // of buffers available for the board

                buffersCompleted++;
                bytesTransferred += bytesPerBuffer;

                // TODO: Process sample data in this buffer.

                // NOTE:
                //
                // While you are processing this buffer, the board is already filling the next
                // available buffer(s).
                //
                // You MUST finish processing this buffer and post it back to the board before
                // the board fills all of its available DMA buffers and on-board memory.
                //
                // Samples are arranged in the buffer as follows: S0A, S0B, ..., S1A, S1B, ...
                // with SXY the sample number X of channel Y.
                //
                // A 12-bit sample code is stored in the most significant bits of in each 16-bit
                // sample value.
                // Sample codes are unsigned by default. As a result:
                // - a sample code of 0x0000 represents a negative full scale input signal.
                // - a sample code of 0x8000 represents a ~0V signal.
                // - a sample code of 0xFFFF represents a positive full scale input signal.

                //bufAddr0 = (Int16*)pBuffer;
                //bufAddr1 = (Int16*)pBuffer + bytesPerBuffer/sizeof(Int16)/2;
                bufAddr0 = pBuffer;
                bufAddr1 = pBuffer + bytesPerBuffer/sizeof(U16)/2;
                if (!m_bActiveSource[0] && m_bActiveSource[1])
                    bufAddr1 = pBuffer;
            }

            // Copy only useful samples into an application buffer; the DMA buffer
            // must be reposted quickly so the board does not exhaust its ring.
            m_buffer = (short int*)m_bufferList[(buffer_index++)%NUM_SECONDARY_BUFFERS];
            if (m_bActiveSource[0])
            {
                if (m_bPhaseCorrection)
                {
                    memcpy(m_bufferUnsigned, bufAddr0, nDataSizeInBytes/2);
                    memcpy(((unsigned char*)m_bufferUnsigned)+nDataSizeInBytes/2, ((unsigned char*)bufAddr0)+nDataSizeInBytes/2+nDataExtraInBytes, nDataSizeInBytes/2);
                }
                else
                    memcpy(m_bufferUnsigned, bufAddr0, nDataSizeInBytes);
            }
            // In B-only mode reverse each spectral line to match the orientation
            // expected by downstream processing.
            if (!m_bActiveSource[0] && m_bActiveSource[1])
            {
                if (m_bPhaseCorrection)
                {
                    memcpy(m_bufferUnsigned, bufAddr1, nDataSizeInBytes/2);
                    memcpy(((unsigned char*)m_bufferUnsigned)+nDataSizeInBytes/2, ((unsigned char*)bufAddr1)+nDataSizeInBytes/2+nDataExtraInBytes, nDataSizeInBytes/2);
                }
                else
                {
                    //    memcpy(m_buffer, bufAddr1, nDataSizeInBytes);
                    for (int j = 0; j < A_line; j++)
                    {
                        U16* p = ((U16*)m_bufferUnsigned)+j*m_nZSize;
                        U16* p2 = ((U16*)bufAddr1)+j*m_nZSize;
                        for (int i = 0; i < m_nZSize; i++)
                            p[m_nZSize-1-i] = p2[i];
                    }
                }
            }
            // Dual-channel samples arrive interleaved; split even and odd samples
            // into two contiguous channel planes in m_bufferUnsigned.
            if (m_bActiveSource[0] && m_bActiveSource[1])
            {
                if (m_bPhaseCorrection)
                {
                    memcpy(((unsigned char*)m_bufferUnsigned)+nDataSizeInBytes, bufAddr1, nDataSizeInBytes/2);
                    memcpy(((unsigned char*)m_bufferUnsigned)+nDataSizeInBytes+nDataSizeInBytes/2, ((unsigned char*)bufAddr1)+nDataSizeInBytes/2+nDataExtraInBytes, nDataSizeInBytes/2);
                }
                else
                {
                    //                memcpy(((char*)m_buffer)+nDataSizeInBytes, bufAddr1, nDataSizeInBytes);
                    for (int j = 0; j < A_line; j++)
                    {
                        //JG 5/4/26 De-interleave CH1 & CH2 , leaving flipping for now, will undo later
                        //JG 6/18/26 Removing the flip
                        U16* p_ch1 = ((U16*)m_bufferUnsigned)+j*m_nZSize;
                        U16* p_ch2 = ((U16*)m_bufferUnsigned)+nDataSize+j*m_nZSize;
                        U16* p2 = ((U16*)bufAddr0)+j*m_nZSize;
                        for (int i = 0; i < m_nZSize; i++){
                            p_ch1[i] = p2[2*i];
                            //p_ch2[m_nZSize-1-i] = p2[2*i+1];
                            p_ch2[i] = p2[2*i+1];
                        }
                    }


                    // int nSizePerLine = m_nZSize*sizeof(Int16);
                    // for (int i = 0; i < A_line; i++)
                    // {
                    //    memcpy(((char*)m_buffer)+nDataSizeInBytes+nSizePerLine*(A_line-1-i), ((char*)bufAddr1)+nSizePerLine*i, nSizePerLine);
                    // }
                }
            }

            //        if (m_nTargetFrame <= 0 || counter < m_nTargetFrame)
            // Convert the ADC's unsigned midpoint representation to signed samples.
            int nSize = nDataSize*(IsDualSourceOn()?2:1);
            for (int i = 0; i < nSize; i++)
            {
                m_buffer[i] = (int)(m_bufferUnsigned[i]) - 32768;
            }
            emit DataAvailable(m_buffer, nDataSize*(IsDualSourceOn()?2:1), counter, m_nScanId);

            // Add the buffer to the end of the list of available buffers.
            if (success)
            {
                retCode = AlazarPostAsyncBuffer(boardHandle, pBuffer, bytesPerBuffer);
                if (retCode != ApiSuccess)
                {
                    printf("Error: AlazarPostAsyncBuffer failed -- %s\n",
                           AlazarErrorToText(retCode));
                    success = FALSE;
                }
            }
            // If the acquisition failed, exit the acquisition loop
            if (!success)
                break;

            counter++;
            // Now get next buffer
            BufNum0 ++;
            BufNum1 ++;

            if (external &&
                (m_nTargetFrame > 0 || !m_bRecording) &&
                counter >= tileFrameTarget)
            {
                {
                    QMutexLocker locker(&m_mutex);
                    m_externalVolumeCompleted = true;
                    m_bToStop = true;
                }
                qDebug() << "Tile frame target reached after"
                         << counter << "image(s)";
                break;
            }

            //     QThread::msleep(m_bFullSpeedMode?1:1);
        //  JG 5/4/26 Disabling this sleep, slows down 100 kHz swept source not sure if needed for other interfaces
            // Simply remove the sleep() call.
        }
    }
Error:
    // Stop all tasks and prevent automatic tile restart after a DAQ or ATS failure.
    if (!success && runError.isEmpty())
        runError = "Alazar acquisition failed.";
    if (error || !runError.isEmpty())
    {
        {
            QMutexLocker locker(&m_mutex);
            m_externalVolumeCompleted = false;
            m_cancelExternalResetWait = true;
        }
        m_bErrorOccurred = true;
        QString msg = runError;
        if (!m_bToStop)
        {
            if (!msg.isEmpty())
                msg += " ";
            msg += "Error occurred while collecting data. ";
        }

        if (DAQmxFailed(error))
        {
            DAQmxGetExtendedErrorInfo(errBuff, sizeof(errBuff));
            msg += errBuff;
        }

        DoStop();
        qDebug() << msg;
        emit Error(msg);
    }
}

void SweptSourceDigitizer::CompleteExternalVolume()
{
    // Recorder completion is authoritative when recording began during an
    // already-running preview and m_nTargetFrame was therefore left at zero.
    QMutexLocker locker(&m_mutex);
    if (!m_bExternalTriggerEnabled || !m_bExternalTrigger || m_bErrorOccurred)
        return;

    m_externalVolumeCompleted = true;
    m_cancelExternalResetWait = false;
    m_bToStop = true;
}

void SweptSourceDigitizer::CancelExternalVolume()
{
    // Manual Stop and error handling must interrupt the reset wait and must
    // never be interpreted as a completed tile eligible for automatic rearm.
    QMutexLocker locker(&m_mutex);
    m_externalVolumeCompleted = false;
    m_cancelExternalResetWait = true;
    m_bToStop = true;
}

int32 CVICALLBACK SweptSourceDigitizer::OnTTLBatchCh1(
    TaskHandle task, int32 type, uInt32 nSamples, void* callbackData)
{
    Q_UNUSED(type);
    Q_UNUSED(nSamples);

    SweptSourceDigitizer* self = static_cast<SweptSourceDigitizer*>(callbackData);
    if (!self)
        return 0;

    uInt32 available = 0;
    if (DAQmxGetReadAvailSampPerChan(task, &available) < 0 || available == 0)
        return 0;

    std::vector<uInt32> ticks(available);
    int32 samplesRead = 0;
    if (DAQmxReadCounterU32(
            task, static_cast<int32>(ticks.size()), 0.0, &ticks[0],
            static_cast<uInt32>(ticks.size()), &samplesRead, NULL) < 0 || samplesRead <= 0)
    {
        return 0;
    }

    ticks.resize(samplesRead);
    self->RecordTimestampSamples(ticks, true);
    return 0;
}

int32 CVICALLBACK SweptSourceDigitizer::OnTTLBatchCh2(
    TaskHandle task, int32 type, uInt32 nSamples, void* callbackData)
{
    Q_UNUSED(type);
    Q_UNUSED(nSamples);

    SweptSourceDigitizer* self = static_cast<SweptSourceDigitizer*>(callbackData);
    if (!self)
        return 0;

    uInt32 available = 0;
    if (DAQmxGetReadAvailSampPerChan(task, &available) < 0 || available == 0)
        return 0;

    std::vector<uInt32> ticks(available);
    int32 samplesRead = 0;
    if (DAQmxReadCounterU32(
            task, static_cast<int32>(ticks.size()), 0.0, &ticks[0],
            static_cast<uInt32>(ticks.size()), &samplesRead, NULL) < 0 || samplesRead <= 0)
    {
        return 0;
    }

    ticks.resize(samplesRead);
    self->RecordTimestampSamples(ticks, false);
    return 0;
}

void SweptSourceDigitizer::RecordTimestampSamples(
    const std::vector<uInt32>& ticks, bool channelOne)
{
    if (ticks.empty())
        return;

    QMutexLocker locker(&m_ttlMutex);

    if (channelOne && !m_haveT0)
    {
        m_tick0 = ticks[0];
        m_haveT0 = true;
    }

    if (!m_haveT0)
    {
        // Channel 2 may reach its callback before channel 1 establishes the
        // shared strip origin. Retain those samples instead of timestamping
        // them against an uninitialized origin.
        m_pendingTicksCh2.insert(m_pendingTicksCh2.end(), ticks.begin(), ticks.end());
        return;
    }

    TimeStampWriter* writer = channelOne ? m_ttlWriterCh1.get() : m_ttlWriterCh2.get();
    if (writer)
    {
        for (size_t i = 0; i < ticks.size(); ++i)
        {
            const uInt32 elapsedTicks = ticks[i] - m_tick0;
            writer->writeRow(ticks[i], static_cast<double>(elapsedTicks) * m_invHz);
        }
    }

    if (channelOne && m_ttlWriterCh2 && !m_pendingTicksCh2.empty())
    {
        for (size_t i = 0; i < m_pendingTicksCh2.size(); ++i)
        {
            const uInt32 tick = m_pendingTicksCh2[i];
            const uInt32 elapsedTicks = tick - m_tick0;
            m_ttlWriterCh2->writeRow(tick, static_cast<double>(elapsedTicks) * m_invHz);
        }
        m_pendingTicksCh2.clear();
    }
}


void SweptSourceDigitizer::TurnOnSLD(bool bOn)
{
    // This hardware path is compiled only for TELESTO2 builds. It creates the
    // digital-output task on first enable and writes the configured on/off mask.
#ifdef TELESTO2
    int error;
    if (bOn)
    {
        DAQmxErrChk (DAQmxCreateTask("",&DOHandle4SLD));
        DAQmxErrChk (DAQmxCreateDOChan(DOHandle4SLD,"Dev2/port0/line0:7","",DAQmx_Val_ChanForAllLines));

        DAQmxErrChk (DAQmxStartTask(DOHandle4SLD));
    }

    DAQmxErrChk (DAQmxWriteDigitalLines(DOHandle4SLD,1,1,10.0,DAQmx_Val_GroupByChannel,bOn?data_sldon:data_sldoff,NULL,NULL));
Error:
    return;
#endif
}

void SweptSourceDigitizer::DoStop()
{
    uInt8 low = 0;
    QString resetError;
    bool normalExternalCompletion = false;
    {
        QMutexLocker locker(&m_mutex);
        normalExternalCompletion =
            m_externalVolumeCompleted && !m_cancelExternalResetWait;
    }

    const auto resetWaitCancelled = [this]() -> bool
    {
        QMutexLocker locker(&m_mutex);
        return m_cancelExternalResetWait;
    };

    // Stop scan generation before reporting completion to movement. The master
    // AO task owns the clock used by the B-line DO task.
    if (gMasterAOtaskHandle)
    {
        DAQmxStopTask(gMasterAOtaskHandle);
    }
    if (gSlaveChtaskHandle)
        DAQmxStopTask(gSlaveChtaskHandle);

    // Abort DMA before lowering the acquisition response so movement cannot
    // begin the next move while the digitizer is still collecting this tile.
    RETURN_CODE retCode = AlazarAbortAsyncRead(boardHandle);
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarAbortAsyncRead failed -- %s\n", AlazarErrorToText(retCode));
        fflush(0);
        if (normalExternalCompletion)
        {
            resetError = QString("AlazarAbortAsyncRead failed before response LOW: %1")
                .arg(AlazarErrorToText(retCode));
        }
    }
    // Stop callbacks, drain sub-batch timestamp samples, then release counters.
    if (gTimeStampCh1)
    {
        DAQmxRegisterEveryNSamplesEvent(
            gTimeStampCh1, DAQmx_Val_Acquired_Into_Buffer, 0, 0, NULL, NULL);
    }
    if (gTimeStampCh2)
    {
        DAQmxRegisterEveryNSamplesEvent(
            gTimeStampCh2, DAQmx_Val_Acquired_Into_Buffer, 0, 0, NULL, NULL);
    }

    if (gTimeStampCh1)
        OnTTLBatchCh1(gTimeStampCh1, 0, 0, this);
    if (gTimeStampCh2)
        OnTTLBatchCh2(gTimeStampCh2, 0, 0, this);

    if (gTimeStampCh1)
    {
        DAQmxStopTask(gTimeStampCh1);
        DAQmxClearTask(gTimeStampCh1);
        gTimeStampCh1 = 0;
    }
    if (gTimeStampCh2)
    {
        DAQmxStopTask(gTimeStampCh2);
        DAQmxClearTask(gTimeStampCh2);
        gTimeStampCh2 = 0;
    }

    {
        QMutexLocker locker(&m_ttlMutex);

        // If channel 1 produced no pulse, keep channel 2 data usable by falling
        // back to its first observed tick as the relative origin.
        if (!m_haveT0 && !m_pendingTicksCh2.empty())
        {
            m_tick0 = m_pendingTicksCh2[0];
            m_haveT0 = true;
        }
        if (m_haveT0 && m_ttlWriterCh2)
        {
            for (size_t i = 0; i < m_pendingTicksCh2.size(); ++i)
            {
                const uInt32 tick = m_pendingTicksCh2[i];
                const uInt32 elapsedTicks = tick - m_tick0;
                m_ttlWriterCh2->writeRow(
                    tick, static_cast<double>(elapsedTicks) * m_invHz);
            }
        }
        m_pendingTicksCh2.clear();

        if (m_ttlWriterCh1)
        {
            m_ttlWriterCh1->close();
            m_ttlWriterCh1.reset();
        }
        if (m_ttlWriterCh2)
        {
            m_ttlWriterCh2->close();
            m_ttlWriterCh2.reset();
        }
    }

    if (gMasterAOtaskHandle)
    {
        DAQmxClearTask(gMasterAOtaskHandle);
        gMasterAOtaskHandle = 0;
    }
    if (gSlaveChtaskHandle)
    {
        DAQmxClearTask(gSlaveChtaskHandle);
        gSlaveChtaskHandle = 0;
    }
    if (gArmTTL)
    {
        DAQmxStopTask(gArmTTL);
        DAQmxClearTask(gArmTTL);
        gArmTTL = 0;
    }

    // Keep a very short tile observable to movement software that polls its
    // Digital In rather than registering an edge callback.
    while (normalExternalCompletion &&
           m_responseHighTimer.isValid() &&
           m_responseHighTimer.elapsed() < MOVEMENT_RESPONSE_MIN_HIGH_MS &&
           !resetWaitCancelled())
    {
        QThread::msleep(5);
    }

    // LOW means the tile is complete. stageReady and RunStrip stay allocated
    // until the movement request has returned HIGH.
    if (RunStrip)
    {
        const int32 writeError = DAQmxWriteDigitalLines(
            RunStrip, 1, 1, 10.0,
            DAQmx_Val_GroupByChannel, &low, NULL, NULL);
        if (DAQmxFailed(writeError) && normalExternalCompletion)
        {
            char errorBuffer[2048] = { '\0' };
            DAQmxGetExtendedErrorInfo(errorBuffer, sizeof(errorBuffer));
            resetError = QString("Unable to lower acquisition response: %1")
                .arg(QString::fromLocal8Bit(errorBuffer));
        }
    }
    else if (normalExternalCompletion)
    {
        resetError = "Acquisition response task was unavailable at tile completion.";
    }

    if (normalExternalCompletion && resetError.isEmpty() && stageReady)
    {
        QElapsedTimer resetTimer;
        resetTimer.start();
        bool resetObserved = false;
        qDebug() << "Tile complete; waiting for movement request reset HIGH";

        while (resetTimer.elapsed() < MOVEMENT_RESET_TIMEOUT_MS &&
               !resetWaitCancelled())
        {
            int32 samplesRead = 0;
            uInt8 pinValue = 0;
            const int32 readError = DAQmxReadDigitalLines(
                stageReady,
                1,
                0.1,
                DAQmx_Val_GroupByChannel,
                &pinValue,
                1,
                &samplesRead,
                NULL,
                NULL);
            if (DAQmxFailed(readError))
            {
                char errorBuffer[2048] = { '\0' };
                DAQmxGetExtendedErrorInfo(errorBuffer, sizeof(errorBuffer));
                resetError = QString("Unable to read movement request reset: %1")
                    .arg(QString::fromLocal8Bit(errorBuffer));
                break;
            }
            if (samplesRead == 1 && pinValue == 1)
            {
                resetObserved = true;
                qDebug() << "Movement request reset HIGH observed";
                break;
            }
            QThread::msleep(5);
        }

        if (!resetObserved && resetError.isEmpty() && !resetWaitCancelled())
            resetError = "Timed out waiting for movement request reset HIGH.";
    }
    else if (normalExternalCompletion && resetError.isEmpty() && !stageReady)
    {
        resetError = "Movement request task was unavailable at tile completion.";
    }

    if (stageReady)
    {
        DAQmxStopTask(stageReady);
        DAQmxClearTask(stageReady);
        stageReady = 0;
    }
    if (RunStrip)
    {
        DAQmxStopTask(RunStrip);
        DAQmxClearTask(RunStrip);
        RunStrip = 0;
    }

    m_ttlConfigured = false;
    m_responseHighTimer.invalidate();
    {
        QMutexLocker locker(&m_mutex);
        m_externalVolumeCompleted = false;
    }

    if (!resetError.isEmpty() && !resetWaitCancelled())
    {
        m_bErrorOccurred = true;
        qWarning().noquote() << resetError;
        emit Error(resetError);
    }

    // Keep DMA buffers alive while a recording still owns their data.
    if (!m_bRecording)
        DisposeCameraBuffer();
}

void SweptSourceDigitizer::DisposeCameraBuffer()
{
    // Release every ATS-allocated DMA block and reset cached channel state.
    QElapsedTimer et;
    et.start();
    // Free all memory allocated
    for (U32 bufferIndex = 0; bufferIndex < BUFFER_COUNT; bufferIndex++)
    {
        if (BufferArray[bufferIndex] != NULL)
        {
            AlazarFreeBufferU16(boardHandle, BufferArray[bufferIndex]);
            BufferArray[bufferIndex] = NULL;
        }
    }
    m_prevOpt.active_source0 = false;
    m_prevOpt.active_source1 = false;
    m_bRecording = false;

    qDebug() << "dispose buffer" << et.elapsed();
}

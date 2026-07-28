#include "SweptSourceDigitizer.h"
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

// NI-DAQ task handles: analog galvo output, digital B-line trigger, and optional SLD output.
static TaskHandle gMasterAOtaskHandle = 0, gSlaveChtaskHandle = 0, DOHandle4SLD = 0; //DO chan added by BL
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
    m_bPhaseCorrection(false)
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


    // reset ToStop flag
    m_bToStop = false;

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
        QString msg = "Error occured while starting up. ";
        DisposeCameraBuffer();

        m_bToStop = true;
        qDebug() << msg;
        emit Error(msg);
    }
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
    // Set the Buffer index to zero
    BufNum0 = 0;
    BufNum1 = 0;
    //    printf("A_line_total: %d:\n", A_line_total);
    //    printf("A_LINE_FREQ: %d:\n", m_nALineFrequency);

    BOOL success = TRUE;
    RETURN_CODE retCode;
    if (success)
    {
        retCode = AlazarStartCapture(boardHandle);
        if (retCode != ApiSuccess)
        {
            printf("Error: AlazarStartCapture failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
            success = FALSE;
        }
    }

    int nDataSizeInBytes = m_nZSize*A_line*sizeof(Int16); // Useful image bytes/channel.
    int nDataExtraInBytes = m_nZSize*m_nALineExtra*sizeof(Int16); // Flyback bytes to skip.
    int nDataSize = m_nZSize*A_line; // Useful samples/channel.

    if (success)
    {
        U32 buffersCompleted = 0; // Drives the circular DMA slot selection.
        INT64 bytesTransferred = 0; // Running transfer metric retained for diagnostics.
        U32 buffersPerAcquisition = B_line_total; // Legacy finite-run count; loop is stop-driven.
        U32 bufferIndex;

        // Arm the slave first so it is ready when starting AO emits its start trigger.
        DAQmxErrChk(DAQmxStartTask(gSlaveChtaskHandle));
        DAQmxErrChk(DAQmxStartTask(gMasterAOtaskHandle));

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

            //     QThread::msleep(m_bFullSpeedMode?1:1);
        //  JG 5/4/26 Disabling this sleep, slows down 100 kHz swept source not sure if needed for other interfaces
            // Simply remove the sleep() call.
        }
    }
Error:
    // Only DAQmx failures set error; stop all tasks before notifying the UI.
    if (error)
    {
        QString msg;
        if (!m_bToStop)
            msg = "Error occured while collecting data. ";

        DoStop();
        qDebug() << msg;
        emit Error(msg);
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
    // Abort DMA first so a run loop blocked in the ATS API can return.
    RETURN_CODE retCode = AlazarAbortAsyncRead(boardHandle);
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarAbortAsyncRead failed -- %s\n", AlazarErrorToText(retCode));
        fflush(0);
    }
    // Keep DMA buffers alive while a recording still owns their data.
    if (!m_bRecording)
        DisposeCameraBuffer();
    if (gMasterAOtaskHandle) {
        DAQmxStopTask(gMasterAOtaskHandle);
        DAQmxClearTask(gMasterAOtaskHandle);
        gMasterAOtaskHandle = 0;
    }
    if (gSlaveChtaskHandle) {
        DAQmxStopTask(gSlaveChtaskHandle);
        DAQmxClearTask(gSlaveChtaskHandle);
        gSlaveChtaskHandle = 0;
    }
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
        }
    }
    m_prevOpt.active_source0 = false;
    m_prevOpt.active_source1 = false;
    m_bRecording = false;

    qDebug() << "dispose buffer" << et.elapsed();
}

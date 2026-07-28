#include "DualCameraMonkey.h"
#include "math.h"
#include <QDebug>
#include <QMessageBox>
#include "NIDAQmx.h"
#include "Global.h"
#include <QThread>
#include <QElapsedTimer>
#include "SaperaAcquisition.h"
#include <QStringList>
#include <QtGlobal>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QCoreApplication>

/*
 * Dual-camera acquisition pipeline
 * --------------------------------
 * 1. SetScanInfo() converts UI scan settings into safe galvo voltage limits.
 * 2. DoStartUp() builds the interleaved X/Y waveform, configures NI-DAQ timing
 *    and handshaking, opens the selected Sapera cameras, and arms acquisition.
 * 3. DoRun() waits for camera frames, copies them into DataSource buffers, and
 *    emits DataAvailable. In externally triggered mode it also coordinates with
 *    the stage and records camera TTL edges as relative timestamps.
 * 4. DoStop()/DisposeCameraBuffer() stop tasks and release hardware resources.
 *
 * File-scope state below is shared by all DualCameraMonkey instances because the
 * vendor callback APIs require stable task handles and buffers. The application
 * therefore assumes only one active instance at a time.
 */

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QStringConverter>
#else
#include <QTextCodec>
#endif

// Macro for error checking SaperaAcquisition functions; if an error occurs, jump to the Error label.
#define errChk(funcCall) if (!(funcCall)) { goto Error; } else

// Define if DAQ is installed (set to 0 or 1 as appropriate).
#define DAQ_INSTALLED 1

#ifndef PI
#define PI 3.1415926535
#endif

// Macro for error checking DAQmx functions; if a DAQmx error occurs, jump to the Error label.
#define DAQmxErrChk(funcCall) if (DAQmxFailed(error = (funcCall))) goto Error; else

// Sapera server identifiers and camera format expected on the acquisition PC.
// const char* targetServer0 = "Xtium2-CL_MX4_1";
// const char* targetServer1 = "Xtium2-CL_MX4_2";
// const char* targetCameraMode = "CameraLink 8-Tap/10-Bit Mono";
const QString targetServer0 = "Xtium2-CL_MX4_1";
const QString targetServer1 = "Xtium2-CL_MX4_2";
const QString targetCameraMode = "CameraLink 8-Tap/10-Bit Mono";

// Global static variables used by the application.
static int A_line = 512;           // Number of pixels in one line of acquisition (width)
static int B_line = 512;           // Number of lines for a single image (height)

//--- Tilt galvo voltages ---
static const double VX_zero = -0.03; // Currently unused b/c set via offset textbox. Offset voltage that offers most centered/symmetric scanfield FOV
static const double VY_zero = -0.085; // Offset voltage optimized for flat mirror at 0 degrees, maximizes back reflection- ONLY CHANGE IF PHYSICAL ALIGNMENT CHANGES
// static const QVector<double> VY_list = {-1.225, -0.525, 0, 0.465, 1.065}; // December 15, 2025 calibration with VY_zero = -0.085 --> in degrees tilt: [-20, -10, 0, 10, 20]
static const QVector<double> VY_list = {-1.225, 0, 1.065}; // December 15, 2025 calibration with VY_zero = -0.085 --> in degrees tilt: [-20, 0, 20]
static int num_angles = VY_list.size(); // Frames acquired in one external-trigger burst.
static double VY_scale_factor = 1;    // Scale factor to convert input Y galvo voltage to actual voltage
static double VX_scale_factor = 1;    // Scale factor to convert input X galvo voltage to actual voltage

static int A_line_total, B_line_total;  // Total pixels including extra lines

// Maximum and minimum voltage values (for display or calibration)
static double Max_VX = 5;
static double Min_VX = -5;
static double Max_VY = 5;
static double Min_VY = -5;

// NI-DAQ task ownership: AO drives galvos; the remaining tasks generate/read
// trigger, timestamp, stage-ready, and strip-running digital signals.
static TaskHandle gMasterAOtaskHandle = 0, gSlaveChtaskHandle = 0, gTimeStampCh1 = 0, gTimeStampCh2 = 0, gArmTTL = 0, stageReady = 0, RunStrip = 0;// gTimeStampCh3 = 0 Time stamp 3 removed for resource issues

// ROI settings for display
static Int32 AcqWinWidth;           // Acquisition window width
static Int32 AcqWinHeight;          // Acquisition window height

// Buffer numbers used during acquisition.
static uInt32 BufNum0, BufNum1;
static float64 *aoBuffer = NULL;         // Analog output buffer pointer for DAQ tasks

// Forward declaration of utility functions.
// Retrieves the terminal name with device prefix (for DAQ triggering)
static int32 GetTerminalNameWithDevPrefix(TaskHandle taskHandle, const char terminalName[], char triggerName[]);

// Callback for when a DAQ task is done.
int32 CVICALLBACK DoneCallback5(TaskHandle taskHandle, int32 status, void *callbackData);

// Derived sizes used consistently for waveform allocation and DAQ writes.
struct ScanCounts {
    int framesPerBurst;         // Number of B-frames per trigger (1 for internal, 5 for external)
    int linesPerFrame;          // Number of A-lines per B-frame
    uInt64 samplesPerChannel;   // Number of samples per galvo
    uInt64 samplesTotal;        // Number of samples in total (nAO = 2)
};
// Convert scan mode and geometry into per-channel and interleaved sample counts.
static inline ScanCounts computeCounts(bool external, int num_angles, int A_line_total, int nAO) {
    const int frames = external ? qMax(1, num_angles) : 1;
    ScanCounts c;
    c.framesPerBurst = frames;
    c.linesPerFrame = A_line_total;
    c.samplesPerChannel = (uInt64)A_line_total * (uInt64)frames;
    c.samplesTotal = (uInt64)nAO * c.samplesPerChannel;
    return c;
}
// Owns one CSV stream and converts 100 MHz counter ticks to elapsed seconds.
// Instances are created only for external-trigger acquisitions.
struct TimeStampWriter {
    QFile file;
    QTextStream out;
    double clockInterval = 1.0 / 100e6; // 100 MHz default
    quint64 index = 1;                  // Start pulse index at 1 in csv output

    // Create parent directories, open the CSV, and write its header.
    bool open(const QString& filePath, double timebaseHz, quint64 startIndex) {
        clockInterval = 1.0 / timebaseHz;
        QDir().mkpath(QFileInfo(filePath).absolutePath());
        file.setFileName(filePath);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append)){
            return false;
        }

        out.setDevice(&file);

#if QT_VERSION >= QT_VERSION_CHECK(6,0,0)
        out.setEncoding(QStringConverter::Utf8);
#else
        out.setCodec("UTF-8");
#endif
        out.setRealNumberNotation(QTextStream::ScientificNotation);
        out.setRealNumberPrecision(9);

        index = startIndex;
        out << "index (pulse #), clock (tick #), time since strip start (sec)\n";
        out.flush();
        return true;
    }

    // Formatted output line for csv
    void writeRow(quint32 tick, double sec) {
        out << index << ',' << tick << ',' << sec << '\n';
        ++index;
    }

    // Flush pending rows before detaching and closing the underlying file.
    void close() {
        if (out.device()) {
            out.flush();
        }
        out.setDevice(nullptr);
        if (file.isOpen()) {
            file.flush();
            file.close();
        }
    }
};



/////////////////////////////////////////////////////////////////////////////
// DualCameraMonkey Member Functions
/////////////////////////////////////////////////////////////////////////////

//---------------------------------------------------------------------
// Constructor: Initializes DualCameraMonkey instance with default parameters.
//---------------------------------------------------------------------
DualCameraMonkey::DualCameraMonkey(QObject *parent) :
    DataSource("Dual Camera Monkey", parent),
    m_nInterfaceId(0),
    m_nSessionId(0),
    m_nErrorCode(0),
    m_buffer(NULL),
    m_bPhaseCorrection(false)
{
    m_bActiveSource[1] = false;
    m_bActiveSource[0] = false;
    m_nZSize = 2048;
    m_dZFov = 2.2;
    m_nALineExtra = 50;
    m_nBLineExtra = 0;

    m_prevOpt.aline_total = 0;
    m_prevOpt.bline_total = 0;
    m_prevOpt.x_size = 0;
    m_prevOpt.z_size = 0;
    m_prevOpt.active_source0 = false;
    m_prevOpt.active_source1 = false;

    m_ttlLogPath = QDir::cleanPath(QCoreApplication::applicationDirPath() + "/../../../resource/logs_TTLpulses");
    qInfo().noquote() << "TTL log path:" << m_ttlLogPath;
}

//---------------------------------------------------------------------
// ReleaseDataBuffers: Releases allocated data buffers.
//---------------------------------------------------------------------
void DualCameraMonkey::ReleaseDataBuffers()
{
    DataSource::ReleaseDataBuffers();
    if (aoBuffer)
        delete[] aoBuffer;
    aoBuffer = NULL;
}

//---------------------------------------------------------------------
// GetErrorMessage: Returns the NI error message if an error occurred.
//---------------------------------------------------------------------
QString DualCameraMonkey::GetErrorMessage()
{
    if (m_nErrorCode < 0)
    {
        Int8 errorMessage[256];
        memset(errorMessage, 0x00, sizeof(errorMessage));
        imgShowError(m_nErrorCode, errorMessage);
        return QString((char*)errorMessage);
    }
    else
        return "";
}

//---------------------------------------------------------------------
// SetScanInfo: Processes scan information from a QVariantMap and updates internal parameters.
//---------------------------------------------------------------------
bool DualCameraMonkey::SetScanInfo(const QVariantMap &info)
{
    DataSource::SetScanInfo(info);

    int A_line_extra = m_nALineExtra;
    int B_line_extra = m_nBLineExtra;
    A_line_total = m_nXSize + A_line_extra;
    A_line = m_nXSize;
    B_line = 1;
    B_line_total = 1;
    // B_line = 5;
    // B_line_total = 5;

    m_bPhaseCorrection = info["PhaseCorrection"].toBool();
    int nObjective = info["Objective"].toInt();
    QVariantMap map = Global::mObjectives[nObjective].toMap();
    double fov_x = info["FovX"].toDouble();
    double fov_y = info["FovY"].toDouble();
    double scale_x = map["volt_x"].toDouble();
    double scale_y = map["volt_y"].toDouble();
    double volt_x = fov_x * 1000 / scale_x / 2;

    // double volt_y = fov_y * 1000 / scale_y / 2;
    //double volt_y = fov_y * 1000 / scale_y;
    //double volt_y = 1; // Hard coded for single tilt angle
    // double volt_y = scale_y*8/2; // Hard coded for testing +/- 0.4pp TODO: Adjust based on *num_angles and angle_step parameters

    double volt_y = 0; // Nate testing (2025_09_19) - make y (tilt) galvo controlled only by offset_y

    double offset_y = info["OffsetY"].toDouble() * VY_scale_factor; // offset_y is directly writing voltage values
    double offset_x = info["OffsetX"].toDouble() * VX_scale_factor; // offset_x is directly writing voltage values

    // double offset_x = info["OffsetX"].toDouble() * 1000 / scale_x / 2;
    // double offset_y = info["OffsetY"].toDouble() * 1000 / scale_y / 2;
    // double offset_y = info["OffsetY"].toDouble() * 1000 / scale_y;

    int nScanMode = Global::ptr()->GetScanMode();
    m_bPhaseCorrection = (nScanMode == Global::PhaseCorrection);

    if (volt_x > 9.99 || volt_y > 9.99)
    {
        emit Error("Voltage will be over 9.99 because FOV was set too large.");
        return false;
    }

    switch (nScanMode)
    {
    case Global::Mode1D:
        // Max_VX = 0;
        // Max_VY = 0;
        // Max_VX = Min_VX = VX_zero*VY_scale_factor;
        // Max_VY = Min_VY = VY_zero*VY_scale_factor;
        Max_VX = Min_VX = offset_x;
        // Max_VY = Min_VY = offset_y;
        Max_VY = Min_VY = offset_y + VY_zero;
        A_line = 1;
        A_line_total = A_line + m_nALineExtra;
        break;
    case Global::Mode2D:
        Max_VY = offset_y + volt_y;
        Min_VY = offset_y - volt_y;
        Max_VX = offset_x + volt_x;
        Min_VX = offset_x - volt_x;// Jack Testing
        // break;
    case Global::Calibration:
        if (!m_bScanY) {
            Max_VX = offset_x + volt_x;
            Min_VX = offset_x - volt_x;
            Max_VY = Min_VY = offset_y;
        } else {
            Max_VY = offset_y + volt_y;
            // Min_VY = offset_y - volt_y;
            Min_VY = offset_y;              // For positive tilt angles only [0, tiltAngle]
            Max_VX = Min_VX = offset_x;
        }
        break;
    case Global::Mode3D:
        Max_VX = offset_x + volt_x;
        Min_VX = offset_x - volt_x;
        Max_VY = offset_y + volt_y;
        Min_VY = offset_y - volt_y;
        //Min_VY = offset_y;              // For positive tilt angles only [0, tiltAngle]
        B_line = m_nYSize;
        B_line_total = B_line + B_line_extra;
        break;
    case Global::PhaseCorrection:
        Max_VX = offset_x + volt_x;
        Min_VX = offset_x - volt_x;
        Max_VY = offset_y + volt_y;
        Min_VY = offset_y - volt_y;
        //Min_VY = offset_y;              // For positive tilt angles only [0, tiltAngle]
        A_line_total = A_line + A_line_extra * 2;
        B_line_total = 1;
        m_nBLineExtra = 0;
        break;
    }

    if (Max_VX > 9.9 || Max_VY > 9.9 || Min_VX < -9.9 || Min_VY < -9.9)
    {
        emit Error("Voltage will be over 9.9 because offset was set too large.");
        return false;
    }
    // qDebug() << Max_VX << Min_VX << Max_VY << Min_VY << A_line << A_line_total << B_line_total;
    return true;
}

//---------------------------------------------------------------------
// ReallocateBuffers: Allocates or reallocates AO buffers.
//---------------------------------------------------------------------
void DualCameraMonkey::ReallocateBuffers()
{
    DataSource::ReallocateBuffers();

    const bool external = (m_bExternalTriggerEnabled && m_bExternalTrigger);
    const ScanCounts cnt = computeCounts(external, num_angles, A_line_total, /*(nAO)*/2);

    if (aoBuffer) {
        delete[] aoBuffer;
        aoBuffer = nullptr;
    }
    aoBuffer = new float64[(size_t)cnt.samplesTotal];
}

//---------------------------------------------------------------------
// DoStartUp: Initializes acquisition, cameras, and DAQ tasks.
//---------------------------------------------------------------------
void DualCameraMonkey::DoStartUp()
{
    QElapsedTimer et;
    et.start();
    // qDebug() << "[DoStartUp] m_bExternalTriggerEnabled =" << m_bExternalTriggerEnabled;
    // qDebug() << "[DoStartUp] m_bExternalTrigger =" << m_bExternalTrigger;
    const bool external = (m_bExternalTriggerEnabled && m_bExternalTrigger);
    // qDebug() << "[DoStartUp] external =" << external;
    const ScanCounts cnt = computeCounts(external, num_angles, A_line_total, /*(nAO)*/2);

    // Reallocate buffers if scan parameters have changed.
    if (m_prevOpt.x_size != m_nXSize ||
        m_prevOpt.z_size != m_nZSize ||
        m_prevOpt.aline_total != A_line_total ||
        m_prevOpt.bline_total != B_line_total ||
        m_prevOpt.active_source0 != m_bActiveSource[0] ||
        m_prevOpt.active_source1 != m_bActiveSource[1] ||
        m_prevOpt.external_mode != external ||
        m_prevOpt.frames_per_burst != cnt.framesPerBurst)
    {
        ReallocateBuffers();
        m_prevOpt.x_size = m_nXSize;
        m_prevOpt.z_size = m_nZSize;
        m_prevOpt.aline_total = A_line_total;
        m_prevOpt.bline_total = B_line_total;
        m_prevOpt.active_source0 = m_bActiveSource[0];
        m_prevOpt.active_source1 = m_bActiveSource[1];
        m_prevOpt.external_mode = external;
        m_prevOpt.frames_per_burst = cnt.framesPerBurst;
    }
    qDebug() << "Time taken to reallocate AO buffer:" << et.elapsed() << "ms";

    int error = 0;
    unsigned int bytesPerPixel;
    char errBuff[2048] = { '\0' };
    char startTrigger[1024];
    int32 numMasterWritten;
    int nAO = 2;
    int j = 0;
    int A_line_actual, nx, ny, nxa;
    int A_line_extra = m_nALineExtra, B_line_extra = m_nBLineExtra;

    // Reset the stop flag before starting acquisition.
    m_bToStop = false;

    // If phase correction is enabled, perform the survey mirror scan sequence.
    if (m_bPhaseCorrection)
    {
        A_line_actual = A_line / 2;
        // Scan Y from bottom to top; X remains fixed.
        for (j = 0; j < A_line_actual; j++)
        {
            aoBuffer[nAO * j] = 0;
            aoBuffer[nAO * j + 1] = Min_VY + (double)j / ((double)A_line_actual - 1.0) * (Max_VY - Min_VY);
        }
        // Move X & Y from top to left.
        for (j = 0; j < A_line_extra; j++)
        {
            aoBuffer[nAO * (A_line + j)] = (double)j / ((double)A_line_extra - 1.0) * Min_VX;
            aoBuffer[nAO * (A_line + j) + 1] = Max_VY + (double)j / ((double)A_line_extra - 1.0) * Min_VY;
        }
        // Scan X from left to right; Y remains fixed.
        for (j = 0; j < A_line_actual; j++)
        {
            aoBuffer[nAO * (A_line_total + j)] = Min_VX + (double)j / ((double)A_line_actual - 1.0) * (Max_VX - Min_VX);
            aoBuffer[nAO * (A_line_total + j) + 1] = 0;
        }
        // Return X & Y from right to bottom.
        for (j = 0; j < A_line_extra; j++)
        {
            aoBuffer[nAO * (A_line_total + A_line + j)] = Max_VX + (double)j / ((double)A_line_extra - 1.0) * Min_VX;
            aoBuffer[nAO * (A_line_total + A_line + j) + 1] = (double)j / ((double)A_line_extra - 1.0) * Min_VY;
        }
    }
    else if (m_nBScanRepeats > 1)
    {
        // For multiple B-scan repeats.
        int A_line_total_actual, A_line_extra_actual;
        A_line_actual = A_line;
        A_line_total_actual = A_line_total;
        A_line_extra_actual = A_line_extra;
        for (; j < A_line_total * B_line_total * m_nBScanRepeats; j++)
        {
            nx = j % (A_line_total * m_nBScanRepeats);
            ny = j / (A_line_total * m_nBScanRepeats);
            nxa = nx % A_line_total_actual;
            if (Min_VX == Max_VX)
                aoBuffer[nAO * j] = Max_VX;
            else {
                if (nxa < A_line_actual)
                    aoBuffer[nAO * j] = Min_VX + (double)nxa / ((double)A_line_actual - 1.0) * (Max_VX - Min_VX);
                else
                    aoBuffer[nAO * j] = (Max_VX + Min_VX) / 2 + cos(((double)nxa - (double)A_line_actual) / ((double)A_line_extra_actual - 1.0) * PI) * ((Max_VX - Min_VX) / 2);
            }
            if (Min_VY == Max_VY)
                aoBuffer[nAO * j + 1] = Max_VY;
            else {
                if (ny < B_line)
                    aoBuffer[nAO * j + 1] = Min_VY + (double)ny / ((double)B_line - 1.0) * (Max_VY - Min_VY);
                else
                    aoBuffer[nAO * j + 1] = (Max_VY + Min_VY) / 2 + cos(((double)ny - (double)B_line) / ((double)B_line_extra - 1.0) * PI) * ((Max_VY - Min_VY) / 2);
            }
        }
    }
    else if (m_nAScanRepeats > 1)
    {
        // For multiple A-scan repeats.
        int flow_avg = m_nAScanRepeats;
        A_line_actual = A_line / flow_avg;
        for (; j < A_line_total * B_line_total; j++)
        {
            nx = j % A_line_total;
            ny = j / A_line_total;
            nxa = nx / flow_avg;
            if (Min_VX == Max_VX)
                aoBuffer[nAO * j] = Max_VX;
            else {
                if (nx < A_line)
                    aoBuffer[nAO * j] = Min_VX + (double)nxa / ((double)A_line_actual - 1.0) * (Max_VX - Min_VX);
                else
                    aoBuffer[nAO * j] = (Max_VX + Min_VX) / 2 + cos(((double)nx - (double)A_line) / ((double)A_line_extra - 1.0) * PI) * ((Max_VX - Min_VX) / 2);
            }
            if (Min_VY == Max_VY)
                aoBuffer[nAO * j + 1] = Max_VY;
            else {
                if (ny < B_line)
                    aoBuffer[nAO * j + 1] = Min_VY + (double)ny / ((double)B_line - 1.0) * (Max_VY - Min_VY);
                else
                    aoBuffer[nAO * j + 1] = (Max_VY + Min_VY) / 2 + cos(((double)ny - (double)B_line) / ((double)B_line_extra - 1.0) * PI) * ((Max_VY - Min_VY) / 2);
            }
        }
    }
    else
    {
        if (external) {
            //--- External trigger mode ---
            //--- New code with tilt galvo testing ---

            QStringList parts;
            for (int i = 0; i < VY_list.size(); ++i)
                parts << QString::number(VY_list[i], 'g', 6);
            qDebug().noquote() << "Externally triggering" << cnt.framesPerBurst << "B-frames with Y galvo voltages:" << parts.join(", ");
            for (; j < (int)cnt.samplesPerChannel; j++) {
                const int nx = j % cnt.linesPerFrame;                       // Gives A-line of current B-frame
                const int frame = j / cnt.linesPerFrame;                    // Gives the current B-frame
                const double y_current = VY_list[frame] * VY_scale_factor + VY_zero;  // Gives the current Y galvo voltage from VY_list + the offset voltage for tilt galvo 0 degree position

                double y_out = y_current;

                //--- Define X galvo output (even indices) ---
                if (Min_VX == Max_VX)
                    //--- Static ---
                    aoBuffer[nAO * j] = Max_VX;
                else {
                    if (nx < A_line) {
                        //--- Forward sawtooth ---
                        aoBuffer[nAO * j] = Min_VX + (double)nx / ((double)A_line - 1.0) * (Max_VX - Min_VX);
                    } else {
                        //--- Reverse flyback ---
                        aoBuffer[nAO * j] = (Max_VX + Min_VX) / 2 + cos(((double)nx - (double)A_line) / ((double)A_line_extra - 1.0) * PI) * ((Max_VX - Min_VX) / 2);

                        //--- Start transitioning tilt galvo to next setting during flyback ---
                        const int k = nx - A_line;
                        const int N = qMax(1, A_line_extra - 1);
                        const double t = double(k) / double(N);
                        if (frame < cnt.framesPerBurst - 1) {
                            const double y_new = VY_list[frame + 1] * VY_scale_factor;
                            y_out = y_current + t * (y_new - y_current);
                        }
                    }
                }

                //--- Static tilt galvo sequence for each B-frame ---
                aoBuffer[nAO * j + 1] = y_out;
            }

        } else {
            //--- Internal trigger mode ---
            //--- Default acquisition for a single scan ---
            for (; j < (int)cnt.samplesPerChannel; j++) {
                nx = j % cnt.linesPerFrame; // Gives A-line of current B-frame we are on
                ny = j / cnt.linesPerFrame; // Gives the current B-frame we are on (ny is integer)

                //--- Define X galvo output (even indices) ---
                if (Min_VX == Max_VX)
                    //--- Static ---
                    aoBuffer[nAO * j] = Max_VX;
                else {
                    if (nx < A_line)
                        //--- Forward sawtooth ---
                        aoBuffer[nAO * j] = Min_VX + (double)nx / ((double)A_line - 1.0) * (Max_VX - Min_VX);
                    else
                        //--- Reverse flyback ---
                        aoBuffer[nAO * j] = (Max_VX + Min_VX) / 2 + cos(((double)nx - (double)A_line) / ((double)A_line_extra - 1.0) * PI) * ((Max_VX - Min_VX) / 2);
                }

                //--- Define Y galvo output (odd indices) ---
                if (Min_VY == Max_VY)
                    //--- Static ---
                    aoBuffer[nAO * j + 1] = Max_VY;
                else {
                    if (m_bScanY && Global::ptr()->GetScanMode() == Global::Mode2D) {
                        //--- 2D Mode: Old code for B Scan with Y galvo (fast sawtooth) ---
                        if (nx < A_line)
                            //--- Forward sawtooth ---
                            aoBuffer[nAO * j + 1] = Min_VY + (double)nx / ((double)A_line - 1.0) * (Max_VY - Min_VY);
                        else
                            //--- Reverse flyback ---
                            aoBuffer[nAO * j + 1] = (Max_VY + Min_VY) / 2 + cos(((double)nx - (double)A_line) / ((double)A_line_extra - 1.0) * PI) * ((Max_VY - Min_VY) / 2);
                    } else {
                        //--- 3D Mode: Old code for B scan with Y galvo (slow sawtooth) ---
                        if (ny < B_line)
                            //--- Forward sawtooth ---
                            aoBuffer[nAO * j + 1] = Min_VY + (double)ny / ((double)B_line - 1.0) * (Max_VY - Min_VY);

                        else
                            //--- Reverse flyback ---
                            aoBuffer[nAO * j + 1] = (Max_VY + Min_VY) / 2 + cos(((double)ny - (double)B_line) / ((double)B_line_extra - 1.0) * PI) * ((Max_VY - Min_VY) / 2);
                    }
                }


            }
        }
    }

#if DAQ_INSTALLED == 1
    // DAQmx Configure Tasks Code - Initialize DAQ tasks.
    DAQmxErrChk(DAQmxCreateTask("Master output task", &gMasterAOtaskHandle));
    DAQmxErrChk(DAQmxCreateTask("Slave channel task", &gSlaveChtaskHandle));

    //--- Create analog output channels for driving galvos ---
    const char* AO_Galvo1 = "Dev2/ao0";
    const char* AO_Galvo2 = "Dev2/ao1";
    DAQmxErrChk(DAQmxCreateAOVoltageChan(gMasterAOtaskHandle, AO_Galvo1, "", -9.9, 9.9, DAQmx_Val_Volts, 0));
    DAQmxErrChk(DAQmxCreateAOVoltageChan(gMasterAOtaskHandle, AO_Galvo2, "", -9.9, 9.9, DAQmx_Val_Volts, 0));

    //--- Create counter channel for line triggering spectrometers ---
    const char* CTR_SpectrometerLineTrig = "Dev2/ctr0";
    DAQmxErrChk(DAQmxCreateCOPulseChanFreq(gSlaveChtaskHandle, CTR_SpectrometerLineTrig, "", DAQmx_Val_Hz, DAQmx_Val_Low, 0.0, m_nALineFrequency, 0.50));

    qDebug() << "ALineFrequency:" << m_nALineFrequency;

    /*********************************************/
    // DAQmx External Triggering Configuration
    /*********************************************/
    if (external) {
        //--- Triggering every Nth B-frame depending on num_angles ---
        qDebug() << "Using external trigger, framesPerBurst =" << cnt.framesPerBurst;

        /*********************************************/
        // Time Stamping CI Configuration
        /*********************************************/
        //--- Create counter input task for counting stage TTL pulses ---
        const char* CTR_TimeStampCh1 = "Dev2/ctr1";
        const char* CTR_TimeStampCh2 = "Dev2/ctr2";
        //const char* CTR_TimeStampCh3 = "Dev2/ctr3";
        DAQmxErrChk(DAQmxCreateTask("TTL time stamps Ch1", &gTimeStampCh1));    // TTL pulse from stage (every 1 um)
        DAQmxErrChk(DAQmxCreateTask("TTL time stamps Ch2", &gTimeStampCh2));    // TTL pulse from counter circuit (every 5 um)
        // DAQmxErrChk(DAQmxCreateTask("TTL time stamps Zyla Camera",&gTimeStampCh3));    // Exposure pulse from Light Sheet (every 1um)
        DAQmxErrChk(DAQmxCreateCICountEdgesChan(gTimeStampCh1, CTR_TimeStampCh1, "", DAQmx_Val_Rising, 0, DAQmx_Val_CountUp));
        DAQmxErrChk(DAQmxCreateCICountEdgesChan(gTimeStampCh2, CTR_TimeStampCh2, "", DAQmx_Val_Rising, 0, DAQmx_Val_CountUp));
       // DAQmxErrChk(DAQmxCreateCICountEdgesChan(gTimeStampCh3, CTR_TimeStampCh3, "", DAQmx_Val_Rising, 0, DAQmx_Val_CountUp));

        //--- Set initial clock ticks to zero ---
        DAQmxSetCICountEdgesInitialCnt(gTimeStampCh1, CTR_TimeStampCh1, 0);
        DAQmxSetCICountEdgesInitialCnt(gTimeStampCh2, CTR_TimeStampCh2, 0);
        // DAQmxSetCICountEdgesInitialCnt(gTimeStampCh3, CTR_TimeStampCh3, 0);

        //--- Use an unwired PFI line to trigger the start of the counter input clocks ---
        const char* PFI_ArmCounterTasks = "/Dev2/PFI10";        // Use matching DO line
        const char* DO_ArmCounterTasks = "Dev2/port2/line2";    // Match PFI board mapping
        DAQmxErrChk(DAQmxCreateTask("Arm TTL time stamp counters", &gArmTTL));
        DAQmxErrChk(DAQmxCreateDOChan(gArmTTL, DO_ArmCounterTasks, "", DAQmx_Val_ChanForAllLines));

        //--- Initialize arm signal as low to control first rising edge ---
        uInt8 lo = 0;
        DAQmxErrChk(DAQmxWriteDigitalLines(gArmTTL, 1, 1, 10.0, DAQmx_Val_GroupByChannel, &lo, nullptr, nullptr));

        //--- Time stamping tasks trigger with start of digital output ---
        DAQmxErrChk(DAQmxSetArmStartTrigType(gTimeStampCh1, DAQmx_Val_DigEdge));
        DAQmxErrChk(DAQmxSetDigEdgeArmStartTrigSrc(gTimeStampCh1, PFI_ArmCounterTasks));
        DAQmxErrChk(DAQmxSetDigEdgeArmStartTrigEdge(gTimeStampCh1, DAQmx_Val_Rising));
        DAQmxErrChk(DAQmxSetArmStartTrigType(gTimeStampCh2, DAQmx_Val_DigEdge));
        DAQmxErrChk(DAQmxSetDigEdgeArmStartTrigSrc(gTimeStampCh2, PFI_ArmCounterTasks));
        DAQmxErrChk(DAQmxSetDigEdgeArmStartTrigEdge(gTimeStampCh2, DAQmx_Val_Rising));
        // DAQmxErrChk(DAQmxSetArmStartTrigType(gTimeStampCh3, DAQmx_Val_DigEdge));
        // DAQmxErrChk(DAQmxSetDigEdgeArmStartTrigSrc(gTimeStampCh3, PFI_ArmCounterTasks));
        // DAQmxErrChk(DAQmxSetDigEdgeArmStartTrigEdge(gTimeStampCh3, DAQmx_Val_Rising));

        //--- Define counter input clock timebase ---
        const char* timebaseArg = "/Dev2/100MHzTimebase";
        DAQmxErrChk(DAQmxSetCICountEdgesTerm(gTimeStampCh1, CTR_TimeStampCh1, timebaseArg));
        DAQmxErrChk(DAQmxSetCICountEdgesTerm(gTimeStampCh2, CTR_TimeStampCh2, timebaseArg));
        //DAQmxErrChk(DAQmxSetCICountEdgesTerm(gTimeStampCh3, CTR_TimeStampCh3, timebaseArg));

        //--- Use a PFI pin to receive TTL pulses that latch DAQ samples ---
        const uInt64 bufferSamples = 100000;   // Buffer size per strip
        const char* PFI_TimeStampCh1 = "/Dev2/PFI1";
        const char* PFI_TimeStampCh2 = "/Dev2/PFI4";
        //const char* PFI_TimeStampCh3 = "/Dev2/PFI6";
        DAQmxErrChk(DAQmxCfgSampClkTiming(gTimeStampCh1, PFI_TimeStampCh1, 1.0, DAQmx_Val_Rising, DAQmx_Val_ContSamps, bufferSamples));
        DAQmxErrChk(DAQmxCfgSampClkTiming(gTimeStampCh2, PFI_TimeStampCh2, 1.0, DAQmx_Val_Rising, DAQmx_Val_ContSamps, bufferSamples));
        //DAQmxErrChk(DAQmxCfgSampClkTiming(gTimeStampCh3, PFI_TimeStampCh3, 1.0, DAQmx_Val_Rising, DAQmx_Val_ContSamps, bufferSamples));

        //--- Configure how often to write time stamp buffer to file ---
        const uInt32 writeEveryN = 1000;
        DAQmxErrChk(DAQmxRegisterEveryNSamplesEvent(gTimeStampCh1, DAQmx_Val_Acquired_Into_Buffer, writeEveryN, 0, &DualCameraMonkey::OnTTLBatchCh1, this));
        DAQmxErrChk(DAQmxRegisterEveryNSamplesEvent(gTimeStampCh2, DAQmx_Val_Acquired_Into_Buffer, writeEveryN, 0, &DualCameraMonkey::OnTTLBatchCh2, this));
        //DAQmxErrChk(DAQmxRegisterEveryNSamplesEvent(gTimeStampCh2, DAQmx_Val_Acquired_Into_Buffer, writeEveryN, 0, &DualCameraMonkey::OnTTLBatchCh3, this));
        DAQmxErrChk(DAQmxRegisterDoneEvent(gTimeStampCh1, 0, DoneCallback5, NULL));
        DAQmxErrChk(DAQmxRegisterDoneEvent(gTimeStampCh2, 0, DoneCallback5, NULL));
        //DAQmxErrChk(DAQmxRegisterDoneEvent(gTimeStampCh3, 0, DoneCallback5, NULL));
        //TODO Add funtionality to write light sheet camera exposure TTLs to file
        /*********************************************/
        // Galvo and Spectrometer AO Configuration
        /*********************************************/
        //--- Galvo task configured to provide finite samples ---
        DAQmxErrChk(DAQmxCfgSampClkTiming(gMasterAOtaskHandle, "/Dev2/Ctr0InternalOutput", m_nALineFrequency, DAQmx_Val_Rising, DAQmx_Val_FiniteSamps, cnt.samplesPerChannel));

        //--- Spectrometer task configured to provide finite samples ---
        DAQmxErrChk(DAQmxCfgImplicitTiming(gSlaveChtaskHandle, DAQmx_Val_FiniteSamps, cnt.samplesPerChannel));

        //--- Galvo task waiting for external trigger ---
        const char* PFI_FrameTrigBurst = "/Dev2/PFI3";
        DAQmxErrChk(DAQmxCfgDigEdgeStartTrig(gMasterAOtaskHandle, PFI_FrameTrigBurst, DAQmx_Val_Rising));     // TTL pulse from counter circuit

        //--- Galvo task retriggerable ---
        DAQmxErrChk(DAQmxSetStartTrigRetriggerable(gMasterAOtaskHandle, TRUE));

        //--- Spectrometer task waiting for external trigger ---
        DAQmxErrChk(DAQmxCfgDigEdgeStartTrig(gSlaveChtaskHandle, PFI_FrameTrigBurst, DAQmx_Val_Rising));     // TTL pulse from counter circuit

        //--- Spectrometer task retriggerable ---
        DAQmxErrChk(DAQmxSetStartTrigRetriggerable(gSlaveChtaskHandle, TRUE));

        //--- Factor in multiple tilt angles for external triggering ---
        DAQmxErrChk(DAQmxCfgOutputBuffer(gMasterAOtaskHandle, (uInt32)cnt.samplesPerChannel)); // Cast uInt64 to uInt32 for this function
        DAQmxErrChk(DAQmxWriteAnalogF64(gMasterAOtaskHandle, (int32)cnt.samplesPerChannel, 0, 10.0, DAQmx_Val_GroupByScanNumber, aoBuffer, &numMasterWritten, 0)); // Cast uInt64 to int32 for this function

        /*********************************************/
        // Galvo and Spectrometer AO Configuration
        /*********************************************/
        // Receiving stage output in PFI11
        // Receive stage ready signal on "Dev2/port2/line3"
        const char* Stage_Ready_Line = "Dev2/port2/line3";
        const char* Run_Strip_Line = "Dev2/port0/line7";
        DAQmxErrChk(DAQmxCreateTask("Wait for Stage Ready", &stageReady));
        DAQmxErrChk(DAQmxCreateDIChan(stageReady, Stage_Ready_Line, "", DAQmx_Val_ChanForAllLines));
        DAQmxErrChk(DAQmxCreateTask("Tell stage to Run Strip", &RunStrip));
        DAQmxErrChk(DAQmxCreateDOChan(RunStrip, Run_Strip_Line, "", DAQmx_Val_ChanForAllLines));
        DAQmxErrChk(DAQmxWriteDigitalLines(RunStrip, 1, 1, 10.0, DAQmx_Val_GroupByChannel, &lo, nullptr, nullptr)); // OCT Acquisition not ready for a new strip
    }

    /*********************************************/
    // DAQmx Internal Triggering Configuration
    /*********************************************/
    else {
        //--- Interally triggering B-frames independent of num_angles ---
        qDebug() << "Using internal trigger, framesPerBurst =" << cnt.framesPerBurst;

        /*********************************************/
        // Galvo and Spectrometer AO Configuration
        /*********************************************/
        //--- Galvo task with infinite samples ---
        DAQmxErrChk(DAQmxCfgSampClkTiming(gMasterAOtaskHandle, "", m_nALineFrequency, DAQmx_Val_Rising, DAQmx_Val_ContSamps, NULL));

        //--- Spectrometer task configured to provide infinite samples ---
        DAQmxErrChk(DAQmxCfgImplicitTiming(gSlaveChtaskHandle, DAQmx_Val_ContSamps, NULL));

        //--- Get internal trigger signal from galvo task ---
        DAQmxErrChk(GetTerminalNameWithDevPrefix(gMasterAOtaskHandle, "ao/StartTrigger", startTrigger));

        //--- Spectrometer task triggers with start of galvo task ---
        DAQmxErrChk(DAQmxCfgDigEdgeStartTrig(gSlaveChtaskHandle, startTrigger, DAQmx_Val_Rising));

        //--- Ignore multiple tilt angle for internal triggering ---
        DAQmxErrChk(DAQmxCfgOutputBuffer(gMasterAOtaskHandle, (uInt32)cnt.samplesPerChannel)); // Cast uInt64 to uInt32 for this function
        DAQmxErrChk(DAQmxWriteAnalogF64(gMasterAOtaskHandle, (int32)cnt.samplesPerChannel, 0, 10.0, DAQmx_Val_GroupByScanNumber, aoBuffer, &numMasterWritten, 0)); // Cast uInt64 to int32 for this function
    }
    DAQmxErrChk(DAQmxRegisterDoneEvent(gMasterAOtaskHandle, 0, DoneCallback5, NULL));
    DAQmxErrChk(DAQmxRegisterDoneEvent(gSlaveChtaskHandle, 0, DoneCallback5, NULL));
#endif


    // Initialization of camera-1 output parameters.
    AcqWinWidth = m_nZSize;
    AcqWinHeight = A_line_total;

    //--- Initialize Camera 0 ---
    if (m_bActiveSource[0])
    {
        if (!m_prevOpt.active_source0)
        {
            errChk(m_cam0->initializeAcquisition(AcqWinWidth,  AcqWinHeight));
        }
        m_prevOpt.active_source0 = true;
    }

    //--- Initialize Camera 1 ---
    if (m_bActiveSource[1]) {
        if (!m_prevOpt.active_source1) {
            errChk(m_cam1->initializeAcquisition(AcqWinWidth,  AcqWinHeight));
        }
        m_prevOpt.active_source1 = true;
    }

    qDebug() << "Time taken to start up:" << et.elapsed() << "ms";

Error:
    if (error)
    {
        QString msg = "Error occured while starting up. ";
        DisposeCameraBuffer();
#if DAQ_INSTALLED == 1
        if (DAQmxFailed(error))
        {
            DAQmxGetExtendedErrorInfo(errBuff, 2048);
            msg += errBuff;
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
            if (gTimeStampCh1) {
                DAQmxRegisterEveryNSamplesEvent(gTimeStampCh1, DAQmx_Val_Acquired_Into_Buffer, 0, 0, nullptr, nullptr);
                DAQmxStopTask(gTimeStampCh1);
                DAQmxClearTask(gTimeStampCh1);
                gTimeStampCh1 = 0;
            }
            if (gTimeStampCh2) {
                DAQmxRegisterEveryNSamplesEvent(gTimeStampCh2, DAQmx_Val_Acquired_Into_Buffer, 0, 0, nullptr, nullptr);
                DAQmxStopTask(gTimeStampCh2);
                DAQmxClearTask(gTimeStampCh2);
                gTimeStampCh2 = 0;
            }
            // if (gTimeStampCh3) {
            //     DAQmxRegisterEveryNSamplesEvent(gTimeStampCh3, DAQmx_Val_Acquired_Into_Buffer, 0, 0, nullptr, nullptr);
            //     DAQmxStopTask(gTimeStampCh3);
            //     DAQmxClearTask(gTimeStampCh3);
            //     gTimeStampCh3 = 0;
            // }
        }
        m_bToStop = true;
#endif
        emit Error(msg);
    }
}

//---------------------------------------------------------------------
// DoRun: Acquisition loop that processes image data and emits it.
//---------------------------------------------------------------------
void DualCameraMonkey::DoRun()
{
    static qlonglong buffer_index = 0;

    if (m_bToStop)
        return;

    int error = 0;
    uInt32 currBufNum0 = 0, currBufNum1 = 0;
    Int16 *bufAddr0 = NULL;
    Int16 *bufAddr1 = NULL;
    char errBuff[2048] = { '\0' };
    int counter = 0;

    BufNum0 = 0;
    BufNum1 = 0;
    int idx0 = -1, idx1 = -1;
    int nDataSizeInBytes = m_nZSize * A_line * sizeof(Int16);
    int nDataExtraInBytes = m_nZSize * m_nALineExtra * sizeof(Int16);
    int nDataSize = m_nZSize * A_line;
    const int frameWidth = AcqWinWidth;
    const int frameHeight = AcqWinHeight;
    int nScanMode = Global::ptr()->GetScanMode();
    uInt8 lo = 0;
    uInt8 hi = 1;

    if (m_bActiveSource[0]){
        m_cam0->startAcquisition(frameWidth, frameHeight);
    }
    if (m_bActiveSource[1]){
        m_cam1->startAcquisition(frameWidth, frameHeight);
    }
    QThread::msleep(50);  // Wait 50 ms to make sure frame grabbers are ready


    // qDebug() << "[DoRun] m_bExternalTriggerEnabled =" << m_bExternalTriggerEnabled;
    // qDebug() << "[DoRun] m_bExternalTrigger =" << m_bExternalTrigger;
    const bool external = (m_bExternalTriggerEnabled && m_bExternalTrigger);
    const bool waitStage = true;
    // qDebug() << "[DoRun] external =" << external;
    if (external) {
        //--- Reset relative times for TTL time stamps ---
        m_invHz = DAQConstants::kInvTimebase;
        m_haveT0 = false;
        m_tick0 = 0;

        QDir dir(m_ttlLogPath);
        if (!dir.exists() && !dir.mkpath(".")) {
            qWarning() << "[TTL] Failed to create base log dir:" << m_ttlLogPath;
            return;
        }

        const QString day = QDate::currentDate().toString("yyyy_MM_dd");
        dir.mkpath(day);
        dir.cd(day);
        const QString timeString = QDateTime::currentDateTimeUtc().toLocalTime().toString("yyyy_MM_dd__HH_mm_ss_zzz");
        const QString fileNameCh1 = QString("TTL_strip_%1_Ch1.csv").arg(timeString);
        const QString fileNameCh2 = QString("TTL_strip_%1_Ch2.csv").arg(timeString);
        //const QString fileNameCh3 = QString("TTL_strip_%1_Ch3.csv").arg(timeString);
        const QString filePathCh1 = dir.absoluteFilePath(fileNameCh1);
        const QString filePathCh2 = dir.absoluteFilePath(fileNameCh2);
        //const QString filePathCh3 = dir.absoluteFilePath(fileNameCh3);

        //--- Create writers for csv files ---
        if (!m_ttlWriterCh1) {
            m_ttlWriterCh1 = std::make_unique<TimeStampWriter>();
        }
        if (!m_ttlWriterCh2) {
            m_ttlWriterCh2 = std::make_unique<TimeStampWriter>();
        }
        // if (!m_ttlWriterCh3) {
        //     m_ttlWriterCh3 = std::make_unique<TimeStampWriter>();
        // }
        if (m_ttlWriterCh1->file.isOpen()) {
            m_ttlWriterCh1->close();
        }
        if (m_ttlWriterCh2->file.isOpen()) {
            m_ttlWriterCh2->close();
        }
        // if (m_ttlWriterCh3->file.isOpen()) {
        //     m_ttlWriterCh3->close();
        // }

        //--- Open csv files ---
        const quint64 startPulseIndex = 1;
        if (!m_ttlWriterCh1->open(filePathCh1, DAQConstants::kTimebaseHz, startPulseIndex)) {
            qWarning().noquote() << "[TTL] Failed to open" << QDir::toNativeSeparators(filePathCh1);
            return;
        } else {
            qInfo().noquote() << "[TTL] Logging Ch1 TTL pulses to" << QDir::toNativeSeparators(filePathCh1);
        }
        if (!m_ttlWriterCh2->open(filePathCh2, DAQConstants::kTimebaseHz, startPulseIndex)) {
            qWarning().noquote() << "[TTL] Failed to open" << QDir::toNativeSeparators(filePathCh2);
            return;
        } else {
            qInfo().noquote() << "[TTL] Logging Ch2 TTL pulses to" << QDir::toNativeSeparators(filePathCh2);
        }
        // if (!m_ttlWriterCh3->open(filePathCh3, DAQConstants::kTimebaseHz, startPulseIndex)) {
        //     qWarning().noquote() << "[TTL] Failed to open" << QDir::toNativeSeparators(filePathCh2);
        //     return;
        // } else {
        //     qInfo().noquote() << "[TTL] Logging Ch3 TTL pulses to" << QDir::toNativeSeparators(filePathCh3);
        // }

    } else {
        //--- If switching from external → internal, make sure nothing is left open ---
        if (m_ttlWriterCh1) {
            m_ttlWriterCh1->close();
            m_ttlWriterCh1.reset();
        }
        if (m_ttlWriterCh2) {
            m_ttlWriterCh2->close();
            m_ttlWriterCh2.reset();
        }
        // if (m_ttlWriterCh3) {
        //     m_ttlWriterCh3->close();
        //     m_ttlWriterCh3.reset();
        // }
    }

#if DAQ_INSTALLED == 1
    if (external) {
        //--- Arm counter input tasks ---
        if (gTimeStampCh1) {
            DAQmxErrChk(DAQmxStartTask(gTimeStampCh1));
        }
        if (gTimeStampCh2) {
            DAQmxErrChk(DAQmxStartTask(gTimeStampCh2));
        }
        // if (gTimeStampCh3) {
        //     DAQmxErrChk(DAQmxStartTask(gTimeStampCh3));
        // }

        //--- Start counter input tasks ---

        DAQmxErrChk(DAQmxWriteDigitalLines(gArmTTL, 1, 1, 10.0, DAQmx_Val_GroupByChannel, &hi, nullptr, nullptr));
        QThread::msleep(1);
        DAQmxErrChk(DAQmxWriteDigitalLines(gArmTTL, 1, 1, 10.0, DAQmx_Val_GroupByChannel, &lo, nullptr, nullptr));
        qDebug() << "[TTL] Counters armed";
    }

    DAQmxErrChk(DAQmxStartTask(gSlaveChtaskHandle));
    DAQmxErrChk(DAQmxStartTask(gMasterAOtaskHandle));
#endif
    // Wait for Stage Ready signal
    if (waitStage && external) {
            qDebug() << "Waiting for Stage Ready....";
            DAQmxErrChk(DAQmxStartTask(stageReady));
            int32 pinRead = 0;
            bool state = false;
            uInt8 pinVal = 0;
            int numReads = 0;
            while(state == false && !m_bToStop) {
                QThread::msleep(5);
                numReads = numReads + 1;
                DAQmxReadDigitalLines(stageReady,1,10.0,DAQmx_Val_GroupByChannel,&pinVal,1,&pinRead,nullptr,nullptr);
                if (numReads < 5) {
                    qDebug() << "Waiting for Stage. pinRead =" << pinRead << "and pinVal =" << pinVal;
                }
                if (pinRead == 1 && pinVal == 0) {
                    qDebug() << "Stage Ready. pinRead =" << pinRead << "and pinVal =" << pinVal;
                    state = true;
                }

            }
            qDebug() << "Stage Ready. Proceeding with Acquisition...";
            DAQmxErrChk(DAQmxWriteDigitalLines(RunStrip, 1, 1, 10.0, DAQmx_Val_GroupByChannel, &hi, nullptr, nullptr)); // OCT Acquisition ready for a new strip
    }
    QElapsedTimer et;
    et.start();

    while (!m_bToStop)
    {
        // Get image data from m_cam0 if that source is active.
        if (m_bActiveSource[0]) {
            bufAddr0 = m_cam0->getCurrentImageData(idx0);

            // Wait until there is data to grab
            if (!bufAddr0) {
                QThread::msleep(1);
                continue;
            }
        }

        // Get image data from m_cam1 if that source is active.
        if (m_bActiveSource[1]) {
            bufAddr1 = m_cam1->getCurrentImageData(idx1);

            // Wait until there is data to grab
            if (!bufAddr1) {
                QThread::msleep(1);
                continue;
            }
        }

        // Check for buffer overwrites – this logic remains unchanged.
        if ((counter != currBufNum0 && currBufNum0 != 0) || (counter != currBufNum1 && currBufNum1 != 0)) {
            qDebug() << "overwritten buffer" << counter << currBufNum0;
            if (!m_bIgnoreOverwrite) {
                m_bErrorOccurred = true;
                break;
            }
        }

        // Acquire a secondary buffer for processing
        m_buffer = m_bufferList[(buffer_index++) % NUM_SECONDARY_BUFFERS];

        // Process source 0 if active.
        if (m_bActiveSource[0]) {
            if (m_bPhaseCorrection) {
                memcpy(m_buffer, bufAddr0, nDataSizeInBytes / 2);
                memcpy(((char*)m_buffer) + nDataSizeInBytes / 2,
                       ((char*)bufAddr0) + nDataSizeInBytes / 2 + nDataExtraInBytes,
                       nDataSizeInBytes / 2);
            } else {
                memcpy(m_buffer, bufAddr0, nDataSizeInBytes);
            }
        }

        // Process source 1 when only source 1 is active.
        if (!m_bActiveSource[0] && m_bActiveSource[1]) {
            if (m_bPhaseCorrection) {
                memcpy(m_buffer, bufAddr1, nDataSizeInBytes / 2);
                memcpy(((char*)m_buffer) + nDataSizeInBytes / 2,
                       ((char*)bufAddr1) + nDataSizeInBytes / 2 + nDataExtraInBytes,
                       nDataSizeInBytes / 2);
            } else {
                memcpy(m_buffer, bufAddr1, nDataSizeInBytes);
            }
        }

        // Process dual-source case: both sources active.
        if (m_bActiveSource[0] && m_bActiveSource[1]) {
            if (m_bPhaseCorrection) {
                memcpy(((char*)m_buffer) + nDataSizeInBytes, bufAddr1, nDataSizeInBytes / 2);
                memcpy(((char*)m_buffer) + nDataSizeInBytes + nDataSizeInBytes / 2,
                       ((char*)bufAddr1) + nDataSizeInBytes / 2 + nDataExtraInBytes,
                       nDataSizeInBytes / 2);
            } else {
                memcpy(((char*)m_buffer)+nDataSizeInBytes, bufAddr1, nDataSizeInBytes);
            }
        }

        // Emit the signal with the processed image data.
        emit DataAvailable((short int*)m_buffer, nDataSize * (IsDualSourceOn() ? 2 : 1), counter, m_nScanId);

        // Instead of using NI release calls, now call the SaperaAcquisition release method.
        if (m_bActiveSource[0]){
            m_cam0->releaseImageData(idx0);
        }
        if (m_bActiveSource[1]){
            m_cam1->releaseImageData(idx1);
        }

        counter++;
        BufNum0++;
        BufNum1++;

    //    QThread::msleep(1);
        if (external && counter == 1) {
            DAQmxErrChk(DAQmxWriteDigitalLines(RunStrip, 1, 1, 10.0, DAQmx_Val_GroupByChannel, &lo, nullptr, nullptr)); // OCT Acquisition not ready for a new strip
        }
    }
    qDebug() << "et" << et.elapsed() << "ms";

Error:
    if (error)
    {
        QString msg;
        if (!m_bToStop)
            msg = "Error occured while collecting data. ";
        if (m_bActiveSource[0]){
            m_cam0->stopAcquisition();
        }
        if (m_bActiveSource[1]){
            m_cam1->stopAcquisition();
        }
#if DAQ_INSTALLED == 1
        if (DAQmxFailed(error))
        {
            DAQmxGetExtendedErrorInfo(errBuff, 2048);
            msg += errBuff;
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
            if (gTimeStampCh1) {
                DAQmxRegisterEveryNSamplesEvent(gTimeStampCh1, DAQmx_Val_Acquired_Into_Buffer, 0, 0, nullptr, nullptr);
                DAQmxStopTask(gTimeStampCh1);
                DAQmxClearTask(gTimeStampCh1);
                gTimeStampCh1 = 0;
            }
            if (gTimeStampCh2) {
                DAQmxRegisterEveryNSamplesEvent(gTimeStampCh2, DAQmx_Val_Acquired_Into_Buffer, 0, 0, nullptr, nullptr);
                DAQmxStopTask(gTimeStampCh2);
                DAQmxClearTask(gTimeStampCh2);
                gTimeStampCh2 = 0;
            }
            if (gArmTTL) {
                DAQmxStopTask(gArmTTL);
                DAQmxClearTask(gArmTTL);
                gArmTTL = 0;
            }
            if (RunStrip) {
                DAQmxWriteDigitalLines(RunStrip, 1, 1, 10.0, DAQmx_Val_GroupByChannel, &lo, nullptr, nullptr); // OCT Acquisition not ready for a new strip
                DAQmxStopTask(RunStrip);
                DAQmxClearTask(RunStrip);
                RunStrip = 0;
            }
            if (stageReady) {
                DAQmxStopTask(stageReady);
                DAQmxClearTask(stageReady);
                stageReady = 0;
            }
        }
#endif
        emit Error(msg);
    }
}

//---------------------------------------------------------------------
// DoStop: Stops acquisition and cleans up tasks.
//---------------------------------------------------------------------
void DualCameraMonkey::DoStop()
{
    if (m_bActiveSource[0]){
        m_cam0->stopAcquisition();
    }
    if (m_bActiveSource[1]){
        m_cam1->stopAcquisition();
    }
#if DAQ_INSTALLED == 1
    uInt8 lo = 0;
    uInt8 hi = 1;
    //--- Empty and stop counter input Ch1 ---
    if (gTimeStampCh1) {
        //--- Unregister every-N so TTL pulse time stamps stop logging ---
        DAQmxRegisterEveryNSamplesEvent(gTimeStampCh1, DAQmx_Val_Acquired_Into_Buffer, 0, 0, nullptr, nullptr);

        //--- Write any leftover TTL time stamps that remain in the buffer ---
        uInt32 avail = 0;
        if (DAQmxGetReadAvailSampPerChan(gTimeStampCh1, &avail) >= 0 && avail > 0) {
            std::vector<uInt32> raw(avail);
            int32 read = 0;
            if (DAQmxReadCounterU32(gTimeStampCh1, (int32)raw.size(), 1.0, raw.data(), (uInt32)raw.size(), &read, nullptr) >= 0 && read > 0) {
                if (m_ttlWriterCh1) {
                    //--- Set first tick if it wasn't already set (e.g., very short run) ---
                    if (!m_haveT0) {
                        m_tick0 = raw[0];
                        m_haveT0 = true;
                    }
                    const double invHz = m_invHz;
                    for (int i = 0; i < read; ++i) {
                        const uInt32 dticks = raw[i] - m_tick0;       // Unsigned subtraction (avoid wrapping of timer)
                        const double t_sec  = double(dticks) * invHz;
                        m_ttlWriterCh1->writeRow(raw[i], t_sec);
                    }
                }
            }
        }
        DAQmxStopTask(gTimeStampCh1);
        DAQmxClearTask(gTimeStampCh1);
        gTimeStampCh1 = 0;
    }

    //--- Empty and stop counter input Ch2 ---
    if (gTimeStampCh2) {
        //--- Unregister every-N so TTL pulse time stamps stop logging ---
        DAQmxRegisterEveryNSamplesEvent(gTimeStampCh2, DAQmx_Val_Acquired_Into_Buffer, 0, 0, nullptr, nullptr);

        //--- Write any leftover TTL time stamps that remain in the buffer ---
        uInt32 avail = 0;
        if (DAQmxGetReadAvailSampPerChan(gTimeStampCh2, &avail) >= 0 && avail > 0) {
            std::vector<uInt32> raw(avail);
            int32 read = 0;
            if (DAQmxReadCounterU32(gTimeStampCh2, (int32)raw.size(), 1.0, raw.data(), (uInt32)raw.size(), &read, nullptr) >= 0 && read > 0) {
                if (m_ttlWriterCh2) {
                    const double invHz = m_invHz;
                    for (int i = 0; i < read; ++i) {
                        const uInt32 dticks = raw[i] - m_tick0;       // Unsigned subtraction (avoid wrapping of timer)
                        const double t_sec  = double(dticks) * invHz;
                        m_ttlWriterCh2->writeRow(raw[i], t_sec);
                    }
                }
            }
        }
        DAQmxStopTask(gTimeStampCh2);
        DAQmxClearTask(gTimeStampCh2);
        gTimeStampCh2 = 0;
    }
    // //--- Empty and stop counter input Ch3 ---
    // if (gTimeStampCh3) {
    //     //--- Unregister every-N so TTL pulse time stamps stop logging ---
    //     DAQmxRegisterEveryNSamplesEvent(gTimeStampCh3, DAQmx_Val_Acquired_Into_Buffer, 0, 0, nullptr, nullptr);

    //     //--- Write any leftover TTL time stamps that remain in the buffer ---
    //     uInt32 avail = 0;
    //     if (DAQmxGetReadAvailSampPerChan(gTimeStampCh3, &avail) >= 0 && avail > 0) {
    //         std::vector<uInt32> raw(avail);
    //         int32 read = 0;
    //         if (DAQmxReadCounterU32(gTimeStampCh3, (int32)raw.size(), 1.0, raw.data(), (uInt32)raw.size(), &read, nullptr) >= 0 && read > 0) {
    //             if (m_ttlWriterCh2) {
    //                 const double invHz = m_invHz;
    //                 for (int i = 0; i < read; ++i) {
    //                     const uInt32 dticks = raw[i] - m_tick0;       // Unsigned subtraction (avoid wrapping of timer)
    //                     const double t_sec  = double(dticks) * invHz;
    //                     m_ttlWriterCh2->writeRow(raw[i], t_sec);
    //                 }
    //             }
    //         }
    //     }
    //     DAQmxStopTask(gTimeStampCh3);
    //     DAQmxClearTask(gTimeStampCh3);
    //     gTimeStampCh3 = 0;
    // }
    //--- Stop counter output and analog output ---
    if (gSlaveChtaskHandle) {
        DAQmxStopTask(gSlaveChtaskHandle);
    }
    if (gMasterAOtaskHandle) {
        DAQmxStopTask(gMasterAOtaskHandle);
    }
#endif

    //--- Close TTL log csv files ---
    if(m_ttlWriterCh1) {
        m_ttlWriterCh1->close();
        m_ttlWriterCh1.reset();
    }
    if(m_ttlWriterCh2) {
        m_ttlWriterCh2->close();
        m_ttlWriterCh2.reset();
    }
    // if(m_ttlWriterCh3) {
    //     m_ttlWriterCh3->close();
    //     m_ttlWriterCh3.reset();
    // }
    if (!m_bRecording){
        DisposeCameraBuffer();
    }
#if DAQ_INSTALLED == 1
    if (gMasterAOtaskHandle) {
        DAQmxClearTask(gMasterAOtaskHandle);
        gMasterAOtaskHandle = 0;
    }
    if (gSlaveChtaskHandle) {
        DAQmxClearTask(gSlaveChtaskHandle);
        gSlaveChtaskHandle = 0;
    }
    if (gArmTTL) {
        DAQmxStopTask(gArmTTL);
        DAQmxClearTask(gArmTTL);
        gArmTTL = 0;
    }
    if (stageReady) {
        DAQmxStopTask(stageReady);
        DAQmxClearTask(stageReady);
        stageReady = 0;
    }
    if (RunStrip) {
        DAQmxWriteDigitalLines(RunStrip, 1, 1, 10.0, DAQmx_Val_GroupByChannel, &lo, nullptr, nullptr); // OCT Acquisition not ready for a new strip
        DAQmxStopTask(RunStrip);
        DAQmxClearTask(RunStrip);
        RunStrip = 0;
    }

#endif
}

//---------------------------------------------------------------------
// DisposeCameraBuffer: Releases camera resources and buffers.
//---------------------------------------------------------------------
void DualCameraMonkey::DisposeCameraBuffer()
{
    QElapsedTimer timer;
    timer.start();
    // For camera 0:
    if (m_bActiveSource[0]) {
        if (m_cam0) {
            m_cam0->cleanup();
        }
    }

    // For camera 1:
    if (m_bActiveSource[1]) {
        if (m_cam1) {
            m_cam1->cleanup();
        }
    }

    m_prevOpt.active_source0 = false;
    m_prevOpt.active_source1 = false;
    m_bRecording = false;
    qDebug() << "Time to dispose buffer:" << timer.elapsed() << "ms";
}

//---------------------------------------------------------------------
// DoneCallback5: DAQ task callback for error handling.
//---------------------------------------------------------------------
int32 CVICALLBACK DoneCallback5(TaskHandle taskHandle, int32 status, void *callbackData)
{
    int32 error = 0;
    char errBuff[2048] = { '\0' };

#if DAQ_INSTALLED == 1
    // Check if an error stopped the DAQ task.
    DAQmxErrChk(status);
Error:
    if (DAQmxFailed(error)) {
        DAQmxGetExtendedErrorInfo(errBuff, 2048);
        DAQmxClearTask(taskHandle);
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
        if (gTimeStampCh1) {
            DAQmxRegisterEveryNSamplesEvent(gTimeStampCh1, DAQmx_Val_Acquired_Into_Buffer, 0, 0, nullptr, nullptr);
            DAQmxStopTask(gTimeStampCh1);
            DAQmxClearTask(gTimeStampCh1);
            gTimeStampCh1 = 0;
        }
        if (gTimeStampCh2) {
            DAQmxRegisterEveryNSamplesEvent(gTimeStampCh2, DAQmx_Val_Acquired_Into_Buffer, 0, 0, nullptr, nullptr);
            DAQmxStopTask(gTimeStampCh2);
            DAQmxClearTask(gTimeStampCh2);
            gTimeStampCh2 = 0;
        }
        // if (gTimeStampCh3) {
        //     DAQmxRegisterEveryNSamplesEvent(gTimeStampCh3, DAQmx_Val_Acquired_Into_Buffer, 0, 0, nullptr, nullptr);
        //     DAQmxStopTask(gTimeStampCh3);
        //     DAQmxClearTask(gTimeStampCh3);
        //     gTimeStampCh3 = 0;
        // }
        if (gArmTTL) {
            DAQmxStopTask(gArmTTL);
            DAQmxClearTask(gArmTTL);
            gArmTTL = 0;
        }
        if (stageReady) {
            DAQmxStopTask(stageReady);
            DAQmxClearTask(stageReady);
            stageReady = 0;
        }
        if (RunStrip) {
            DAQmxStopTask(RunStrip);
            DAQmxClearTask(RunStrip);
            RunStrip = 0;
        }
        printf("DAQmx Error: %s\n", errBuff);
    }
#endif

    return 0;
}

int32 CVICALLBACK DualCameraMonkey::OnTTLBatchCh1(TaskHandle task, int32 type, uInt32 nSamples, void* cbData)
{
    // DAQmx invokes this on its worker thread whenever channel 1 has a batch of
    // edge-counter samples. type/nSamples are callback metadata; the available
    // count is queried again so all currently buffered ticks can be drained.
    auto* self = static_cast<DualCameraMonkey*>(cbData);

    // Only write time stamps when TimeStampWriter is active (external mode)
    if (!self || !self->m_ttlWriterCh1) {
        return 0;
    }
    const double invHz = self->m_invHz;

    // Read available data
    uInt32 avail = 0;
    if (DAQmxGetReadAvailSampPerChan(task, &avail) < 0 || avail == 0) {
        return 0;
    }

    // Read 32-bit tick data
    std::vector<uInt32> raw(avail);
    int32 read = 0;
    if (DAQmxReadCounterU32(task, (int32)raw.size(), 0.0, raw.data(), (uInt32)raw.size(), &read, nullptr) < 0 || read<=0) {
        return 0;
    }

    if (!self->m_haveT0) {
        self->m_tick0 = raw[0];                                 // Start tick will be used for both channels
        self->m_haveT0 = true;
    }

    // Write raw seconds and relative seconds to csv file
    for (int i = 0; i < read; ++i) {
        const uInt32 dticks = raw[i] - self->m_tick0;           // Unsigned subtraction (avoid wrapping of timer)
        const double t_sec  = double(dticks) * invHz;           // Seconds since start of strip
        self->m_ttlWriterCh1->writeRow(raw[i], t_sec);          // Write row to csv file
    }
    return 0;
}

int32 CVICALLBACK DualCameraMonkey::OnTTLBatchCh2(TaskHandle task, int32 type, uInt32 nSamples, void* cbData)
{
    // Channel 2 uses the channel-1 first tick as the shared time origin so the
    // two camera CSV files can be compared on the same strip-relative timeline.
    auto* self = static_cast<DualCameraMonkey*>(cbData);

    // Only write time stamps when TimeStampWriter is active (external mode)
    if (!self || !self->m_ttlWriterCh2) {
        return 0;
    }
    const double invHz = self->m_invHz;

    // Read available data
    uInt32 avail = 0;
    if (DAQmxGetReadAvailSampPerChan(task, &avail) < 0 || avail == 0) {
        return 0;
    }

    // Read 32-bit tick data
    std::vector<uInt32> raw(avail);
    int32 read = 0;
    if (DAQmxReadCounterU32(task, (int32)raw.size(), 0.0, raw.data(), (uInt32)raw.size(), &read, nullptr) < 0 || read<=0) {
        return 0;
    }

    // Write raw seconds and relative seconds to csv file
    for (int i = 0; i < read; ++i) {
        const uInt32 dticks = raw[i] - self->m_tick0;           // Unsigned subtraction (avoid wrapping of timer)
        const double t_sec  = double(dticks) * invHz;           // Seconds since start of strip
        self->m_ttlWriterCh2->writeRow(raw[i], t_sec);          // Write row to csv file
    }
    return 0;
}
// int32 CVICALLBACK DualCameraMonkey::OnTTLBatchCh3(TaskHandle task, int32 type, uInt32 nSamples, void* cbData)
// {
//     auto* self = static_cast<DualCameraMonkey*>(cbData);

//     // Only write time stamps when TimeStampWriter is active (external mode)
//     if (!self || !self->m_ttlWriterCh3) {
//         return 0;
//     }
//     const double invHz = self->m_invHz;

//     // Read available data
//     uInt32 avail = 0;
//     if (DAQmxGetReadAvailSampPerChan(task, &avail) < 0 || avail == 0) {
//         return 0;
//     }

//     // Read 32-bit tick data
//     std::vector<uInt32> raw(avail);
//     int32 read = 0;
//     if (DAQmxReadCounterU32(task, (int32)raw.size(), 0.0, raw.data(), (uInt32)raw.size(), &read, nullptr) < 0 || read<=0) {
//         return 0;
//     }

//     if (!self->m_haveT0) {
//         self->m_tick0 = raw[0];                                 // Start tick will be used for both channels
//         self->m_haveT0 = true;
//     }

//     // Write raw seconds and relative seconds to csv file
//     for (int i = 0; i < read; ++i) {
//         const uInt32 dticks = raw[i] - self->m_tick0;           // Unsigned subtraction (avoid wrapping of timer)
//         const double t_sec  = double(dticks) * invHz;           // Seconds since start of strip
//         self->m_ttlWriterCh3->writeRow(raw[i], t_sec);          // Write row to csv file
//     }
//     return 0;
// }
//---------------------------------------------------------------------
// GetTerminalNameWithDevPrefix: Utility to retrieve terminal name with device prefix.
//---------------------------------------------------------------------
static int32 GetTerminalNameWithDevPrefix(TaskHandle taskHandle, const char terminalName[], char triggerName[])
{
    // DAQmx routes such as "ao/StartTrigger" need the owning device prefix.
    // Skip C Series/SCXI modules and use the first full DAQ device in the task.
    int32 error = 0;
    char device[256];
    int32 productCategory;
    uInt32 numDevices, i = 1;

    DAQmxErrChk(DAQmxGetTaskNumDevices(taskHandle, &numDevices));
    while (i <= numDevices) {
        DAQmxErrChk(DAQmxGetNthTaskDevice(taskHandle, i++, device, 256));
        DAQmxErrChk(DAQmxGetDevProductCategory(device, &productCategory));
        if (productCategory != DAQmx_Val_CSeriesModule && productCategory != DAQmx_Val_SCXIModule) {
            *triggerName++ = '/';
            strcat(strcat(strcpy(triggerName, device), "/"), terminalName);
            break;
        }
    }

Error:
    return error;
}

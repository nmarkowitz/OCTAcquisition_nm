#include "DualCameraMonkey.h"
#include "math.h"
#include <QDebug>
#include <QMessageBox>
#include "NIDAQmx.h"
#include "niimaq.h"
#include "Global.h"
#include <QThread>
#include <QElapsedTimer>

// Uncomment this define if TELESTO2-specific code is needed
// #define TELESTO2

// Macro for error checking NI functions; if an error occurs, jump to the Error label.
#define errChk(funcCall) if (error = (funcCall), error < 0) { goto Error; } else

// Number of buffers used in the ring buffer for image acquisition.
#define NUM_RING_BUFFERS 1024

// Define if DAQ is installed (set to 0 or 1 as appropriate).
#define DAQ_INSTALLED 0
#define EXTERNAL_TRIGGER 0

#ifndef PI
#define PI 3.1415926535
#endif

// Macro for error checking DAQmx functions; if a DAQmx error occurs, jump to the Error label.
#define DAQmxErrChk(funcCall) if (DAQmxFailed(error = (funcCall))) goto Error; else

// Global static variables used by the application.
static int cn = 0;
static int A_line = 512;           // Number of pixels in one line of acquisition (width)
static int B_line = 512;           // Number of lines for a single image (height)

static int A_line_total, B_line_total;  // Total pixels including extra lines

// Maximum and minimum voltage values (for display or calibration)
static double Max_VX = 5;
static double Min_VX = -5;
static double Max_VY = 5;
static double Min_VY = -5;

// Survey parameters (for mirror scanning)
static double Max_V_survey = 3;
static double Min_V_survey = -3;
static int Line_survey = 200;

// DAQ globals (for NI DAQmx tasks)
static TaskHandle gMasterAOtaskHandle = 0, gSlaveChtaskHandle = 0, gSlaveChtaskHandle2 = 0, DOHandle4SLD = 0;

// NI Imaq globals
static SESSION_ID Sid0 = 0, Sid1 = 0;
static BUFLIST_ID Bid0 = 0, Bid1 = 0;
static INTERFACE_ID Iid0 = 0, Iid1 = 0;
static Int16 *ImaqBuffers0[NUM_RING_BUFFERS];   // Acquisition buffers for camera 0
static Int16 *ImaqBuffers1[NUM_RING_BUFFERS];   // Acquisition buffers for camera 1

// Canvas and ROI settings for display
static Int32 CanvasWidth = 2048;   // Width of the display area
static Int32 CanvasHeight = A_line; // Height of the display area
static Int32 CanvasTop = 10;        // Top position of the display area
static Int32 CanvasLeft = 10;       // Left position of the display area
static Int32 AcqWinWidth;           // Acquisition window width
static Int32 AcqWinHeight;          // Acquisition window height

// Buffer numbers used during acquisition.
static uInt32 BufNum0, BufNum1;
static unsigned int plotFlag;      // Plot flag determining image display mode
static unsigned int scan2D_Y = 1;    // 2D scanning flag
static float64 *data = NULL;         // Data buffer pointer for image data

// Timing and stimulation parameters.
static float64 initialDelay = 1;
static float64 highTime = 0.0002;
static float64 lowTime = 0.33 - highTime;
static int Stim_FREQ = 10000;       // Stimulation frequency (Hz); fast camera, max rate 141000
static float64 Stim_Duration = 3;   // Duration of stimulation (seconds)
static int N_Stim = round(Stim_Duration / Stim_FREQ);
static int N_high = round(highTime * Stim_FREQ);
static int N_low = round(lowTime * Stim_FREQ);
static int N_cycle = N_high + N_low;
static float64 *data2 = NULL;       // Stimulation data buffer

// Forward declaration of utility functions.
// Retrieves the terminal name with device prefix (for DAQ triggering)
static int32 GetTerminalNameWithDevPrefix(TaskHandle taskHandle, const char terminalName[], char triggerName[]);

// Callback for when a DAQ task is done.
int32 CVICALLBACK DoneCallback5(TaskHandle taskHandle, int32 status, void *callbackData);

/////////////////////////////////////////////////////////////////////////////
// Helper Functions (modularized sections)
/////////////////////////////////////////////////////////////////////////////

//---------------------------------------------------------------------
// InitializeCamera: Sets up NI interface, session, and attributes for a camera.
// This function is used for both camera 0 and camera 1.
//---------------------------------------------------------------------
static int InitializeCamera(const char *intfName, SESSION_ID &session, INTERFACE_ID &iface,
                            int acqWidth, int acqHeight, unsigned int &localBitsPerPixel,
                            unsigned int &localPlotFlag)
{
    int error = 0;
    // Open the NI interface and session.
    errChk(imgInterfaceOpen(intfName, &iface));
    errChk(imgSessionOpen(iface, &session));

    // Set the ROI attributes.
    errChk(imgSetAttribute2(session, IMG_ATTR_ROI_WIDTH, acqWidth));
    errChk(imgSetAttribute2(session, IMG_ATTR_ROI_HEIGHT, acqHeight));
    errChk(imgSetAttribute2(session, IMG_ATTR_ROWPIXELS, acqWidth));

    // Retrieve the pixel depth and set the plot flag accordingly.
    errChk(imgGetAttribute(session, IMG_ATTR_BITSPERPIXEL, &localBitsPerPixel));
    switch(localBitsPerPixel)
    {
    case 10:
        localPlotFlag = IMGPLOT_MONO_10;
        break;
    case 12:
        localPlotFlag = IMGPLOT_MONO_12;
        break;
    case 14:
        localPlotFlag = IMGPLOT_MONO_14;
        break;
    case 16:
        localPlotFlag = IMGPLOT_MONO_16;
        break;
    case 24:
    case 32:
        localPlotFlag = IMGPLOT_COLOR_RGB32;
        break;
    default:
        localPlotFlag = IMGPLOT_MONO_8;
        break;
    }

Error:
    return error;
}

//---------------------------------------------------------------------
// CreateRingBuffer: Creates a ring buffer list for a given camera session.
//---------------------------------------------------------------------
static int CreateRingBuffer(SESSION_ID session, BUFLIST_ID &bufList, Int16 *buffers[],
                            int bufSize)
{
    int error = 0;
    unsigned int bytesPerPixel = 0;
    unsigned int bufferCommand = 0;

    errChk(imgCreateBufList(NUM_RING_BUFFERS, &bufList));
    errChk(imgGetAttribute(session, IMG_ATTR_BYTESPERPIXEL, &bytesPerPixel));

    for (int i = 0; i < NUM_RING_BUFFERS; i++)
    {
        errChk(imgCreateBuffer(session, IMG_HOST_FRAME, bufSize, (void **)&buffers[i]));
        errChk(imgSetBufferElement2(bufList, i, IMG_BUFF_ADDRESS, buffers[i]));
        errChk(imgSetBufferElement2(bufList, i, IMG_BUFF_SIZE, bufSize));
        bufferCommand = (i == (NUM_RING_BUFFERS - 1)) ? IMG_CMD_LOOP : IMG_CMD_NEXT;
        errChk(imgSetBufferElement2(bufList, i, IMG_BUFF_COMMAND, bufferCommand));
    }
    errChk(imgMemLock(bufList));

Error:
    return error;
}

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
    m_nBLineExtra = 50;

    m_prevOpt.aline_total = 0;
    m_prevOpt.bline_total = 0;
    m_prevOpt.x_size = 0;
    m_prevOpt.z_size = 0;
    m_prevOpt.active_source0 = false;
    m_prevOpt.active_source1 = false;
}

//---------------------------------------------------------------------
// Destructor: Cleans up by closing NI interfaces if open.
//---------------------------------------------------------------------
DualCameraMonkey::~DualCameraMonkey()
{
    if (Iid0 != 0)
        imgClose(Iid0, TRUE);
    if (Iid1 != 0)
        imgClose(Iid1, TRUE);
}

//---------------------------------------------------------------------
// ReleaseDataBuffers: Releases allocated data buffers.
//---------------------------------------------------------------------
void DualCameraMonkey::ReleaseDataBuffers()
{
    DataSource::ReleaseDataBuffers();

    if (data)
        delete[] data;
    data = NULL;
    if (data2)
        delete[] data2;
    data2 = NULL;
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
// IsActive: (Not used) Returns false.
//---------------------------------------------------------------------
bool DualCameraMonkey::IsActive()
{
    return false;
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

    m_bPhaseCorrection = info["PhaseCorrection"].toBool();
    int nObjective = info["Objective"].toInt();
    QVariantMap map = Global::mObjectives[nObjective].toMap();
    double fov_x = info["FovX"].toDouble();
    double fov_y = info["FovY"].toDouble();
    double scale_x = map["volt_x"].toDouble();
    double scale_y = map["volt_y"].toDouble();
    double volt_x = fov_x * 1000 / scale_x / 2;
    double volt_y = fov_y * 1000 / scale_y / 2;
    double offset_x = info["OffsetX"].toDouble() * 1000 / scale_x / 2;
    double offset_y = info["OffsetY"].toDouble() * 1000 / scale_y / 2;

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
        Max_VX = Min_VX = 0;
        Max_VY = Min_VY = 0;
        A_line = 1;
        A_line_total = A_line + m_nALineExtra;
        break;
    case Global::Mode2D:
    case Global::Calibration:
        if (!m_bScanY) {
            Max_VX = offset_x + volt_x;
            Min_VX = offset_x - volt_x;
            Max_VY = Min_VY = offset_y;
        } else {
            Max_VY = offset_y + volt_y;
            Min_VY = offset_y - volt_y;
            Max_VX = Min_VX = offset_x;
        }
        break;
    case Global::Mode3D:
        Max_VX = offset_x + volt_x;
        Min_VX = offset_x - volt_x;
        Max_VY = offset_y + volt_y;
        Min_VY = offset_y - volt_y;
        B_line = m_nYSize;
        B_line_total = B_line + B_line_extra;
        break;
    case Global::PhaseCorrection:
        Max_VX = offset_x + volt_x;
        Min_VX = offset_x - volt_x;
        Max_VY = offset_y + volt_y;
        Min_VY = offset_y - volt_y;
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
    qDebug() << Max_VX << Min_VX << Max_VY << Min_VY << A_line << A_line_total;
    return true;
}

//---------------------------------------------------------------------
// ReallocateBuffers: Allocates or reallocates data buffers.
//---------------------------------------------------------------------
void DualCameraMonkey::ReallocateBuffers()
{
    DataSource::ReallocateBuffers();
    data = new float64[A_line_total * B_line_total * 2];
    data2 = new float64[N_cycle];
}

//---------------------------------------------------------------------
// DoStartUp: Initializes acquisition, cameras, and DAQ tasks.
//---------------------------------------------------------------------
void DualCameraMonkey::DoStartUp()
{
    QElapsedTimer et;
    et.start();

    // Reallocate buffers if scan parameters have changed.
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
    qDebug() << "Time taken to reallocate data buffer:" << et.elapsed() << "ms";

    int i, error;
    char intfName0[] = "img0", intfName1[] = "img1";
    unsigned int bufCmd, bytesPerPixel;
    unsigned int bitsPerPixel;
    char errBuff[2048] = { '\0' };
    char startTrigger[1024], trigName[1024], timebaseSrc[1024], syncPulseSrc[1024];
    int32 numMasterWritten;
    int nAO = 2;
    int j = 0, k = 0;
    int A_line_actual, nx, ny, nxa;
    int A_line_extra = m_nALineExtra, B_line_extra = m_nBLineExtra;
    unsigned int skippedBuffers[NUM_RING_BUFFERS] = {0};

    // Reset the stop flag before starting acquisition.
    m_bToStop = false;

    // If phase correction is enabled, perform the survey mirror scan sequence.
    if (m_bPhaseCorrection)
    {
        A_line_actual = A_line / 2;
        // Scan Y from bottom to top; X remains fixed.
        for (j = 0; j < A_line_actual; j++)
        {
            data[nAO * j] = 0;
            data[nAO * j + 1] = Min_VY + (double)j / ((double)A_line_actual - 1.0) * (Max_VY - Min_VY);
        }
        // Move X & Y from top to left.
        for (j = 0; j < A_line_extra; j++)
        {
            data[A_line + nAO * j] = (double)j / ((double)A_line_extra - 1.0) * Min_VX;
            data[A_line + nAO * j + 1] = Max_VY + (double)j / ((double)A_line_extra - 1.0) * Min_VY;
        }
        // Scan X from left to right; Y remains fixed.
        for (j = 0; j < A_line_actual; j++)
        {
            data[A_line_total + nAO * j] = Min_VX + (double)j / ((double)A_line_actual - 1.0) * (Max_VX - Min_VX);
            data[A_line_total + nAO * j + 1] = 0;
        }
        // Return X & Y from right to bottom.
        for (j = 0; j < A_line_extra; j++)
        {
            data[A_line_total + A_line + nAO * j] = Max_VX + (double)j / ((double)A_line_extra - 1.0) * Min_VX;
            data[A_line_total + A_line + nAO * j + 1] = (double)j / ((double)A_line_extra - 1.0) * Min_VY;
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
                data[nAO * j] = Max_VX;
            else {
                if (nxa < A_line_actual)
                    data[nAO * j] = Min_VX + (double)nxa / ((double)A_line_actual - 1.0) * (Max_VX - Min_VX);
                else
                    data[nAO * j] = (Max_VX + Min_VX) / 2 + cos(((double)nxa - (double)A_line_actual) / ((double)A_line_extra_actual - 1.0) * PI) * ((Max_VX - Min_VX) / 2);
            }
            if (Min_VY == Max_VY)
                data[nAO * j + 1] = Max_VY;
            else {
                if (ny < B_line)
                    data[nAO * j + 1] = Min_VY + (double)ny / ((double)B_line - 1.0) * (Max_VY - Min_VY);
                else
                    data[nAO * j + 1] = (Max_VY + Min_VY) / 2 + cos(((double)ny - (double)B_line) / ((double)B_line_extra - 1.0) * PI) * ((Max_VY - Min_VY) / 2);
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
                data[nAO * j] = Max_VX;
            else {
                if (nx < A_line)
                    data[nAO * j] = Min_VX + (double)nxa / ((double)A_line_actual - 1.0) * (Max_VX - Min_VX);
                else
                    data[nAO * j] = (Max_VX + Min_VX) / 2 + cos(((double)nx - (double)A_line) / ((double)A_line_extra - 1.0) * PI) * ((Max_VX - Min_VX) / 2);
            }
            if (Min_VY == Max_VY)
                data[nAO * j + 1] = Max_VY;
            else {
                if (ny < B_line)
                    data[nAO * j + 1] = Min_VY + (double)ny / ((double)B_line - 1.0) * (Max_VY - Min_VY);
                else
                    data[nAO * j + 1] = (Max_VY + Min_VY) / 2 + cos(((double)ny - (double)B_line) / ((double)B_line_extra - 1.0) * PI) * ((Max_VY - Min_VY) / 2);
            }
        }
    }
    else
    {
        // Default acquisition for a single scan.
        for (; j < A_line_total * B_line_total; j++)
        {
            nx = j % A_line_total;
            ny = j / A_line_total;
            if (Min_VX == Max_VX)
                data[nAO * j] = Max_VX;
            else {
                if (nx < A_line)
                    data[nAO * j] = Min_VX + (double)nx / ((double)A_line - 1.0) * (Max_VX - Min_VX);
                else
                    data[nAO * j] = (Max_VX + Min_VX) / 2 + cos(((double)nx - (double)A_line) / ((double)A_line_extra - 1.0) * PI) * ((Max_VX - Min_VX) / 2);
            }
            if (Min_VY == Max_VY)
                data[nAO * j + 1] = Max_VY;
            else {
                if (m_bScanY && Global::ptr()->GetScanMode() == Global::Mode2D)
                {
                    if (nx < A_line)
                        data[nAO * j + 1] = Min_VY + (double)nx / ((double)A_line - 1.0) * (Max_VY - Min_VY);
                    else
                        data[nAO * j + 1] = (Max_VY + Min_VY) / 2 + cos(((double)nx - (double)A_line) / ((double)A_line_extra - 1.0) * PI) * ((Max_VY - Min_VY) / 2);
                }
                else {
                    if (ny < B_line)
                        data[nAO * j + 1] = Min_VY + (double)ny / ((double)B_line - 1.0) * (Max_VY - Min_VY);
                    else
                        data[nAO * j + 1] = (Max_VY + Min_VY) / 2 + cos(((double)ny - (double)B_line) / ((double)B_line_extra - 1.0) * PI) * ((Max_VY - Min_VY) / 2);
                }
            }
        }
    }

    // Initialize stimulation data.
    for (k = 0; k < N_cycle; k++) {
        if (k <= N_high)
            data2[k] = 5.0;
        else
            data2[k] = 0.0;
    }

#if DAQ_INSTALLED == 1
    // DAQmx Configure Tasks Code - Initialize DAQ tasks.
    DAQmxErrChk(DAQmxCreateTask("Master output task", &gMasterAOtaskHandle));
#ifdef TELESTO2
    DAQmxErrChk(DAQmxCreateAOVoltageChan(gMasterAOtaskHandle, "Dev2/ao0", "", -9.9, 9.9, DAQmx_Val_Volts, 0));
    DAQmxErrChk(DAQmxCreateAOVoltageChan(gMasterAOtaskHandle, "Dev2/ao1", "", -9.9, 9.9, DAQmx_Val_Volts, 0));
#else
    DAQmxErrChk(DAQmxCreateAOVoltageChan(gMasterAOtaskHandle, "Dev2/ao0", "", -9.9, 9.9, DAQmx_Val_Volts, 0));
    DAQmxErrChk(DAQmxCreateAOVoltageChan(gMasterAOtaskHandle, "Dev2/ao1", "", -9.9, 9.9, DAQmx_Val_Volts, 0));
#endif

    qDebug() << "ALineFrequency:" << m_nALineFrequency;
    DAQmxErrChk(DAQmxCfgSampClkTiming(gMasterAOtaskHandle, "", m_nALineFrequency, DAQmx_Val_Rising, DAQmx_Val_ContSamps, NULL));
    DAQmxErrChk(DAQmxCreateTask("Slave channel task", &gSlaveChtaskHandle));
#ifdef TELESTO2
    DAQmxErrChk(DAQmxCreateCOPulseChanFreq(gSlaveChtaskHandle, "Dev2/ctr1", "", DAQmx_Val_Hz, DAQmx_Val_Low, 0.0, m_nALineFrequency, 0.50));
#else
    DAQmxErrChk(DAQmxCreateCOPulseChanFreq(gSlaveChtaskHandle, "Dev2/ctr1", "", DAQmx_Val_Hz, DAQmx_Val_Low, 0.0, m_nALineFrequency, 0.50));
#endif
    DAQmxErrChk(DAQmxCfgImplicitTiming(gSlaveChtaskHandle, DAQmx_Val_ContSamps, NULL));

    /*********************************************/
    // DAQmx Configure Start Trigger Code
    /*********************************************/
    if (m_bExternalTriggerEnabled && m_bExternalTrigger)
    {
        DAQmxErrChk(DAQmxCfgDigEdgeStartTrig(gMasterAOtaskHandle, "/Dev2/PFI0", DAQmx_Val_Rising)); //external trig
        DAQmxErrChk(DAQmxCfgDigEdgeStartTrig(gSlaveChtaskHandle, "/Dev2/PFI0", DAQmx_Val_Rising)); //external trig
    }
    else
    {
        DAQmxErrChk(GetTerminalNameWithDevPrefix(gMasterAOtaskHandle, "ao/StartTrigger", startTrigger));
        DAQmxErrChk(DAQmxCfgDigEdgeStartTrig(gSlaveChtaskHandle, startTrigger, DAQmx_Val_Rising));
    }

    DAQmxErrChk(DAQmxCfgOutputBuffer(gMasterAOtaskHandle, A_line_total * B_line_total));
    DAQmxErrChk(DAQmxWriteAnalogF64(gMasterAOtaskHandle, A_line_total * B_line_total, 0, 10.0, DAQmx_Val_GroupByScanNumber, data, &numMasterWritten, 0));
    DAQmxErrChk(DAQmxRegisterDoneEvent(gMasterAOtaskHandle, 0, DoneCallback5, NULL));
    DAQmxErrChk(DAQmxRegisterDoneEvent(gSlaveChtaskHandle, 0, DoneCallback5, NULL));
#endif

    // Initialization of camera-1 output parameters.
    AcqWinWidth = m_nZSize;
    AcqWinHeight = A_line_total;
    bytesPerPixel = sizeof(Int16);
    m_bufAddrSize = AcqWinWidth * AcqWinHeight * bytesPerPixel;

    //--- Initialize Camera 0 ---
    if (m_bActiveSource[0])
    {
        errChk(InitializeCamera(intfName0, Sid0, Iid0, AcqWinWidth, AcqWinHeight, bitsPerPixel, plotFlag));
        if (!m_prevOpt.active_source0)
        {
            QElapsedTimer timer2;
            timer2.start();
            errChk(CreateRingBuffer(Sid0, Bid0, ImaqBuffers0, m_bufAddrSize));
            qDebug() << "Time taken to create ring buffer0:" << timer2.elapsed();
        }
#if EXTERNAL_TRIGGER == 1
        errChk(imgSessionLineTrigSource2(Sid0, IMG_SIGNAL_EXTERNAL, 0, IMG_TRIG_POLAR_ACTIVEH, 0));
#endif
        errChk(imgSessionConfigure(Sid0, Bid0));
        m_prevOpt.active_source0 = true;
    }

    //--- Initialize Camera 1 ---
    if (m_bActiveSource[1])
    {
        errChk(InitializeCamera(intfName1, Sid1, Iid1, AcqWinWidth, AcqWinHeight, bitsPerPixel, plotFlag));
        if (!m_prevOpt.active_source1)
        {
            QElapsedTimer timer3;
            timer3.start();
            errChk(CreateRingBuffer(Sid1, Bid1, ImaqBuffers1, m_bufAddrSize));
            qDebug() << "Time taken to create ring buffer1:" << timer3.elapsed();
        }
#if EXTERNAL_TRIGGER == 1
        errChk(imgSessionLineTrigSource2(Sid1, IMG_SIGNAL_EXTERNAL, 0, IMG_TRIG_POLAR_ACTIVEH, 0));
#endif
        errChk(imgSessionConfigure(Sid1, Bid1));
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
        }
        m_bToStop = true;
        emit Error(msg);
#endif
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

    int error;
    uInt32 currBufNum0 = 0, currBufNum1 = 0;
    Int16 *bufAddr0 = NULL;
    Int16 *bufAddr1 = NULL;
    char errBuff[2048] = { '\0' };
    int bytesPerPixel = sizeof(Int16);
    int counter = 0;
    BufNum0 = 0;
    BufNum1 = 0;
    int Stim_Stop_N = round(double(Stim_Duration) / (double(A_line_total) / double(m_nALineFrequency)));

    if (m_bActiveSource[1])
        errChk(imgSessionAcquire(Sid1, TRUE, NULL));
    if (m_bActiveSource[0])
        errChk(imgSessionAcquire(Sid0, TRUE, NULL));

#if DAQ_INSTALLED == 1
    DAQmxErrChk(DAQmxStartTask(gSlaveChtaskHandle));
    DAQmxErrChk(DAQmxStartTask(gMasterAOtaskHandle));
#endif

    int nDataSizeInBytes = m_nZSize * A_line * sizeof(Int16);
    int nDataExtraInBytes = m_nZSize * m_nALineExtra * sizeof(Int16);
    int nDataSize = m_nZSize * A_line;

    while (!m_bToStop)
    {
        if (m_bActiveSource[1])
            errChk(imgSessionExamineBuffer2(Sid1, BufNum1, &currBufNum1, (void **)&bufAddr1));
        if (m_bActiveSource[0])
            errChk(imgSessionExamineBuffer2(Sid0, BufNum0, &currBufNum0, (void **)&bufAddr0));
        if ((counter != currBufNum0 && currBufNum0 != 0) || (counter != currBufNum1 && currBufNum1 != 0))
        {
            qDebug() << "overwritten buffer" << counter << currBufNum0;
            if (!property("ignore_overwrite").toBool())
            {
                m_bErrorOccurred = true;
                break;
            }
        }

        m_buffer = m_bufferList[(buffer_index++) % NUM_SECONDARY_BUFFERS];
        if (m_bActiveSource[0])
        {
            if (m_bPhaseCorrection)
            {
                memcpy(m_buffer, bufAddr0, nDataSizeInBytes / 2);
                memcpy(((char*)m_buffer) + nDataSizeInBytes / 2,
                       ((char*)bufAddr0) + nDataSizeInBytes / 2 + nDataExtraInBytes,
                       nDataSizeInBytes / 2);
            }
            else
            {
                memcpy(m_buffer, bufAddr0, nDataSizeInBytes);
            }
        }
        if (!m_bActiveSource[0] && m_bActiveSource[1])
        {
            if (m_bPhaseCorrection)
            {
                memcpy(m_buffer, bufAddr1, nDataSizeInBytes / 2);
                memcpy(((char*)m_buffer) + nDataSizeInBytes / 2,
                       ((char*)bufAddr1) + nDataSizeInBytes / 2 + nDataExtraInBytes,
                       nDataSizeInBytes / 2);
            }
            else
            {
                for (int j = 0; j < A_line; j++)
                {
                    Int16 *p = ((Int16*)m_buffer) + j * m_nZSize;
                    Int16 *p2 = ((Int16*)bufAddr1) + j * m_nZSize;
                    for (int i = 0; i < m_nZSize; i++)
                        p[m_nZSize - 1 - i] = p2[i];
                }
            }
        }
        if (m_bActiveSource[0] && m_bActiveSource[1])
        {
            if (m_bPhaseCorrection)
            {
                memcpy(((char*)m_buffer) + nDataSizeInBytes, bufAddr1, nDataSizeInBytes / 2);
                memcpy(((char*)m_buffer) + nDataSizeInBytes + nDataSizeInBytes / 2,
                       ((char*)bufAddr1) + nDataSizeInBytes / 2 + nDataExtraInBytes,
                       nDataSizeInBytes / 2);
            }
            else
            {
                for (int j = 0; j < A_line; j++)
                {
                    Int16 *p = ((Int16*)m_buffer) + nDataSize + j * m_nZSize;
                    Int16 *p2 = ((Int16*)bufAddr1) + j * m_nZSize;
                    for (int i = 0; i < m_nZSize; i++)
                        p[m_nZSize - 1 - i] = p2[i];
                }
            }
        }

        emit DataAvailable((short int*)m_buffer, nDataSize * (IsDualSourceOn() ? 2 : 1), counter, m_nScanId);

        if (m_bActiveSource[0])
            errChk(imgSessionReleaseBuffer(Sid0));
        if (m_bActiveSource[1])
            errChk(imgSessionReleaseBuffer(Sid1));

        counter++;
        BufNum0++;
        BufNum1++;

        QThread::msleep(1);
    }

Error:
    if (error)
    {
        QString msg;
        if (!m_bToStop)
            msg = "Error occured while collecting data. ";
        if (m_bActiveSource[0])
            imgSessionStopAcquisition(Sid0);
        if (m_bActiveSource[1])
            imgSessionStopAcquisition(Sid1);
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
        }
#endif
        emit Error(msg);
    }
}

//---------------------------------------------------------------------
// TurnOnSLD: Controls SLD via DAQ (if TELESTO2 is defined)
//---------------------------------------------------------------------
void DualCameraMonkey::TurnOnSLD(bool bOn)
{
#ifdef TELESTO2
    int error;
    if (bOn)
    {
        DAQmxErrChk(DAQmxCreateTask("", &DOHandle4SLD));
        DAQmxErrChk(DAQmxCreateDOChan(DOHandle4SLD, "Dev2/port0/line0:7", "", DAQmx_Val_ChanForAllLines));
        DAQmxErrChk(DAQmxStartTask(DOHandle4SLD));
    }
    DAQmxErrChk(DAQmxWriteDigitalLines(DOHandle4SLD, 1, 1, 10.0, DAQmx_Val_GroupByScanNumber,
                                       bOn ? data_sldon : data_sldoff, NULL, NULL));
Error:
    return;
#else
    Q_UNUSED(bOn);
#endif
}

//---------------------------------------------------------------------
// DoStop: Stops acquisition and cleans up tasks.
//---------------------------------------------------------------------
void DualCameraMonkey::DoStop()
{
    if (m_bActiveSource[0])
        imgSessionStopAcquisition(Sid0);
    if (m_bActiveSource[1])
        imgSessionStopAcquisition(Sid1);
#if DAQ_INSTALLED == 1
    DAQmxStopTask(gSlaveChtaskHandle);
    DAQmxStopTask(gMasterAOtaskHandle);
#endif
    if (!m_bRecording)
        DisposeCameraBuffer();
#if DAQ_INSTALLED == 1
    DAQmxClearTask(gMasterAOtaskHandle);
    gMasterAOtaskHandle = 0;
    DAQmxClearTask(gSlaveChtaskHandle);
    gSlaveChtaskHandle = 0;
#endif
}

//---------------------------------------------------------------------
// DisposeCameraBuffer: Releases NI resources and buffers.
//---------------------------------------------------------------------
void DualCameraMonkey::DisposeCameraBuffer()
{
    QElapsedTimer timer;
    timer.start();
    if (m_bActiveSource[0])
    {
        if (Bid0 != 0)
            imgMemUnlock(Bid0);
        for (int i = 0; i < NUM_RING_BUFFERS; i++)
            if (ImaqBuffers0[i] != NULL)
                imgDisposeBuffer(ImaqBuffers0[i]);
        if (Bid0 != 0)
            imgDisposeBufList(Bid0, FALSE);
        if (Sid0)
            imgClose(Sid0, TRUE);
        if (Iid0)
            imgClose(Iid0, TRUE);
        Iid0 = 0;
        Sid0 = 0;
    }
    if (m_bActiveSource[1])
    {
        if (Bid1 != 0)
            imgMemUnlock(Bid1);
        for (int i = 0; i < NUM_RING_BUFFERS; i++)
            if (ImaqBuffers1[i] != NULL)
                imgDisposeBuffer(ImaqBuffers1[i]);
        if (Bid1 != 0)
            imgDisposeBufList(Bid1, FALSE);
        if (Sid1)
            imgClose(Sid1, TRUE);
        if (Iid1)
            imgClose(Iid1, TRUE);
        Iid1 = 0;
        Sid1 = 0;
    }
    m_prevOpt.active_source0 = false;
    m_prevOpt.active_source1 = false;
    m_bRecording = false;
    qDebug() << "dispose buffer" << timer.elapsed();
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
        printf("DAQmx Error: %s\n", errBuff);
    }
#endif

    return 0;
}

//---------------------------------------------------------------------
// GetTerminalNameWithDevPrefix: Utility to retrieve terminal name with device prefix.
//---------------------------------------------------------------------
static int32 GetTerminalNameWithDevPrefix(TaskHandle taskHandle, const char terminalName[], char triggerName[])
{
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

#include "DualCamera.h"
#include "math.h"
#include <QDebug>
#include <QMessageBox>
#include "NIDAQmx.h"
#include "niimaq.h"
#include "Global.h"
#include <QThread>

// #define TELESTO2

// error checking macro
#define errChk(fCall) if (error = (fCall), error < 0) {goto Error;} else

// number of buffers used in the ring
#define NUM_RING_BUFFERS 1024

//define if DAQ is installed
#define DAQ_INSTALLED     1
#define EXTERNAL_TRIGGER  1

#ifndef PI
#define PI	3.1415926535
#endif

#define DAQmxErrChk(functionCall) if( DAQmxFailed(error=(functionCall)) ) goto Error; else

static int cn = 0;
static int A_line = 512;
static int B_line = 512;

static int A_line_total, B_line_total;

static double Max_VX = 5;
static double Min_VX = -5;
static double Max_VY = 5;
static double Min_VY = -5;

uInt8 data_sldon[8]={1,1,1,1,1,1,1,1};  // added by BL
uInt8 data_sldoff[8]={0,0,0,0,0,0,0,0}; // added by BL

static double Max_V_survey = 3;
static double Min_V_survey = -3;
static int Line_survey = 200;

// Daq globals
static TaskHandle gMasterAOtaskHandle = 0, gSlaveChtaskHandle = 0, gSlaveChtaskHandle2 = 0, DOHandle4SLD = 0; //DO chan added by BL
// Imaq globals
static SESSION_ID   Sid0 = 0, Sid1 = 0;
static BUFLIST_ID   Bid0 = 0, Bid1 = 0;
static INTERFACE_ID Iid0 = 0, Iid1 = 0;
static Int16        *ImaqBuffers0[NUM_RING_BUFFERS];   // acquisiton buffer
static Int16        *ImaqBuffers1[NUM_RING_BUFFERS];   // acquisiton buffer
static Int32        CanvasWidth = 2048;     // width of the display area
static Int32        CanvasHeight = A_line;  // height of the display area
static Int32        CanvasTop = 10;         // top of the display area
static Int32        CanvasLeft = 10;        // left of the display area
static Int32        AcqWinWidth;
static Int32        AcqWinHeight;
static uInt32		BufNum0, BufNum1;
static unsigned int plotFlag;
static unsigned int scan2D_Y=1;
static float64* data = NULL;

static float64 initialDelay = 1;
static float64 highTime = 0.0002;
static float64 lowTime = 0.33 - highTime;
static int Stim_FREQ = 10000; // 25000; 32500; max: 62500; fast camera, max rate 141000
static float64 Stim_Duration = 3; // unit: seconds
static int N_Stim = round(Stim_Duration / Stim_FREQ);
static int N_high = round(highTime * Stim_FREQ);
static int N_low = round(lowTime * Stim_FREQ);
static int N_cycle = N_high + N_low;
static float64* data2 = NULL;

static int32 GetTerminalNameWithDevPrefix(TaskHandle taskHandle, const char terminalName[], char triggerName[]);

//int32 CVICALLBACK EveryNCallback(TaskHandle taskHandle, int32 everyNsamplesEventType, uInt32 nSamples, void *callbackData);
int32 CVICALLBACK DoneCallback2(TaskHandle taskHandle, int32 status, void *callbackData);


DualCamera::DualCamera(QObject *parent) :
    DataSource("Dual Camera", parent),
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

DualCamera::~DualCamera()
{
    if (Iid0 != 0)
        imgClose (Iid0, TRUE);
    if (Iid1 != 0)
        imgClose (Iid1, TRUE);
}

void DualCamera::ReleaseDataBuffers()
{
    DataSource::ReleaseDataBuffers();

    if (data)
        delete[] data;
    data =  NULL;
    if (data2)
        delete[] data2;
    data2 =  NULL;
}


QString DualCamera::GetErrorMessage()
{
    if (m_nErrorCode < 0)
    {
        Int8 ErrorMessage[256];
        memset(ErrorMessage, 0x00, sizeof(ErrorMessage));

        imgShowError(m_nErrorCode, ErrorMessage);
        return QString((char*)ErrorMessage);
    }
    else
        return "";
}

// do not use
bool DualCamera::IsActive()
{
    return false;
}

bool DualCamera::SetScanInfo(const QVariantMap &info)
{
    DataSource::SetScanInfo(info);

    int A_line_extra = m_nALineExtra;
    int B_line_extra = m_nBLineExtra;
    A_line_total = m_nXSize + A_line_extra;
    A_line = m_nXSize;
    B_line = 1;
    B_line_total = 1;

    // qDebug() << info;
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

    if (Max_VX > 9.9 || Max_VY > 9.9 || Min_VX < -9.9 || Min_VY < -9.9)
    {
        emit Error("Voltage will be over 9.99 because offset was set too large.");
        return false;
    }
    qDebug() << Max_VX << Min_VX << Max_VY << Min_VY << A_line << A_line_total;
    return true;
}

void DualCamera::ReallocateBuffers()
{
    DataSource::ReallocateBuffers();

    data = new float64[A_line_total*B_line_total*2];
    data2 = new float64[N_cycle];
}

void DualCamera::DoStartUp()
{
    QElapsedTimer et;
    et.start();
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

    int 	        i, error;
    char intfName0[] = "img0", intfName1[] = "img1";
    unsigned int    bufCmd, bytesPerPixel;
    unsigned int	bitsPerPixel;
    char    errBuff[2048] = { '\0' };
    char    startTrigger[1024], trigName[1024], timebaseSrc[1024], syncPulseSrc[1024];
    int32   numMasterWritten;
    int nAO = 2;
    int j = 0, k = 0;
    int A_line_actual, nx, ny, nxa;
    int A_line_extra = m_nALineExtra, B_line_extra = m_nBLineExtra;
    unsigned int skippedBuffers[NUM_RING_BUFFERS] = {0};

    // reset ToStop flag
    m_bToStop = false;
    //    cn++;
    //    qDebug()<<"cn"<<cn;

    //    if (cn == 1)
    //    {
    if (m_bPhaseCorrection)
    {
        /********** survey mirror scan sequence **********/
        // asuming x&y GMs are at the bottom of the cross-lines before starting this sequence

        // scan y from bottom to top; x is fixed at 0
        A_line_actual = A_line/2;
        for (j=0; j<A_line_actual; j++)
        {
            data[nAO*j] = 0;
            data[nAO*j+1] = Min_VY + (double)j/((double)A_line_actual-1.0)*(Max_VY - Min_VY);
        }

        // move x&y GMs from top to left
        for (j=0; j<A_line_extra; j++)
        {
            data[A_line + nAO*j] = (double)j/((double)A_line_extra-1.0)*Min_VX;
            data[A_line + nAO*j+1] = Max_VY + (double)j/((double)A_line_extra-1.0)*Min_VY;
        }

        // scan x from left to right; y is fixed at 0
        for (j=0; j<A_line_actual; j++)
        {
            data[A_line_total + nAO*j] = Min_VX + (double)j/((double)A_line_actual-1.0)*(Max_VX - Min_VX);
            data[A_line_total + nAO*j+1] = 0;
        }

        // return x&y GMs from right to bottom
        for (j=0; j<A_line_extra; j++)
        {
            data[A_line_total + A_line + nAO*j] = Max_VX + (double)j/((double)A_line_extra-1.0)*Min_VX;
            data[A_line_total + A_line + nAO*j+1] = (double)j/((double)A_line_extra-1.0)*Min_VY;;
        }
        /******* survey mirror scan sequence complete *******/
    }
    //    else if (m_nBScanRepeats > 1)
    //    {
    //        int A_line_total_actual, A_line_extra_actual;
    //        A_line_actual = A_line/m_nBScanRepeats;
    //        A_line_total_actual = A_line_total/m_nBScanRepeats;
    //        A_line_extra_actual = A_line_extra;
    //        for (; j<A_line_total*B_line_total; j++)
    //        {
    //            nx=j%A_line_total;
    //            ny=j/A_line_total;
    //            nxa=nx%A_line_total_actual;
    //            if (Min_VX == Max_VX)
    //                data[nAO*j] = Max_VX;
    //            else{
    //                if (nxa < A_line_actual)
    //                    data[nAO*j] = Min_VX+(double)nxa/((double)A_line_actual-1.0)*(Max_VX-Min_VX);
    //                else
    //                    data[nAO*j] = (Max_VX+Min_VX)/2+cos(((double)nxa-(double)A_line_actual)/((double)A_line_extra_actual-1.0)*PI)*((Max_VX-Min_VX)/2);
    //            }

    //            if (Min_VY == Max_VY)
    //                data[nAO*j+1] = Max_VY;
    //            else{
    //                if (ny < B_line)
    //                    data[nAO*j+1] = Min_VY+(double)ny/((double)B_line-1.0)*(Max_VY-Min_VY);
    //                else
    //                    data[nAO*j+1] = (Max_VY+Min_VY)/2+cos(((double)ny-(double)B_line)/((double)B_line_extra-1.0)*PI)*((Max_VY-Min_VY)/2);
    //            }
    //        }
    //        // printf("data[0]: %f, data[2]: %f, data[1024]: %f, data[1026]: %f, data[2048]: %f, data[2050]: %f,\n", data[0], data[2], data[1224], data[1226], data[2448], data[2450]);
    //    }
    else if (m_nBScanRepeats > 1)
    {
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
                data[nAO*j] = Max_VX;
            else{
                if (nxa < A_line_actual)
                    data[nAO*j] = Min_VX+(double)nxa/((double)A_line_actual-1.0)*(Max_VX-Min_VX);
                else
                    data[nAO*j] = (Max_VX+Min_VX)/2+cos(((double)nxa-(double)A_line_actual)/((double)A_line_extra_actual-1.0)*PI)*((Max_VX-Min_VX)/2);
            }

            if (Min_VY == Max_VY)
                data[nAO*j+1] = Max_VY;
            else{
                if (ny < B_line)
                    data[nAO*j+1] = Min_VY+(double)ny/((double)B_line-1.0)*(Max_VY-Min_VY);
                else
                    data[nAO*j+1] = (Max_VY+Min_VY)/2+cos(((double)ny-(double)B_line)/((double)B_line_extra-1.0)*PI)*((Max_VY-Min_VY)/2);
            }
        }
        // printf("data[0]: %f, data[2]: %f, data[1024]: %f, data[1026]: %f, data[2048]: %f, data[2050]: %f,\n", data[0], data[2], data[1224], data[1226], data[2448], data[2450]);
    }
    else if (m_nAScanRepeats > 1)
    {
        int flow_avg = m_nAScanRepeats;
        A_line_actual = A_line/flow_avg;
        for (; j<A_line_total*B_line_total; j++)
        {
            nx=j%A_line_total;
            ny=j/A_line_total;
            nxa=nx/flow_avg;
            if (Min_VX == Max_VX)
                data[nAO*j] = Max_VX;
            else{
                if (nx < A_line)
                    data[nAO*j] = Min_VX+(double)nxa/((double)A_line_actual-1.0)*(Max_VX-Min_VX);
                else
                    data[nAO*j] = (Max_VX+Min_VX)/2+cos(((double)nx-(double)A_line)/((double)A_line_extra-1.0)*PI)*((Max_VX-Min_VX)/2);
            }

            if (Min_VY == Max_VY)
                data[nAO*j+1] = Max_VY;
            else{
                if (ny < B_line)
                    data[nAO*j+1] = Min_VY+(double)ny/((double)B_line-1.0)*(Max_VY-Min_VY);
                else
                    data[nAO*j+1] = (Max_VY+Min_VY)/2+cos(((double)ny-(double)B_line)/((double)B_line_extra-1.0)*PI)*((Max_VY-Min_VY)/2);
            }
        }
        //printf("data[0]: %f, data[2]: %f, data[4]: %f, data[6]: %f, data[2048]: %f, data[2050]: %f,\n", data[0], data[2], data[4], data[6], data[2048], data[2050]);
    }
    else
    {
        for (; j<A_line_total*B_line_total; j++)
        {
            nx=j%A_line_total;
            ny=j/A_line_total;
            if (Min_VX == Max_VX)
                data[nAO*j] = Max_VX;
            else{
                if (nx < A_line)
                    data[nAO*j] = Min_VX+(double)nx/((double)A_line-1.0)*(Max_VX-Min_VX);
                else
                    data[nAO*j] = (Max_VX+Min_VX)/2+cos(((double)nx-(double)A_line)/((double)A_line_extra-1.0)*PI)*((Max_VX-Min_VX)/2);
            }

            if (Min_VY == Max_VY)
                data[nAO*j+1] = Max_VY;
            else{
                if (m_bScanY && Global::ptr()->GetScanMode() == Global::Mode2D)
                {
                    if (nx < A_line)
                        data[nAO*j+1] = Min_VY+(double)nx/((double)A_line-1.0)*(Max_VY-Min_VY);
                    else
                        data[nAO*j+1] = (Max_VY+Min_VY)/2+cos(((double)nx-(double)A_line)/((double)A_line_extra-1.0)*PI)*((Max_VY-Min_VY)/2);
                }
                else
                {
                    if (ny < B_line)
                        data[nAO*j+1] = Min_VY+(double)ny/((double)B_line-1.0)*(Max_VY-Min_VY);
                    else
                        data[nAO*j+1] = (Max_VY+Min_VY)/2+cos(((double)ny-(double)B_line)/((double)B_line_extra-1.0)*PI)*((Max_VY-Min_VY)/2);
                }
            }
        }
    }

    for (k = 0; k < N_cycle; k++){
        if (k <= N_high)
            data2[k] = 5.0;
        else
            data2[k] = 0.0;
    }

#if DAQ_INSTALLED == 1
    /*********************************************/
    // DAQmx Configure Tasks Code
    /*********************************************/
    /* takes a little bit time */
    DAQmxErrChk(DAQmxCreateTask("Master output task", &gMasterAOtaskHandle));
#ifdef TELESTO2
    DAQmxErrChk(DAQmxCreateAOVoltageChan(gMasterAOtaskHandle, "Dev2/ao0", "", -9.9, 9.9, DAQmx_Val_Volts, 0));
    DAQmxErrChk(DAQmxCreateAOVoltageChan(gMasterAOtaskHandle, "Dev2/ao1", "", -9.9, 9.9, DAQmx_Val_Volts, 0));
#else
    DAQmxErrChk(DAQmxCreateAOVoltageChan(gMasterAOtaskHandle, "Dev2/ao0", "", -9.9, 9.9, DAQmx_Val_Volts, 0));
    DAQmxErrChk(DAQmxCreateAOVoltageChan(gMasterAOtaskHandle, "Dev2/ao1", "", -9.9, 9.9, DAQmx_Val_Volts, 0));
#endif

    qDebug() << "ALineFrequency:" << m_nALineFrequency;
    // int32 DAQmxCfgSampClkTiming (TaskHandle taskHandle, const char source[], float64 rate, int32 activeEdge, int32 sampleMode, uInt64 sampsPerChanToAcquire);
    DAQmxErrChk(DAQmxCfgSampClkTiming(gMasterAOtaskHandle, "", m_nALineFrequency, DAQmx_Val_Rising, DAQmx_Val_ContSamps, NULL));
    //DAQmxErrChk(GetTerminalNameWithDevPrefix(gMasterAOtaskHandle, "ao/SampleClock", trigName));
    //printf("trigName: %s\n", trigName);

    DAQmxErrChk(DAQmxCreateTask("Slave channel task", &gSlaveChtaskHandle));
    // int32 DAQmxCreateCOPulseChanFreq (TaskHandle taskHandle, const char counter[], const char nameToAssignToChannel[], int32 units, int32 idleState, float64 initialDelay, float64 freq, float64 dutyCycle);
#ifdef TELESTO2
    DAQmxErrChk(DAQmxCreateCOPulseChanFreq(gSlaveChtaskHandle, "Dev2/ctr1", "", DAQmx_Val_Hz, DAQmx_Val_Low, 0.0, m_nALineFrequency, 0.50));
#else
    DAQmxErrChk(DAQmxCreateCOPulseChanFreq(gSlaveChtaskHandle, "Dev2/ctr1", "", DAQmx_Val_Hz, DAQmx_Val_Low, 0.0, m_nALineFrequency, 0.50));
#endif
    // DAQmxErrChk(DAQmxCfgSampClkTiming(gSlaveChtaskHandle, "", m_nALineFrequency, DAQmx_Val_Rising, DAQmx_Val_ContSamps, A_line));
    DAQmxErrChk(DAQmxCfgImplicitTiming(gSlaveChtaskHandle, DAQmx_Val_ContSamps, NULL));

    //#ifndef TELESTO2
    //    DAQmxErrChk(DAQmxCreateTask("Slave channel task2", &gSlaveChtaskHandle2));
    //    //    DAQmxErrChk(DAQmxCreateCOPulseChanTime (gSlaveChtaskHandle2, "Dev1/ctr1", "", DAQmx_Val_Seconds	, DAQmx_Val_Low, initialDelay, lowTime, highTime));
    //   DAQmxErrChk(DAQmxCreateCOPulseChanFreq(gSlaveChtaskHandle2, "Dev1/ctr1", "", DAQmx_Val_Hz, DAQmx_Val_Low, 0.0, (float64)m_nALineFrequency/(float64)A_line_total, 0.50));
    //    DAQmxErrChk(DAQmxCfgImplicitTiming(gSlaveChtaskHandle2, DAQmx_Val_ContSamps, NULL));
    //#endif

    //    DAQmxErrChk(DAQmxCreateTask("Slave channel task2", &gSlaveChtaskHandle2));
    //    DAQmxErrChk(DAQmxCreateAOVoltageChan(gSlaveChtaskHandle2, "Dev1/ao2", "", 0, 9.9, DAQmx_Val_Volts, 0));
    //    DAQmxErrChk (DAQmxCfgSampClkTiming(gSlaveChtaskHandle2,"",A_LINE_FREQ,DAQmx_Val_Rising,DAQmx_Val_ContSamps,NULL));    //DAQmxErrChk(DAQmxCfgSampClkTiming(gSlaveChtaskHandle, "", A_LINE_FREQ, DAQmx_Val_Rising, DAQmx_Val_ContSamps, A_LINE));
    //    DAQmxErrChk (DAQmxWriteAnalogF64(gSlaveChtaskHandle2,N_cycle,0,10.0,DAQmx_Val_GroupByChannel,data2,NULL,NULL));
    //    DAQmxErrChk(DAQmxRegisterDoneEvent(gSlaveChtaskHandle2, 0, DoneCallback2, NULL));

    /*********************************************/
    // DAQmx Clock Synchronization Code
    /*********************************************/


    //DAQmxErrChk(GetTerminalNameWithDevPrefix(gMasterAOtaskHandle, "SampleClockTimebase", timebaseSrc));
    //printf("timebaseSrc: %s\n", timebaseSrc);
    //DAQmxErrChk(DAQmxSetSampClkTimebaseSrc(gSlaveChtaskHandle, timebaseSrc));

    //DAQmxErrChk(GetTerminalNameWithDevPrefix(gMasterAOtaskHandle, "SyncPulse", syncPulseSrc));
    //printf("syncPulseSrc: %s\n", syncPulseSrc);
    //DAQmxErrChk(DAQmxSetSyncPulseSrc(gSlaveChtaskHandle, syncPulseSrc));

    /*********************************************/
    // DAQmx Configure Start Trigger Code
    /*********************************************/
    if (m_bExternalTriggerEnabled && m_bExternalTrigger)
    {
        DAQmxErrChk(DAQmxCfgDigEdgeStartTrig(gMasterAOtaskHandle, "/Dev2/PFI0", DAQmx_Val_Rising)); //external trig
        DAQmxErrChk(DAQmxCfgDigEdgeStartTrig(gSlaveChtaskHandle, "/Dev2/PFI0", DAQmx_Val_Rising)); //external trig
        //        DAQmxErrChk(DAQmxCfgDigEdgeStartTrig(gSlaveChtaskHandle2, "/Dev1/PFI0", DAQmx_Val_Rising)); //external trig
    }
    else
    {
        DAQmxErrChk(GetTerminalNameWithDevPrefix(gMasterAOtaskHandle, "ao/StartTrigger", startTrigger));
        //printf("startTrigger: %s\n", startTrigger);
        DAQmxErrChk(DAQmxCfgDigEdgeStartTrig(gSlaveChtaskHandle, startTrigger, DAQmx_Val_Rising));
        //        DAQmxErrChk(DAQmxCfgDigEdgeStartTrig(gSlaveChtaskHandle2, startTrigger, DAQmx_Val_Rising));

    }
    //#ifndef TELESTO2
    //    DAQmxErrChk(DAQmxExportSignal (gSlaveChtaskHandle, DAQmx_Val_CounterOutputEvent, "RTSI0"));
    //#endif
    //    DAQmxErrChk(DAQmxCfgDigEdgeStartTrig(gSlaveChtaskHandle2, startTrigger, DAQmx_Val_Rising));


    /*********************************************/
    // DAQmx Write Code
    /*********************************************/
    DAQmxErrChk(DAQmxCfgOutputBuffer (gMasterAOtaskHandle, A_line_total*B_line_total));
    DAQmxErrChk(DAQmxWriteAnalogF64(gMasterAOtaskHandle, A_line_total*B_line_total, 0, 10.0, DAQmx_Val_GroupByScanNumber, data, &numMasterWritten, 0));
    DAQmxErrChk(DAQmxRegisterDoneEvent(gMasterAOtaskHandle, 0, DoneCallback2, NULL));
    DAQmxErrChk(DAQmxRegisterDoneEvent(gSlaveChtaskHandle, 0, DoneCallback2, NULL));
    //    DAQmxErrChk(DAQmxRegisterDoneEvent(gSlaveChtaskHandle2, 0, DoneCallback2, NULL));
#endif

    /*********************************************/
    // Initialization of camera-1
    /*********************************************/

    // do initialization (this can be done in Start() as well)
    AcqWinWidth = this->m_nZSize;
    AcqWinHeight = A_line_total;

    bytesPerPixel = sizeof(Int16);
    m_bufAddrSize = AcqWinWidth * AcqWinHeight * bytesPerPixel;

    //    if (!m_buffer)
    //        m_buffer = new Int16[m_nZSize*A_line*(IsDualSourceOn()?2:1)];

    if (m_bActiveSource[0])
    {
        if (Iid0 == 0)
            errChk(imgInterfaceOpen (intfName0, &Iid0));
        errChk(imgSessionOpen (Iid0, &Sid0));

        // Let's check that the Acquisition window is not smaller than the Canvas
        //        errChk(imgGetAttribute (Sid0, IMG_ATTR_ROI_WIDTH, &AcqWinWidth));
        //        errChk(imgGetAttribute (Sid0, IMG_ATTR_ROI_HEIGHT, &AcqWinHeight));

        //        //        if (!saveFlag)
        //        //            CanvasHeight = 1;

        //        if(CanvasWidth < AcqWinWidth)
        //            AcqWinWidth = CanvasWidth;
        //        if(CanvasHeight < AcqWinHeight)
        //            AcqWinHeight = CanvasHeight;


        // Set the ROI to the size of the Canvas so that it will fit nicely
        errChk(imgSetAttribute2 (Sid0, IMG_ATTR_ROI_WIDTH, AcqWinWidth));
        errChk(imgSetAttribute2 (Sid0, IMG_ATTR_ROI_HEIGHT, AcqWinHeight));
        errChk(imgSetAttribute2 (Sid0, IMG_ATTR_ROWPIXELS, AcqWinWidth));

        // get the pixel depth of the camera.
        errChk(imgGetAttribute (Sid0, IMG_ATTR_BITSPERPIXEL, &bitsPerPixel));

        switch(bitsPerPixel)
        {
        case 10:
            plotFlag = IMGPLOT_MONO_10;
            break;
        case 12:
            plotFlag = IMGPLOT_MONO_12;
            break;
        case 14:
            plotFlag = IMGPLOT_MONO_14;
            break;
        case 16:
            plotFlag = IMGPLOT_MONO_16;
            break;
        case 24:
        case 32:
            // assumes that a 24 bits camera is a color camera.
            // in this mode, even if the camera is 24 bits the board returns 32 bits values
            plotFlag = IMGPLOT_COLOR_RGB32;
            break;
        default:
            plotFlag = IMGPLOT_MONO_8;
            break;
        }

        if (!m_prevOpt.active_source0)
        {
            QElapsedTimer et;
            et.start();
            // create a buffer list with one element
            errChk(imgCreateBufList(NUM_RING_BUFFERS, &Bid0));

            // compute the size of the required buffer
            errChk(imgGetAttribute (Sid0, IMG_ATTR_BYTESPERPIXEL, &bytesPerPixel));

            /* the following configuration assigns the following to buffer list
               element i:

                    1) buffer pointer that will contain image
                    2) size of the buffer for buffer element i
                    3) command to loop when this element is reached

             */
            for (i = 0; i < NUM_RING_BUFFERS; i++)
            {
                errChk(imgCreateBuffer(Sid0, IMG_HOST_FRAME, m_bufAddrSize, (void **)&ImaqBuffers0[i]));
                errChk(imgSetBufferElement2(Bid0, i, IMG_BUFF_ADDRESS, ImaqBuffers0[i]));
                errChk(imgSetBufferElement2(Bid0, i, IMG_BUFF_SIZE, m_bufAddrSize));
                bufCmd = (i == (NUM_RING_BUFFERS - 1)) ? IMG_CMD_LOOP : IMG_CMD_NEXT; // there are skpped buffernums when AcqWinHeight < 10
                errChk(imgSetBufferElement2(Bid0, i, IMG_BUFF_COMMAND, bufCmd));
                //    errChk(imgSetBufferElement2(Bid0, i, IMG_BUFF_SKIPCOUNT, skippedBuffers[i]));
            }

            // lock down the buffers contained in the buffer list
            errChk(imgMemLock(Bid0));
            qDebug() << "Time taken to create ring buffer0" << et.elapsed();
        }

        // Tell the acquisition to use a line trigger, which should be derived from the scaled encoder signal.
        // #ifdef TELESTO2
        //        errChk(imgSessionLineTrigSource2(Sid0, IMG_SIGNAL_EXTERNAL, 0, IMG_TRIG_POLAR_ACTIVEH, 0));
        // #else
        //        errChk(imgSessionLineTrigSource2(Sid0, IMG_SIGNAL_RTSI, 0, IMG_TRIG_POLAR_ACTIVEH, 0));
        // #endif
#if EXTERNAL_TRIGGER == 1
        errChk(imgSessionLineTrigSource2(Sid0, IMG_SIGNAL_EXTERNAL, 0, IMG_TRIG_POLAR_ACTIVEH, 0));
#endif
        //errChk(imgSessionTriggerConfigure2(Sid0, IMG_SIGNAL_RTSI, 0, IMG_TRIG_POLAR_ACTIVEH, 500, IMG_TRIG_ACTION_CAPTURE));
        /*  IMG_TRIG_ACTION_NONE Clears the trigger.
        IMG_TRIG_ACTION_CAPTURE Starts acquiring.
        IMG_TRIG_ACTION_BUFLIST Acquires the buffer list once.
        IMG_TRIG_ACTION_BUFFER Acquires a single image.
        IMG_TRIG_ACTION_STOP Stops the acquisition. */


        // configure the session to use this buffer list
        /* takes a lot of time */
        errChk(imgSessionConfigure(Sid0, Bid0));
        m_prevOpt.active_source0 = true;
    }


    /*********************************************/
    // Initialization of camera-2
    /*********************************************/
    if (m_bActiveSource[1])
    {
        if (Iid1 == 0)
            errChk(imgInterfaceOpen (intfName1, &Iid1));
        errChk(imgSessionOpen (Iid1, &Sid1));

        //        // Let's check that the Acquisition window is not smaller than the Canvas
        //        errChk(imgGetAttribute (Sid1, IMG_ATTR_ROI_WIDTH, &AcqWinWidth));
        //        errChk(imgGetAttribute (Sid1, IMG_ATTR_ROI_HEIGHT, &AcqWinHeight));

        //        //    if (!saveFlag)
        //        //        CanvasHeight = 1;

        //        if(CanvasWidth < AcqWinWidth)
        //            AcqWinWidth = CanvasWidth;
        //        if(CanvasHeight < AcqWinHeight)
        //            AcqWinHeight = CanvasHeight;

        // Set the ROI to the size of the Canvas so that it will fit nicely
        errChk(imgSetAttribute2 (Sid1, IMG_ATTR_ROI_WIDTH, AcqWinWidth));
        errChk(imgSetAttribute2 (Sid1, IMG_ATTR_ROI_HEIGHT, AcqWinHeight));
        errChk(imgSetAttribute2 (Sid1, IMG_ATTR_ROWPIXELS, AcqWinWidth));

        // get the pixel depth of the camera.
        errChk(imgGetAttribute (Sid1, IMG_ATTR_BITSPERPIXEL, &bitsPerPixel));

        switch(bitsPerPixel)
        {
        case 10:
            plotFlag = IMGPLOT_MONO_10;
            break;
        case 12:
            plotFlag = IMGPLOT_MONO_12;
            break;
        case 14:
            plotFlag = IMGPLOT_MONO_14;
            break;
        case 16:
            plotFlag = IMGPLOT_MONO_16;
            break;
        case 24:
        case 32:
            // assumes that a 24 bits camera is a color camera.
            // in this mode, even if the camera is 24 bits the board returns 32 bits values
            plotFlag = IMGPLOT_COLOR_RGB32;
            break;
        default:
            plotFlag = IMGPLOT_MONO_8;
            break;
        }
        if (!m_prevOpt.active_source1)
        {
            QElapsedTimer et;
            et.start();
            // create a buffer list with one element
            errChk(imgCreateBufList(NUM_RING_BUFFERS, &Bid1));

            // compute the size of the required buffer
            errChk(imgGetAttribute (Sid1, IMG_ATTR_BYTESPERPIXEL, &bytesPerPixel));

            /* the following configuration assigns the following to buffer list
                   element i:

                        1) buffer pointer that will contain image
                        2) size of the buffer for buffer element i
                        3) command to loop when this element is reached

                 */

            for (i = 0; i < NUM_RING_BUFFERS; i++)
            {
                errChk(imgCreateBuffer(Sid1, IMG_HOST_FRAME, m_bufAddrSize, (void **)&ImaqBuffers1[i]));
                errChk(imgSetBufferElement2(Bid1, i, IMG_BUFF_ADDRESS, ImaqBuffers1[i]));
                errChk(imgSetBufferElement2(Bid1, i, IMG_BUFF_SIZE, m_bufAddrSize));
                bufCmd = (i == (NUM_RING_BUFFERS - 1)) ? IMG_CMD_LOOP : IMG_CMD_NEXT; // there are skpped buffernums when AcqWinHeight < 10
                errChk(imgSetBufferElement2(Bid1, i, IMG_BUFF_COMMAND, bufCmd));
                //    errChk(imgSetBufferElement2(Bid1, i, IMG_BUFF_SKIPCOUNT, skippedBuffers[i]));
            }

            // lock down the buffers contained in the buffer list
            errChk(imgMemLock(Bid1));
            qDebug() << "Time taken to create ring buffer1" << et.elapsed();
        }

        // Tell the acquisition to use a line trigger, which should be derived from the scaled encoder signal.
        // #ifdef TELESTO2
        //        errChk(imgSessionLineTrigSource2(Sid1, IMG_SIGNAL_EXTERNAL, 0, IMG_TRIG_POLAR_ACTIVEH, 0));
        // #else
        //        errChk(imgSessionLineTrigSource2(Sid1, IMG_SIGNAL_RTSI, 0, IMG_TRIG_POLAR_ACTIVEH, 0));
        // #endif
#if EXTERNAL_TRIGGER == 1
        errChk(imgSessionLineTrigSource2(Sid1, IMG_SIGNAL_EXTERNAL, 0, IMG_TRIG_POLAR_ACTIVEH, 0));
#endif
        //    }

        //errChk(imgSessionTriggerConfigure2(Sid1, IMG_SIGNAL_RTSI, 0, IMG_TRIG_POLAR_ACTIVEH, 500, IMG_TRIG_ACTION_CAPTURE));
        /*  IMG_TRIG_ACTION_NONE Clears the trigger.
        IMG_TRIG_ACTION_CAPTURE Starts acquiring.
        IMG_TRIG_ACTION_BUFLIST Acquires the buffer list once.
        IMG_TRIG_ACTION_BUFFER Acquires a single image.
        IMG_TRIG_ACTION_STOP Stops the acquisition. */


        // configure the session to use this buffer list
        /* takes a lot of time */
        errChk(imgSessionConfigure(Sid1, Bid1));
        m_prevOpt.active_source1 = true;
    }

    qDebug() << "Time taken to start up" << et.elapsed();

//}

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

            /*********************************************/
            // DAQmx Cleanup Code
            /*********************************************/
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
            //            if (gSlaveChtaskHandle2) {
            //                DAQmxStopTask(gSlaveChtaskHandle2);
            //                DAQmxClearTask(gSlaveChtaskHandle2);
            //                gSlaveChtaskHandle2 = 0;
            //            }
        }


        m_bToStop = true;
        emit Error(msg);
#endif
    }
}

void DualCamera::DoRun()
{
    static qlonglong buffer_index = 0;

    if (m_bToStop)
        return;

    int 	        error;
    uInt32 currBufNum0 = 0, currBufNum1 = 0;
    Int16* bufAddr0 = NULL;
    Int16* bufAddr1 = NULL;
    char    errBuff[2048] = { '\0' };
    int bytesPerPixel = sizeof(Int16);
    int counter = 0;
    // Set the Buffer index to zero
    BufNum0 = 0;
    BufNum1 = 0;
    int Stim_Stop_N = round (double(Stim_Duration) / (double(A_line_total)/double(m_nALineFrequency)));
    //    printf("Stim_Stop_N: %d:\n", Stim_Stop_N);
    //    printf("A_line_total: %d:\n", A_line_total);
    //    printf("A_LINE_FREQ: %d:\n", m_nALineFrequency);

    // DAQmxErrChk(DAQmxStartTask(gSlaveChtaskHandle));
    //DAQmxErrChk(DAQmxStartTask(gMasterAOtaskHandle)); /* trigger task must be started last */

    if (m_bActiveSource[1])
        errChk(imgSessionAcquire(Sid1, TRUE, NULL));
    //        imgSessionStartAcquisition(Sid1);
    if (m_bActiveSource[0])
        errChk(imgSessionAcquire(Sid0, TRUE, NULL));
    //    imgSessionStartAcquisition(Sid0);
#if DAQ_INSTALLED == 1
    /*********************************************/
    // DAQmx Start Code
    /*********************************************/

    DAQmxErrChk(DAQmxStartTask(gSlaveChtaskHandle));
    //#ifndef TELESTO2
    //    DAQmxErrChk(DAQmxStartTask(gSlaveChtaskHandle2));
    //#endif
    DAQmxErrChk(DAQmxStartTask(gMasterAOtaskHandle)); /* trigger task must be started last */
#endif

    int nDataSizeInBytes = m_nZSize*A_line*sizeof(Int16);
    int nDataExtraInBytes = m_nZSize*m_nALineExtra*sizeof(Int16);
    int nDataSize = m_nZSize*A_line;

    while(!m_bToStop)
    {
#ifndef TELESTO2
        //        if ((BufNum0==Stim_Stop_N) | (BufNum0==Stim_Stop_N))
        //            DAQmxStopTask(gSlaveChtaskHandle2);
#endif

        //t2 = GetTickCount();

        // Hold the buffer whose index is BufNum. This is a cumulative buffer
        // index, if the buffer has not been acquired yet this function will block
        // until it is available. If the buffer has been overwritten this function
        // will return the last available buffer. Once the buffer is hold the buffer
        // won't be overwritten until it is released with imgSessionReleaseBuffer.

        if (m_bActiveSource[1])
            errChk(imgSessionExamineBuffer2 (Sid1, BufNum1, &currBufNum1, (void **)&bufAddr1));
        if (m_bActiveSource[0])
            errChk(imgSessionExamineBuffer2 (Sid0, BufNum0, &currBufNum0, (void **)&bufAddr0));
        if ((counter != currBufNum0 && currBufNum0 != 0) || (counter != currBufNum1 && currBufNum1 != 0))
        {
            qDebug() << "overwritten buffer" << counter << currBufNum0;
            if (!property("ignore_overwrite").toBool())
            {
                m_bErrorOccurred = true;
                break;
            }
        }
        //        //if(currBufNum1 - BufNum1)
        //        printf("BufNum0: %d; currBufNum0: %d; currBufNum1: %d bufAddr0: %x bufAddr1 %x\n",BufNum0, currBufNum0, currBufNum1, bufAddr0, bufAddr1); fflush(0);

        m_buffer = m_bufferList[(buffer_index++)%NUM_SECONDARY_BUFFERS];
        if (m_bActiveSource[0])
        {
            if (m_bPhaseCorrection)
            {
                memcpy(m_buffer, bufAddr0, nDataSizeInBytes/2);
                memcpy(((char*)m_buffer)+nDataSizeInBytes/2, ((char*)bufAddr0)+nDataSizeInBytes/2+nDataExtraInBytes, nDataSizeInBytes/2);
            }
            else
                memcpy(m_buffer, bufAddr0, nDataSizeInBytes);
        }
        if (!m_bActiveSource[0] && m_bActiveSource[1])
        {
            if (m_bPhaseCorrection)
            {
                memcpy(m_buffer, bufAddr1, nDataSizeInBytes/2);
                memcpy(((char*)m_buffer)+nDataSizeInBytes/2, ((char*)bufAddr1)+nDataSizeInBytes/2+nDataExtraInBytes, nDataSizeInBytes/2);
            }
            else
            {
                //    memcpy(m_buffer, bufAddr1, nDataSizeInBytes);
                for (int j = 0; j < A_line; j++)
                {
                    Int16* p = ((Int16*)m_buffer)+j*m_nZSize;
                    Int16* p2 = ((Int16*)bufAddr1)+j*m_nZSize;
                    for (int i = 0; i < m_nZSize; i++)
                        p[m_nZSize-1-i] = p2[i];
                }
            }
        }
        if (m_bActiveSource[0] && m_bActiveSource[1])
        {
            if (m_bPhaseCorrection)
            {
                memcpy(((char*)m_buffer)+nDataSizeInBytes, bufAddr1, nDataSizeInBytes/2);
                memcpy(((char*)m_buffer)+nDataSizeInBytes+nDataSizeInBytes/2, ((char*)bufAddr1)+nDataSizeInBytes/2+nDataExtraInBytes, nDataSizeInBytes/2);
            }
            else
            {
                //                memcpy(((char*)m_buffer)+nDataSizeInBytes, bufAddr1, nDataSizeInBytes);

                for (int j = 0; j < A_line; j++)
                {
                    Int16* p = ((Int16*)m_buffer)+nDataSize+j*m_nZSize;
                    Int16* p2 = ((Int16*)bufAddr1)+j*m_nZSize;
                    for (int i = 0; i < m_nZSize; i++)
                        p[m_nZSize-1-i] = p2[i];
                }

                // int nSizePerLine = m_nZSize*sizeof(Int16);
                // for (int i = 0; i < A_line; i++)
                // {
                //    memcpy(((char*)m_buffer)+nDataSizeInBytes+nSizePerLine*(A_line-1-i), ((char*)bufAddr1)+nSizePerLine*i, nSizePerLine);
                // }
            }
        }

        //        if (m_nTargetFrame <= 0 || counter < m_nTargetFrame)
        emit DataAvailable((short int*)m_buffer, nDataSize*(IsDualSourceOn()?2:1), counter, m_nScanId);
        //        else if (counter == m_nTargetFrame)
        //        {
        //            m_bToStop = true;
        //        }

        // reinsert the buffer back in the ring
        if (m_bActiveSource[0])
            errChk(imgSessionReleaseBuffer (Sid0));
        if (m_bActiveSource[1])
            errChk(imgSessionReleaseBuffer (Sid1));

        counter++;
        // Now get next buffer
        BufNum0 ++;
        BufNum1 ++;

        //     QThread::msleep(m_bFullSpeedMode?1:1);
        QThread::msleep(1);
    }

Error:
    if (error)
    {
        QString msg;
        if (!m_bToStop)
            msg = "Error occured while collecting data. ";

        // stop the acquisition
        if (m_bActiveSource[0])
            imgSessionStopAcquisition(Sid0);
        if (m_bActiveSource[1])
            imgSessionStopAcquisition(Sid1);

#if DAQ_INSTALLED == 1
        if (DAQmxFailed(error))
        {
            DAQmxGetExtendedErrorInfo(errBuff, 2048);
            msg += errBuff;

            /*********************************************/
            // DAQmx Cleanup Code
            /*********************************************/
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
            //            if (gSlaveChtaskHandle2) {
            //                DAQmxStopTask(gSlaveChtaskHandle2);
            //                DAQmxClearTask(gSlaveChtaskHandle2);
            //                gSlaveChtaskHandle2 = 0;
            //            }
        }
#endif

        emit Error(msg);
    }
}


void DualCamera::TurnOnSLD(bool bOn)
{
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

void DualCamera::DoStop()
{
    //    DAQmxU

    if (m_bActiveSource[0])
    {
        // stop the acquisition - 1
        //        imgSessionAbort(Sid0, NULL);
        /* takes time */
        imgSessionStopAcquisition(Sid0);
    }

    if (m_bActiveSource[1])
    {
        // stop the acquisition - 2
        //        imgSessionAbort(Sid1, NULL);
        /* takes time */
        imgSessionStopAcquisition(Sid1);
    }

#if DAQ_INSTALLED == 1
    DAQmxStopTask(gSlaveChtaskHandle);
    //#ifndef TELESTO2
    //    DAQmxStopTask(gSlaveChtaskHandle2);
    //#endif
    DAQmxStopTask(gMasterAOtaskHandle);
#endif

    //if (cn == 10)
    //{
    if (!m_bRecording)
        DisposeCameraBuffer();

#if DAQ_INSTALLED == 1
    DAQmxClearTask(gMasterAOtaskHandle);
    gMasterAOtaskHandle = 0;
    /* takes a little time */
    DAQmxClearTask(gSlaveChtaskHandle);
    gSlaveChtaskHandle = 0;
    //   DAQmxClearTask(gSlaveChtaskHandle2);
    //  gSlaveChtaskHandle2 = 0;
    //}
#endif
}

void DualCamera::DisposeCameraBuffer()
{
    QElapsedTimer et;
    et.start();
    if (m_bActiveSource[0])
    {
        // unlock the buffers in the buffer list
        if (Bid0 != 0)
            imgMemUnlock(Bid0);

        // dispose of the buffers
        for (int i = 0; i < NUM_RING_BUFFERS; i++)
            if (ImaqBuffers0[i] != NULL)
                imgDisposeBuffer(ImaqBuffers0[i]);

        // close this buffer list
        if (Bid0 != 0)
            imgDisposeBufList(Bid0, FALSE);

        // Close the interface and the session
        if(Sid0)
            imgClose (Sid0, TRUE);
        if(Iid0)
            imgClose (Iid0, TRUE);
        Iid0 = 0;
        Sid0 = 0;
    }
    if (m_bActiveSource[1])
    {
        // unlock the buffers in the buffer list
        if (Bid1 != 0)
            imgMemUnlock(Bid1);

        // dispose of the buffers
        for (int i = 0; i < NUM_RING_BUFFERS; i++)
            if (ImaqBuffers1[i] != NULL)
                imgDisposeBuffer(ImaqBuffers1[i]);

        // close this buffer list
        if (Bid1 != 0)
            imgDisposeBufList(Bid1, FALSE);

        // Close the interface and the session
        if(Sid1)
            imgClose (Sid1, TRUE);
        if(Iid1)
            imgClose (Iid1, TRUE);
        Iid1 = 0;
        Sid1 = 0;
    }
    m_prevOpt.active_source0 = false;
    m_prevOpt.active_source1 = false;
    m_bRecording = false;

    qDebug() << "dispose buffer" << et.elapsed();
}

int32 CVICALLBACK DoneCallback2(TaskHandle taskHandle, int32 status, void *callbackData)
{
    int32   error = 0;
    char    errBuff[2048] = { '\0' };

#if DAQ_INSTALLED == 1
    // Check to see if an error stopped the task.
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
        //        if (gSlaveChtaskHandle2) {
        //            DAQmxStopTask(gSlaveChtaskHandle2);
        //            DAQmxClearTask(gSlaveChtaskHandle2);
        //            gSlaveChtaskHandle = 0;
        //        }
        printf("DAQmx Error: %s\n", errBuff);
    }
#endif

    return 0;
}


static int32 GetTerminalNameWithDevPrefix(TaskHandle taskHandle, const char terminalName[], char triggerName[])
{
    int32	error = 0;
    char	device[256];
    int32	productCategory;
    uInt32	numDevices, i = 1;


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

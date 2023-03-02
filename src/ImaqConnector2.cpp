#include "ImaqConnector2.h"
#include "math.h"
#include <QDebug>
#include <QMessageBox>
#include "NIDAQmx.h"
#include "niimaq.h"
#include "Global.h"
#include <QThread>
#include <DataProcessor.h>

// error checking macro
#define errChk(fCall) if (error = (fCall), error < 0) {goto Error;} else

// number of buffers used in the ring
#define NUM_RING_BUFFERS 200
#define PI	3.1415926535

#define DAQmxErrChk(functionCall) if( DAQmxFailed(error=(functionCall)) ) goto Error; else

static int A_line = 512;
static int B_line = 512;
static int A_line_total, B_line_total;

//static int A_line_freq = 75500; //46780; //31495; //16846; //46780; // max: 31565; 8717
static double Max_VX = 4.8;
static double Min_VX = -4.8;
static double Max_VY = 4.8;
static double Min_VY = -4.8;

// Daq globals
static TaskHandle gMasterAOtaskHandle = 0, gSlaveChtaskHandle = 0, gSlaveChtaskHandle2 = 0;
// Imaq globals
static SESSION_ID   Sid = 0;
static BUFLIST_ID   Bid = 0;
static INTERFACE_ID Iid = 0;
static Int16        *ImaqBuffers[NUM_RING_BUFFERS];   // acquisiton buffer
static Int32        AcqWinWidth = 1024;
static Int32        AcqWinHeight = A_line;
static uInt32		BufNum;
static unsigned int plotFlag;
static float64* data = NULL;

static float64 initialDelay = 1;
static float64 highTime = 0.0002;
static float64 lowTime = 0.3-highTime;

static int32 GetTerminalNameWithDevPrefix(TaskHandle taskHandle, const char terminalName[], char triggerName[]);
int32 CVICALLBACK DoneCallback3(TaskHandle taskHandle, int32 status, void *callbackData);


ImaqConnector2::ImaqConnector2(QObject *parent) :
    DataSource("Imaq 2", parent),
    m_nInterfaceId(0),
    m_nSessionId(0),
    m_nErrorCode(0),
    m_buffer(NULL)
{
    m_nALineExtra = 100;
    m_nBLineExtra = 100;
}

void ImaqConnector2::ReleaseDataBuffers()
{
    DataSource::ReleaseDataBuffers();

    if (data)
       delete[] data;
    data =  NULL;
}

QString ImaqConnector2::GetErrorMessage()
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
bool ImaqConnector2::IsActive()
{
    return false;
}

bool ImaqConnector2::SetScanInfo(const QVariantMap &info)
{
    DataSource::SetScanInfo(info);

    int A_line_extra = m_nALineExtra, B_line_extra = m_nBLineExtra;
    A_line_total = m_nXSize + A_line_extra;
    A_line = m_nXSize;
    B_line = 1;
    B_line_total = 1;
    int nObjective = info["Objective"].toInt();
    QVariantMap map = Global::mObjectives[nObjective].toMap();
    double fov_x = info["FovX"].toDouble();
    double fov_y = info["FovY"].toDouble();
    double scale_x = map["volt_x"].toDouble();
    double scale_y = map["volt_y"].toDouble();
    double volt_x = fov_x*1000/scale_x/2;
    double volt_y = fov_y*1000/scale_y/2;
   // double volt_x = 1;
    //double volt_y = 1;
    double offset_x = info["OffsetX"].toDouble()*1000/scale_x/2;
    double offset_y = info["OffsetY"].toDouble()*1000/scale_y/2;

//    qDebug() << map;

    if (volt_x > 9.99 || volt_y > 9.99)
    {
        emit Error("Voltage will be over 9.99 because FOV was set too big.");
        return false;
    }

    int nScanMode = Global::ptr()->GetScanMode();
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
//            A_line_total = A_line + A_line_extra*2;
//        }
        break;
    }
    if (Max_VX > 9.9 || Max_VY > 9.9 || Min_VX < -9.9 || Min_VY < -9.9)
    {
        emit Error("Voltage will be over 9.99 because offset was set too large.");
        return false;
    }
    qDebug() << Max_VX << Max_VY << "BScanRepeats" << m_nBScanRepeats;
    return true;
}

void ImaqConnector2::ReallocateBuffers()
{
    DataSource::ReallocateBuffers();

    int nAScanRepeatTotal = 1;
    if (m_nAScanRepeats > 1)
        nAScanRepeatTotal = m_nAScanRepeats + m_nALineExtra;

    data = new float64[A_line_total*B_line_total*m_nBScanRepeats*nAScanRepeatTotal*2];

    qDebug() << A_line_total << B_line_total;

}

void ImaqConnector2::DoStartUp()
{   
    ReallocateBuffers();    // safer to call it here

    int 	        i, error;
    char intfName[] = "img0";
    unsigned int    bufCmd, bytesPerPixel;
    unsigned int	bitsPerPixel;
    char    errBuff[1024] = { '\0' };
    char    startTrigger[1024], trigName[1024];
    int32   numMasterWritten;
    int nAO = 2;
    int j = 0;
    int A_line_actual, nx, ny, nxa;
    int A_line_extra = m_nALineExtra, B_line_extra = m_nBLineExtra;

    if (m_nBScanRepeats > 1)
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
	
	/********* old angiogram code - added by Baoqiang 10/19/2016 **********/
    else if (m_nBScanRepeats == -1 )
    {
        int A_line_total_actual, A_line_extra_actual;
        A_line_actual = A_line/2;
        A_line_total_actual = A_line_total/2;
        A_line_extra_actual = A_line_extra;
        for (; j<A_line_total*B_line_total; j++)
        {
            nx=j%A_line_total;
            ny=j/A_line_total;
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

	/********* DLS **********/
    else if (m_nAScanRepeats > 1)
    {
        int AScanRepeats_total = A_line_extra + m_nAScanRepeats;

        for (; j<A_line*B_line; j++)
        {
            nx=j%A_line;
            ny=j/B_line;

            for (int aa = 0; aa < AScanRepeats_total; aa++)
            {
                // qDebug() << "nx: " << aa;
                // aa = aa + 1;
                // X galvo
                if ((Min_VX == 0) && (Max_VX == 0))
                    data[2*j*AScanRepeats_total + nAO*aa] = 0;
                else{
                    if (nx < (A_line-1)){
                        data[2*j*AScanRepeats_total + nAO*aa] = Min_VX+(double)nx/((double)A_line-1.0)*(Max_VX-Min_VX);
                    }
                    else{
                        if (aa <= (m_nAScanRepeats-1)){
                            data[2*j*AScanRepeats_total + nAO*aa] = Min_VX+(double)nx/((double)A_line-1.0)*(Max_VX-Min_VX);
                        }
                        else{
                            //qDebug() << "return: " << (Max_VX+Min_VX)/2+cos(((double)(aa + 1)-(double)m_nAScanRepeats)/((double)A_line_extra)*PI)*((Max_VX-Min_VX)/2);
                            data[2*j*AScanRepeats_total + nAO*aa] = (Max_VX+Min_VX)/2+cos(((double)(aa + 1)-(double)m_nAScanRepeats)/((double)A_line_extra)*PI)*((Max_VX-Min_VX)/2);
                        }
                    }
                }

                //qDebug() << "datax: " << data[2*j*AScanRepeats_total + nAO*aa];
                //qDebug() << data[2*j*AScanRepeats_total + nAO*aa];
                //qDebug() << "index: " << 2*j*AScanRepeats_total + nAO*aa;
                //qDebug() << "j: " << j;
                //qDebug() << "aa: " << aa;
                //qDebug() << "AScanRepeats_total: " << AScanRepeats_total;
                //qDebug() << "nAO: " << nAO;


                // Y galvo
                if ((Min_VY == 0) && (Max_VY == 0))
                    data[2*j*AScanRepeats_total + nAO*aa + 1] = 0;
                else{
                    data[2*j*AScanRepeats_total + nAO*aa + 1] = Min_VY+(double)ny/((double)B_line-1.0)*(Max_VY-Min_VY);
                    // qDebug() << "datay: " << Min_VY+(double)ny/((double)B_line-1.0)*(Max_VY-Min_VY);
                }
            }
        }
        //qDebug() << "data: " << *data;
    }
	
	/*********** regular 3D ***********/
    else
    {
        for (; j<A_line_total*B_line_total; j++)
        {
            nx=j%A_line_total;
            ny=j/A_line_total;

            if ((Min_VX == 0) && (Max_VX == 0))
                data[nAO*j] = 0;
            else{
                if (nx < A_line)
                    data[nAO*j] = Min_VX+(double)nx/((double)A_line-1.0)*(Max_VX-Min_VX);
                else
                    data[nAO*j] = (Max_VX+Min_VX)/2+cos(((double)nx-(double)A_line)/((double)A_line_extra-1.0)*PI)*((Max_VX-Min_VX)/2);
            }

            if ((Min_VY == 0) && (Max_VY == 0))
                data[nAO*j+1] = 0;
            else{
                if (ny < B_line)
                    data[nAO*j+1] = Min_VY+(double)ny/((double)B_line-1.0)*(Max_VY-Min_VY);
                else
                    data[nAO*j+1] = (Max_VY+Min_VY)/2+cos(((double)ny-(double)B_line)/((double)B_line_extra-1.0)*PI)*((Max_VY-Min_VY)/2);
            }
        }
    }

    /*********************************************/
    // DAQmx Configure Tasks Code
    /*********************************************/
    DAQmxErrChk(DAQmxCreateTask("Master output task", &gMasterAOtaskHandle));
    DAQmxErrChk(DAQmxCreateAOVoltageChan(gMasterAOtaskHandle, "Dev1/ao0", "", -9.9, 9.9, DAQmx_Val_Volts, 0));
    DAQmxErrChk(DAQmxCreateAOVoltageChan(gMasterAOtaskHandle, "Dev1/ao1", "", -9.9, 9.9, DAQmx_Val_Volts, 0));
    DAQmxErrChk(DAQmxCreateTask("Slave channel task", &gSlaveChtaskHandle));

	//     DAQmxErrChk(DAQmxCreateCOPulseChanTime (gSlaveChtaskHandle, "Dev1/ctr0", "", DAQmx_Val_Seconds, DAQmx_Val_Low, 0, 0.00002, 0.00002));
	//    // int32 DAQmxCreateCOPulseChanFreq (TaskHandle taskHandle, const char counter[], const char nameToAssignToChannel[], int32 units, int32 idleState, float64 initialDelay, float64 freq, float64 dutyCycle);
    DAQmxErrChk(DAQmxCfgSampClkTiming(gMasterAOtaskHandle, "", m_nALineFrequency, DAQmx_Val_Rising, DAQmx_Val_ContSamps, NULL));
    DAQmxErrChk(DAQmxCreateCOPulseChanFreq(gSlaveChtaskHandle, "Dev1/ctr0", "", DAQmx_Val_Hz, DAQmx_Val_Low, 0.0, m_nALineFrequency, 0.50));
    DAQmxErrChk(DAQmxCfgImplicitTiming(gSlaveChtaskHandle, DAQmx_Val_ContSamps, NULL));
	//    DAQmxErrChk(DAQmxCfgImplicitTiming(gSlaveChtaskHandle, DAQmx_Val_FiniteSamps, 6));

	//    DAQmxErrChk(DAQmxCreateTask("Slave channel task2", &gSlaveChtaskHandle2));
	//    DAQmxErrChk(DAQmxCreateCOPulseChanTime (gSlaveChtaskHandle2, "Dev1/ctr1", "", DAQmx_Val_Seconds	, DAQmx_Val_Low, initialDelay, lowTime, highTime));
	//    DAQmxErrChk(DAQmxCfgImplicitTiming(gSlaveChtaskHandle2, DAQmx_Val_ContSamps, NULL));

    /*********************************************/
    // DAQmx Configure Start Trigger Code
    /*********************************************/
    DAQmxErrChk(GetTerminalNameWithDevPrefix(gMasterAOtaskHandle, "ao/StartTrigger", startTrigger));
    DAQmxErrChk(DAQmxCfgDigEdgeStartTrig(gSlaveChtaskHandle, startTrigger, DAQmx_Val_Rising));
    DAQmxErrChk(DAQmxExportSignal (gSlaveChtaskHandle, DAQmx_Val_CounterOutputEvent, "RTSI0"));



    /*********************************************/
    // DAQmx Write Code
    /*********************************************/
    int nTotalPoints = A_line_total*B_line_total*m_nBScanRepeats;
	
    if (m_nAScanRepeats > 1)
        nTotalPoints = A_line*B_line*(m_nAScanRepeats+m_nALineExtra);
	
    qDebug() << "here";
    qDebug() << "nTot: " << nTotalPoints;
    qDebug() << "data butter: " << A_line_total*B_line_total*m_nBScanRepeats*(m_nAScanRepeats+m_nALineExtra)*2;
    qDebug() << "data: " << A_line*B_line*m_nBScanRepeats*(m_nAScanRepeats+m_nALineExtra)*2;

    DAQmxErrChk(DAQmxCfgOutputBuffer (gMasterAOtaskHandle, nTotalPoints));
    DAQmxErrChk(DAQmxWriteAnalogF64(gMasterAOtaskHandle, nTotalPoints, 0, 10.0, DAQmx_Val_GroupByScanNumber, data, &numMasterWritten, 0));
    DAQmxErrChk(DAQmxRegisterDoneEvent(gMasterAOtaskHandle, 0, DoneCallback3, NULL));
    DAQmxErrChk(DAQmxRegisterDoneEvent(gSlaveChtaskHandle, 0, DoneCallback3, NULL));
//    DAQmxErrChk(DAQmxRegisterDoneEvent(gSlaveChtaskHandle2, 0, DoneCallback3, NULL));


    errChk(imgInterfaceOpen (intfName, &Iid));
    errChk(imgSessionOpen (Iid, &Sid));

    // Let's check that the Acquisition window is not smaller than the Canvas
//    errChk(imgGetAttribute (Sid, IMG_ATTR_ROI_WIDTH, &AcqWinWidth));
//    errChk(imgGetAttribute (Sid, IMG_ATTR_ROI_HEIGHT, &AcqWinHeight));

    AcqWinWidth = this->m_nZSize;
    AcqWinHeight = A_line_total;
    if (m_nAScanRepeats > 1)
        AcqWinHeight = m_nAScanRepeats + m_nALineExtra;

    // Set the ROI to the size of the Canvas so that it will fit nicely
    errChk(imgSetAttribute2 (Sid, IMG_ATTR_ROI_WIDTH, AcqWinWidth));
    errChk(imgSetAttribute2 (Sid, IMG_ATTR_ROI_HEIGHT, AcqWinHeight));
    errChk(imgSetAttribute2 (Sid, IMG_ATTR_ROWPIXELS, AcqWinWidth));

    // get the pixel depth of the camera.
    errChk(imgGetAttribute (Sid, IMG_ATTR_BITSPERPIXEL, &bitsPerPixel));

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

    // create a buffer list with one element
    errChk(imgCreateBufList(NUM_RING_BUFFERS, &Bid));

	
    // compute the size of the required buffer
    errChk(imgGetAttribute (Sid, IMG_ATTR_BYTESPERPIXEL, &bytesPerPixel));
    m_bufAddrSize = AcqWinWidth * AcqWinHeight * bytesPerPixel;
//    qDebug() << "bytes/pixel " << bytesPerPixel;

    // do initialization (this can be done in Start() as well)
//    if (!m_buffer)
//        m_buffer = new Int16[m_nZSize*A_line];

    /* the following configuration assigns the following to buffer list
               element i:

                    1) buffer pointer that will contain image
                    2) size of the buffer for buffer element i
                    3) command to loop when this element is reached

             */
    for (i = 0; i < NUM_RING_BUFFERS; i++)
    {
        errChk(imgCreateBuffer(Sid, FALSE, m_bufAddrSize, (void **)&ImaqBuffers[i]));
        errChk(imgSetBufferElement2(Bid, i, IMG_BUFF_ADDRESS, ImaqBuffers[i]));
        errChk(imgSetBufferElement2(Bid, i, IMG_BUFF_SIZE, m_bufAddrSize));
        bufCmd = (i == (NUM_RING_BUFFERS - 1)) ? IMG_CMD_LOOP : IMG_CMD_NEXT;
        errChk(imgSetBufferElement2(Bid, i, IMG_BUFF_COMMAND, bufCmd));
    }

    // lock down the buffers contained in the buffer list
    errChk(imgMemLock(Bid));
    //errChk(imgSessionTriggerDrive2(Sid, IMG_SIGNAL_RTSI, 0, IMG_TRIG_POLAR_ACTIVEH, IMG_TRIG_DRIVE_FRAME_START));

    errChk(imgSessionTriggerConfigure2(Sid, IMG_SIGNAL_RTSI, 0, IMG_TRIG_POLAR_ACTIVEH, 1000, IMG_TRIG_ACTION_CAPTURE));
    //errChk(imgSessionLineTrigSource2(Sid, IMG_SIGNAL_EXTERNAL, 0, IMG_TRIG_POLAR_ACTIVEH, 0));

    // configure the session to use this buffer list
    errChk(imgSessionConfigure(Sid, Bid));


    // do not call Run() directly because it is a long process
    // use signal to trigger it to make sure it will run in its own thread

Error:
    if (error != 0)
    {
        QString msg = "Error occured while starting up. ";

        // unlock the buffers in the buffer list
        if (Bid != 0)
            imgMemUnlock(Bid);

        // dispose of the buffers
        for (i = 0; i < NUM_RING_BUFFERS; i++)
            if (ImaqBuffers[i] != NULL)
                imgDisposeBuffer(ImaqBuffers[i]);

        // close this buffer list
        if (Bid != 0)
            imgDisposeBufList(Bid, FALSE);

        // Close the interface and the session
        if(Sid)
            imgClose (Sid, TRUE);
        if(Iid)
            imgClose (Iid, TRUE);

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
//           }
        }
        m_bToStop = true;
        emit Error(msg);
    }
}

void ImaqConnector2::DoRun()
{
    static qlonglong buffer_index = 0;
    if (m_bToStop)
        return;

    int 	        error;
    uInt32 currBufNum;
    Int16* bufAddr = NULL;
    char    errBuff[2048] = { '\0' };
    PULSE_ID* PlsID;

    // Set the Buffer index to zero
    BufNum = 0;
    // the thread stop when StopRing goes to TRUE or there is an error
    int counter = 0;
 //   short int* output_buffer = new short int[m_bufAddrSize*100];
//    qDebug() << m_bToStop;

    errChk(imgSessionAcquire(Sid, TRUE, NULL));
    /*********************************************/
    // DAQmx Start Code
    /*********************************************/
    DAQmxErrChk(DAQmxStartTask(gSlaveChtaskHandle));
    DAQmxErrChk(DAQmxStartTask(gMasterAOtaskHandle)); /* trigger task must be started last */
//    DAQmxErrChk(DAQmxStartTask(gSlaveChtaskHandle2));

//    errChk(imgSessionAcquire(Sid, TRUE, NULL));

    //errChk(imgPulseCreate2(PULSE_TIMEBASE_100KHZ, 0, 10, IMG_SIGNAL_STATUS, IMG_FRAME_START, IMG_TRIG_POLAR_ACTIVEH, IMG_SIGNAL_RTSI, 0, IMG_PULSE_POLAR_ACTIVEH, PULSE_MODE_SINGLE, PlsID));
    int x_line = (m_nAScanRepeats > 1 ? m_nAScanRepeats : A_line);
    int nDataSizeInBytes = m_nZSize*x_line*sizeof(Int16);
    int nDataExtraInBytes = m_nZSize*m_nALineExtra*sizeof(Int16);
    int nDataSize = m_nZSize*x_line;
    while(!m_bToStop)
    {
        //t2 = GetTickCount();

        // Hold the buffer whose index is BufNum. This is a cumulative buffer
        // index, if the buffer has not been acquired yet this function will block
        // until it is available. If the buffer has been overwritten this function
        // will return the last available buffer. Once the buffer is hold the buffer
        // won't be overwritten until it is released with imgSessionReleaseBuffer.
        errChk(imgSessionExamineBuffer2 (Sid, BufNum, &currBufNum, (void **)&bufAddr));
        m_buffer = m_bufferList[(buffer_index++)%NUM_SECONDARY_BUFFERS];
//        if (m_nBScanRepeats > 1)
//        {
//            memcpy(m_buffer, bufAddr, nDataSizeInBytes/2);
//            memcpy(((char*)m_buffer)+nDataSizeInBytes/2, ((char*)bufAddr)+nDataSizeInBytes/2+nDataExtraInBytes, nDataSizeInBytes/2);
//        }
//        else
        {
            memcpy(m_buffer, bufAddr, nDataSizeInBytes);
        }

//        if (counter < 3)
//        {
//            QFile file("e://rawdata4_ref.dat");
//            file.open(QIODevice::Append);
//            file.write((const char*)m_buffer, m_bufAddrSize);
//            file.close();
//        }

        // Display it using imgPlot
        // Note that if you are using a board or camera with a bitdepth greater
        // that 8 bits, you need to set the flag parameter of imgPlot to match
        // the bit depth of the camera. See the "snap imgPlot" sample.
        //errChk(imgPlot2 ((HWND)ui->widgetDisplay->winId(), bufAddr, 0, 0, AcqWinWidth,
        //        AcqWinHeight, CanvasLeft, CanvasTop, plotFlag));


        // reinsert the buffer back in the ring
        errChk(imgSessionReleaseBuffer (Sid));

        emit DataAvailable((short int*)m_buffer, nDataSize, counter);
   //     qDebug() << counter;
        counter++;
        // Now get next buffer
 //       qDebug() << "BufNum:" << BufNum <<  "  currBufNum:" << currBufNum;
        if (BufNum != currBufNum)
        {
        //    emit Error(QString("Missing frame: %1 %2").arg(BufNum).arg(currBufNum));
        //    BufNum = currBufNum;
        }
        BufNum ++;

        QThread::msleep(m_bFullSpeedMode?1:1);
    }

    /*
    // save
    QFile file(filename);
    if (file.open(QIODevice::WriteOnly))
    {
        file.write(output_buffer, m_bufAddrSize*100);
        file.close();
    }
    delete[] output_buffer;
    */

Error:
    if (error != 0)
    {
        QString msg;
        if (!m_bToStop)
            msg = "Error occured while collecting data. ";

        // stop the acquisition
        imgSessionAbort(Sid, NULL);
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
        emit Error(msg);
    }
}

void ImaqConnector2::DoStop()
{
//    qDebug() << "DoStop()";
    int i;

//    DAQmxWaitUntilTaskDone(gMasterAOtaskHandle);

    // stop the acquisition
    imgSessionAbort(Sid, NULL);

    // unlock the buffers in the buffer list
    imgMemUnlock(Bid);

    // dispose of the buffers
    for (i = 0; i < NUM_RING_BUFFERS; i++)
        if (ImaqBuffers[i] != NULL)
            imgDisposeBuffer(ImaqBuffers[i]);

    // close this buffer list
    imgDisposeBufList(Bid, FALSE);

    // Close the interface and the session
    imgClose (Sid, TRUE);
    imgClose (Iid, TRUE);
    DAQmxStopTask(gSlaveChtaskHandle);
    DAQmxClearTask(gSlaveChtaskHandle);
    gSlaveChtaskHandle = 0;
    DAQmxStopTask(gMasterAOtaskHandle);
    DAQmxClearTask(gMasterAOtaskHandle);
    gMasterAOtaskHandle = 0;
//    DAQmxClearTask(gSlaveChtaskHandle2);
//    gSlaveChtaskHandle2 = 0;
//    qDebug() << "Done DoStop()";
}

int32 CVICALLBACK DoneCallback3(TaskHandle taskHandle, int32 status, void *callbackData)
{
    int32   error = 0;
    char    errBuff[2048] = { '\0' };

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

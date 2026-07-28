#include "ImageProcessor2.h"
#include <QCoreApplication>

//-------------------------------------------------------------------
// Constructor & Destructor
//-------------------------------------------------------------------
ImageProcessor2::ImageProcessor2(U32 sys_id, U32 board_id)
    : systemId(sys_id)
    , boardId(board_id)
    , boardHandle(0)
{
    qDebug() << "[Constructor] ImageProcessor2 created.";
    qDebug() << "[Constructor] System Id:" << sys_id;
    qDebug() << "[Constructor] Board Id:" << board_id;
    boardHandle = AlazarGetBoardBySystemID(systemId, boardId);
    if (boardHandle == NULL)
    {
        printf("Error: Unable to open board system Id %u board Id %u\n", systemId, boardId);
    }
}

ImageProcessor2::~ImageProcessor2() {
    qDebug() << "[Destructor] ImageProcessor2 destroyed. Initiating cleanup.";
    cleanup();
}

//-------------------------------------------------------------------
// initializeAcquisition()
// Here we update the configuration to retrieve parameters using the documented API.
//-------------------------------------------------------------------
bool ImageProcessor2::initializeAcquisition(int acqWidth, int acqHeight) {

    //acq1->SetParameter(CORACQ_PRM_SCALE_HORZ, acqWidth);
    //acq1->SetParameter(CORACQ_PRM_SCALE_VERT, acqHeight);

    RETURN_CODE retCode;


    // TODO: Specify the sample rate (see sample rate id below)
    double samplesPerSec = 4000000000.0;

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

    retCode = AlazarSetCaptureClock(boardHandle,
                                    INTERNAL_CLOCK,
                                    SAMPLE_RATE_4000MSPS,
                                    CLOCK_EDGE_RISING,
                                    0);
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarSetCaptureClock failed -- %s\n", AlazarErrorToText(retCode));
        return false;
    }


    // TODO: Select channel A input parameters as required

    retCode = AlazarInputControlEx(boardHandle,
                                   CHANNEL_A,
                                   DC_COUPLING,
                                   INPUT_RANGE_PM_400_MV,
                                   IMPEDANCE_50_OHM);
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarInputControlEx failed -- %s\n", AlazarErrorToText(retCode));
        return false;
    }

    // TODO: Select channel B input parameters as required

    retCode = AlazarInputControlEx(boardHandle,
                                   CHANNEL_B,
                                   DC_COUPLING,
                                   INPUT_RANGE_PM_400_MV,
                                   IMPEDANCE_50_OHM);
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarInputControlEx failed -- %s\n", AlazarErrorToText(retCode));
        return false;
    }

    // TODO: Select trigger inputs and levels as required.
    //
    // NOTE: CS (Continuous Streaming) mode does not wait for a trigger event before acquiring
    // a record, therefore trigger-related parameters have no effect.

    retCode = AlazarSetTriggerOperation(boardHandle,
                                        TRIG_ENGINE_OP_J,
                                        TRIG_ENGINE_J,
                                        TRIG_CHAN_A,
                                        TRIGGER_SLOPE_POSITIVE,
                                        150,
                                        TRIG_ENGINE_K,
                                        TRIG_DISABLE,
                                        TRIGGER_SLOPE_POSITIVE,
                                        128);
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarSetTriggerOperation failed -- %s\n", AlazarErrorToText(retCode));
        return FALSE;
    }

    // TODO: Select external trigger parameters as required. AlazarSetExternalTrigger has no effect
    // unless AlazarSetTriggerOperation is configured with TRIG_EXTERNAL as Source.

    retCode = AlazarSetExternalTrigger(boardHandle,
                                       DC_COUPLING,
                                       ETR_TTL);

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
        printf("Error: AlazarSetTriggerDelay failed -- %s\n", AlazarErrorToText(retCode));
        return false;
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
        printf("Error: AlazarSetTriggerTimeOut failed -- %s\n", AlazarErrorToText(retCode));
        return false;
    }

    // TODO: Configure AUX I/O connector as required. This sample program configures the AUX I/O to
    // be a trigger output. AUX I/O can also be configured as a frame trigger
    // (AUX_IN_TRIGGER_ENABLE) for imaging applications. Refer to ATS-SDK manual
    // (https://docs.alazartech.com/ats-sdk-user-guide/latest/reference/AlazarConfigureAuxIO.html)

    retCode = AlazarConfigureAuxIO(boardHandle, AUX_OUT_TRIGGER, 0);
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarConfigureAuxIO failed -- %s\n", AlazarErrorToText(retCode));
        return false;
    }

    // TODO: Select the total acquisition length in seconds
    double acquisitionLength_sec = 1.;

    // TODO: Select the number of samples in each DMA buffer
    samplesPerBuffer = 1024000;

    // TODO: Select which channels to capture (A, B, or both). Channels to capture should be
    // combined using a bitwise OR.
    channelMask = CHANNEL_A;

    // TODO: Select if you wish to save the sample data to a file. Saving data will increase the
    // buffer consumption time based on the system writing to disk speed and might cause a buffer
    // overflow.

    // Calculate the number of enabled channels from the channel mask
    int channelCount = 0;
    int channelsPerBoard = 2;
    for (int channel = 0; channel < channelsPerBoard; channel++)
    {
        U32 channelId = 1U << channel;
        if (channelMask & channelId)
            channelCount++;
    }

    // Get the sample size in bits, and the on-board memory size in samples per channel
    U8 bitsPerSample;
    U32 maxSamplesPerChannel;
    retCode = AlazarGetChannelInfo(boardHandle, &maxSamplesPerChannel, &bitsPerSample);
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarGetChannelInfo failed -- %s\n", AlazarErrorToText(retCode));
        return false;
    }

    // Calculate the size of each DMA buffer in bytes
    float bytesPerSample = (float)((bitsPerSample + 7) / 8);
    bytesPerBuffer = (U32)(bytesPerSample * samplesPerBuffer * channelCount + 0.5);

    // Calculate the number of buffers in the acquisition
    INT64 samplesPerAcquisition = (INT64)(samplesPerSec * acquisitionLength_sec + 0.5);
    buffersPerAcquisition =
        (U32)((samplesPerAcquisition + samplesPerBuffer - 1) / samplesPerBuffer);

    for (U32 bufferIndex = 0; bufferIndex < BUFFER_COUNT; bufferIndex++)
    {
        IoBufferArray[bufferIndex] = CreateIoBuffer(bytesPerBuffer);
        if (IoBufferArray[bufferIndex] == NULL)
        {
            printf("Error: Alloc %u bytes failed\n", bytesPerBuffer);
        }
    }

    return true;
}

//-------------------------------------------------------------------
// startAcquisition()
// Starts image acquisition and polls until the image is captured.
//-------------------------------------------------------------------
bool ImageProcessor2::startAcquisition() {
    RETURN_CODE retCode;
    if (true)
    {
        U32 admaFlags = ADMA_EXTERNAL_STARTCAPTURE | ADMA_CONTINUOUS_MODE | ADMA_FIFO_ONLY_STREAMING;
        if (channelCount > 1)
            admaFlags |= ADMA_INTERLEAVE_SAMPLES; // Interleave samples for highest transfer rate
        retCode = AlazarBeforeAsyncRead(boardHandle, channelMask,
                                        0, // Must be 0
                                        samplesPerBuffer,
                                        1,          // Must be 1
                                        0x7FFFFFFF, // Ignored. Behave as if infinite
                                        admaFlags);
        if (retCode != ApiSuccess)
        {
            printf("Error: AlazarBeforeAsyncRead failed -- %s\n", AlazarErrorToText(retCode));
        }
    }

    // Add the buffers to a list of buffers available to be filled by the board
    BOOL success = true;
    for (U32 bufferIndex = 0; (bufferIndex < BUFFER_COUNT) && (success == TRUE); bufferIndex++)
    {
        IO_BUFFER *pIoBuffer = IoBufferArray[bufferIndex];
        if (!ResetIoBuffer(pIoBuffer))
        {
            success = FALSE;
        }
        else
        {
            retCode =
                AlazarAsyncRead(boardHandle,                    // HANDLE -- board handle
                                pIoBuffer->pBuffer,             // void* -- buffer
                                pIoBuffer->uBufferLength_bytes, // U32 -- buffer length in bytes
                                &pIoBuffer->overlapped          // OVERLAPPED*
                                );
            if (retCode != ApiDmaPending)
            {
                printf("Error: AlazarAsyncRead %u failed -- %s\n", bufferIndex,
                       AlazarErrorToText(retCode));
                success = FALSE;
            }
        }
    }

    // Arm the board system to begin the acquisition

    if (success)
    {
        retCode = AlazarStartCapture(boardHandle);
        if (retCode != ApiSuccess)
        {
            printf("Error: AlazarStartCapture failed -- %s\n", AlazarErrorToText(retCode));
            success = FALSE;
        }
    }

    // Wait for each buffer to be filled, process the buffer, and re-post it to
    // the board.
    if (success)
    {
        printf("Capturing %d buffers ... press any key to abort\n", buffersPerAcquisition);

        U32 startTickCount = GetTickCount();
        U32 buffersCompleted = 0;
        INT64 bytesTransferred = 0;
        while (buffersCompleted < buffersPerAcquisition)
        {

            // TODO: Set a buffer timeout that is longer than the time
            //       required to capture all the records in one buffer.
            U32 timeout_ms = 5000;

            // Wait for the buffer at the head of the list of available buffers
            // to be filled by the board.
            U32 bufferIndex = buffersCompleted % BUFFER_COUNT;
            IO_BUFFER *pIoBuffer = IoBufferArray[bufferIndex];
            U32 result = WaitForSingleObject(pIoBuffer->hEvent, timeout_ms);
            if (result == WAIT_OBJECT_0)
            {
                // The wait succeeded
                U32 bytesTransferred;
                success = GetOverlappedResult(boardHandle, &pIoBuffer->overlapped,
                                              &bytesTransferred, FALSE);
                if (!success)
                {
                    // The transfer completed with an error
                    U32 error = GetLastError();
                    if (error != ERROR_OPERATION_ABORTED)
                        printf("Error: The transfer failed with error %lu\n", error);
                }
            }
            else
            {
                // The wait failed
                success = FALSE;

                switch (result)
                {
                case WAIT_TIMEOUT:
                    printf("Error: Wait timeout after %lu ms\n", timeout_ms);
                    break;

                case WAIT_ABANDONED:
                    printf("Error: Wait abandoned\n");
                    break;

                default:
                    printf("Error: Wait failed with error %lu -- %s\n", GetLastError());
                    break;
                }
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
                if (saveData)
                {
                    // Write record to file
                    size_t bytesWritten =
                        fwrite(pIoBuffer->pBuffer, sizeof(BYTE), bytesPerBuffer, fpData);
                    if (bytesWritten != bytesPerBuffer)
                    {
                        printf("Error: Write buffer %u failed -- %u\n", buffersCompleted,
                               GetLastError());
                        success = FALSE;
                    }
                }
            }

            // Add the buffer to the end of the list of available buffers.
            if (success)
            {
                if (!ResetIoBuffer(pIoBuffer))
                {
                    success = FALSE;
                }
                else
                {
                    retCode =
                        AlazarAsyncRead(boardHandle, pIoBuffer->pBuffer,
                                        pIoBuffer->uBufferLength_bytes, &pIoBuffer->overlapped);
                    if (retCode != ApiDmaPending)
                    {
                        printf("Error: AlazarAsyncRead failed -- %s\n",
                               AlazarErrorToText(retCode));
                        success = FALSE;
                    }
                }
            }

            // If the acquisition failed, exit the acquisition loop
            if (!success)
                break;

            // Display progress
            printf("Completed %u buffers\r", buffersCompleted);
        }

        // Display results
        double transferTime_sec = (GetTickCount() - startTickCount) / 1000.;
        printf("Capture completed in %.2lf sec\n", transferTime_sec);

        double buffersPerSec;
        double bytesPerSec;

        if (transferTime_sec > 0.)
        {
            buffersPerSec = buffersCompleted / transferTime_sec;
            bytesPerSec = bytesTransferred / transferTime_sec;
        }
        else
        {
            buffersPerSec = 0.;
            bytesPerSec = 0.;
        }

        printf("Captured %u buffers (%.4g buffers per sec)\n", buffersCompleted, buffersPerSec);
        printf("Transferred %I64d bytes (%.4g bytes per sec)\n", bytesTransferred, bytesPerSec);
    }
    return true;
}

//-------------------------------------------------------------------
// stopAcquisition()
// Stops image acquisition.
//-------------------------------------------------------------------
bool ImageProcessor2::stopAcquisition() {
    qDebug() << "[stopAcquisition] Stopping image acquisition...";
    // Abort the acquisition
    RETURN_CODE retCode = AlazarAbortAsyncRead(boardHandle);
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarAbortAsyncRead failed -- %s\n", AlazarErrorToText(retCode));
        return false;
    }
    return true;
}


//-------------------------------------------------------------------
// cleanup()
// Releases all Sapera resources.
//-------------------------------------------------------------------
bool ImageProcessor2::cleanup() {
    qDebug() << "[cleanup] Cleaning up Sapera resources...";
    // Free all memory allocated
    for (U32 bufferIndex = 0; bufferIndex < BUFFER_COUNT; bufferIndex++)
    {
        if (IoBufferArray[bufferIndex] != NULL)
            DestroyIoBuffer(IoBufferArray[bufferIndex]);
    }
    qDebug() << "[cleanup] All but acq resources cleaned up.";
    return true;
}

short* ImageProcessor2::getCurrentImageData()
{
    short* pData = nullptr;
    if (buffer1) {
        // Attempt to get the virtual address of the data in buffer1.
        if (!buffer1->GetAddress(0,(void**)&pData)) {
            qCritical() << "[ImageProcessor2] Failed to get address from SapBuffer";
            return nullptr;
        }
    } else {
        qCritical() << "[ImageProcessor2] buffer1 is not initialized";
    }
    return pData;
}

bool ImageProcessor2::releaseCurrentImageData()
{
    if (buffer1) {
        // Release the address mapping using the same index used in GetAddress.
        if (!buffer1->ReleaseAddress(0)) {
            qWarning() << "[ImageProcessor2] Failed to release address for SapBuffer";
        }
        return false;
    }
    return true;
}

bool ImageProcessor2::setExternalTrigger(bool enable)
{
    // Enable external trigger if requested
    int triggerEnableValue = enable ? 1 : 0;
    if (!acq1->SetParameter(CORACQ_PRM_EXT_TRIGGER_ENABLE, triggerEnableValue)) {
        qCritical() << "[ImageProcessor2] Error: Failed to set external trigger enable to" << triggerEnableValue;
        return false;
    }

    // If enabling, also set the trigger polarity.
    if (enable) {
        // Use the appropriate Sapera LT constant for active-high polarity.
        // (Replace CORACQ_VAL_EXT_TRIGGER_POLARITY_ACTIVEHIGH with your SDK’s correct constant.)
        if (!acq1->SetParameter(CORACQ_PRM_LINE_TRIGGER_POLARITY, CORACQ_PRM_LINE_TRIGGER_POLARITY )) {
            qCritical() << "[ImageProcessor2] Error: Failed to set external trigger polarity to active high.";
            return false;
        }
    }
    return true;
}

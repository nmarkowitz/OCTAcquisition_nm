/// @file DataStreamHandler.cpp
/// Implements bounded ownership rings that decouple temporary acquisition/processor buffers from
/// queued Qt consumers such as the display and `DataRecorder`.
// Declare the handler implemented here.
#include "DataStreamHandler.h"
// Provide developer diagnostics for allocation failures.
#include <QDebug>
// Select 1D/2D display behavior from the global scan mode.
#include "Global.h"
// Inspect the emitting source's full-speed setting through a safe Qt runtime cast.
#include "DataSource.h"

// Maximum number of copied raw frames retained before the oldest allocation is reused.
#define SOURCE_BUFFER_SIZE      2000
// Maximum number of copied processed frames retained before the oldest allocation is reused.
#define PROCESSED_BUFFER_SIZE   2000

/// Initializes empty frame rings and invalid frame-number sentinels.
/// @param parent Optional Qt owner of this handler.
DataStreamHandler::DataStreamHandler(QObject *parent) : QObject(parent),
    m_nSourceFrame(-1),
    m_nProcessedFrame(-1),
    m_nFrameTarget(0),
    m_nSizeZ(0),
    m_nDataLength(0),
    m_nProcessedDataLength(0),
    m_bAllProcessed(false),
    m_bStopped(false),
    m_bRawSavingMode(false),
    m_bDualSource(false),
    m_nMaxFrame(0)
{
    // Apply the same reset path used between scans so constructor and restart behavior agree.
    Reset();
}

/// Releases all heap arrays owned by both frame rings.
DataStreamHandler::~DataStreamHandler()
{
    ReleaseAllBuffers();
}

/// Clears previous frames and permits new source/processor callbacks.
void DataStreamHandler::Start()
{
    // Reset frame accounting and delete stale allocations before accepting a new scan.
    Reset();
    m_bStopped = false; // Allow `OnSourceDataAvailable()` and `OnFrameProcessed()` to proceed.
}

/// Rejects new callbacks and marks the source-frame position invalid.
void DataStreamHandler::Stop()
{
    m_bStopped = true; // Make subsequent queued callback deliveries harmless no-ops.
    m_nSourceFrame = -1; // Expose that no current source frame is valid after stop.
}

/// Restores initial frame counters and empties both owned rings.
void DataStreamHandler::Reset()
{
    m_nSourceFrame = -1; // Sentinel meaning no raw frame has been accepted.
    m_nProcessedFrame = -1; // Sentinel meaning no processed frame has been displayed.
    m_displayTimer.invalidate(); // The first frame of the next scan is displayed immediately.
    // Delete retained arrays so a new scan cannot see data from the previous scan.
    ReleaseAllBuffers();
}

/// Copies frame-boundary and channel-layout values from the current scan snapshot.
/// @param info Settings map produced by the acquisition UI/orchestration layer.
void DataStreamHandler::SetDataInfo(const QVariantMap& info)
{
    m_bDualSource = info["DualSource"].toBool(); // Controls processed 1D segment layout.
    // Retain a positive explicit limit; zero/negative values disable that optional filter.
    if (info.value("FrameTarget").toInt() > 0)
        m_nFrameTarget = info["FrameTarget"].toInt();
    else
        m_nFrameTarget = 0;

    m_nMaxFrame = info["SizeY"].toInt(); // Generic 3D boundary used to emit `MaxFrameReached()`.
}

/// Deletes every raw and processed array and leaves both rings empty.
void DataStreamHandler::ReleaseAllBuffers()
{
    // Reset() can run on the GUI thread (Start()) while the GUI may also be taking a display frame.
    QMutexLocker ml(&m_mutex);
    m_displayFrame = nullptr; // Its ring slot is deleted below.
    // Delete each raw frame allocation retained in arrival order.
    for (int i = 0; i < m_bufferSource.size(); i++)
        delete[] m_bufferSource[i];
    // Remove dangling pointer values after their allocations are deleted.
    m_bufferSource.clear();
    // Delete each processed floating-point frame allocation.
    for (int i = 0; i < m_bufferProcessed.size(); i++)
        delete[] m_bufferProcessed[i];
    // Restore an empty processed ring.
    m_bufferProcessed.clear();
}

/// Copies and dispatches one raw frame emitted by a `DataSource`.
/// @param ptr Non-owning source pointer valid only until its producer reuses the ring slot.
/// @param nsize Number of signed 16-bit samples available at `ptr`.
/// @param frame_number Zero-based frame sequence assigned by the source.
/// @param scanId Millisecond identifier tying the frame to its scan/recording session.
void DataStreamHandler::OnSourceDataAvailable(const qint16 *ptr, int nsize, int frame_number, qlonglong scanId)
{
//    qDebug() << frame_number << m_nMaxFrame << scanId << m_bStopped;

    // Protect raw-ring mutation and signals that expose ring-owned pointers.
    QMutexLocker ml(&m_mutex);
    // Ignore queued data that arrives after `Stop()` closed this handler session.
    if (m_bStopped)
        return;

    // Drop frames beyond an explicitly configured positive frame limit.
    if (m_nFrameTarget > 0 && frame_number > m_nFrameTarget)
        return;

    m_nSourceFrame = frame_number; // Publish the newest accepted raw frame number.
    bool bBufferAvailable = false; // Tracks whether this callback obtained a writable ring slot.
    // Grow the ring until it reaches its fixed retention capacity.
    if (m_bufferSource.size() < SOURCE_BUFFER_SIZE)
    {
        qint16* buffer = new qint16[nsize]; // New handler-owned copy of this raw frame.
        // Retain the legacy null check for builds where `new` may return null rather than throw.
        if (!buffer)
        {
            qDebug() << "can't allocate "; 
        }
        else
        {
            // Copy before the source can reuse or overwrite its own acquisition ring slot.
            memcpy(buffer, ptr, nsize*sizeof(qint16));
            // Append ownership in arrival order and mark this callback successfully buffered.
            m_bufferSource << buffer;
            bBufferAvailable = true;
            // Publish the stable handler-owned pointer to raw recorders/consumers.
            emit SourceDataBufferReady(buffer, nsize, frame_number, scanId);
        }
    }

    // Once full (or after allocation failure), recycle the oldest raw allocation in place.
    if (!bBufferAvailable)
    {
        qint16* oldest = m_bufferSource[0]; // Oldest owned allocation selected for reuse.
        // Remove it from the head before replacing its contents and appending it as newest.
        m_bufferSource.removeAt(0);
        // Overwrite the recycled allocation with the current source frame.
        memcpy(oldest, ptr, nsize*sizeof(qint16));
        m_bufferSource << oldest;
        emit SourceDataBufferReady(oldest, nsize, frame_number, scanId);
    }

    // Recover the emitting source to honor its request to bypass processing at full speed.
    DataSource* src = qobject_cast<DataSource*>(sender());
    // Process when the sender is unknown or when the source did not request full-speed bypass.
    if (!src || !src->IsFullSpeed())
    {
        emit ProcessingRequested(m_bufferSource.last(), nsize, frame_number, scanId);
    }

    // Notify generic 3D orchestration on the zero-based frame matching SizeY's final position.
    if (frame_number >= m_nMaxFrame-1)
        emit MaxFrameReached();
}

/// Copies one processed frame, publishes it to recording/display, and aligns optional 1D data.
/// @param ptr Non-owning processor output containing `nsize` floats.
/// @param nsize Number of floating-point samples at `ptr`.
/// @param frame_number Source frame sequence represented by this result.
/// @param scanId Scan identifier copied from the source frame.
/// @param second_angle True when this result represents the secondary acquisition angle.
void DataStreamHandler::OnFrameProcessed(const float* ptr, int nsize, int frame_number, qlonglong scanId, bool second_angle)
{
    // Ignore processor results queued after this handler was stopped.
    if (m_bStopped)
        return;
    m_nProcessedDataLength = nsize; // Byte-copy length source for `ReadNewestProcessedData()`.

    bool bBufferAvailable = false; // Tracks whether this result obtained a writable ring slot.
    // Grow the processed ring until it reaches the fixed retention capacity.
    if (m_bufferProcessed.size() < PROCESSED_BUFFER_SIZE)
    {
        float* buffer = new float[nsize]; // New handler-owned copy of this processed frame.
        // Retain the legacy allocation failure diagnostic.
        if (!buffer)
        {
            qDebug() << "can't allocate ";
        }
        else
        {
            // Copy before the processor reuses its own output buffer.
            memcpy(buffer, ptr, nsize*sizeof(float));
            QMutexLocker ml(&m_mutex); // Protect processed-ring append and pointer publication.
            // Append this allocation as the newest processed result.
            m_bufferProcessed << buffer;
            bBufferAvailable = true;
            // Publish the stable copied pointer to processed-data recorders.
            emit ProcessedDataReady(buffer, nsize, frame_number, scanId, second_angle);
        }
    }

    // Recycle the oldest processed allocation once the ring is full.
    if (!bBufferAvailable)
    {
//        qDebug() << "Buffer full" << m_nSourceFrame << frame_number;
        QMutexLocker ml(&m_mutex); // Protect removal, overwrite, append, and signal emission.
        float* oldest = m_bufferProcessed[0]; // Oldest owned allocation selected for reuse.
        m_bufferProcessed.removeAt(0);
        memcpy(oldest, ptr, nsize*sizeof(float));
        m_bufferProcessed << oldest;
        emit ProcessedDataReady(oldest, nsize, frame_number, scanId, second_angle);
    }

    // Display only monotonically newer frame numbers; secondary/out-of-order results do not regress UI.
    if (m_nProcessedFrame < frame_number)
    {
        m_nProcessedFrame = frame_number; // New highest processed frame displayed this run.

        // Refresh the live display at most ~30 times per second. Frames in between are not sent,
        // so the view keeps showing the last displayed B-scan and makes no draw call for them.
        // Recording is unaffected: ProcessedDataReady above still carries every frame.
        const qint64 displayIntervalMs = 1000 / 30;
        if (m_displayTimer.isValid() && m_displayTimer.elapsed() < displayIntervalMs)
            return;
        m_displayTimer.restart();

        // Record the newest ring allocation for the live display. Notify only when the GUI has
        // taken the previous frame; if it is still busy, it will draw this newer one instead.
        {
            QMutexLocker ml(&m_mutex);
            m_displayFrame = m_bufferProcessed.last();
            m_displayFrameSize = nsize;
            m_displayFrameNumber = frame_number;
        }
        if (m_displayPending.testAndSetOrdered(0, 1))
            emit DisplayFrameAvailable();

        // For 1D/2D modes, align the latest displayed processed segment with its original raw data.
        if (!m_bStopped && (Global::ptr()->GetScanMode() == Global::Mode1D || Global::ptr()->GetScanMode() == Global::Mode2D))
        {
            // Verify the raw ring still retains the frame distance represented by processing lag.
            if (m_bufferSource.size() > m_nSourceFrame-m_nProcessedFrame)
            {
                int dataLength = (m_nSizeZ/2)*(m_bDualSource?3:1); // Samples in one display A-line group.
                int nOffset = nsize/dataLength-1; // Final complete group within the processed frame.
                // Raw-ring index corresponding to the processed frame after accounting for lag.
                int nSourceIndex = m_bufferSource.size()-(m_nSourceFrame-m_nProcessedFrame)-1;
                // Emit only when lag arithmetic produced a valid retained raw-frame index.
                if (nSourceIndex >= 0)
                    emit OneDDataReady(m_bufferSource[nSourceIndex]+nOffset*dataLength,
                        m_bufferProcessed.last()+nOffset*dataLength, dataLength, frame_number);
            }
        }
    }
}

/*
 * Inactive legacy implementation retained for reference only. This entire block is excluded from
 * compilation; the active overload above uses bounded allocation/reuse and supports `second_angle`.
void DataStreamHandler::OnFrameProcessed(const float* ptr, int nsize, int frame_number, qlonglong scanId)
{
    QMutexLocker ml(&m_mutex);

    if (m_bStopped)
        return;
    m_nProcessedDataLength = nsize;
    float* buffer = NULL;
    if (frame_number <= m_nProcessedFrame)
    {
        int n = m_bufferProcessed.size()-(m_nProcessedFrame-frame_number)-1;
        if (m_bufferProcessed[n] == NULL)
            m_bufferProcessed[n] = new float[nsize];
        buffer = m_bufferProcessed[n];
        if (!buffer)
            qDebug() << "Cannot allocate buffer";
    }

    if (buffer == NULL)
    {
        for (int i = 0; i < frame_number-m_nProcessedFrame-1; i++)
            m_bufferProcessed << NULL;
        buffer = new float[nsize];
        if (buffer)
        {
            m_bufferProcessed << buffer;
            m_nProcessedFrame = frame_number;
        }
        else
            qDebug() << "Cannot allocate buffer";
    }
    if (buffer)
    {
        memcpy(buffer, ptr, nsize*sizeof(float));
    }

    while (m_bufferProcessed.size() > PROCESSED_BUFFER_SIZE)
    {
        delete[] m_bufferProcessed.at(0);
        m_bufferProcessed.removeAt(0);
    }

//    qDebug() << "frame: " << m_nSourceFrame << frame_number ;
    if (m_nProcessedFrame == frame_number)
    {
        emit DisplayDataReady(m_bufferProcessed.last(), nsize, frame_number);

        if (!m_bStopped && (Global::ptr()->GetScanMode() == Global::Mode1D || Global::ptr()->GetScanMode() == Global::Mode2D))
        {
            if (m_bufferSource.size() > m_nSourceFrame-m_nProcessedFrame)
            {
                int dataLength = (m_nSizeZ/2)*(m_bDualSource?3:1);
                int nOffset = nsize/dataLength-1;
                emit OneDDataReady(m_bufferSource[m_bufferSource.size()-1-(m_nSourceFrame-m_nProcessedFrame)]+nOffset*dataLength,
                    m_bufferProcessed.last()+nOffset*dataLength, dataLength, frame_number);
            }
        }
    }
    if (buffer)
    {
        emit ProcessedDataReady(buffer, nsize, frame_number, scanId);
    }
}
*/

bool DataStreamHandler::TakeDisplayFrame(QVector<float>& out, int* frame_number)
{
    QMutexLocker ml(&m_mutex);
    // Re-arm first: a frame recorded after this point sends a fresh notification.
    m_displayPending.storeRelease(0);
    if (!m_displayFrame)
        return false;
    out.resize(m_displayFrameSize);
    memcpy(out.data(), m_displayFrame, sizeof(float) * m_displayFrameSize);
    *frame_number = m_displayFrameNumber;
    m_displayFrame = nullptr; // Each frame is drawn once.
    return true;
}

/// Copies the newest processed frame into memory owned by the caller.
/// @param buffer_out Writable destination with room for `m_nProcessedDataLength` floats.
void DataStreamHandler::ReadNewestProcessedData(char *buffer_out)
{
    // Copy only when the processed ring contains a valid newest allocation.
    if (!m_bufferProcessed.isEmpty() && m_bufferProcessed.last())
    {
        // Treat the destination as raw bytes and copy the exact remembered float count.
        memcpy(buffer_out, (char*)m_bufferProcessed.last(), sizeof(float)*m_nProcessedDataLength);
    }
}

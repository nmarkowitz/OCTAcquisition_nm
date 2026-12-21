/// @file DataStreamHandler.h
/// Declares the frame-lifetime bridge between hardware sources, image processing, display,
/// and recording. It copies short-lived source data into owned rings before queued Qt receivers
/// can observe it, then retains processed floating-point frames in a second owned ring.
#ifndef DATASTREAMHANDLER_H
#define DATASTREAMHANDLER_H

// Provide QObject signals, slots, sender inspection, and thread affinity.
#include <QObject>
// Own ordered rings of raw and processed frame pointers.
#include <QList>
// Retained processing-thread member used by the wider processing architecture.
#include <QThread>
// Serialize ring mutations performed from acquisition and processing callbacks.
#include <QMutex>
// Lock-free counters shared with recorder threads for ring-overrun detection.
#include <QAtomicInt>

/// Copies source frames into bounded rings and dispatches processing/display work.
///
/// The handler decouples hardware-owned buffers from queued Qt consumers. `MaxFrameReached()`
/// is a generic 3D boundary; the external-TTL path deliberately lets the digitizer's
/// averaging-aware target control source completion instead.
class DataStreamHandler : public QObject
{
    Q_OBJECT
public:
    /// Initializes empty stopped-state rings and frame counters.
    /// @param parent Optional Qt owner of this handler.
    explicit DataStreamHandler(QObject *parent = 0);
    /// Deletes every raw and processed frame allocation still held by the rings.
    ~DataStreamHandler();

    /// Copies the newest processed frame into caller-owned storage when one is available.
    /// @param buffer_out Destination large enough for the configured processed frame.
    void ReadNewestProcessedData(char* buffer_out);

    /// Returns the frame number most recently accepted from the active source.
    int GetCurrentSourceFrame()
    {
        return m_nSourceFrame;
    }
    /// Selects which rings have a recorder consuming them, so recycling a slot that recorder has
    /// not written yet counts as an overrun. Clears the pending counts. Thread-safe.
    void SetRecordingConsumers(bool raw, bool processed);
    /// Returns the number of ring overruns since the last call and resets it. Thread-safe.
    int TakeOverrunCount()
    {
        return m_nOverruns.fetchAndStoreOrdered(0);
    }

signals:
    /// Requests processing of a copied source frame.
    void ProcessingRequested(const qint16* ptr, int nsize, int frame_number, qlonglong scanId);
    /// Publishes an owned processed frame to recorders and other consumers.
    void ProcessedDataReady(const float* buffer, int nsize, int frame_number, qlonglong scanId, bool second_angle);
    /// Publishes only the newest processed frame for live display.
    void DisplayDataReady(const float* buffer, int nsize, int frame_number);
    /// Pairs the corresponding raw and processed tail segments for 1D/2D plotting.
    void OneDDataReady(const qint16* rawdata, const float* data, int nSize, int frame_number);
    /// Publishes a copied raw frame whose lifetime is owned by this handler's source ring.
    void SourceDataBufferReady(const qint16* ptr, int nsize, int frame_number, qlonglong scanId);

    /// Reports that the generic SizeY-derived 3D frame boundary was reached.
    void MaxFrameReached();

public slots:
    /// Copies one transient source frame into the raw ring and dispatches it downstream.
    void OnSourceDataAvailable(const qint16* ptr, int nsize, int frame_number, qlonglong scanId);
    /// Copies one processor-owned float frame into the processed ring and updates displays.
    void OnFrameProcessed(const float* ptr, int nsize, int frame_number, qlonglong scanId, bool second_angle);
    /// Deletes all raw/processed ring allocations and empties both lists.
    void ReleaseAllBuffers();
    /// Loads dual-source, explicit frame-target, and SizeY boundary settings.
    void SetDataInfo(const QVariantMap& info);
    /// Resets frame numbers and deletes retained frame data.
    void Reset();
    /// Rejects subsequent callbacks and invalidates the current source frame number.
    void Stop();
    /// Clears old data and allows subsequent callbacks to be accepted.
    void Start();
    /// Stores the raw axial sample count used to align 1D/2D display slices.
    void SetSizeZ(int n)
    {
        m_nSizeZ = n;
    }
    /// Called (directly, from the raw recorder's thread) once per raw frame it has handled.
    void OnRawFrameConsumed()
    {
        m_nRawPending.fetchAndAddOrdered(-1);
    }
    /// Called (directly, from the processed recorder's thread) once per processed frame handled.
    void OnProcessedFrameConsumed()
    {
        m_nProcessedPending.fetchAndAddOrdered(-1);
    }
    /// Frees both rings if the handler is still stopped, i.e. no new scan has started since the
    /// recording session ended. MainWindow schedules this after a delay so queued receivers drain.
    void ReleaseBuffersIfStopped();

private:
    int   m_nSourceFrame; // Highest source frame number accepted during the current run.
    int   m_nProcessedFrame; // Highest processed frame number published to display.
    int   m_nFrameTarget; // Optional explicit input-frame limit; zero disables the limit.

    QList<qint16*> m_bufferSource; // Owns copied raw signed-16-bit frames in arrival order.
    QList<float*> m_bufferProcessed; // Owns copied processed float frames in arrival order.
    int   m_nSizeZ; // Raw depth samples per A-line, used to compute display segment length.
    int   m_nDataLength;             // Source-frame length in samples.
    int   m_nProcessedDataLength;    // Most recent processed-frame length in float samples.
    QThread m_threadProcess; // Reserved worker thread for the broader processing architecture.
    bool  m_bAllProcessed; // Legacy completion flag retained for compatibility; unused here.
    bool  m_bStopped; // True when incoming raw/processed callbacks must be ignored.
    bool  m_bRawSavingMode; // Legacy raw-saving state retained for compatibility; unused here.
    bool  m_bDualSource; // True when processed layout contains two source channels.
    int   m_nMaxFrame; // SizeY-derived boundary used by the generic 3D stop path.

    QMutex m_mutex; // Protects ring mutation and raw-frame dispatch from concurrent callbacks.
    // Overrun detection. Pending = frames handed to a consuming recorder and not yet handled by
    // it; consumption is in order, so recycling the oldest slot while pending >= ring size
    // overwrites a frame that recorder has not written yet.
    QAtomicInt m_bCountRaw;
    QAtomicInt m_bCountProcessed;
    QAtomicInt m_nRawPending;
    QAtomicInt m_nProcessedPending;
    QAtomicInt m_nOverruns;
};

#endif // DATASTREAMHANDLER_H: prevent duplicate handler declarations.

/// @file SweptSourceDigitizer.h
/// Declares the hardware source that coordinates an AlazarTech digitizer, NI-DAQ galvo
/// outputs, B-line timing, and the movement/acquisition TTL handshake. `DataSource` owns
/// the generic scan state and output buffers; this subclass owns the hardware-specific
/// resources and converts one configured scan into a stream of OCT image frames.
#ifndef SweptSourceDigitizer_H
#define SweptSourceDigitizer_H

// Supply the common acquisition lifecycle, scan settings, and output-buffer interface.
#include "DataSource.h"
// Supply NI-DAQ task handles, sample types, constants, and the CVICALLBACK convention.
#include <NIDAQmx.h>
// Measure how long the acquisition response has remained HIGH during a TTL handshake.
#include <QElapsedTimer>
// Serialize timestamp writers and state shared with NI-DAQ callback threads.
#include <QMutex>
// Own the two timestamp writers without exposing their implementation in this header.
#include <memory>
// Retain counter samples that arrive before the shared timestamp origin is known.
#include <vector>

/// Forward declaration of the private CSV-writer helper defined in the implementation file.
struct TimeStampWriter;

/// Acquires swept-source OCT frames through Alazar DMA while driving NI-DAQ scan waveforms.
///
/// External-triggered 3D scans also implement the movement handshake and record two TTL
/// timestamp streams. The NI-DAQ and Alazar handles are file-scoped in the implementation,
/// so only one instance may own the physical acquisition hardware at a time.
/// @note The object is expected to run on the data-source worker thread. Completion and
/// cancellation slots may be invoked from the UI thread and synchronize through `m_mutex`.
class SweptSourceDigitizer : public DataSource
{
    Q_OBJECT
public:
    /// Constructs an inactive swept-source acquisition object and resolves the Alazar board.
    /// @param parent Optional Qt owner that destroys this object with its QObject children.
    explicit SweptSourceDigitizer(QObject *parent = 0);

    /// Destroys the C++ object after the acquisition lifecycle has released its hardware.
    /// @note Call `Stop()`/`DoStop()` before destruction; the destructor does not stop devices.
    ~SweptSourceDigitizer() override;

    /// Returns legacy NI-IMAQ error text when that path supplies a negative error code.
    /// @return An empty string for the active Alazar/NI-DAQ path.
    QString GetErrorMessage();

    /// Reports that either or both Alazar input channels may be enabled.
    bool HasDualSource() override
    {
        // The ATS board exposes input channels A and B, represented as source 0 and source 1.
        return true;
    }

signals:
    // This subclass adds no Qt signals; it emits the lifecycle/data signals inherited from DataSource.

public slots:
    /// Converts common scan settings into galvo limits and acquisition geometry.
    /// @param info Snapshot of scan, objective, averaging, and recording settings.
    /// @return `false` when the requested galvo range exceeds the permitted voltage range.
    bool SetScanInfo(const QVariantMap& info) override;

    /// Controls the optional TELESTO2 SLD digital-output path.
    /// @param bOn `true` to drive the configured on mask; `false` for the off mask.
    void TurnOnSLD(bool bOn);

    /// Marks recorder-driven external acquisition as a normally completed tile.
    /// @note This is used when recording attaches to a preview and no source frame target exists.
    void CompleteExternalVolume();

    /// Cancels external completion/reset waiting and prevents automatic tile rearming.
    void CancelExternalVolume();

    /// Releases Alazar DMA buffers after the recording pipeline no longer references scan data.
    void PostRecordingCleanUp() override
    {
        // Recorder completion is the safe point at which no consumer should retain a DMA buffer.
        DisposeCameraBuffer();
    }

protected:
    /// Builds scan waveforms and configures NI-DAQ and Alazar resources for the current settings.
    /// @note Runs on the data-source worker thread before `DoRun()`.
    void DoStartUp() override;

    /// Stops hardware tasks, closes TTL logs, restores the response output LOW, and releases tasks.
    /// @note Runs on the data-source worker thread after `DoRun()` returns.
    void DoStop() override;

    /// Waits for any external request, starts the devices, and transfers DMA buffers into Qt data.
    /// @note Runs synchronously on the data-source worker thread until stopped or failed.
    void DoRun() override;

    /// Rebuilds generic image buffers plus the analog and digital scan waveforms.
    void ReallocateBuffers() override;

    /// Releases generic image buffers and the two dynamically allocated NI-DAQ waveforms.
    void ReleaseDataBuffers() override;

    /// Frees all Alazar DMA buffers currently stored in the file-level DMA ring.
    void DisposeCameraBuffer();

    /// Resolves the configured Alazar system/board identifiers into the shared SDK handle.
    void InitBoardHandle();

private:
    /// Drains newly available channel-1 counter samples from the NI-DAQ callback thread.
    /// @param task NI-DAQ counter task that owns the available samples.
    /// @param type NI-DAQ event kind; registered as "samples acquired into buffer."
    /// @param nSamples Number of new counter samples reported by NI-DAQ.
    /// @param callbackData Non-owning pointer back to the active `SweptSourceDigitizer`.
    /// @return Zero to keep the callback registered, or a negative DAQ status after a read failure.
    static int32 CVICALLBACK OnTTLBatchCh1(TaskHandle task, int32 type, uInt32 nSamples, void* callbackData);

    /// Drains newly available channel-2 counter samples from the NI-DAQ callback thread.
    /// @param task NI-DAQ counter task that owns the available samples.
    /// @param type NI-DAQ event kind; registered as "samples acquired into buffer."
    /// @param nSamples Number of new counter samples reported by NI-DAQ.
    /// @param callbackData Non-owning pointer back to the active `SweptSourceDigitizer`.
    /// @return Zero to keep the callback registered, or a negative DAQ status after a read failure.
    static int32 CVICALLBACK OnTTLBatchCh2(TaskHandle task, int32 type, uInt32 nSamples, void* callbackData);

    /// Writes a callback batch relative to the first channel-1 tick under `m_ttlMutex`.
    /// @param ticks Monotonic 32-bit counter samples from one timestamp input.
    /// @param channelOne Selects the channel-1 writer; `false` selects channel 2.
    void RecordTimestampSamples(const std::vector<uInt32>& ticks, bool channelOne);

    /// Polls the movement request until a level, timeout, DAQ error, or cancellation occurs.
    /// @param expectedLevel Digital level to accept (`0` or `1`).
    /// @param timeoutMs Maximum wait in milliseconds; a negative value waits indefinitely.
    /// @param description Human-readable state included in diagnostics.
    /// @param errorMessage Receives DAQ or timeout details on failure.
    /// @return `true` only after reading `expectedLevel` from the movement request input.
    bool WaitForMovementRequestLevel(
        uInt8 expectedLevel,
        int timeoutMs,
        const QString& description,
        QString& errorMessage);

    int m_nErrorCode;       // Legacy NI-IMAQ status read only by `GetErrorMessage()`.
    short int* m_buffer;    // Current non-owning destination selected from `DataSource::m_buffers`.
    int m_bufAddrSize;      // Bytes in one single-channel Alazar DMA record/buffer.
    bool m_bPhaseCorrection; // True when the current scan captures phase-correction calibration data.

    double m_invHz;         // Seconds represented by one 100 MHz timestamp-counter tick.
    quint32 m_tick0;        // First channel-1 tick, used as the common zero-time reference.
    bool m_haveT0;          // True after `m_tick0` contains a valid channel-1 origin.
    bool m_ttlConfigured;   // True only when every external-trigger NI-DAQ task was created.
    bool m_externalVolumeCompleted; // Set by the recorder to distinguish success from cancellation.
    bool m_cancelExternalResetWait; // Set by Stop/Error to interrupt movement-level polling.
    QElapsedTimer m_responseHighTimer; // Measures the externally observable response-HIGH duration.
    QMutex m_ttlMutex;      // Protects CSV writers, origin state, and pending channel-2 samples.
    std::vector<uInt32> m_pendingTicksCh2; // Channel-2 ticks held until channel 1 defines time zero.
    std::unique_ptr<TimeStampWriter> m_ttlWriterCh1; // Owns the channel-1 timestamp CSV writer.
    std::unique_ptr<TimeStampWriter> m_ttlWriterCh2; // Owns the channel-2 timestamp CSV writer.
    QString m_ttlLogPath;   // Absolute directory receiving timestamp CSV files for each run.

    /// Cached geometry and channel selection used to decide whether buffers must be rebuilt.
    struct PreviousSetting {
        int x_size;          // Previously allocated image width, in emitted A-lines.
        int z_size;          // Previously allocated A-line depth, in digitizer samples.
        int aline_total;     // Previously allocated fast-axis samples including flyback.
        int bline_total;     // Previously allocated slow-axis lines including flyback.
        bool active_source0; // Previous channel-A enable state used by buffer sizing.
        bool active_source1; // Previous channel-B enable state used by buffer sizing.
    };

    PreviousSetting m_prevOpt; // Snapshot used to skip unnecessary output/waveform reallocation.
};

#endif // SweptSourceDigitizer_H: include each declaration only once per translation unit.

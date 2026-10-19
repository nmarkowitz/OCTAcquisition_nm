/// @file DataSource.h
/// Declares the hardware-independent acquisition lifecycle used by `SweptSourceDigitizer`.
/// The base stores scan settings and reusable output buffers, while subclasses configure devices,
/// produce frames, and stop their own hardware through the `DoStartUp`/`DoRun`/`DoStop` hooks.
#ifndef DATASOURCE_H
#define DATASOURCE_H

// Provide QObject ownership, signals, slots, thread affinity, and runtime casts.
#include <QObject>
// Retained for data-source subclasses that schedule work with Qt timers.
#include <QTimer>
// Retained for subclasses that read or write acquisition files.
#include <QFile>
// Serialize cooperative Stop state and subclass handshake flags.
#include <QMutex>
// Carry heterogeneous scan settings from the GUI without a hardware-specific structure.
#include <QVariantMap>
// Provide Qt diagnostic output to inline/derived acquisition code.
#include <QDebug>

#ifndef NUM_SECONDARY_BUFFERS
// Number of reusable signed output buffers rotated between acquisition and queued consumers.
#define NUM_SECONDARY_BUFFERS  512
#endif

/// Forward declaration retained for source subclasses that expose QTimer pointers.
class QTimer;
/// Forward declaration retained for source subclasses that expose QFile pointers.
class QFile;

/// Defines the common lifecycle and frame-delivery contract for acquisition devices.
///
/// `Scan()` prepares the concrete device and schedules `Run()` on the object's worker
/// thread. Derived classes emit `DataAvailable()` until stopped, then release per-run
/// hardware in `DoStop()` before `Stopped()` is emitted.
class DataSource : public QObject
{
    Q_OBJECT
public:
    /// Initializes common scan defaults and connects `Started()` to the worker-thread `Run()` slot.
    /// @param name Human-readable source name displayed in the GUI.
    /// @param parent Optional Qt owner; normally null before the source moves to its worker thread.
    explicit DataSource(const QString& name, QObject *parent = 0);
    /// Stops the source cooperatively and releases application-owned output buffers.
    virtual ~DataSource();

    /// Returns the current axial sample count and physical field of view.
    /// @return Map containing integer `Size` and millimetre `Fov` entries.
    QVariantMap GetZInfo()
    {
        QVariantMap map; // Return container consumed by UI/processing configuration code.
        map["Size"] = m_nZSize; // Number of raw samples in each optical depth profile.
        map["Fov"] = m_dZFov; // Displayed axial field of view in millimetres.
        return map;
    }

    /// Reports whether the concrete device can acquire two simultaneous source channels.
    /// @return `false` for single-source devices; dual devices override this method.
    virtual bool HasDualSource()
    {
        return false;
    }

    /// Reports whether both channels of a dual-capable device are currently enabled.
    bool IsDualSourceOn()
    {
        return HasDualSource() && m_bActiveSource[0] && m_bActiveSource[1];
    }

    /// Returns one channel's current enable state.
    /// @param n Zero for source/channel A or one for source/channel B.
    bool IsSourceOn(int n)
    {
        return m_bActiveSource[n];
    }

    /// Reports whether processing should be skipped to favor maximum acquisition speed.
    bool IsFullSpeed()
    {
        return m_bFullSpeedMode;
    }

    /// Reports whether a 2D scan sweeps Y instead of the default X direction.
    bool IsScanY()
    {
        return m_bScanY;
    }

    /// Returns fast-axis flyback/settling samples appended to each image line.
    int GetALineExtra()
    {
        return m_nALineExtra;
    }

    /// Returns slow-axis flyback/settling lines appended to each image volume.
    int GetBLineExtra()
    {
        return m_nBLineExtra;
    }

    /// Returns the human-readable source name shown in the source selector.
    QString GetName()
    {
        return m_sName;
    }

    /// Returns the user-requested external-trigger mode.
    bool GetExternalTrigger()
    {
        return m_bExternalTrigger;
    }

    /// Reports whether downstream output should contain only the combined dual-source product.
    bool GetOutputCombinedOnly()
    {
        return m_bOutputCombinedOnly;
    }

    /// Reports whether the most recent run ended with a source error.
    bool GetErrorOccurred()
    {
        return m_bErrorOccurred;
    }
    /// Returns the identifier of the most recently started scan (0 before the first scan).
    qlonglong GetScanId() const
    {
        return m_nScanId;
    }

signals:
//    void DataAvailable(const qint16* data, int nsize, int frame_number);
    /// Publishes one source frame; receivers must copy data before its ring slot is reused.
    void DataAvailable(const qint16* data, int nsize, int frame_number, qlonglong scan_id = 0);
    /// Indicates that startup completed and the worker-thread run loop may begin.
    void Started();
    /// Indicates that `DoRun()` and `DoStop()` have both returned.
    void Stopped();
    /// Publishes a source error for logging/UI display.
    /// @param msg Human-readable failure description.
    /// @param level Optional application severity; `-1` requests the default handling.
    void Error(const QString& msg, int level = -1);

public slots:
    /// Prepares and schedules one acquisition run.
    /// @param nScanMode Application scan mode used by the concrete source.
    /// @return Millisecond timestamp used to correlate source and recorder frames.
    qlonglong Scan(int nScanMode);

    /// Requests cooperative termination of the active source loop.
    void Stop();

    /// Copies common dimensions, scan speed, averaging, and frame-target settings from the GUI.
    /// @param info Immutable key/value snapshot for the upcoming scan.
    /// @return `true`; subclasses may reject device-specific settings after calling this method.
    virtual bool SetScanInfo(const QVariantMap& info);

    /// Selects the downstream processing algorithm/mode identifier.
    /// @param n Application-defined processing mode.
    void SetProcessMode(int n)
    {
        m_nProcessMode = n;
    }

    /// Enables or disables hardware source/channel 0 for the next run.
    void SetSource0(bool bActive)
    {
        m_bActiveSource[0] = bActive;
    }

    /// Enables or disables hardware source/channel 1 for the next run.
    void SetSource1(bool bActive)
    {
        m_bActiveSource[1] = bActive;
    }

    /// Selects Y-oriented 2D scanning when `b` is true.
    void SetScanY(bool b)
    {
        m_bScanY = b;
    }

    /// Updates the external-trigger selection used by the next source startup.
    void SetExternalTrigger(bool bExternal)
    {
        m_bExternalTrigger = bExternal;
    }

    /// Applies the internal gate that may temporarily suppress the selected trigger mode.
    void SetExternalTriggerEnabled(bool enabled)
    {
        m_bExternalTriggerEnabled = enabled;
    }

    /// Selects whether dual-source processing emits combined output only.
    void SetOutputCombinedOnly(bool bOnly)
    {
        m_bOutputCombinedOnly = bOnly;
    }

    /// Tells the source whether recorder-owned data must remain available after a run.
    void SetRecording(bool b)
    {
        m_bRecording = b;
    }

    /// Controls overwrite-warning behavior in recorder/UI code using this shared setting.
    void SetIgnoreOverwrite(bool b)
    {
        m_bIgnoreOverwrite = b;
    }

    /// Releases source resources that must remain valid until recording finishes.
    virtual void PostRecordingCleanUp()
    {
        // Most sources need no deferred cleanup; ATS sources override this to free DMA buffers.
    }

protected slots:
    /// Runs the subclass acquisition loop, always follows it with hardware stop, then emits `Stopped()`.
    void Run();

protected:
    /// Creates/configures hardware and per-run resources before `Started()` schedules the run loop.
    virtual void DoStartUp() = 0;
    /// Stops/clears hardware resources after the run loop exits or during error cleanup.
    virtual void DoStop() = 0;
    /// Produces frames synchronously until the cooperative stop flag or device logic ends the run.
    virtual void DoRun() = 0;
    /// Recreates reusable application output buffers for current dimensions/channel selection.
    virtual void ReallocateBuffers();
    /// Deletes reusable application output buffers and clears their owning pointers.
    virtual void ReleaseDataBuffers();

    QString m_sName; // Immutable human-readable source label supplied by the subclass constructor.

    bool    m_bToStop; // Cooperative stop flag shared between control and acquisition paths.
    int     m_nScanMode; // Current `Global` scan-mode enumeration value.

    int     m_nDataSize; // Useful sample count in one single-channel emitted frame.
    int     m_nXSize; // Image-producing A-lines along the fast/lateral X dimension.
    int     m_nYSize; // Image-producing B-lines/frames along the slow Y dimension.
    int     m_nZSize; // Raw spectral/depth samples contained in one A-line.
    double  m_dZFov; // Axial field of view presented to the application, in millimetres.
    bool    m_bActiveSource[2]; // GUI-selected enable state for hardware channels 0 and 1.

    int     m_nProcessMode; // Application-defined downstream processing selection.
    QMutex  m_mutex; // Protects stop/completion state shared across UI and acquisition threads.
    bool    m_bFullSpeedMode; // True when raw acquisition bypasses normal processing requests.
    bool    m_bScanY; // True when a 2D scan sweeps Y instead of X.
    int     m_nAScanRepeats; // Consecutive acquisitions averaged/repeated at each lateral position.
    int     m_nBScanRepeats; // Number of complete B-scan repeats requested per slow-axis position.
    int     m_nALineFrequency; // Galvo/trigger waveform rate in samples per second.
    int     m_nALineExtra; // Non-image fast-axis samples used for flyback and settling.
    int     m_nBLineExtra; // Non-image slow-axis lines used for flyback and settling.
    short int** m_bufferList; // Owns `NUM_SECONDARY_BUFFERS` reusable signed frame arrays.
    unsigned short int* m_bufferUnsigned; // Owns one unsigned staging frame before ADC recentering.
    int     m_nTargetFrame; // Frames required for the current recorded volume; zero is open-ended.

    bool    m_bExternalTrigger;        // User selection copied from the data-source panel.
    bool    m_bExternalTriggerEnabled; // Internal gate combined with the user selection.
    bool    m_bOutputCombinedOnly; // Requests only combined data from dual-source processing.

    bool    m_bRecording;     // Keeps source buffers alive while recorders consume a run.
    bool    m_bErrorOccurred; // Cleared at run start and set by a concrete source on failure.

    bool    m_bIgnoreOverwrite; // Suppresses overwrite confirmation in workflows that honor it.

    qlonglong m_nScanId; // Millisecond epoch timestamp identifying the active scan across threads.
};

#endif // DATASOURCE_H: prevent duplicate base-class declarations.

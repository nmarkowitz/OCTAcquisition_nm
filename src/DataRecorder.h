/// @file DataRecorder.h
/// Declares the worker-thread object that writes raw or processed OCT frames and signals when a
/// finite volume is complete. `MainWindow` uses two instances—processed and raw—as a completion
/// barrier before allowing `SweptSourceDigitizer` to finish and rearm an external TTL tile.
#ifndef DATARECORDER_H
#define DATARECORDER_H

// Provide QObject ownership, queued signals/slots, and thread affinity.
#include <QObject>
// Write standard NIfTI volume files and manage their headers.
#include "NiftiWriter.h"
// Retain the secondary NIfTI writer interface used by related recording paths.
#include "NiftiWriter2.h"
// Serialize map-processor ownership and queue changes.
#include <QMutex>
#include <atomic>
// Associate each scan identifier with its asynchronous map processor.
#include <QMap>
#include <QVector>
// Host the pool of map-processing worker threads.
#include <QThread>
// Write packed 12-bit raw digitizer frames when that output option is selected.
#include "Raw12BitWriter.h"

// Fixed number of worker threads available to distribute per-volume map processing.
#define PROCESSOR_THREAD_NUM    12

/// Forward declaration of the per-scan 3D map/surface processing worker.
class MapProcessor;

/// Removes the `temp` staging directory of `workingFilename` when it is empty.
void RemoveEmptyStagingDirectory(const QString& workingFilename);

/// Persists raw or processed acquisition frames and finalizes per-volume products.
///
/// One instance records processed frames and another records raw frames. The external-TTL
/// rearm barrier treats a tile as saved only after every enabled recorder reports stopped.
class DataRecorder : public QObject
{
    Q_OBJECT
public:
    /// Initializes recorder state and starts the map-processor thread pool.
    /// @param parent Optional Qt owner; MainWindow normally moves the recorder to its own thread.
    explicit DataRecorder(QObject *parent = 0);
    /// Stops writing, shuts down worker threads, deletes map processors, and frees focus arrays.
    ~DataRecorder() override;

    /// Reports whether this recorder is still accepting frames for the current volume.
    bool IsRecording()
    {
        return m_bRecording;
    }

signals:
    /// Reports a file-open, processing, or map-generation failure.
    void Error(const QString& error);
    /// Reports automatic target completion when `m_bEmitStopSignal` permits it.
    void Stopped();
    void Processed3DDataSaved(const QString& filename); // Publishes the completed processed volume path.
    void RawDataSaved(const QString& filename); // Publishes the completed raw volume path.
    /// Sends a closed staged NIfTI file to the independent compression worker when enabled.
    /// @param sourceFilename Absolute `temp/*.nii` path no longer owned by this recorder.
    /// @param finalFilename Absolute acquisition-directory `.nii.gz` publication path.
    /// @param rawData True for spectral/raw NIfTI and false for processed NIfTI.
    void NiftiFileReadyForCompression(const QString& sourceFilename,
                                      const QString& finalFilename,
                                      bool rawData);
    //void SurfaceFindingDataAvailable(const float* data, int nsize, int offset, int depth); // Relays surface results.
    void SurfaceFindingDataAvailable(const QVector<float>& data, int nsize, int offset, int depth); // Relays surface results.
    void MapsSaved(const QStringList& filenames); // Publishes derived map paths.
    void StopRequested(); // Queues writer closure onto this recorder object's thread.
    /// Emitted exactly once per successful Start(), after the session's main output is settled:
    /// published, handed to the compression worker, never created (zero frames, map-only), or failed.
    /// @param filename Destination path configured for the session.
    /// @param frameCount Frames accepted by the session; zero means no data was saved.
    void OutputSettled(const QString& filename, qlonglong frameCount);

public slots:
    /// Prepares the configured output and begins accepting frames; NIfTI opens on the first frame.
    void Start();

    /// Stops accepting frames and queues writer closure.
    void Stop();
    /// Accepts a copied processed frame from `DataStreamHandler` for mapping and file output.
    void OnProcessedDataAvailable(const float* buffer, int nSize, int frame_number, qlonglong scan_id, bool second_angle);
    /// Accepts a copied raw source frame from `DataStreamHandler` for raw file output.
    void OnSourceDataAvailable(const qint16* buffer, int nSize, int frame_number, qlonglong scan_id);
    /// Loads filenames, dimensions, output options, and the finite frame target for the next file.
    void SetDataInfo(const QVariantMap& map);
    /// Sets the absolute source-frame number treated as output frame zero.
    void SetStartFrame(int n)
    {
        m_nStartFrame = n;
    }
    /// Accepts only frames whose scan ID is at least `id`. Scan IDs are increasing start times, so
    /// late frames still being processed from an earlier scan cannot enter this session's files.
    void SetMinimumScanId(qlonglong id)
    {
        m_nMinimumScanId = id;
    }
    /// Sources that emit no scan ID (0: Telesto2, ImaqConnector2, simulators) are never filtered.
    bool IsCurrentScan(qlonglong scan_id) const
    {
        return scan_id == 0 || scan_id >= m_nMinimumScanId;
    }
    /// Enables or disables saving/fitting the surface-focus array.
    void SetOutputFocus(bool b)
    {
        m_bOutputFocus = b;
    }

    /// Deletes the map processor associated with a completed scan identifier.
    void OnVolumeProcessed(qlonglong scan_id);
    /// Advances map-write ownership after one processor reports saved files.
    void OnMapSaved(const QStringList& filenames, qlonglong scan_id);
    /// Schedules deletion of every active map processor and clears the ownership map.
    void ClearMapProcessors();
    /// Returns the number of per-volume map processors whose en-face maps are not yet released.
    /// Thread-safe; called from the GUI thread.
    int PendingMapProcessorCount();

private slots:
    /// Closes both possible file writers after `StopRequested()` is delivered on the recorder thread.
    void DoClose();

private:
    /// Starts writing the first queued processor's derived maps, when such a processor exists.
    void ProcessMapWriteQueue();
    /// Writes one frame and performs finite-volume completion signaling.
    void WriteFrame(const char* buffer, int nFrameSizeInBytes, int nframe);
    /// Opens the transactional working writer immediately before the first NIfTI frame.
    bool OpenNiftiWriterForFirstFrame();
    /// Creates/selects the scan's `MapProcessor` and submits one processed 3D frame.
    void FillBuffer(const float* data, int data_size, int frame_number, qlonglong scan_id, bool second_angle);

    QString m_strFilename; // Destination path for the current raw or processed volume.
    QString m_strNiftiWorkingFilename; // Shared `temp/*.nii` path used until publication succeeds.
    long long m_nFrameCount; // Number of frames accepted by `WriteFrame()` in this file.
    bool m_bCropping; // True when the settings map contains an explicit crop rectangle.
    bool m_bRecording; // True only while incoming frames may be written.
    int m_nSizeX; // Lateral samples/A-lines represented by one output frame.
    int m_nSizeZ; // Raw axial/spectral samples represented by one A-line.
    int m_nCropX0; // Inclusive first X index of the configured crop.
    int m_nCropX1; // Inclusive last X index of the configured crop.
    int m_nCropY0; // Inclusive first Y/depth index of the configured crop.
    int m_nCropY1; // Inclusive last Y/depth index of the configured crop.
    int         m_nFrameTarget; // Frames required before automatic recorder completion.
    bool m_bRawData; // Selects raw signed/unsigned source input instead of processed float input.
    bool m_bSave12BitRaw; // Selects packed 12-bit writer instead of a raw NIfTI container.
    bool m_bCompressNifti; // Queues closed `.nii` output for background gzip compression.
    bool m_bNiftiFinalized; // True only after a non-empty working NIfTI is promoted to its final name.
    std::atomic_bool m_bOutputPending; // Set by Start(); the first Stop() consumes it.
    std::atomic_bool m_bCloseSettlesOutput; // DoClose() owes OutputSettled for the closed writer.
    bool m_bAllowOverwrite; // Retains overwrite behavior for explicitly marked internal cache output.
    int m_nStartFrame; // Absolute source frame corresponding to output frame index zero.
    std::atomic<qlonglong> m_nMinimumScanId; // Frames from older scans are ignored.
    bool        m_bEmitStopSignal; // Mirrors AutoStop3D and gates the completion signal.
    bool m_bDualSource; // True when input contains two simultaneous source-channel layouts.
    bool m_bOutputComplex; // Writes complex-valued processed planes rather than intensity data.
    bool m_bOutputCombinedOnly; // Expects the reduced five-block dual-source processed layout.
    bool m_bOutput2DMapOnly; // Suppresses main processed volume writing while retaining map output.
    long long m_nVolumeDataSize; // Legacy total-volume byte/sample count; unused in this implementation.
    int m_nAScanRepeats; // Repeated A-scan count used to shape the NIfTI dimensions.
    int m_nBScanRepeats; // Repeated B-scan count used to shape the NIfTI dimensions.

    bool m_bUseSurfaceFinding; // Enables surface-location analysis inside each MapProcessor.
    bool m_bSurfaceFinding3D; // Detects the surface once per tile instead of per B-scan.
    int m_nSurfaceFindingDepth; // Search depth/window size in processed axial samples.
    int m_nSurfaceFindingOffset; // Axial offset applied to the detected surface.
    int m_nOrientationMethod; // Orientation map method: 0 = 5-degree histogram mode, 1 = circular mean (PSOCTRec).
    bool m_bSaveBirefringence; // Requests the _biref.nii en-face birefringence map.
    double m_dBirefringenceWavelengthUm; // Centre wavelength used by the birefringence fit, um.
    double m_dOrientationKappa; // Orientation drift with depth in degrees per depth pixel (0 = none).
    bool m_bSaveSurfaceFinding; // Requests persistence of surface-finding output.
    bool m_bSaveCropped3DVolume; // Requests a cropped processed 3D volume.
    float* m_dataFocus; // Owns first-angle focus values, one value per X/Y position.
    float* m_dataFocus2; // Owns second-angle focus values with the same layout.
    bool m_bSecondAngle; // Selects second-angle focus data and output naming.
    bool m_bSaveCroppedByFocus; // Requests cropping relative to saved focus positions.

    NiftiWriter m_niftiWriter; // Owns the main processed/raw NIfTI output file.
    NiftiWriter m_mapWriter; // Legacy writer for derived 2D maps.
    NiftiHeader m_niftiHeader; // Complete dimensions/datatype/pixel spacing for current output.
    Raw12BitWriter m_raw12BitWriter; // Owns the optional packed raw-data output file.
    QMutex m_mutex; // Protects map-processor map and write-queue ownership.

    QMap<qlonglong, MapProcessor*> m_mapProcessors; // Owns one asynchronous processor per scan ID.
    QThread m_threadMapProcessor[PROCESSOR_THREAD_NUM]; // Fixed processing worker pool.
    QList<MapProcessor*> m_processorWriteQueue; // Legacy serialization queue for map-file writes.

    bool m_bOutputFocus; // Enables focus fitting and separate focus NIfTI output.
    QVariantMap m_mapDatasetInfo; // Full current settings snapshot forwarded to MapProcessor.
};

#endif // DATARECORDER_H: prevent duplicate recorder declarations.

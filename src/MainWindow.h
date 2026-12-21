/// @file MainWindow.h
/// Declares the application's central UI/orchestration object. For swept-source acquisition it
/// selects the source, moves acquisition/processing/recording objects to worker threads, starts and
/// stops scans, and waits for both source and recorder completion before rearming the next TTL tile.
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

// Provide the top-level Qt window base, events, signals, and slots.
#include <QMainWindow>
// Host long-running source, processing, recorder, reader, and transfer objects.
#include <QThread>
// Cache one constructed DataSource instance under each lowercase source name.
#include <QMap>
// Measure scan/recording elapsed time for status reporting.
#include <QElapsedTimer>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
// Declare processing-related data types used by MainWindow connections.
#include "DataProcessor.h"
#include "RecordingFileNamer.h"

namespace Ui {
/// Qt Designer-generated widget tree owned by `MainWindow`.
class MainWindow;
}

class PanelScanPattern; // GUI editor for scan dimensions, offsets, and field of view.
class PanelAveraging; // GUI editor for A-scan/B-scan repeat settings.
class PanelProcessing; // GUI editor for image-processing options.
class PanelRecording; // GUI editor for filenames, volume counts, and save options.
class PanelObjectives; // GUI editor for objective/calibration selection.
class PanelDataSource; // GUI editor for source channels and External Trigger.
class DialogSettings; // Application settings dialog.
class DataSource; // Hardware-independent acquisition interface.
class DataStreamHandler; // Raw/processed frame ownership and dispatch bridge.
class DataRecorder; // Raw or processed volume writer.
class DataProcessors; // Processing pipeline coordinator.
class QMessageBox; // Modal Qt message dialog.
class VolumeReader; // Background reader for saved volume data.
class PanelFocusDepth; // GUI editor for focus/surface depth options.
class WindowMapView; // Window displaying derived 2D maps.
class OCTClient; // Network client that issues remote OCT commands.
class DataTransferClient; // Background file-transfer client.
class NiftiCompressionWorker; // Serial background `.nii` to `.nii.gz` compressor.

/// Owns the GUI and coordinates acquisition, processing, recording, and external TTL rearming.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    /// Creates panels, worker objects/threads, signal connections, and the initial data source.
    /// @param parent Optional owner widget.
    explicit MainWindow(QWidget *parent = 0);
    /// Stops worker activity, joins threads, and releases UI/application-owned objects.
    ~MainWindow() override;

    /// Updates UI feedback while the pointer moves over the main window.
    void mouseMoveEvent(QMouseEvent* e) override;
    /// Performs controlled acquisition/thread shutdown before the application window closes.
    void closeEvent(QCloseEvent* e) override;

signals:
    void SliceRequested(int nPlane, int nSliceNumber); // Requests a displayed volume plane/slice.
    void TurnOnSLDRequested(bool bOn); // Requests optional swept-laser diode output state.
    void Request3DFocusFinding(const QString& filename); // Starts focus analysis for a saved volume.
    void VolumeLoadRequested(const QString& filename); // Loads a saved volume on the reader thread.

public slots:
    void OnSettings(); // Opens and applies the application settings dialog.
    void OnScanMode(QAction* act); // Changes the global scan mode from a selected menu action.
    void OnViewPlane(QAction* act); // Changes the displayed orthogonal volume plane.
    void OnScan(bool autoRecordToCache = true); // Starts preview scanning and optional cache output.
    /// Configures recorder files and starts one scan, or one external-TTL tile session.
    /// @param bManualStart `true` for a user/client request; `false` for automatic rearm.
    void OnRecord(bool bManualStart = true);
    void OnAutoRecord()
    {
        // Automatic TTL rearm must preserve the current session rather than resetting it as manual.
        OnRecord(false);
    }

    /// Stops acquisition and recording.
    /// @param bManual True for user/client stop, which cancels external automatic rearming.
    void OnStop(bool bManual = true);
    // void OnAutoStop()
    // {
    //     OnStop(false);
    // }

    void OnReference(); // Captures/loads reference data for processing.
    void OnFocus(); // Starts the focus-finding workflow.
    void OnDepthMeasurement(); // Starts depth measurement using the current data.
    void OnError(const QString& msg); // Displays/logs an acquisition or processing error.
    /// Advances external-TTL rearming after every enabled recorder has closed its tile.
    void OnRecorderStopped();
    void On3DDataSaved(const QString& filename); // Handles completed processed volume output.
    void On2DMapsSaved(const QStringList& filenames); // Handles completed derived-map outputs.
    void OnRawDataSaved(const QString& filename); // Handles completed raw volume output.
    void OnVolumeLoaded(bool ok); // Enables the slice controls once a saved volume is loaded.
    /// Reports a processed tile whose maps were written with frames left blank.
    void OnMapFramesMissing(const QString& filename, int missingFrames);
    /// Routes a background-compression result through the existing processed/raw completion path.
    /// @param filename Final acquisition-directory `.nii.gz` after successful publication.
    /// @param rawData True for spectral/raw output and false for processed output.
    void OnCompressedNiftiReady(const QString& filename, bool rawData);
    /// Displays a compression-only failure without cancelling acquisition or external-TTL rearm.
    /// @param message Explanation from the compressor; recovery `.nii` remains in `temp`.
    void OnCompressionError(const QString& message);
    void OnCheckboxShow1DView(bool bShow); // Shows or hides the 1D plot window.
    void OnCheckboxShowMapView(bool bShow); // Shows or hides the derived-map window.
    void OnCheckboxNoPreview(bool bNoPreview); // Updates no-preview recording behavior.
    void OnImageWindowRangeChanged(double dMin, double dMax); // Updates display intensity range.
    void OnEditWindowLevel(); // Opens/applies display window-level editing.

    void OnConnectServer(); // Connects the remote command client.
    void OnDisconnectServer(); // Disconnects the remote command client.
    void OnConnectError(const QString& msg); // Handles remote-client connection failures.

    void OnConnectFileServer(); // Connects the background file-transfer client.
    void OnDisconnectFileServer(); // Disconnects the background file-transfer client.

    void OnDataSourceMaxFrameReached(); // Handles the stream handler's generic SizeY boundary.

    void StopRecorder(bool bManual = true); // Stops enabled recorder(s) and updates recording UI state.
    void StopDataSource(bool bManual = true); // Stops the source and cancels TTL reset on manual stop.

protected slots:
    void OnIdle(); // Performs periodic work while the GUI is otherwise idle.
    void OnSettingChanged(const QString& name = ""); // Rebuilds dependent state after a setting edit.
    void Update3DControls(); // Enables/disables controls according to the active scan mode.
    void OnSliceNumberChanged(int nSlice); // Requests display of a newly selected volume slice.
    void OnDataSourceChanged(const QString& name); // Selects/constructs and connects a source worker.
    void OnDataSourceStopped(); // Marks source cleanup complete and advances the TTL rearm barrier.
    void ResetScanningFlag()
    {
        m_bScanning = false; // Mark preview/acquisition inactive.
        m_bRecording = false; // Mark all recorder orchestration inactive.
    }
    void ResetFileNumberCount()
    {
        m_nFileNumberCount = -1; // Sentinel: the next Record rescans the folder and filenames.csv.
        m_recordingFileNamer.StartSession(); // The next manual Record repositions from filenames.csv.
    }
    void OnScanRequestedFromClient(bool b2ndAngle = false); // Starts a network-requested scan angle.
    void RepeatLastScan(); // Replays the most recently configured scan.

private:
    bool UpdateScanInfo(const QVariantMap& info); // Applies one shared setting snapshot to workers.
    void DoScan(int nProcessMode, bool autoRecordToCache); // Performs common scan startup orchestration.
    void UpdateSecondAngleInfo(QVariantMap& map); // Rewrites settings/paths for the second angle.
    /// Returns whether the selected source and UI mode use the external tile handshake.
    bool IsExternalTtlRecording() const;

    /// Starts the next tile only after both source cleanup and recorder completion.
    void TryRearmExternalTtlRecording();
    /// Logs a completed data file, its creation time, and session JSON in filenames.csv.
    void LogCompletedRecordingFile(const QString& filename);
    /// Returns existing data filenames that the proposed manual Record session would reuse.
    QStringList FindRecordingNameCollisions(const QString& datasetDirectory,
                                            int storageFormat,
                                            bool save12BitRaw,
                                            bool compression,
                                            qlonglong firstLegacyNumber,
                                            int plannedUnits) const;
    /// Shows all collision details in an always-visible scrollable text box.
    void ShowRecordingNameCollisions(const QStringList& collisions);
    /// Positions the file namer for a manual Record: a set Start at Slice wins, otherwise the tile
    /// after the last filenames.csv row. Warns and returns false when the position is unknown.
    /// @param usedStartOverride Set true when Start at Slice was used and must be cleared once recording starts.
    bool StartRecordingPosition(bool* usedStartOverride);

    Ui::MainWindow *ui; // Owns all widgets generated from `MainWindow.ui`.
    PanelScanPattern* m_panelScanPattern; // Owned scan-pattern toolbox panel.
    PanelAveraging* m_panelAveraging; // Owned averaging toolbox panel.
    PanelProcessing* m_panelProcessing; // Owned processing toolbox panel.
    PanelRecording* m_panelRecording; // Owned recording toolbox panel.
    PanelObjectives* m_panelObjectives; // Owned objective toolbox panel.
    PanelDataSource* m_panelDataSource; // Owned source/trigger toolbox panel.
    PanelFocusDepth* m_panelFocusDepth; // Owned focus-depth toolbox panel.
    DataSource* m_dataSource; // Non-owning pointer to the currently selected cached source.
    DataStreamHandler* m_dataHandler; // Owned raw/processed frame lifetime bridge.
    DataRecorder* m_dataRecorder; // Owned processed-frame recorder worker.
    DataRecorder* m_rawdataRecorder; // Owned raw-source recorder worker.
    DataProcessors* m_dataProcessors; // Owned image-processing coordinator.
    QMessageBox* m_dlgMessage; // Owned reusable modal message dialog.
    VolumeReader* m_volumeReader; // Owned background saved-volume reader.
    QMap<QString, DataSource*> m_mapDataSources; // Owns lazily constructed sources by lowercase name.

    WindowMapView* m_viewMaps; // Owned window for derived map visualization.

    QThread m_threadDataRecorder; // Event loop owning processed-recorder slots.
    QThread m_threadRawDataRecorder; // Event loop owning raw-recorder slots.
    QThread m_threadDataHandler; // Event loop owning frame-copy/dispatch slots.
    QThread m_threadDataSource; // Event loop owning selected source startup/run/stop slots.
    QThread m_threadDataProcessors; // Event loop owning processing coordinator slots.
    QThread m_threadVolumeReader; // Event loop owning saved-volume read operations.

    bool m_bScanning; // True between scan startup and source stop completion.
    bool m_bRecording; // True while recorder orchestration accepts/saves a session.
    bool m_bShow1DView; // Cached visibility selection for the 1D plot.

    int                 m_nVolumesToSave; // Remaining finite tiles; negative means unlimited.
    OCTClient* m_client; // Owned remote command/control client.
    DataTransferClient* m_clientFileTransfer; // Owned background output-transfer client.
    QThread m_threadFileTransfer; // Event loop owning file-transfer operations.
    NiftiCompressionWorker* m_niftiCompressionWorker; // Owns serial gzip work outside acquisition.
    QThread m_threadNiftiCompression; // Event loop that prevents gzip from blocking rearm/UI work.
    qlonglong m_nFileNumberCount; // Numeric suffix for successive tile/volume filenames.
    RecordingFileNamer m_recordingFileNamer; // Counts slice/tiling positions and expands descriptive names.
    bool m_bClearStartOverride; // True while a one-time Start at Slice awaits a successful Record start.
    QString m_recordingManifestPath; // One stable JSON path shared by every file in a Record session.
    QVariantList m_recordingSessionUnits; // Per-tile settings retained while rewriting the one JSON.
    QMap<QString, QVariantMap> m_pendingFileMappings; // CSV metadata keyed by original data path.
    QMap<QString, QStringList> m_pendingFileFlags; // filenames.csv flags waiting for their row.

    bool m_b3DFocusing; // True while the 3D focus-finding workflow is active.
    bool m_bAutoTransferData; // True when saved files should be sent automatically.
    QElapsedTimer m_timerElapsed; // Monotonic timer for scan/recording duration reporting.

    bool m_bMaxFrameReached; // Generic stream boundary reached for the current scan.
    bool m_bScanRequestedFromClient; // Current scan originated from the network client.
    bool                m_bExternalTtlSessionActive; // Authorizes automatic per-tile restart.
    bool                m_bExternalTtlSourceStopped; // Source half of the rearm barrier.
    bool                m_bExternalTtlCompletionRequested; // Recorder half and duplicate guard.
    bool                m_bExternalTtlRearmPending; // Prevents duplicate queued OnRecord calls.

    /// Ends a recording session: loads the last processed volume for the slice controls and
    /// schedules release of the stream rings. Called when the tile limit is reached, on Stop and
    /// on an error.
    void OnRecordingSessionEnded();
    /// Appends this tile's row to tile_stats.csv in the dataset folder.
    void WriteTileStats();
    /// Shows one non-blocking warning per recording session.
    void WarnOncePerSession(const QString& message);
    /// Records a problem with a data file in filenames.csv's `flags` column: added to the file's
    /// row when it is logged, or to the existing row when the file was already logged.
    void FlagRecordingFile(const QString& filename, const QString& flag);
    /// filenames.csv / pending-mapping key of a data file: lower-case absolute path without `.gz`.
    static QString RecordingFileKey(const QString& filename);

    QString m_strLastProcessedVolume; // Newest saved processed volume of the session, for viewing.
    bool m_bSessionWarningShown; // The once-per-session data-loss warning has been shown.
    // Per-tile statistics for tile_stats.csv, set when a tile's recorders start.
    bool m_bTileStatsActive;
    QElapsedTimer m_tileTimer; // Started with the tile's recorders.
    qint64 m_nTileSourceStoppedMs; // Tile time at which the source stopped, or -1.
    qlonglong m_nTileNumber; // Spectral sequence number of the tile.
    QString m_strTileFile; // Absolute path of the tile's main output (raw if recorded).
    QString m_strTileRawFile; // The tile's spectral output path; empty when not recorded.
    QString m_strTileProcessedFile; // The tile's processed output path; empty when not recorded.
};

#endif // MAINWINDOW_H: prevent duplicate orchestration declarations.

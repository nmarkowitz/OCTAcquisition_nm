/// @file MainWindow.cpp
/// Implements application orchestration. The swept-source path is assembled here by selecting a
/// `SweptSourceDigitizer`, connecting it to `DataStreamHandler`, connecting processed/raw recorders,
/// and enforcing the two-sided source-plus-recorder barrier before each external TTL tile rearms.
// MainWindow, generated UI, toolbox panels, acquisition sources, processing/recording workers,
// networking helpers, and Qt utility headers used by the orchestration implementation.
#include "MainWindow.h"
#include "ScanMetadataWriter.h"
#include "ui_MainWindow.h"
#include "PanelScanPattern.h"
#include "PanelAveraging.h"
#include "PanelRecording.h"
#include "PanelProcessing.h"
#include "PanelObjectives.h"
#include "PanelDataSource.h"
#include "DialogSettings.h"
#include <QSettings>
#include <QActionGroup>
#include <QStandardPaths>
#include <QMessageBox>
#include <QFileInfo>
#include <QTimer>
#include "Global.h"
#include "DataStructures.h"
#include "ImaqConnector.h"
#include "ImaqConnector2.h"
#include <QDebug>
#include <QMouseEvent>
#include "DataSourceSimulator.h"
#include "DataProcessor.h"
#include "DataStreamHandler.h"
#include "DataProcessor.h"
#include "DataProcessors.h"
#include "DataRecorder.h"
#include "VolumeReader.h"
#include "DataSourceSimulatorDual.h"
#include "DualCamera.h"
#include "DualCameraMonkey.h"
#include "SweptSourceDigitizer.h"
#include "PanelFocusDepth.h"
#include "WindowMapView.h"
#include "Telesto2.h"
#include <QDir>
#include "OCTClient.h"
#include <QDateTime>
#include "DialogConnectServer.h"
#include "DataTransferClient.h"
#include "NiftiCompressionWorker.h"
#include <QFile>
#include <QDialogButtonBox>
#include <QLabel>
#include <QPlainTextEdit>
#include <QSet>
#include <QVBoxLayout>

/// Constructs the GUI and all long-lived worker-thread pipeline objects.
/// @param parent Optional Qt owner widget.
MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow),
    m_bScanning(false),
    m_bRecording(false),
    m_dataSource(NULL),
    m_bShow1DView(false),
    m_nVolumesToSave(0),
    m_nFileNumberCount(-1),
    m_bClearStartOverride(false),
    m_bAutoTransferData(false),
    m_bMaxFrameReached(false),
    m_bScanRequestedFromClient(false),
    m_bExternalTtlSessionActive(false),
    m_bExternalTtlSourceStopped(false),
    m_bExternalTtlCompletionRequested(false),
    m_bExternalTtlRearmPending(false),
    m_nRecorderOutputsPending(0),
    m_nCompressionsPending(0),
    m_bSaveWaitPollPending(false),
    m_bRecorderCompletionHandled(false)
{
    // Build the Designer widget tree and establish the initial visibility/layout of display controls.
    ui->setupUi(this);
    ui->statusBar->hide();
    ui->widget1DView->hide();
    ui->widgetPhaseView->hide();
    ui->scrollAreaToolBox->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->frame3DViewControls->hide();
    ui->checkBoxShowMIPView->hide();
//    ui->actionPhaseCorrection->setVisible(false);
    ui->actionCalibration->setVisible(false);

    // Create each settings panel and insert it into the main toolbox in operator workflow order.
    m_panelDataSource = new PanelDataSource();
    ui->widgetToolBox->AddWidget("Source", m_panelDataSource);
    m_panelObjectives = new PanelObjectives();
    ui->widgetToolBox->AddWidget("Objectives", m_panelObjectives);
    m_panelScanPattern = new PanelScanPattern();
    ui->widgetToolBox->AddWidget("Scan Pattern", m_panelScanPattern);
    m_panelAveraging = new PanelAveraging;
    ui->widgetToolBox->AddWidget("Repeats / Imaging Speed", m_panelAveraging);
    m_panelRecording = new PanelRecording;
    ui->widgetToolBox->AddWidget("Recording", m_panelRecording);
    m_panelProcessing = new PanelProcessing;
    ui->widgetToolBox->AddWidget("Processing", m_panelProcessing);
    m_panelFocusDepth = new PanelFocusDepth;
    ui->widgetToolBox->AddWidget("Focus Depth", m_panelFocusDepth);
    // Route every panel setting change into the shared scan-settings refresh path.
    connect(m_panelScanPattern, SIGNAL(SettingChanged(QString)), SLOT(OnSettingChanged(QString)));
    connect(m_panelAveraging, SIGNAL(SettingChanged(QString)), SLOT(OnSettingChanged(QString)));
    connect(m_panelRecording, SIGNAL(SettingChanged(QString)), SLOT(OnSettingChanged(QString)));
    connect(m_panelProcessing, SIGNAL(SettingChanged(QString)), SLOT(OnSettingChanged(QString)));
    connect(m_panelFocusDepth, SIGNAL(SettingChanged(QString)), SLOT(OnSettingChanged(QString)));
    connect(m_panelObjectives, SIGNAL(ObjectiveChanged(int)), SLOT(OnSettingChanged()));
    connect(m_panelDataSource, SIGNAL(SourceChanged(QString)), SLOT(OnDataSourceChanged(QString)));

    // A manual toolbar Stop restarts automatic filename numbering on the next recording session.
    connect(ui->actionStop, SIGNAL(triggered()), SLOT(ResetFileNumberCount()));

    // Store the application scan-mode enum on each menu action and enforce one checked mode.
    ui->actionMode1D->setData(Global::Mode1D);
    ui->actionMode2D->setData(Global::Mode2D);
    ui->actionMode3D->setData(Global::Mode3D);
    ui->actionCalibration->setData(Global::Calibration);
    ui->actionPhaseCorrection->setData(Global::PhaseCorrection);
    QActionGroup* ag = new QActionGroup(this); // Qt-owned exclusive scan-mode action group.
    ag->addAction(ui->actionMode1D);
    ag->addAction(ui->actionMode2D);
    ag->addAction(ui->actionMode3D);
    ag->addAction(ui->actionCalibration);
    ag->addAction(ui->actionPhaseCorrection);
    ag->setExclusive(true);
    connect(ag, SIGNAL(triggered(QAction*)), this, SLOT(OnScanMode(QAction*)));

    // Store display-plane enums on their actions and enforce one selected orthogonal view.
    ui->actionPlaneXZ->setData(RenderView::VP_XZ);
    ui->actionPlaneXY->setData(RenderView::VP_XY);
    ui->actionPlaneYZ->setData(RenderView::VP_YZ);
    ag = new QActionGroup(this); // Replace the local pointer with a Qt-owned view-plane group.
    ag->addAction(ui->actionPlaneXZ);
    ag->addAction(ui->actionPlaneXY);
    ag->addAction(ui->actionPlaneYZ);
    ui->toolButtonPlaneXY->setDefaultAction(ui->actionPlaneXY);
    ui->toolButtonPlaneYZ->setDefaultAction(ui->actionPlaneYZ);
    ui->toolButtonPlaneXZ->setDefaultAction(ui->actionPlaneXZ);
    ag->setExclusive(true);
    ui->actionPlaneXZ->setChecked(true);
    connect(ag, SIGNAL(triggered(QAction*)), this, SLOT(OnViewPlane(QAction*)));

    // timer served as idle loop to update action status
    QTimer* timer = new QTimer( this ); // MainWindow-owned 500-ms UI maintenance timer.
    connect( timer, SIGNAL( timeout() ), this, SLOT( OnIdle() ), Qt::QueuedConnection );
    timer->start( 500 );

    // Create the frame-copy bridge on its own event-loop thread so source callbacks remain short.
    m_dataHandler = new DataStreamHandler;
    m_dataHandler->moveToThread(&m_threadDataHandler);
    m_threadDataHandler.start();
    // Always connected, so every notification is taken and re-armed; OnScanMode() only decides
    // whether the frame is drawn.
    connect(m_dataHandler, SIGNAL(DisplayFrameAvailable()), this, SLOT(OnDisplayFrameAvailable()),
            Qt::ConnectionType(Qt::UniqueConnection | Qt::QueuedConnection));

    // Create the image-processing coordinator on a high-priority worker thread.
    m_dataProcessors = new DataProcessors;
    m_dataProcessors->moveToThread(&m_threadDataProcessors);
    m_threadDataProcessors.start();
    m_threadDataProcessors.setPriority(QThread::HighPriority);
    connect(m_dataHandler, SIGNAL(ProcessingRequested(const qint16*,int,int,qlonglong)),
            m_dataProcessors, SLOT(OnSourceDataAvailable(const qint16*,int,int,qlonglong)));
    connect(m_dataProcessors, SIGNAL(ProcessedDataAvailable(const float*,int,int,qlonglong, bool)),
            m_dataHandler, SLOT(OnFrameProcessed(const float*,int,int,qlonglong, bool)));

    // Queue the generic SizeY boundary back to the GUI; external TTL mode may deliberately ignore it.
    connect(m_dataHandler, SIGNAL(MaxFrameReached()), SLOT(OnDataSourceMaxFrameReached()), Qt::QueuedConnection);

    // Route special processing results to stop logic, focus controls, and display widgets.
    connect(m_dataProcessors, SIGNAL(ReferenceReady()), SLOT(OnStop()));
    connect(m_dataProcessors, SIGNAL(FocusDataAvailable(float*,int)), SLOT(OnStop()));
    connect(m_dataProcessors, SIGNAL(DepthInfoAvailable(double,double)), SLOT(OnStop()));
    connect(m_dataProcessors, SIGNAL(DepthInfoAvailable(double,double)), m_panelFocusDepth, SLOT(OnDepthInfoAvailable(double,double)));
    connect(m_dataProcessors, SIGNAL(FocusDataAvailable(float*,int)), ui->widgetView, SLOT(OnSurfaceFocusDataAvailable(float*,int)));
    connect(m_dataProcessors, SIGNAL(SurfaceDataAvailable(float*,int,int,int)),
            ui->widgetView, SLOT(OnSurfaceFocusDataAvailable(float*,int,int,int)));
    connect(m_dataProcessors, SIGNAL(PhaseDataAvailable(float*,int,int)), ui->widgetPhaseView,
            SLOT(SetPhaseData(float*,int,int)));

    // Create the processed recorder and connect its Stopped signal to the TTL completion barrier.
    m_dataRecorder = new DataRecorder;
    m_dataRecorder->moveToThread(&m_threadDataRecorder);
    m_threadDataRecorder.start();
    connect(m_dataRecorder, SIGNAL(Error(QString)), SLOT(OnError(QString)),
            Qt::QueuedConnection);
    connect(m_dataRecorder, SIGNAL(Stopped()), SLOT(OnRecorderStopped()), Qt::QueuedConnection);
    connect(m_dataRecorder, SIGNAL(Processed3DDataSaved(QString)), SLOT(On3DDataSaved(QString)), Qt::QueuedConnection);
    /*
     * connect(m_dataRecorder, SIGNAL(SurfaceFindingDataAvailable(const float*,int,int,int)), ui->widgetView,
            SLOT(OnSurfaceFindingDataAvailable(const float*,int,int,int)), Qt::QueuedConnection);

    */
    qRegisterMetaType<QVector<float> >("QVector<float>"); // Needed for queued string-based connections.
    connect(m_dataRecorder, SIGNAL(SurfaceFindingDataAvailable(QVector<float>,int,int,int)), ui->widgetView,
            SLOT(OnSurfaceFindingDataAvailable(QVector<float>,int,int,int)), Qt::QueuedConnection);
    connect(m_dataRecorder, SIGNAL(MapsSaved(QStringList)), SLOT(On2DMapsSaved(QStringList)), Qt::QueuedConnection);

    // Create an independent raw recorder whose completion forms the barrier's second recorder input.
    m_rawdataRecorder = new DataRecorder;
    m_rawdataRecorder->moveToThread(&m_threadRawDataRecorder);
    m_threadRawDataRecorder.start();
    connect(m_rawdataRecorder, SIGNAL(Error(QString)), SLOT(OnError(QString)),
            Qt::QueuedConnection);
    connect(m_rawdataRecorder, SIGNAL(Stopped()), SLOT(OnRecorderStopped()), Qt::QueuedConnection);
    connect(m_rawdataRecorder, SIGNAL(RawDataSaved(QString)), SLOT(OnRawDataSaved(QString)), Qt::QueuedConnection);

    // Serialize optional gzip work on a thread independent of both acquisition recorders.
    m_niftiCompressionWorker = new NiftiCompressionWorker;
    m_niftiCompressionWorker->moveToThread(&m_threadNiftiCompression);
    // Delete the worker in its own affinity context when the compression event loop finishes.
    connect(&m_threadNiftiCompression, SIGNAL(finished()),
            m_niftiCompressionWorker, SLOT(deleteLater()));
    connect(m_dataRecorder, SIGNAL(NiftiFileReadyForCompression(QString,QString,bool)),
            m_niftiCompressionWorker, SLOT(CompressFile(QString,QString,bool)), Qt::QueuedConnection);
    connect(m_rawdataRecorder, SIGNAL(NiftiFileReadyForCompression(QString,QString,bool)),
            m_niftiCompressionWorker, SLOT(CompressFile(QString,QString,bool)), Qt::QueuedConnection);
    connect(m_niftiCompressionWorker, SIGNAL(FileReady(QString,bool)),
            SLOT(OnCompressedNiftiReady(QString,bool)), Qt::QueuedConnection);
    connect(m_niftiCompressionWorker, SIGNAL(Error(QString)),
            SLOT(OnCompressionError(QString)), Qt::QueuedConnection);
    // Track outstanding saves so the next external TTL tile cannot start before the last one is
    // saved. Queued delivery keeps each recorder's compression hand-off ahead of its settle signal.
    connect(m_dataRecorder, SIGNAL(OutputSettled(QString,qlonglong)),
            SLOT(OnRecorderOutputSettled(QString,qlonglong)), Qt::QueuedConnection);
    connect(m_rawdataRecorder, SIGNAL(OutputSettled(QString,qlonglong)),
            SLOT(OnRecorderOutputSettled(QString,qlonglong)), Qt::QueuedConnection);
    connect(m_dataRecorder, SIGNAL(NiftiFileReadyForCompression(QString,QString,bool)),
            SLOT(OnCompressionQueued()), Qt::QueuedConnection);
    connect(m_rawdataRecorder, SIGNAL(NiftiFileReadyForCompression(QString,QString,bool)),
            SLOT(OnCompressionQueued()), Qt::QueuedConnection);
    connect(m_niftiCompressionWorker, SIGNAL(JobFinished()),
            SLOT(OnCompressionJobFinished()), Qt::QueuedConnection);
    m_threadNiftiCompression.start();

    // Create one reusable non-modal error dialog owned by the main window.
    m_dlgMessage = new QMessageBox(QMessageBox::Critical, "Error", "", QMessageBox::Ok, this, Qt::Tool|Qt::MSWindowsFixedSizeDialogHint);
    m_dlgMessage->setModal(false);
    m_dlgMessage->hide();

    // Create a background saved-volume reader and connect slice requests/results to the display.
    m_volumeReader = new VolumeReader;
    m_volumeReader->moveToThread(&m_threadVolumeReader);
    m_threadVolumeReader.start();
    connect(this, SIGNAL(SliceRequested(int,int)), m_volumeReader, SLOT(RequestSlice(int,int)));
    connect(m_volumeReader, SIGNAL(SliceDataReady(const char*,int,int)), ui->widgetView, SLOT(OnSliceDataReady(const char*)));
    connect(ui->sliderSliceNumber, SIGNAL(valueChanged(int)), SLOT(OnSliceNumberChanged(int)));
    connect(ui->spinBoxSliceNumber, SIGNAL(valueChanged(int)), SLOT(OnSliceNumberChanged(int)));

    // Create the derived-map window as a hidden child until the operator enables it.
    m_viewMaps = new WindowMapView(this);
    m_viewMaps->hide();

    QSettings s; // Platform-backed store for geometry, server URLs, and other persistent state.
    QVariant v; // Temporary setting value checked for validity before restoring geometry.
    // Restore main/map window geometry when saved state is available.
    v = s.value("MainWindow/Geometry");
    if (v.isValid())
        restoreGeometry(v.toByteArray());
    v = s.value("MainWindow/State");
 //   if (v.isValid())
 //       restoreState(v.toByteArray());

    v = s.value("MapView/Geometry");
    if (v.isValid())
        m_viewMaps->restoreGeometry(v.toByteArray());

    // Populate every panel from global settings, excluding transient second-angle state.
    Global::mSettingsScanPattern.remove("SecondAngle");
    m_panelScanPattern->SetSettings(Global::mSettingsScanPattern);
    m_panelAveraging->SetSettings(Global::mSettingsAveraging);
    m_panelProcessing->SetSettings(Global::mSettingsProcessing);
    m_panelRecording->SetSettings(Global::mSettingsRecording);
    m_panelFocusDepth->SetSettings(Global::mSettingsFocusDepth);

    // Construct, thread, and connect the source selected by the restored combo-box value.
    OnDataSourceChanged(m_panelDataSource->GetCurrentSource());

    // OCT client
    QString url = s.value("Application/OCTServer").toString(); // Restored remote command endpoint.
    m_client = new OCTClient(url, this);
    connect(m_client, SIGNAL(ScanRequested(bool)), SLOT(OnScanRequestedFromClient(bool)), Qt::UniqueConnection);
    connect(m_client, SIGNAL(Connected(bool)), ui->actionConnectServer, SLOT(setDisabled(bool)));
    connect(m_client, SIGNAL(Connected(bool)), ui->actionDisconnectServer, SLOT(setEnabled(bool)));
    connect(ui->actionConnectServer, SIGNAL(triggered()), SLOT(OnConnectServer()));
    connect(ui->actionDisconnectServer, SIGNAL(triggered()), SLOT(OnDisconnectServer()));
    ui->actionDisconnectServer->setDisabled(true);

    // File Transfer Client
    url = s.value("Application/FileServer").toString(); // Reuse local text for transfer endpoint.
    m_clientFileTransfer = new DataTransferClient(url);
    m_clientFileTransfer->moveToThread(&m_threadFileTransfer);
    m_threadFileTransfer.start();
    connect(m_clientFileTransfer, SIGNAL(Connected(bool)), ui->actionConnectFileServer, SLOT(setDisabled(bool)));
    connect(m_clientFileTransfer, SIGNAL(Connected(bool)), ui->actionDisconnectFileServer, SLOT(setEnabled(bool)));
    connect(ui->actionConnectFileServer, SIGNAL(triggered()), SLOT(OnConnectFileServer()));
    connect(ui->actionDisconnectFileServer, SIGNAL(triggered()), SLOT(OnDisconnectFileServer()));
    ui->actionDisconnectFileServer->setDisabled(true);
}

/// Stops acquisition, persists UI state, joins every worker thread, and releases owned objects.
MainWindow::~MainWindow()
{
    // Disable the optional laser output before initiating general scan/recording shutdown.
    emit TurnOnSLDRequested(false);
    OnStop();

    QSettings s; // Persistent store matching the constructor's restoration keys.
    // Save window geometry/state and the latest server endpoints.
    s.setValue("MainWindow/Geometry", this->saveGeometry());
    s.setValue("MainWindow/State", this->saveState());
    s.setValue("MapView/Geometry", m_viewMaps->saveGeometry());
    s.setValue("Application/OCTServer", m_client->GetUrl());
    s.setValue("Application/FileServer", m_clientFileTransfer->GetUrl());

    // Stop the processing event loop first and wait before scheduling processor deletion.
    m_threadDataProcessors.quit();
    m_threadDataProcessors.wait();
    m_dataProcessors->deleteLater();

    // Ask every remaining worker event loop to exit.
    m_threadDataRecorder.quit();
    m_threadRawDataRecorder.quit();
    m_threadDataHandler.quit();
    m_threadDataSource.quit();
    m_threadVolumeReader.quit();
    m_threadFileTransfer.quit();
    // Let an active gzip call return; unstarted requests leave staged `.nii` files in `temp`.
    m_threadNiftiCompression.quit();
    // Join every worker so no queued callback can access MainWindow during destruction.
    m_threadDataRecorder.wait();
    m_threadRawDataRecorder.wait();
    m_threadDataHandler.wait();
    m_threadDataSource.wait();
    m_threadVolumeReader.wait();
    m_threadFileTransfer.wait();
    m_threadNiftiCompression.wait();
    // Schedule deletion of worker objects and all lazily created data sources.
    m_dataRecorder->deleteLater();
    m_rawdataRecorder->deleteLater();
    m_dataHandler->deleteLater();
    QStringList names = m_mapDataSources.keys(); // Stable key snapshot for source cleanup iteration.
    foreach (QString name, names)
        m_mapDataSources[name]->deleteLater();
    m_volumeReader->deleteLater();
    m_clientFileTransfer->deleteLater();

    // Delete the generated UI wrapper after worker activity has ended.
    delete ui;
}

/// Selects or lazily constructs a source, moves it to the source thread, and connects the pipeline.
/// @param name Human-readable combo-box source name.
void MainWindow::OnDataSourceChanged(const QString &name)
{
    QString lowername = name.toLower(); // Case-normalized cache/factory key.
    // Construct each source type once, then retain it in the map for later reselection.
    if (!m_mapDataSources.contains(lowername))
    {
        if (lowername == "simulator")
            m_mapDataSources[lowername] = new DataSourceSimulator;
        else if (lowername == "imaq")
            m_mapDataSources[lowername] = new ImaqConnector;
        else if (lowername == "imaq 2")
            m_mapDataSources[lowername] = new ImaqConnector2;
        else if (lowername == "dual camera simulator")
            m_mapDataSources[lowername] = new DataSourceSimulatorDual;
        else if (lowername == "dual camera monkey")
            m_mapDataSources[lowername] = new DualCameraMonkey;
        // This is the live Alazar/NI-DAQ implementation reviewed by the current task.
        else if (lowername == "swept source digitizer")
            m_mapDataSources[lowername] = new SweptSourceDigitizer;
        else if (lowername == "dual camera")
            m_mapDataSources[lowername] = new DualCamera;
        else if (lowername == "telesto2")
        {
            m_mapDataSources[lowername] = new Telesto2;
            connect(this, SIGNAL(TurnOnSLDRequested(bool)), m_mapDataSources[lowername], SLOT(TurnOnSLD(bool)), Qt::UniqueConnection);
        }
    }
    // Disconnect the previously active source from MainWindow, handler, and source panel.
    if (m_dataSource)
    {
        disconnect(m_dataSource, 0, this, 0);
        disconnect(m_dataSource, 0, m_dataHandler, 0);
        disconnect(m_panelDataSource, 0, m_dataSource, 0);
    }

    m_dataSource = m_mapDataSources[lowername]; // Non-owning pointer to selected cached source.
    // Restart the single source worker thread before moving the selected QObject into it.
    m_threadDataSource.quit();
    m_threadDataSource.wait();
    m_dataSource->moveToThread(&m_threadDataSource);
    m_threadDataSource.start();

    // Turn on the optional SLD only when selecting its corresponding source implementation.
    if (lowername == "telesto2")
    {
        emit TurnOnSLDRequested(true);
    }

    // Connect source errors/lifecycle/data to the GUI and frame handler exactly once.
    connect(m_dataSource, SIGNAL(Error(QString)), SLOT(OnError(QString)), Qt::UniqueConnection);
    connect(m_dataSource, SIGNAL(Stopped()), SLOT(ResetScanningFlag()), Qt::UniqueConnection);
    connect(m_dataSource, SIGNAL(Stopped()), SLOT(OnDataSourceStopped()),
            Qt::ConnectionType(Qt::UniqueConnection|Qt::QueuedConnection));
    connect(m_dataSource, SIGNAL(DataAvailable(const qint16*,int,int,qlonglong)),
            m_dataHandler, SLOT(OnSourceDataAvailable(const qint16*,int,int,qlonglong)),
            Qt::UniqueConnection);
    // Forward channel, trigger, and combined-output checkbox changes to the worker-affine source.
    connect(m_panelDataSource, SIGNAL(Source0Activated(bool)), m_dataSource, SLOT(SetSource0(bool)), Qt::UniqueConnection);
    connect(m_panelDataSource, SIGNAL(Source1Activated(bool)), m_dataSource, SLOT(SetSource1(bool)), Qt::UniqueConnection);
    connect(m_panelDataSource, SIGNAL(ExternalTriggerChanged(bool)), m_dataSource, SLOT(SetExternalTrigger(bool)), Qt::UniqueConnection);
    connect(m_panelDataSource, SIGNAL(OutputCombinedChanged(bool)), m_dataSource, SLOT(SetOutputCombinedOnly(bool)), Qt::UniqueConnection);

    // Refresh visible panel state and merge source-specific axial/flyback values into scan settings.
    m_panelDataSource->UpdateCameraSettings(m_dataSource);
    Global::mSettingsScanPattern = m_panelScanPattern->GetSettings();
    QVariantMap z_info = m_dataSource->GetZInfo(); // Source-reported Z samples and millimetre FOV.
    Global::mSettingsScanPattern["SizeZ"] = z_info["Size"].toInt();
    Global::mSettingsScanPattern["FovZ"] = z_info["Fov"].toDouble();
    Global::mSettingsScanPattern["PixelSizeZ"] = z_info["Fov"].toDouble()*1000 / z_info["Size"].toInt();
    Global::mSettingsScanPattern["ScanY"] = m_dataSource->IsScanY();
    QVariantMap map = Global::mSettingsScanPattern; // Mutable copy returned to the panel/global store.
    map["ALineExtra"] = m_dataSource->GetALineExtra();
    map["BLineExtra"] = m_dataSource->GetBLineExtra();
    m_panelScanPattern->SetSettings(map);
    Global::mSettingsScanPattern = map;
}

/// Opens the general settings dialog and applies accepted values to global/UI state.
void MainWindow::OnSettings()
{
    DialogSettings dlg(this); // Stack-owned modal dialog parented to MainWindow.
    // Populate the dialog from current global settings before showing it.
    dlg.SetSettings(Global::mSettingsGeneral);
    // Commit edits only when the user accepts rather than cancels the dialog.
    if (dlg.exec() == QDialog::Accepted)
    {
        // Merge rather than replace, so settings the dialog doesn't show (e.g. SaveBirefringence)
        // keep their values.
        const QVariantMap edited = dlg.GetSettings();
        for (auto it = edited.constBegin(); it != edited.constEnd(); ++it)
            Global::mSettingsGeneral[it.key()] = it.value();
        this->menuBar()->setVisible(Global::mSettingsGeneral["ShowMenuBar"].toBool());
    }
}

/// Forwards mouse movement to QMainWindow after optional local diagnostics.
/// @param e Qt-owned mouse-move event valid for this callback only.
void MainWindow::mouseMoveEvent(QMouseEvent *e)
{
    //    qDebug() << e->pos();
    QMainWindow::mouseMoveEvent(e);
}

/// Refreshes mode checks, view visibility, and action enable state every 500 milliseconds.
void MainWindow::OnIdle()
{
    // Skip maintenance while the main window is hidden.
    if (!isVisible())
        return;

    int nScanMode = Global::ptr()->GetScanMode(); // Current global mode reflected into the GUI.
    // Check exactly the action corresponding to the current scan mode.
    switch (nScanMode)
    {
    case Global::Mode1D:
        ui->actionMode1D->setChecked(true);
        break;
    case Global::Mode2D:
        ui->actionMode2D->setChecked(true);
        break;
    case Global::Mode3D:
        ui->actionMode3D->setChecked(true);
        break;
    case Global::Calibration:
        ui->actionCalibration->setChecked(true);
        break;
    case Global::PhaseCorrection:
        ui->actionPhaseCorrection->setChecked(true);
        break;
    default:
        break;
    }

    // Adapt auxiliary view controls to 2D/3D mode and synchronize map visibility state.
    ui->checkBoxShow1DView->setVisible(nScanMode == Global::Mode2D);
    ui->checkBoxShowMIPView->setVisible(nScanMode == Global::Mode3D);
    if (nScanMode != Global::Mode3D)
        m_viewMaps->hide();
    ui->checkBoxShowMIPView->setChecked(m_viewMaps->isVisible());

    // Disable scan controls when no source or no enabled source channel can produce data.
    if (!m_dataSource || (!m_dataSource->IsSourceOn(0) && !m_dataSource->IsSourceOn(1)))
    {
        ui->toolbar->setEnabled(false);
        ui->widgetViewControls->setEnabled(false);
        return;
    }
    else
    {
        ui->toolbar->setEnabled(true);
        ui->widgetViewControls->setEnabled(true);
    }

//    m_bRecording = m_dataRecorder->IsRecording() || m_rawdataRecorder->IsRecording();
    // While scanning, lock configuration/start controls and leave only Stop enabled.
    ui->actionScan->setEnabled(!m_bScanning);
    ui->actionRecord->setEnabled(!m_bScanning);
    ui->actionStop->setEnabled(m_bScanning);
    ui->actionMode1D->setEnabled(!m_bScanning);
    ui->actionMode2D->setEnabled(!m_bScanning);
    ui->actionMode3D->setEnabled(!m_bScanning);
    ui->actionCalibration->setEnabled(!m_bScanning);
    ui->actionPhaseCorrection->setEnabled(!m_bScanning);
    m_panelScanPattern->setEnabled(!m_bScanning);
    ui->actionReference->setEnabled(!m_bScanning);
    ui->actionResetView->setEnabled(nScanMode != Global::Mode1D);
    m_panelObjectives->setEnabled(!m_bScanning);
    m_panelDataSource->setEnabled(!m_bScanning);
    ui->frame3DViewControls->setEnabled(!m_bScanning);
    ui->actionFocus->setEnabled(!m_bScanning);
    ui->actionDepthMeasurement->setEnabled(!m_bScanning);

    ui->checkBoxNoPreview->setEnabled(!m_bScanning);
    if (!m_bScanning)
    {
        ui->widgetView->setProperty("IsRecording", false);
        m_displayGapTimer.invalidate(); // The next scan's first frame is not a stall.
    }

    if (!ui->mainToolBar->isVisible())
        ui->mainToolBar->show();
}

/// Asks for confirmation before closing during scanning or active file transfer.
/// @param e Qt close event that may be ignored to keep the application running.
void MainWindow::closeEvent(QCloseEvent *e)
{
    // Scanning has priority because closing will abort hardware acquisition.
    if (m_bScanning)
    {
        if (QMessageBox::question(this, "Quit", "Are you sure you want to stop the scan and quit?",
                                  QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        {
            e->ignore();
            return;
        }
    }
    // Otherwise warn when closing would interrupt an active data transfer.
    else if (m_clientFileTransfer->IsConnected() && m_clientFileTransfer->IsTransfering())
    {
        if (QMessageBox::question(this, "Quit", "Acquired data files are still being transfered. Are you sure you want to abort and quit?",
                                  QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        {
            e->ignore();
            return;
        }
    }
}

/// Applies a selected scan mode and reconnects the appropriate live display stream.
/// @param act Triggered menu action carrying a `Global` mode in its QVariant data.
void MainWindow::OnScanMode(QAction *act)
{
    int mode = act->data().toInt(); // Scan-mode enum stored during construction.
    // Publish mode globally and update which view/control widgets are relevant.
    Global::ptr()->SetScanMode(mode);
    ui->widget1DView->setVisible(mode == Global::Mode1D || (mode == Global::Mode2D && m_bShow1DView));
    ui->widgetView->setVisible(mode != Global::Mode1D);
    ui->widgetPhaseView->setVisible(mode == Global::PhaseCorrection);
    ui->frame3DViewControls->setVisible(mode == Global::Mode3D);
    ui->frameBottomBar->setVisible(mode != Global::Mode1D);

    // Remove both display routes before adding exactly the one needed by this mode.
    disconnect(m_dataHandler, SIGNAL(OneDDataReady(const qint16*,const float*,int,int)),
            ui->widget1DView, SLOT(SetData(const qint16*,const float*,int,int)));
    m_bDisplayToView = !(mode == Global::Mode1D || (mode == Global::Mode2D && m_bShow1DView));
    if (!m_bDisplayToView)
        connect(m_dataHandler, SIGNAL(OneDDataReady(const qint16*,const float*,int,int)),
                    ui->widget1DView, SLOT(SetData(const qint16*,const float*,int,int)), Qt::ConnectionType(Qt::UniqueConnection | Qt::QueuedConnection));
}

/// Takes the newest processed frame from the stream handler and draws it in the 2D view.
/// The handler sends at most one notification until the frame is taken, so if drawing falls
/// behind, frames in between are skipped rather than queued and the view never shows old frames.
void MainWindow::OnDisplayFrameAvailable()
{
    int frameNumber = -1;
    // Always take the frame, even when not drawing it, so the next notification is re-armed.
    if (!m_dataHandler->TakeDisplayFrame(m_displayFrame, &frameNumber) || !m_bDisplayToView)
        return;

    // Stall diagnostics. A long gap with a small lag means the GUI thread was held off; a long gap
    // with a jump in lag means processing itself paused. Frames normally arrive every ~33 ms.
    const qint64 gapMs = m_displayGapTimer.isValid() ? m_displayGapTimer.restart() : -1;
    if (!m_displayGapTimer.isValid())
        m_displayGapTimer.start();
    const int lag = m_dataHandler->GetCurrentSourceFrame() - frameNumber; // Source frames not yet shown.
    if (m_bScanning && gapMs > 50)
        qDebug() << "display gap" << gapMs << "ms, frame" << frameNumber << "lag" << lag << "frames";

    // The render itself happens later in RenderView::paintEvent, which logs slow paints.
    ui->widgetView->OnDataReady(m_displayFrame.constData(), m_displayFrame.size(), frameNumber);
}

/// Changes the displayed orthogonal plane and updates its valid slice range.
/// @param act Triggered action containing a `RenderView` plane identifier.
void MainWindow::OnViewPlane(QAction *act)
{
    ui->widgetView->SetViewPlane(act->data().toInt());
    Update3DControls();
}

/// Queues a completed raw file for transfer when automatic/connected transfer is active.
/// @param filename Saved raw file path.
void MainWindow::OnRawDataSaved(const QString &filename)
{
    LogCompletedRecordingFile(filename);

    // Transfer only an existing file and only when policy or current connection requests it.
    if ( (m_bAutoTransferData || m_clientFileTransfer->IsConnected()) && QFile::exists(filename))
    {
        m_clientFileTransfer->SendFiles(QStringList(filename));
        if (!m_clientFileTransfer->IsConnected() && !m_clientFileTransfer->IsReconnecting())
        {
            m_clientFileTransfer->Connect();
        }
    }
}

void MainWindow::LogCompletedRecordingFile(const QString& filename)
{
    if (!QFileInfo(filename).exists())
        return;

    // Compression replaces `.nii` with `.nii.gz`; normalize it back to the reserved source path.
    QString mappingKey = QDir::cleanPath(QFileInfo(filename).absoluteFilePath());
    if (mappingKey.endsWith(".nii.gz", Qt::CaseInsensitive))
        mappingKey.chop(3);
    mappingKey = mappingKey.toLower();

    if (m_pendingFileMappings.contains(mappingKey))
    {
        const QVariantMap mapping = m_pendingFileMappings.take(mappingKey);
        const QFileInfo completedFile(filename);
        QDateTime creationTime = completedFile.birthTime();
        // Some filesystems do not expose birth time; modification time is the closest durable value.
        if (!creationTime.isValid())
            creationTime = completedFile.lastModified();
        if (!creationTime.isValid())
            creationTime = QDateTime::currentDateTimeUtc();

        FileNameMappingRow row;
        row.rawName = completedFile.fileName();
        row.descName = mapping.value("descname").toString();
        // Compression publishes `.nii.gz`; keep the descriptive name's extension consistent.
        if (!row.descName.isEmpty() && row.rawName.endsWith(".nii.gz", Qt::CaseInsensitive) &&
            row.descName.endsWith(".nii", Qt::CaseInsensitive))
            row.descName += ".gz";
        row.number = mapping.value("number", 0).toLongLong();
        row.slice = mapping.value("slice", 0).toInt();
        row.acq = mapping.value("acq").toString();
        row.tile = mapping.value("tile", 0).toInt();
        row.dateTime = creationTime.toUTC().toString(Qt::ISODateWithMs);
        row.json = mapping.value("json").toString();

        QString mappingError;
        if (!RecordingFileNamer::UpdateFileNameMapping(
                completedFile.absolutePath(),
                row,
                &mappingError))
        {
            qWarning() << mappingError;
            m_dlgMessage->setText(mappingError);
            m_dlgMessage->show();
        }
    }
}

bool MainWindow::StartRecordingPosition(bool* usedStartOverride)
{
    *usedStartOverride = false;
    const QString datasetFolder = Global::mSettingsGeneral["DatasetFolder"].toString();
    const int startChunk = qMax(1, Global::mSettingsGeneral.value("StartChunk", 1).toInt());

    const int startSlice = qMax(1, Global::mSettingsGeneral.value("StartAtSlice", 1).toInt());

    // With Continue from csv file off, Start at Slice is a deliberate redo or a new sample; it
    // applies to one session, after which continuing is turned back on.
    if (!Global::mSettingsGeneral.value("ContinueFromCsv", true).toBool())
    {
        m_recordingFileNamer.StartSession(startSlice, startChunk);
        *usedStartOverride = true;
        return true;
    }

    // Continue after the last tile recorded here, surviving Stop, restarts and deletions.
    const RecordedTilePosition last = RecordingFileNamer::FindLastRecordedPosition(datasetFolder);
    if (last.valid)
    {
        if (m_recordingFileNamer.StartSessionAfter(last))
            return true;
        QMessageBox::warning(
            this, "Record",
            QString("The last tile in filenames.csv (number %1, slice %2) has acquisition label "
                    "'%3', which is not one of the Acquisition Labels in Settings. Fix the labels, "
                    "or turn off Continue from csv file and set Start at Slice to choose where "
                    "this recording starts.")
                .arg(last.number).arg(last.slice).arg(last.acq));
        return false;
    }

    // No filenames.csv (or no tile positions in it yet): a new folder starts at Start at Slice and
    // Start Chunk. Without tilings there are no slices to keep in step with opticstream.
    m_recordingFileNamer.StartSession(m_recordingFileNamer.UsesTilings() ? startSlice : 1, startChunk);
    return true;
}

void MainWindow::OnCompressedNiftiReady(const QString& filename, bool rawData)
{
    // Reuse the established UI/display/transfer paths only after gzip has a final usable filename.
    if (rawData)
        OnRawDataSaved(filename);
    else
        On3DDataSaved(filename);
}

void MainWindow::OnCompressionError(const QString& message)
{
    // Compression is downstream of a valid closed `.nii`; it must never abort the next TTL tile.
    qWarning() << message;
    m_dlgMessage->setText(message);
    m_dlgMessage->show();
}

/// Opens a completed processed volume for viewing and optionally queues it for transfer.
/// @param filename Saved processed NIfTI path.
void MainWindow::On3DDataSaved(const QString &filename)
{
    LogCompletedRecordingFile(filename);

    // Load volume metadata before enabling 3D slice controls.
    if (m_volumeReader->Open(qPrintable(filename)))
    {
        Update3DControls();
    }
    if ( (m_bAutoTransferData || m_clientFileTransfer->IsConnected()) && QFile::exists(filename))
    {
        m_clientFileTransfer->SendFiles(QStringList(filename));
        if (!m_clientFileTransfer->IsConnected() && !m_clientFileTransfer->IsReconnecting())
        {
            m_clientFileTransfer->Connect();
        }
    }
//    if (m_b3DFocusing)
//        emit Request3DFocusFinding(filename);

    m_b3DFocusing = false; // End any focus workflow associated with this saved volume.
}

/// Loads AIP/MIP maps for display and optionally transfers every derived file.
/// @param filenames_in Paths emitted by the completed MapProcessor.
void MainWindow::On2DMapsSaved(const QStringList &filenames_in)
{
    QStringList filenames = filenames_in; // Mutable copy retained for legacy filtering logic.
    // MapProcessor outputs are recording files too, so give each one its own CSV row.
    QSet<QString> usedParents; // Tiles whose maps arrived; all of a tile's maps come in one call.
    foreach (const QString& fileName, filenames)
    {
        if (!QFileInfo(fileName).exists())
            continue;
        QVariantMap pendingMapping;
        pendingMapping["json"] = m_recordingManifestPath.isEmpty()
                                     ? QString()
                                     : QFileInfo(m_recordingManifestPath).fileName();
        const QString mappingKey =
            QDir::cleanPath(QFileInfo(fileName).absoluteFilePath()).toLower();
        // Copy number/slice/acq/tile from the processed volume this map was derived from.
        for (auto parent = m_mapOutputParents.constBegin();
             parent != m_mapOutputParents.constEnd(); ++parent)
        {
            if (!mappingKey.startsWith(parent.key() + "_"))
                continue;
            const QVariantMap& tile = parent.value();
            pendingMapping["number"] = tile.value("number");
            if (tile.contains("slice"))
            {
                pendingMapping["slice"] = tile.value("slice");
                pendingMapping["acq"] = tile.value("acq");
                pendingMapping["tile"] = tile.value("tile");
            }
            if (tile.contains("json"))
                pendingMapping["json"] = tile.value("json");
            // A descriptive processed name gets the same map suffix, e.g. `_aip.nii`.
            const QString parentDesc = tile.value("descname").toString();
            if (parentDesc.endsWith(".nii", Qt::CaseInsensitive))
            {
                const QString suffix = QFileInfo(fileName).fileName().mid(
                    QFileInfo(parent.key()).fileName().size());
                pendingMapping["descname"] = parentDesc.left(parentDesc.size() - 4) + suffix;
            }
            usedParents.insert(parent.key());
            break;
        }
        m_pendingFileMappings[mappingKey] = pendingMapping;
        LogCompletedRecordingFile(fileName);
    }
    foreach (const QString& parentKey, usedParents)
        m_mapOutputParents.remove(parentKey);
    QString fn; // Average-intensity-projection path selected for primary map loading.
    QString fn2; // Maximum-intensity-projection companion path.
    // Identify map roles from filename suffixes.
    foreach (QString strg, filenames)
    {
        if (strg.contains("_aip"))
            fn = strg;
        else if (strg.contains("_mip"))
            fn2 = strg;
    }
    // Load maps only when the required AIP path was found and exists.
    if (!fn.isEmpty() && QFile::exists(fn))
        m_viewMaps->LoadMaps(fn, fn2);
    // Queue every derived output and connect when automatic transfer requires it.
    if (m_bAutoTransferData || m_clientFileTransfer->IsConnected())
    {
//        QStringList large_files;
//        for (int i = 0; i < filenames.size(); i++)
//        {
//            if (filenames[i].contains("_cropped"))
//            {
//                large_files << filenames[i];
//                filenames.removeAt(i);
//                i--;
//            }
//        }
//        m_clientFileTransfer->SendFiles(filenames);
        if (!filenames.isEmpty())
        {
            foreach (QString fn, filenames)
                m_clientFileTransfer->SendFiles(QStringList(fn));
        }
        if (!m_clientFileTransfer->IsConnected() && !m_clientFileTransfer->IsReconnecting())
        {
            m_clientFileTransfer->Connect();
        }
    }
}

/// Reads saved-volume geometry and configures the slice selector for the active view plane.
void MainWindow::Update3DControls()
{
    int dim[3]; // Voxel counts along the saved volume's three axes.
    int nBytesPerPixel; // Saved voxel storage width returned for completeness.
    double vs[3]; // Physical voxel spacing along the three axes.
    // Query dimensions/spacing before calculating valid slice indices.
    m_volumeReader->GetVolumeInfo(dim, vs, &nBytesPerPixel);
    int nPlane = ui->widgetView->GetViewPlane(); // Axis perpendicular to the selected view.
    ui->sliderSliceNumber->setRange(0, dim[nPlane]-1);
    ui->spinBoxSliceNumber->setRange(0, dim[nPlane]-1);
    OnSliceNumberChanged(dim[nPlane]/2);
}

/// Requests a saved-volume slice and keeps slider/spinbox values synchronized.
/// @param nSlice Zero-based slice index along the active view plane.
void MainWindow::OnSliceNumberChanged(int nSlice)
{
    // Ask the background reader for this plane/index pair.
    emit SliceRequested(ui->widgetView->GetViewPlane(), nSlice);
    // Update whichever control did not originate the change without recursive signals.
    if (sender() != ui->sliderSliceNumber)
    {
        ui->sliderSliceNumber->blockSignals(true);
        ui->sliderSliceNumber->setValue(nSlice);
        ui->sliderSliceNumber->blockSignals(false);
    }
    if (sender() != ui->spinBoxSliceNumber)
    {
        ui->spinBoxSliceNumber->blockSignals(true);
        ui->spinBoxSliceNumber->setValue(nSlice);
        ui->spinBoxSliceNumber->blockSignals(false);
    }
}

/// Starts a normal preview scan using the current settings.
/// @param autoRecordToCache True when 3D preview should also write the temporary processed cache.
void MainWindow::OnScan(bool autoRecordToCache)
{
    // Remote sessions may overwrite their managed output; local sessions retain overwrite checks.
    m_dataSource->SetIgnoreOverwrite(!m_client->IsConnected());
    // Use the standard scanning processor mode and the requested cache behavior.
    DoScan(DataProcessor::PM_Scan, autoRecordToCache);
}

/// Applies the primary/secondary angle choice and substitutes second-angle X geometry when needed.
/// @param map Mutable scan settings snapshot.
void MainWindow::UpdateSecondAngleInfo(QVariantMap& map)
{
    bool b2ndAngle = map["SecondAngle"].toBool(); // Panel-selected angle before client override.
    // Network requests carry their desired angle through transient MainWindow properties.
    if (property("request_from_client").toBool())
    {
        b2ndAngle = property("2nd_angle").toBool();
    }
    map["SecondAngle"] = b2ndAngle; // Publish the final angle choice to every downstream worker.
    // Replace primary X size/FOV/pixel spacing with the separately configured second-angle values.
    if (b2ndAngle)
    {
        map["SizeX"] = map["SizeX2"];
        map["FovX"] = map["FovX2"];
        map["PixelSizeX"] = map["PixelSizeX2"];
    }
}

/// Builds a common settings snapshot, configures pipeline workers, and starts the selected source.
/// @param nProcessMode `DataProcessor` mode for scan, focus, reference, or depth measurement.
/// @param autoRecordToCache True to open the temporary processed 3D cache recorder.
void MainWindow::DoScan(int nProcessMode, bool autoRecordToCache)
{
    m_bScanRequestedFromClient = false; // Clear stale network repeat state for a local/common scan.
    m_bMaxFrameReached = false; // Permit this scan's first generic frame-boundary notification.
    // Guarantee at least one active hardware source because acquisition cannot produce zero channels.
    if (!m_dataSource->IsSourceOn(0) && !m_dataSource->IsSourceOn(1))
    {
        m_dataSource->SetSource0(true);
        m_panelDataSource->UpdateCameraSettings(m_dataSource);
    }

    // A large map of lots of things
    QVariantMap map = Global::mSettingsScanPattern; // Base geometry/FOV/offset settings snapshot.
    // Merge processing and focus settings; later maps overwrite duplicate keys.
    map.unite(Global::mSettingsProcessing);
    map.unite(Global::mSettingsFocusDepth);
    map["FullSpeed"] = (ui->checkBoxNoPreview->isChecked()); // Skip preview processing when checked.

    UpdateSecondAngleInfo(map);

    // A cache-backed 3D scan uses recorder semantics even when Record was not pressed explicitly.
    if (autoRecordToCache && Global::ptr()->GetScanMode() == Global::Mode3D)
        m_bRecording = true;

    map["Recording"] = m_bRecording; // Lets DataSource derive finite frame targets.
    map["ProcessMode"] = nProcessMode; // Selects the processing algorithm.
    map["OutputFocus"] = m_b3DFocusing; // Enables focus data for the focus workflow.
    // Abort before changing UI/handler state when source-specific scan validation fails.
    if (!UpdateScanInfo(map))
        return;
    // Reset visible 1D data, default plane, and handler rings for the new scan.
    ui->widget1DView->Reset();
    ui->actionPlaneXZ->setChecked(true);
    m_dataHandler->Start();

    // Configure a temporary processed recorder only for cache-enabled 3D acquisition.
    if (autoRecordToCache && m_bRecording)
    {
        // Rebuild a recorder map from scan settings plus averaging and general output settings.
        map = Global::mSettingsScanPattern;
        map["OutputFocus"] = m_b3DFocusing;
        QStringList keys = Global::mSettingsAveraging.keys(); // Keys copied into recorder snapshot.
        foreach (QString key, keys)
            map[key] = Global::mSettingsAveraging[key];
        keys = Global::mSettingsGeneral.keys(); // Reuse list for filename/output settings.
        foreach (QString key, keys)
            map[key] = Global::mSettingsGeneral[key];
        map["SaveMultiLayerMaps"] = false;
        map["RawData"] = false;
        map["Save2DMapOnly"] = false;
    //    map["Filename"] = QStandardPaths::locate(QStandardPaths::TempLocation, "", QStandardPaths::LocateDirectory) + "oct_temp3d.nii";
        map["Filename"] = "E://oct_temp3d.nii";
        map["OverwriteOutput"] = true; // Internal focus cache may replace its previous transaction.
        map["Compression"] = false; // The focus workflow requires this exact uncompressed cache.
        map["DualSource"] = m_dataSource->IsDualSourceOn();
        map["OutputCombinedOnly"] = m_dataSource->GetOutputCombinedOnly();
        map["SecondCamera"] = m_dataSource->IsSourceOn(1);
        map["AutoStop3D"] = Global::mSettingsScanPattern["AutoStop3D"];

        UpdateSecondAngleInfo(map);

        // Configure/start processed recording from the next source frame, then connect frame delivery.
        m_dataRecorder->SetDataInfo(map);
        m_dataRecorder->SetStartFrame(m_dataHandler->GetCurrentSourceFrame()+1);
        // The scan started below gets a newer ID than any earlier scan's still-queued frames.
        m_dataRecorder->SetMinimumScanId(m_dataSource->GetScanId() + 1);
        m_bRecorderCompletionHandled = false;
        m_dataRecorder->Start();
        if (m_dataRecorder->IsRecording())
            ++m_nRecorderOutputsPending; // Settled by exactly one OutputSettled signal.
        connect(m_dataHandler, SIGNAL(ProcessedDataReady(const float*,int,int,qlonglong,bool)),
                m_dataRecorder, SLOT(OnProcessedDataAvailable(const float*,int,int,qlonglong,bool)),
                Qt::ConnectionType(Qt::UniqueConnection|Qt::QueuedConnection));
    }
    // Queue source startup/run using the authoritative scan mode.
    m_dataSource->Scan(Global::ptr()->GetScanMode());
    m_bScanning = true; // Prevent duplicate scan startup until source Stopped resets this flag.
}

QStringList MainWindow::FindRecordingNameCollisions(const QString& datasetDirectory,
                                                    int storageFormat,
                                                    bool save12BitRaw,
                                                    bool compression,
                                                    qlonglong firstLegacyNumber,
                                                    int plannedUnits) const
{
    const QDir directory(datasetDirectory);
    if (!directory.exists())
        return QStringList();

    QMap<QString, QString> existingNames;
    foreach (const QString& name, directory.entryList(QDir::Files | QDir::NoDotAndDotDot))
        existingNames[name.toLower()] = name;
    const QDir stagingDirectory(directory.filePath("temp"));
    foreach (const QString& name,
             stagingDirectory.entryList(QDir::Files | QDir::NoDotAndDotDot))
    {
        const QString relativeName = "temp/" + name;
        existingNames[relativeName.toLower()] = relativeName;
    }

    QSet<QString> collisions;
    for (int unit = 0; unit < qMax(1, plannedUnits); ++unit)
    {
        QStringList proposedNames;
        QString processedName;
        // Every data file is numbered; descriptive template names exist only in filenames.csv.
        const qlonglong number = firstLegacyNumber + unit;
        if (storageFormat == SettingsGeneral::Processed ||
            storageFormat == SettingsGeneral::SpectralAndProcessed)
        {
            processedName =
                QString("spectral_%1_processed.nii").arg(number, 4, 10, QChar('0'));
        }
        if (storageFormat == SettingsGeneral::Spectral ||
            storageFormat == SettingsGeneral::SpectralAndProcessed)
        {
            proposedNames.append(QString("spectral_%1.%2")
                                     .arg(number, 4, 10, QChar('0'))
                                     .arg(save12BitRaw ? "raw" : "nii"));
        }

        if (!processedName.isEmpty())
        {
            const bool is3D = Global::ptr()->GetScanMode() == Global::Mode3D;
            const bool mapOnly = is3D &&
                (Global::mSettingsGeneral["Save2DMapOnly"].toBool() ||
                 Global::mSettingsGeneral["SaveCroppedVolume"].toBool() ||
                 Global::mSettingsGeneral["SaveCroppedVolumeFocus"].toBool() ||
                 Global::mSettingsGeneral["SaveCroppedVolumeFixed"].toBool());
            if (!mapOnly)
                proposedNames.append(processedName);
            if (is3D)
            {
                QString derivative = processedName;
                proposedNames.append(derivative.replace(".nii", "_aip.nii"));
                derivative = processedName;
                proposedNames.append(derivative.replace(".nii", "_mip.nii"));
                if (m_dataSource->IsDualSourceOn())
                {
                    derivative = processedName;
                    proposedNames.append(derivative.replace(".nii", "_retardance.nii"));
                    derivative = processedName;
                    proposedNames.append(derivative.replace(".nii", "_orientation.nii"));
                    if (Global::mSettingsGeneral.value("SaveBirefringence", true).toBool())
                    {
                        derivative = processedName;
                        proposedNames.append(derivative.replace(".nii", "_biref.nii"));
                    }
                }
                if (Global::mSettingsGeneral["SaveSurfaceFinding"].toBool())
                {
                    derivative = processedName;
                    proposedNames.append(derivative.replace(".nii", "_surface_finding.nii"));
                }
                if (Global::mSettingsGeneral["SaveMultiLayerMaps"].toBool())
                {
                    const int layerCount = Global::mSettingsGeneral["FocusLayerCount"].toInt();
                    derivative = processedName;
                    proposedNames.append(derivative.replace(
                        ".nii", QString("_aip%1.nii").arg(layerCount)));
                    if (Global::mSettingsGeneral["FocusLayerDepth"].toInt() > 1)
                    {
                        derivative = processedName;
                        proposedNames.append(derivative.replace(
                            ".nii", QString("_mip%1.nii").arg(layerCount)));
                    }
                }
                if (Global::mSettingsGeneral["SaveCroppedVolume"].toBool())
                {
                    derivative = processedName;
                    proposedNames.append(derivative.replace(".nii", "_cropped.nii"));
                }
                if (Global::mSettingsGeneral["SaveCroppedVolumeFocus"].toBool())
                {
                    derivative = processedName;
                    proposedNames.append(derivative.replace(".nii", "_cropped_focus.nii"));
                }
                else if (Global::mSettingsGeneral["SaveCroppedVolumeFixed"].toBool())
                {
                    derivative = processedName;
                    proposedNames.append(derivative.replace(".nii", "_cropped_fixed.nii"));
                }
            }
        }

        foreach (const QString& proposedName, proposedNames)
        {
            QStringList namesToCheck(proposedName);
            if (proposedName.endsWith(".nii", Qt::CaseInsensitive))
            {
                if (compression)
                {
                    namesToCheck.append("temp/" + proposedName);
                    namesToCheck.append("temp/" + proposedName + ".gz.part");
                    namesToCheck.append(proposedName + ".gz");
                }
                else
                {
                    namesToCheck.append("temp/" + proposedName);
                }
            }
            foreach (const QString& nameToCheck, namesToCheck)
            {
                const QString key = nameToCheck.toLower();
                if (existingNames.contains(key))
                    collisions.insert(existingNames.value(key));
            }
        }
    }

    QStringList result = collisions.values();
    result.sort(Qt::CaseInsensitive);
    return result;
}

void MainWindow::ShowRecordingNameCollisions(const QStringList& collisions)
{
    QDialog dialog(this);
    dialog.setWindowTitle("Recording File Names Already Exist");
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    const bool overLimit = collisions.size() > 50;
    const QString summary = overLimit
        ? "Recording was not started because more than 50 files have the same names as files that would be created. Only the first 50 are shown."
        : QString("Recording was not started because %1 file%2 %3 the same name as %4 that would be created.")
              .arg(collisions.size())
              .arg(collisions.size() == 1 ? "" : "s")
              .arg(collisions.size() == 1 ? "has" : "have")
              .arg(collisions.size() == 1 ? "a file" : "files");
    QLabel* label = new QLabel(summary, &dialog);
    label->setWordWrap(true);
    layout->addWidget(label);

    QPlainTextEdit* details = new QPlainTextEdit(&dialog);
    details->setReadOnly(true);
    details->setPlainText(collisions.mid(0, 50).join("\n"));
    details->setMinimumSize(620, 260);
    layout->addWidget(details);

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dialog);
    connect(buttons, SIGNAL(accepted()), &dialog, SLOT(accept()));
    layout->addWidget(buttons);
    dialog.exec();
}

/// Opens selected processed/raw files and starts or joins one acquisition session.
/// @param bManualStart True for user/client Record; false when TTL/volume logic rearms automatically.
void MainWindow::OnRecord(bool bManualStart)
{
    qDebug() << "***** start requested. " << m_timerElapsed.elapsed() << "ms since last stop";

    // An automatic start must never reconfigure a recorder that is still recording: before its
    // first frame that would silently replace the tile and skip its number.
    if (!bManualStart && (m_dataRecorder->IsRecording() || m_rawdataRecorder->IsRecording()))
    {
        qWarning() << "Automatic record ignored: a recorder is still recording.";
        return;
    }

    // Revalidate persisted settings because QSettings can be edited outside the Settings dialog.
    if (bManualStart)
    {
        const QString namingError = RecordingFileNamer::Validate(
            Global::mSettingsGeneral["FileNameTemplate"].toString(),
            Global::mSettingsGeneral["StorageFormat"].toInt(),
            Global::mSettingsGeneral["TilesInTiling1"].toInt(),
            Global::mSettingsGeneral["TilesInTiling2"].toInt(),
            Global::mSettingsGeneral["AcquisitionLabels"].toString());
        if (!namingError.isEmpty())
        {
            QMessageBox::warning(this, "Invalid File Name Template", namingError);
            return;
        }
    }

    m_bScanRequestedFromClient = false; // Clear stale network repeat marker.
    m_bMaxFrameReached = false; // Permit this recording's generic boundary notification.
    // Tell the source that DMA/resources may need to survive until recorder completion.
    m_dataSource->SetRecording(true);
    ui->widgetView->setProperty("IsRecording", true);
    // Diagnose duplicate Record requests; existing behavior continues building another file session.
    if (m_bRecording)
    {
        qDebug() << "Still recording. Should not call record again.";
    }
    static QString last_prefix = ""; // Previous dataset folder used by automatic numbering.
    static qlonglong last_save = 0; // Millisecond timestamp of prior file startup; diagnostic legacy state.
    qlonglong nNum = m_nFileNumberCount; // Candidate numeric suffix for this tile's files.
    int nDataFormat = Global::mSettingsGeneral["StorageFormat"].toInt(); // 0 processed, 1 raw, 2 both.

    // Processed output requires preview processing; refuse incompatible no-preview formats.
    if (ui->checkBoxNoPreview->isChecked() && (nDataFormat == 0 || nDataFormat == 2))
    {
        QMessageBox::warning(this, "Record", "To save processed images, you must uncheck \"Do not show processed images\".");
        return;
    }

    // A manual press defines whether this new session uses repeated external TTL tile orchestration.
    if (bManualStart)
    {
        m_bExternalTtlSessionActive = IsExternalTtlRecording();
        // Snapshot naming settings and position this manual Record session's first tile.
        m_recordingFileNamer.Configure(
            Global::mSettingsGeneral["FileNameTemplate"].toString(),
            Global::mSettingsGeneral["TilesInTiling1"].toInt(),
            Global::mSettingsGeneral["TilesInTiling2"].toInt(),
            Global::mSettingsGeneral["AcquisitionLabels"].toString());
        if (!StartRecordingPosition(&m_bClearStartOverride))
        {
            m_dataSource->SetRecording(false);
            ui->widgetView->setProperty("IsRecording", false);
            m_bExternalTtlSessionActive = false;
            return;
        }
        // A manual Record request starts a fresh optional metadata document. Automatic tile/volume
        // rearms append entries to this list and atomically rewrite the same JSON path when enabled.
        m_recordingManifestPath.clear();
        m_recordingSessionUnits.clear();
        // Ensure the source's internal trigger gate is open for the first tile.
        if (m_bExternalTtlSessionActive)
            m_dataSource->SetExternalTriggerEnabled(true);
    }
    // Reset the two-sided source/recorder barrier before every external tile.
    if (m_bExternalTtlSessionActive)
    {
        m_bExternalTtlSourceStopped = false;
        m_bExternalTtlCompletionRequested = false;
        m_bExternalTtlRearmPending = false;
    }

//    qDebug() << m_dataHandler->GetCurrentSourceFrame();
    QVariantMap map = Global::mSettingsScanPattern; // Mutable recorder/source settings snapshot.
    QStringList keys = Global::mSettingsGeneral.keys(); // General keys copied into the snapshot.
    foreach (QString key, keys)
        map[key] = Global::mSettingsGeneral[key];
    // Add an explicit generic frame target only when its GUI checkbox is checked.
    if (Global::mSettingsRecording["StopRecordingByFrame"].toBool())
        map["FrameTarget"] = Global::mSettingsRecording["NumberOfFrames"].toInt();
    int nScanMode = Global::ptr()->GetScanMode(); // Authoritative mode for geometry/file behavior.
    // A 1D recording contains exactly one lateral sample for either angle.
    if (nScanMode == Global::Mode1D){
        map["SizeX"] = 1;
        map["SizeX2"] = 1;
    }
    QString prefix = Global::mSettingsGeneral["DatasetFolder"].toString() + "/"; // Output directory.
    // Normalize to Windows separators for legacy writer/file enumeration calls.
    prefix.replace("/", "\\");

    // Changing dataset folders restarts suffix discovery instead of carrying another folder's number.
    if (prefix != last_prefix)
    {
        nNum = -1;
        last_prefix = prefix;
    }
    // Short spectral outputs plus filenames.csv are the persistent sequence authority. The CSV keeps
    // numbers of deleted spectral files reserved, so a number is never reused in a dataset folder.
    if (nNum <0)
        nNum = RecordingFileNamer::FindLastRecordedNumber(
            Global::mSettingsGeneral["DatasetFolder"].toString());
    nNum++; // Reserve the next suffix after the highest discovered/previous number.
    m_nFileNumberCount = nNum; // Persist suffix for the next automatically rearmed tile.
    last_save = QDateTime::currentMSecsSinceEpoch(); // Retain this session's start timestamp.

    map["DualSource"] = m_dataSource->IsDualSourceOn();
    map["OutputCombinedOnly"] = m_dataSource->GetOutputCombinedOnly();
    map["SecondCamera"] = m_dataSource->IsSourceOn(1);
    map["AutoStop3D"] = Global::mSettingsScanPattern["AutoStop3D"];
    map["SaveComplexData"] = Global::mSettingsGeneral["SaveComplexData"];
    map["Save2DMapOnly"] = Global::mSettingsGeneral["Save2DMapOnly"];

    // External TTL mode treats each request as one volume and supports finite or unlimited sessions.
    if (m_bExternalTtlSessionActive)
    {
        // A negative value represents an unlimited TTL-driven session. The
        // checked GUI limit remains available for finite tile sequences.
        if (bManualStart)
        {
            m_nVolumesToSave =
                Global::mSettingsRecording["StopRecordingByVolume"].toBool()
                ? Global::mSettingsRecording["NumberOfVolumes"].toInt()
                : -1;
        }
    }
    // Non-TTL 3D auto-record preserves the existing finite multi-volume behavior.
    else if (nScanMode == Global::Mode3D && Global::mSettingsRecording["StopRecordingByVolume"].toBool())
    {
        if (bManualStart)
            m_nVolumesToSave = Global::mSettingsRecording["NumberOfVolumes"].toInt();
    }
    else
        // Zero disables automatic volume repetition outside an active unlimited TTL session.
        m_nVolumesToSave = 0;

    // Y-oriented 2D acquisition stores its line count in the recorder's X dimension.
    if (nScanMode == Global::Mode2D && map["ScanY"].toBool())
    {
        map["SizeX"] = map["SizeY"];
        map["SizeX2"] = map["SizeY"];
    }

    int nBScanRepeats = (Global::Mode3D ? Global::mSettingsAveraging["BScanAveraging"].toInt():1); // Repeat count used by output layout.
    // Repeated B-scans do not support the complex-output layout in this implementation.
    if (nBScanRepeats > 1)
        map["SaveComplexData"] = false;
    keys = Global::mSettingsAveraging.keys();
    foreach (QString key, keys)
        map[key] = Global::mSettingsAveraging[key];

    UpdateSecondAngleInfo(map);

    QString fn_extra; // Optional network-supplied filename prefix such as mosaic tile metadata.
    if (m_client->IsConnected())
        fn_extra = m_client->property("filename_string").toString();

    // Normalize mosaic metadata to its first four underscore-separated fields.
    if (fn_extra.contains("mosaic_"))
    {
        QStringList strs = fn_extra.split("_", Qt::SkipEmptyParts); // Mosaic name components.
        if (strs.size() >= 4)
            fn_extra = strs.mid(0,4).join("_");
    }

    if (bManualStart)
    {
        int plannedUnits = 1;
        if ((m_bExternalTtlSessionActive || nScanMode == Global::Mode3D) &&
            Global::mSettingsRecording["StopRecordingByVolume"].toBool())
        {
            plannedUnits = qMax(1, Global::mSettingsRecording["NumberOfVolumes"].toInt());
        }
        else if (m_bExternalTtlSessionActive)
        {
            const int configuredTiles =
                Global::mSettingsGeneral["TilesInTiling1"].toInt() +
                Global::mSettingsGeneral["TilesInTiling2"].toInt();
            if (configuredTiles > 0)
                plannedUnits = configuredTiles;
        }

        const QStringList collisions = FindRecordingNameCollisions(
            Global::mSettingsGeneral["DatasetFolder"].toString(),
            nDataFormat,
            map["Save12BitRaw"].toBool(),
            map["Compression"].toBool(),
            nNum,
            plannedUnits);
        if (!collisions.isEmpty())
        {
            // Leave the acquisition idle and allow the corrected template to reuse this number.
            m_nFileNumberCount = nNum - 1;
            m_dataSource->SetRecording(false);
            ui->widgetView->setProperty("IsRecording", false);
            m_bExternalTtlSessionActive = false;
            ShowRecordingNameCollisions(collisions);
            return;
        }
        // A one-time Start at Slice applies to this session only; turn Continue from csv file back
        // on and persist it now so a crash cannot replay the override on the next launch.
        if (m_bClearStartOverride)
        {
            Global::mSettingsGeneral["ContinueFromCsv"] = true;
            Global::mSettingsGeneral["StartChunk"] = 1;
            QSettings().setValue("Settings/General", Global::mSettingsGeneral);
            m_bClearStartOverride = false;
        }
    }

    // Reserve this tile's slice/tiling position once, even when the storage format writes two files.
    const RecordingFileNames tileNames = m_recordingFileNamer.NextFileNames(
        nDataFormat,
        map["Save12BitRaw"].toBool());
    qDebug() << "Recording position: slice" << tileNames.sliceNumber
             << tileNames.acquisitionLabel << "tile" << tileNames.chunkNumber;

    // Resolve every output path before starting either recorder. When JSON output is enabled, the
    // first selected output fixes the directory and stable filename for the run's compact manifest.
    QString processedOutputPath;
    QString spectralOutputPath;
    if (nDataFormat == SettingsGeneral::Processed ||
        nDataFormat == SettingsGeneral::SpectralAndProcessed)
    {
        // Data files are always numbered; the template only names the filenames.csv descname.
        processedOutputPath = QString("%1spectral_%2_processed.nii")
                                  .arg(prefix)
                                  .arg(nNum, 4, 10, QChar('0'));
    }
    if (nDataFormat == SettingsGeneral::Spectral ||
        nDataFormat == SettingsGeneral::SpectralAndProcessed)
    {
        spectralOutputPath = QString("%1spectral_%2.%3")
                                 .arg(prefix)
                                 .arg(nNum, 4, 10, QChar('0'))
                                 .arg(map["Save12BitRaw"].toBool() ? "raw" : "nii");
    }

    const bool writeRecordingJson =
        Global::mSettingsGeneral.value("WriteRecordingJson", true).toBool();
    if (!writeRecordingJson)
    {
        // Prevent a disabled automatic rearm from reusing metadata state from an earlier volume.
        m_recordingManifestPath.clear();
        m_recordingSessionUnits.clear();
    }
    if (writeRecordingJson)
    {
        // Retain one flattened settings snapshot internally. The JSON writer selects only the compact
        // geometry and en-face fields needed for reconstruction rather than serializing this map.
        QVariantMap effectiveSettings = map;
        effectiveSettings.unite(Global::mSettingsProcessing);
        effectiveSettings.unite(Global::mSettingsFocusDepth);
        const int objectiveIndex = m_panelObjectives->GetCurrentObjective();
        effectiveSettings["Objective"] = objectiveIndex;
        effectiveSettings["ScanMode"] = nScanMode;
        effectiveSettings["DataSourceName"] = m_panelDataSource->GetCurrentSource();
        effectiveSettings["ExternalTriggerEnabled"] = m_dataSource->GetExternalTrigger();
        effectiveSettings["PrimarySourceEnabled"] = m_dataSource->IsSourceOn(0);
        effectiveSettings["SecondarySourceEnabled"] = m_dataSource->IsSourceOn(1);
        effectiveSettings["CombinedSourceOutputOnly"] =
            m_dataSource->GetOutputCombinedOnly();
        effectiveSettings["SourceType"] =
            (qobject_cast<Telesto2*>(m_dataSource) ||
             qobject_cast<DualCamera*>(m_dataSource) ||
             qobject_cast<DualCameraMonkey*>(m_dataSource) ||
             qobject_cast<SweptSourceDigitizer*>(m_dataSource)) ? 1 : 0;

        const QString primaryOutputPath = !processedOutputPath.isEmpty()
                                              ? processedOutputPath : spectralOutputPath;
        const QFileInfo primaryOutputInfo(primaryOutputPath);
        // The first output fixes the session manifest name. Later automatic volumes keep this path even
        // though their NIfTI/raw filenames advance to new chunks or tile numbers.
        if (m_recordingManifestPath.isEmpty())
        {
            const QString portableSessionTimestamp =
                QDateTime::currentDateTimeUtc().toString("yyyyMMdd'T'HHmmsszzz'Z'");
            m_recordingManifestPath = primaryOutputInfo.absolutePath() +
                                      "/recording_session_" + portableSessionTimestamp + ".json";
        }

        QVariantMap recordingUnit;
        recordingUnit["effective_settings"] = effectiveSettings;
        QVariantList prospectiveSessionUnits = m_recordingSessionUnits;
        prospectiveSessionUnits.append(recordingUnit);

        QString manifestError;
        QVariantMap liveProcessingState;
        const bool stateCaptured = QMetaObject::invokeMethod(
            m_dataProcessors,
            "GetReconstructionState",
            Qt::BlockingQueuedConnection,
            Q_RETURN_ARG(QVariantMap, liveProcessingState));
        if (!stateCaptured)
            manifestError = "Could not capture the live processor state for the scan manifest.";
        if (!stateCaptured ||
            !ScanMetadataWriter::Write(m_recordingManifestPath,
                                       nScanMode,
                                       liveProcessingState,
                                       prospectiveSessionUnits,
                                       &manifestError))
        {
            // Do not create image data that lacks the metadata and calibration needed to interpret it.
            qWarning() << manifestError;
            m_dataSource->SetRecording(false);
            ui->widgetView->setProperty("IsRecording", false);
            m_bExternalTtlSessionActive = false;
            QMessageBox::critical(this, "Record", manifestError);
            return;
        }
        // Commit the in-memory session list only after the prospective JSON was safely replaced.
        m_recordingSessionUnits = prospectiveSessionUnits;
    }

    // Log each selected output only after completion, when its filesystem creation time exists.
    const QStringList outputPaths = QStringList()
        << processedOutputPath << spectralOutputPath;
    foreach (const QString& outputPath, outputPaths)
    {
        if (outputPath.isEmpty())
            continue;
        QVariantMap pendingMapping;
        pendingMapping["json"] = writeRecordingJson
                                     ? QFileInfo(m_recordingManifestPath).fileName()
                                     : QString();
        pendingMapping["log_on_recorder_stop"] =
            outputPath == processedOutputPath &&
            nScanMode != Global::Mode3D &&
            !map["Compression"].toBool();
        pendingMapping["descname"] = outputPath == processedOutputPath
                                         ? tileNames.processedDescName
                                         : tileNames.spectralDescName;
        pendingMapping["number"] = nNum;
        // Slice/tiling positions exist only when Tiles in Tiling 1 is configured.
        if (m_recordingFileNamer.UsesTilings())
        {
            pendingMapping["slice"] = tileNames.sliceNumber;
            pendingMapping["acq"] = tileNames.acquisitionLabel;
            pendingMapping["tile"] = tileNames.chunkNumber;
        }
        const QString mappingKey =
            QDir::cleanPath(QFileInfo(outputPath).absoluteFilePath()).toLower();
        m_pendingFileMappings[mappingKey] = pendingMapping;
        // MapProcessor names its outputs `<processed name>_<map>.nii`; keep this tile's fields so
        // those rows get the same number, slice, acquisition and tile as their parent volume.
        if (outputPath == processedOutputPath && nScanMode == Global::Mode3D &&
            mappingKey.endsWith(".nii"))
            m_mapOutputParents[mappingKey.left(mappingKey.size() - 4)] = pendingMapping;
    }

    // Record the running scan when Record joins one; otherwise only the scan started below, whose
    // ID is newer than any earlier scan's frames still draining from the processors.
    const qlonglong minimumScanId =
        m_bScanning ? m_dataSource->GetScanId() : m_dataSource->GetScanId() + 1;
    m_bRecorderCompletionHandled = false;

    // Configure/start the processed recorder for processed-only or combined storage.
    if (nDataFormat == 0 || nDataFormat == 2)
    {
        map["RawData"] = false;
        map["Filename"] = processedOutputPath;
        qDebug() << map["Filename"].toString();
        m_dataRecorder->SetDataInfo(map);
        m_dataRecorder->SetStartFrame(m_dataHandler->GetCurrentSourceFrame()+1);
        m_dataRecorder->SetMinimumScanId(minimumScanId);
        m_dataRecorder->Start();
        if (m_dataRecorder->IsRecording())
            ++m_nRecorderOutputsPending; // Settled by exactly one OutputSettled signal.

        connect(m_dataHandler, SIGNAL(ProcessedDataReady(const float*,int,int,qlonglong,bool)),
                m_dataRecorder, SLOT(OnProcessedDataAvailable(const float*,int,int,qlonglong,bool)),
                Qt::ConnectionType(Qt::UniqueConnection|Qt::QueuedConnection));
    }
    // Configure/start the raw recorder for raw-only or combined storage.
    if (nDataFormat == 1 || nDataFormat == 2)
    {
        map["RawData"] = true;
        map["Filename"] = spectralOutputPath;
        qDebug() << map["Filename"].toString();
        m_rawdataRecorder->SetDataInfo(map);
        m_rawdataRecorder->SetStartFrame(m_dataHandler->GetCurrentSourceFrame()+1);
        m_rawdataRecorder->SetMinimumScanId(minimumScanId);
        m_rawdataRecorder->Start();
        if (m_rawdataRecorder->IsRecording())
            ++m_nRecorderOutputsPending; // Settled by exactly one OutputSettled signal.
//        connect(m_dataSource, SIGNAL(DataAvailable(const qint16*,int,int)),
//                m_rawdataRecorder, SLOT(OnSourceDataAvailable(const qint16*,int,int)), Qt::UniqueConnection);
        connect(m_dataHandler, SIGNAL(SourceDataBufferReady(const qint16*,int,int,qlonglong)),
                m_rawdataRecorder, SLOT(OnSourceDataAvailable(const qint16*,int,int,qlonglong)),
                Qt::ConnectionType(Qt::UniqueConnection|Qt::QueuedConnection));
    }
//    qDebug() << "**************start " << QDateTime::currentDateTime();
    m_bRecording = true; // Recorders are configured and should participate in stop/completion logic.
    // If no preview scan exists, start acquisition now; external mode will wait for request LOW.
    // Clear the display's recording property after source completion.
    if (!m_bScanning)
        OnScan(false);

    // A new manual session clears stale transfer jobs and snapshots automatic-transfer availability.
    if (bManualStart)
    {
        m_clientFileTransfer->ClearQueue();
        m_bAutoTransferData =  m_clientFileTransfer->IsConnected();
    }
}

/// Stops source and recorders, cancelling automatic TTL rearm for a manual request.
/// @param bManual True for operator/client Stop; false for internal end-of-tile coordination.
void MainWindow::OnStop(bool bManual)
{
    qDebug() << "******stop requested " << QDateTime::currentDateTime();
    m_timerElapsed.start(); // Start timing the interval until any subsequent Record request.
    // Manual Stop invalidates every external session/barrier flag before worker shutdown begins.
    if (bManual)
    {
        m_bExternalTtlSessionActive = false;
        m_bExternalTtlSourceStopped = false;
        m_bExternalTtlCompletionRequested = false;
        m_bExternalTtlRearmPending = false;
        // Tell the concrete source to interrupt request/reset polling and mark completion invalid.
        if (SweptSourceDigitizer* source =
                qobject_cast<SweptSourceDigitizer*>(m_dataSource))
        {
            source->CancelExternalVolume();
        }
    }
    // Stop acquisition first, then disconnect and stop both recorder paths.
    StopDataSource(bManual);
    StopRecorder(bManual);
}

/// Requests cooperative source termination.
/// @param bManual True when recorder ownership of source data should be released immediately.
void MainWindow::StopDataSource(bool bManual)
{
    // Manual stop means there will be no recorder-completion cleanup callback for this session.
    if (bManual)
        m_dataSource->SetRecording(false);

    // Set the source's cooperative stop flag; its worker loop performs physical shutdown.
    m_dataSource->Stop();
}

/// Disconnects frame delivery, closes both recorders, and resets manual-session state.
/// @param bManual True when the user/client explicitly ended the whole recording session.
void MainWindow::StopRecorder(bool bManual)
{
    // Manual stop resets finite-repeat accounting, numbering, and focus-output state.
    if (bManual)
    {
        m_nVolumesToSave = 0;
        m_nFileNumberCount = -1;
        m_b3DFocusing = false;
        m_dataRecorder->SetOutputFocus(false);
    }

    // Stop new processed/raw frame deliveries before closing their destination writers.
    disconnect(m_dataHandler, SIGNAL(ProcessedDataReady(const float*,int,int,qlonglong,bool)),
               m_dataRecorder, SLOT(OnProcessedDataAvailable(const float*,int,int,qlonglong,bool)));
    disconnect(m_dataHandler, SIGNAL(SourceDataBufferReady(const qint16*,int,int,qlonglong)),
               m_rawdataRecorder, SLOT(OnSourceDataAvailable(const qint16*,int,int,qlonglong)));
    m_dataHandler->Stop(); // Reject queued incoming raw and processed frames.
    // Finalize both writers; each recorder independently updates its `IsRecording()` state.
    m_dataRecorder->Stop();
    m_rawdataRecorder->Stop();
    m_bRecording = false; // MainWindow no longer considers recorder orchestration active.
    qDebug() << "Recorder stopped";
}

/// Ensures a source channel is active, configures reference processing, and starts acquisition.
void MainWindow::OnReference()
{
    // Guarantee reference capture has at least one enabled hardware input.
    if (!m_dataSource->IsSourceOn(0) && !m_dataSource->IsSourceOn(1))
    {
        m_dataSource->SetSource0(true);
        m_panelDataSource->UpdateCameraSettings(m_dataSource);
    }
    QVariantMap map = Global::mSettingsScanPattern; // Geometry snapshot extended for reference mode.
    map["ProcessMode"] = DataProcessor::PM_Reference;
    // Start handler/source only when source-specific settings are accepted.
    if (UpdateScanInfo(map))
    {
        m_dataHandler->Start();
        m_dataSource->Scan(Global::ptr()->GetScanMode());
        m_bScanning = true;
    }
}

/// Copies one panel edit into global state and updates affected live pipeline settings.
/// @param name Key identifying the edited setting; empty for whole-panel/objective refreshes.
void MainWindow::OnSettingChanged(const QString &name)
{
    // Identify the emitting panel so only its corresponding global settings map is modified.
    if (sender() == m_panelAveraging)
    {
        Global::mSettingsAveraging = m_panelAveraging->GetSettings();
    }
    else if (sender() == m_panelProcessing)
    {
        Global::mSettingsProcessing[name] = m_panelProcessing->GetSettings().value(name);
        if (name == "DispersionFactor")
        {
            m_dataProcessors->SetDispersionCoefficient(Global::mSettingsProcessing["DispersionFactor"].toDouble());
        }
        else if (name == "SpectralShaping" || name == "ApodizationWindow")
        {
            m_dataProcessors->SetSpectralShaping(Global::mSettingsProcessing["SpectralShaping"].toBool(),
                    Global::mSettingsProcessing["ApodizationWindow"].toInt());
        }
        else if (name == "AlineJitterCorrection")
        {
            m_dataProcessors->SetAlineJitterCorrection(
                Global::mSettingsProcessing["AlineJitterCorrection"].toBool());
        }

    }
    else if (sender() == m_panelRecording)
    {
        Global::mSettingsRecording[name] = m_panelRecording->GetSettings().value(name);
    }
    else if (sender() == m_panelScanPattern)
    {
        Global::mSettingsScanPattern =  m_panelScanPattern->GetSettings();
        if (name == "SizeX" || name == "PixelSizeX" || name == "FovX" || name == "SizeX2" || name == "PixelSizeX2" || name == "FovX2")
        {
            UpdateScanInfo(Global::mSettingsScanPattern);
        }
        else if (name == "ScanY")
        {
            m_dataSource->SetScanY(Global::mSettingsScanPattern["ScanY"].toBool());
        }
    }
    else if (sender() == m_panelObjectives)
    {
        UpdateScanInfo(Global::mSettingsScanPattern);
    }
    else if (sender() == m_panelFocusDepth)
    {
        Global::mSettingsFocusDepth[name] = m_panelFocusDepth->GetSettings().value(name);
    }
}

/// Applies one scan-settings snapshot to source, processors, handler, and display widgets.
/// @param info_in Base map assembled by scan/record orchestration.
/// @return False only when the selected source rejects hardware-specific settings.
bool MainWindow::UpdateScanInfo(const QVariantMap& info_in)
{
    QVariantMap info = info_in; // Mutable copy extended without changing the caller's map.
    QStringList keys = Global::mSettingsAveraging.keys(); // Averaging keys merged into every worker.
    // Copy current averaging settings over any stale values in the incoming snapshot.
    foreach (QString key, keys)
        info[key] = Global::mSettingsAveraging[key];
    info["Objective"] = m_panelObjectives->GetCurrentObjective();
    info["DualSource"] = m_dataSource->IsDualSourceOn();
    info["OutputCombinedOnly"] = m_dataSource->GetOutputCombinedOnly();
    info["SecondCamera"] = m_dataSource->IsSourceOn(1);
    // Classify swept/dual real sources as source type 1; simulators/IMAQ use type 0.
    if (qobject_cast<Telesto2*>(m_dataSource) ||
        qobject_cast<DualCamera*>(m_dataSource) ||
        qobject_cast<DualCameraMonkey*>(m_dataSource) ||
        qobject_cast<SweptSourceDigitizer*>(m_dataSource))
        info["SourceType"] = 1;
    else
        info["SourceType"] = 0;

    int nScanMode = Global::ptr()->GetScanMode(); // Authoritative mode for geometry transformation.
    // One-dimensional acquisition always requests one lateral position.
    if (nScanMode == Global::Mode1D)
        info["SizeX"] = 1;
    // Phase correction concatenates two lateral directions and therefore doubles X samples.
    if (nScanMode == Global::PhaseCorrection)
    {
        info["PhaseCorrection"] = true;
        info["SizeX"] = info["SizeX"].toInt() * 2;
    }
    // A Y-oriented 2D scan uses SizeY as its emitted fast-axis frame width.
    if (nScanMode == Global::Mode2D && info["ScanY"].toBool())
    {
        info["SizeX"] = info["SizeY"];
    }
    int nBScanRepeats = (Global::Mode3D ? Global::mSettingsAveraging["BScanAveraging"].toInt():1); // Legacy repeat selection expression.
    int nSizeX = info["SizeX"].toInt(); // Final lateral width after mode transformation.
    info["SaveComplexData"] = Global::mSettingsGeneral["SaveComplexData"];
    // Force complex dual-source data for recorded 3D polarization processing.
    if (m_bRecording && info.value("DualSource").toBool() && nScanMode == Global::Mode3D)
        info["SaveComplexData"] = true;
    // Disable complex output for preview or repeated-B-scan layouts.
    if (!m_bRecording || nBScanRepeats > 1)
        info["SaveComplexData"] = false;

    // Configure every pipeline stage only for a positive frame width.
    if (nSizeX > 0)
    {
        // Source validation must succeed before downstream buffers adopt this layout.
        if (!m_dataSource->SetScanInfo(info))
            return false;
        // Give processing, ownership, and display widgets the identical geometry snapshot.
        m_dataProcessors->SetDataInfo(info);
        m_dataHandler->SetDataInfo(info);
        ui->widgetView->SetDataInfo(info);
        ui->widget1DView->SetDataInfo(info);
        m_dataHandler->SetSizeZ(info["SizeZ"].toInt());
    }

    // Apply spectral shaping even when SizeX is zero, preserving existing processing behavior.
    m_dataProcessors->SetSpectralShaping(info["SpectralShaping"].toBool(), info["ApodizationWindow"].toInt());

    // Default A-line jitter correction to true
    m_dataProcessors->SetAlineJitterCorrection(info["AlineJitterCorrection"].toBool());
    return true;

    

}

/// Cancels any external session and displays a source/processor error.
/// @param msg Human-readable diagnostic supplied by the failing component.
void MainWindow::OnError(const QString &msg)
{
    const bool cancelExternalSource = m_bExternalTtlSessionActive; // Snapshot before clearing session.
    // Always close active recorders on source/processing failures. Otherwise an eagerly/lazily
    // opened working file can retain its handle and never reach finalization or cleanup.
    if (m_bRecording || m_dataRecorder->IsRecording() || m_rawdataRecorder->IsRecording())
        StopRecorder(false);
    // Prevent future barrier/rearm callbacks from continuing the failed external session.
    m_bExternalTtlSessionActive = false;
    m_bExternalTtlSourceStopped = false;
    m_bExternalTtlCompletionRequested = false;
    m_bExternalTtlRearmPending = false;
    // Interrupt source handshake waits and stop acquisition when failure occurred in TTL mode.
    if (cancelExternalSource)
    {
        if (SweptSourceDigitizer* source =
                qobject_cast<SweptSourceDigitizer*>(m_dataSource))
        {
            source->CancelExternalVolume();
        }
        StopDataSource(false);
    }
    // Present the supplied failure in the reusable non-modal critical dialog.
    m_dlgMessage->setText(msg);
    m_dlgMessage->show();
}

/// Shows/hides the 1D view and connects only the data route needed while visible.
/// @param bShow Desired visibility state from the checkbox.
void MainWindow::OnCheckboxShow1DView(bool bShow)
{
    ui->widget1DView->setVisible(bShow);
    m_bShow1DView = bShow;
    if (bShow)
        connect(m_dataHandler, SIGNAL(OneDDataReady(const qint16*,const float*,int,int)),
                    ui->widget1DView, SLOT(SetData(const qint16*,const float*,int,int)), Qt::UniqueConnection);
    else
        disconnect(m_dataHandler, SIGNAL(OneDDataReady(const qint16*,const float*,int,int)),
                   ui->widget1DView, SLOT(SetData(const qint16*,const float*,int,int)));
}

/// Shows or hides the derived-map window.
/// @param bShow Desired visibility state.
void MainWindow::OnCheckboxShowMapView(bool bShow)
{
    m_viewMaps->setVisible(bShow);
}

/// Starts 3D focus recording or the non-3D live focus processing mode.
void MainWindow::OnFocus()
{
    if (Global::ptr()->GetScanMode() == Global::Mode3D)
    {
        m_b3DFocusing = true;
        OnScan();
    }
    else
        DoScan(DataProcessor::PM_Focus, false);
}

/// Starts acquisition using the depth-measurement processor mode without cache recording.
void MainWindow::OnDepthMeasurement()
{
    DoScan(DataProcessor::PM_DepthMeasurement, false);
}

/// Handles one recorder completion and advances volume repetition or the external TTL barrier.
void MainWindow::OnRecorderStopped()
{
    // Wait until both recorder objects report they are no longer accepting frames.
    if (!m_dataRecorder->IsRecording() && !m_rawdataRecorder->IsRecording())
    {
        // Both recorders' Stopped signals are queued. When both recorders finish before the first
        // is delivered, both calls get here; outside TTL mode only the first may count the volume
        // and schedule the next recording (TTL mode has its own barrier below).
        if (!m_bExternalTtlSessionActive)
        {
            if (m_bRecorderCompletionHandled)
                return;
            m_bRecorderCompletionHandled = true;
        }

        // Non-3D uncompressed processed output has no specialized saved-file signal.
        const QStringList pendingKeys = m_pendingFileMappings.keys();
        foreach (const QString& pendingKey, pendingKeys)
        {
            if (m_pendingFileMappings.value(pendingKey)
                    .value("log_on_recorder_stop").toBool())
            {
                LogCompletedRecordingFile(pendingKey);
            }
        }

        // Disconnect deliveries and close both writers after the last recorder finishes.
        StopRecorder(false);

        // External sessions coordinate recorder completion with independent source cleanup.
        if (m_bExternalTtlSessionActive)
        {
            // Process the recorder half only once even if two Stopped signals arrive.
            if (!m_bExternalTtlCompletionRequested)
            {
                m_bExternalTtlCompletionRequested = true; // Satisfy recorder half of barrier.
                // Decrement only finite positive limits; negative represents unlimited acquisition.
                if (m_nVolumesToSave > 0)
                    --m_nVolumesToSave;

                qDebug() << "External TTL tile saving completed; remaining limit="
                         << m_nVolumesToSave;

                // Recorder completion is needed when Record was pressed during
                // an existing preview and the source had no frame target.
                // If source is still running, tell SweptSourceDigitizer the tile is complete.
                if (!m_bExternalTtlSourceStopped)
                {
                    SweptSourceDigitizer* source = // Null unless active source supports this TTL API.
                        qobject_cast<SweptSourceDigitizer*>(m_dataSource);
                    if (source)
                        source->CompleteExternalVolume();
                    else
                        StopDataSource(false);
                }
            }

            // Rearm immediately only if source cleanup/reset has also completed.
            TryRearmExternalTtlRecording();
            return;
        }

        int nScanMode = Global::ptr()->GetScanMode(); // Mode used by legacy non-TTL repetition.
        if (nScanMode == Global::Mode3D) // && Global::mSettingsRecording["StopRecordingByVolume"].toBool())
        {
            qDebug() << "volumes to save" << m_nVolumesToSave;
            // Local finite-volume mode decrements and schedules another recording while positive.
            if (!m_client->IsConnected())
            {
                m_nVolumesToSave--;
                if (m_nVolumesToSave > 0)
                {
                    QTimer::singleShot(200, this, SLOT(OnAutoRecord()));
                }
            }
            else
            {
                if (m_bScanRequestedFromClient)
                {
                    m_bScanRequestedFromClient = false;
                    QTimer::singleShot(200, this, SLOT(OnAutoRecord()));
                }
            }
            qDebug() << "saving completed";
        }
    }

    // send msg
//    QThread::msleep(4000);
//    system("E:\\src\\OCTAcquisition\\send_OCTdone.exe r");
}

/// Handles source hardware cleanup completion and advances the external TTL rearm barrier.
void MainWindow::OnDataSourceStopped()
{
    // External mode treats this signal as proof that response LOW/reset HIGH handling returned.
    if (m_bExternalTtlSessionActive)
    {
        // DoStop() has halted imaging, driven the response LOW, and observed
        // movement request HIGH before this signal is emitted.
        m_bScanning = false; // Permit the next `OnRecord(false)` to start a new scan.
        m_bRecording = false; // Current tile's recording orchestration has ended.
        m_bExternalTtlSourceStopped = true; // Satisfy source half of the rearm barrier.
        qDebug() << "External TTL tile acquisition completed";
        TryRearmExternalTtlRecording();
        return;
    }

    int nScanMode = Global::ptr()->GetScanMode(); // Mode for legacy non-TTL post-scan behavior.
    if (nScanMode == Global::Mode3D) // && Global::mSettingsRecording["StopRecordingByVolume"].toBool())
    {
        // Legacy finite-volume repetition temporarily gates triggering until the final volume.
        if (m_nVolumesToSave-1 > 0)
        {
            m_dataSource->SetExternalTriggerEnabled(false);
        }
        else
        {
            m_dataSource->SetExternalTriggerEnabled(true);
            m_dataSource->SetRecording(false);
            m_dataSource->PostRecordingCleanUp();
        }
        // A remote acquisition error repeats the current numbered volume after a delay.
        if (m_dataSource->GetErrorOccurred() && m_client->IsConnected())
        {
            // error occurred, re-scan current volume"
            StopRecorder(false);
            qDebug() << "repeating last scan";
            m_nFileNumberCount--;
            m_recordingFileNamer.RetryLastTile(); // Reuse the failed custom chunk on the retry.
            QTimer::singleShot(3000, this, SLOT(RepeatLastScan()));
            return;
        }
        qDebug() << "scan completed";
        if (m_client->IsConnected())
        {
           m_client->SendMessage("scan completed");
        }
    }
}

/// Handles the stream handler's generic SizeY-derived frame boundary.
void MainWindow::OnDataSourceMaxFrameReached()
{
    // Only 3D acquisition treats SizeY as a volume boundary.
    if (Global::ptr()->GetScanMode() != Global::Mode3D)
        return;

    // Suppress duplicate queued boundary signals for the same scan.
    if (!m_bMaxFrameReached)
    {
        // SweptSourceDigitizer owns the external tile frame target. The generic
        // SizeY limit would truncate tiles that use B-scan/A-scan averaging.
        if (m_bExternalTtlSessionActive && IsExternalTtlRecording())
            return;

        qDebug() << "Max frame reached";
        m_bMaxFrameReached = true;
        StopDataSource(false);
    }
}

/// Reports whether current state selects the swept-source 3D external-trigger protocol.
/// @return True only for 3D + SweptSourceDigitizer + checked External Trigger.
bool MainWindow::IsExternalTtlRecording() const
{
    return Global::ptr()->GetScanMode() == Global::Mode3D &&
           qobject_cast<SweptSourceDigitizer*>(m_dataSource) &&
           m_dataSource->GetExternalTrigger();
}

/// Starts the next external tile only after source cleanup and every recorder have completed.
void MainWindow::TryRearmExternalTtlRecording()
{
    // Source and recorder completion arrive from different worker threads.
    // Whichever arrives second schedules exactly one fresh tile run.
    // Return until every barrier predicate is true and no rearm callback is already queued.
    if (!m_bExternalTtlSessionActive ||
        m_bExternalTtlRearmPending ||
        !m_bExternalTtlSourceStopped ||
        !m_bExternalTtlCompletionRequested ||
        m_dataRecorder->IsRecording() ||
        m_rawdataRecorder->IsRecording())
    {
        return;
    }

    // Source failure permanently ends automatic rearming for this session.
    if (m_dataSource->GetErrorOccurred())
    {
        m_bExternalTtlSessionActive = false;
        return;
    }

    // Zero is a completed finite limit. Negative means the GUI volume limit
    // was unchecked, so remain armed until manual Stop or an error.
    if (m_nVolumesToSave == 0)
    {
        m_bExternalTtlSessionActive = false;
        m_dataSource->SetRecording(false);
        m_dataSource->PostRecordingCleanUp();
        qDebug() << "External TTL finite tile limit completed";
        return;
    }

    // The next tile may not start scanning until the previous tile's files are closed and the
    // background saving backlog is small (see TileSavesPending). Recorder and compression
    // completions retry this function directly; map processors are polled.
    if (TileSavesPending())
    {
        // A backlog that never drains ends the session instead of scanning on unsaved data.
        const qint64 saveTimeoutMs = 120000;
        if (!m_timerSaveWait.isValid())
            m_timerSaveWait.start();
        if (m_timerSaveWait.elapsed() > saveTimeoutMs)
        {
            m_timerSaveWait.invalidate();
            m_bExternalTtlSessionActive = false;
            m_dataSource->SetRecording(false);
            m_dataSource->PostRecordingCleanUp();
            const QString message = QString(
                "Recording stopped: the previous tile's data was not saved within %1 s, so the "
                "next tile was not started.").arg(saveTimeoutMs / 1000);
            qWarning() << message;
            m_dlgMessage->setText(message);
            m_dlgMessage->show();
            return;
        }
        if (!m_bSaveWaitPollPending)
        {
            m_bSaveWaitPollPending = true;
            QTimer::singleShot(50, this, [this]()
            {
                m_bSaveWaitPollPending = false;
                TryRearmExternalTtlRecording();
            });
        }
        return;
    }
    if (m_timerSaveWait.isValid())
    {
        qDebug() << "Saving caught up after waiting" << m_timerSaveWait.elapsed() << "ms";
        m_timerSaveWait.invalidate();
    }

    m_bExternalTtlRearmPending = true; // Guard against duplicate zero-delay callbacks.
    // Queue rearm on the GUI event loop after the current completion signal unwinds.
    QTimer::singleShot(0, this, [this]()
    {
        // A manual Stop/error may cancel the session before this queued lambda executes.
        if (!m_bExternalTtlSessionActive)
        {
            m_bExternalTtlRearmPending = false;
            return;
        }

        // Reset both barrier halves and the scheduling guard for the upcoming tile.
        m_bExternalTtlSourceStopped = false;
        m_bExternalTtlCompletionRequested = false;
        m_bExternalTtlRearmPending = false;
        qDebug() << "Re-arming external TTL recording for the next tile";
        OnRecord(false); // Create new files and start a source that waits for request LOW.
    });
}

bool MainWindow::TileSavesPending()
{
    // The next tile reuses both recorders, so their files must be closed first. Gzip compression
    // and en-face maps (3D surface finding takes seconds per tile) of earlier tiles keep running
    // in the background while the stage moves and the next tile scans, up to this many tiles
    // behind, so memory and the temp folder stay bounded when saving is slower than scanning.
    const int maxBackgroundTiles = 3;
    const int maxCompressionsPerTile = 2; // Raw and processed volumes.
    return m_nRecorderOutputsPending > 0 ||
           m_nCompressionsPending > maxBackgroundTiles * maxCompressionsPerTile ||
           m_dataRecorder->PendingMapProcessorCount() > maxBackgroundTiles;
}

void MainWindow::OnRecorderOutputSettled(const QString& filename, qlonglong frameCount)
{
    m_nRecorderOutputsPending = qMax(0, m_nRecorderOutputsPending - 1);
    // A tile that received no frames reserved a number and position but saved nothing.
    if (frameCount <= 0 && m_bExternalTtlSessionActive)
    {
        const QString message = QString(
            "Tile %1 received no frames; no file was saved and its number is skipped.")
            .arg(QFileInfo(filename).fileName());
        qWarning() << message;
        m_dlgMessage->setText(message);
        m_dlgMessage->show();
    }
    TryRearmExternalTtlRecording();
}

void MainWindow::OnCompressionQueued()
{
    ++m_nCompressionsPending;
}

void MainWindow::OnCompressionJobFinished()
{
    m_nCompressionsPending = qMax(0, m_nCompressionsPending - 1);
    TryRearmExternalTtlRecording();
}

/// Mirrors a display intensity-range change into the two editable text fields.
/// @param dMin New minimum displayed intensity.
/// @param dMax New maximum displayed intensity.
void MainWindow::OnImageWindowRangeChanged(double dMin, double dMax)
{
    // Block edit callbacks while both fields are updated programmatically.
    ui->lineEditWindowMin->blockSignals(true);
    ui->lineEditWindowMax->blockSignals(true);
    ui->lineEditWindowMin->setText(QString::number(dMin));
    ui->lineEditWindowMax->setText(QString::number(dMax));
    ui->lineEditWindowMin->blockSignals(false);
    ui->lineEditWindowMax->blockSignals(false);
}

/// Parses whichever window-level field emitted the edit and applies a valid numeric value.
void MainWindow::OnEditWindowLevel()
{
    // Handle minimum and maximum fields separately based on Qt's sender pointer.
    if (sender() == ui->lineEditWindowMin)
    {
        bool ok; // Receives whether the field contained a valid floating-point number.
        double val = ui->lineEditWindowMin->text().trimmed().toDouble(&ok); // Parsed minimum.
        if (ok)
            ui->widgetView->SetImageWindowRangeMin(val);
    }
    else if (sender() == ui->lineEditWindowMax)
    {
        bool ok; // Receives whether the maximum field parsed successfully.
        double val = ui->lineEditWindowMax->text().trimmed().toDouble(&ok); // Parsed maximum.
        if (ok)
            ui->widgetView->SetImageWindowRangeMax(val);
    }
}

/// Receives the No Preview checkbox change; acquisition reads the checkbox directly at startup.
/// @param bNoPreview New checkbox state, intentionally unused by this legacy slot.
void MainWindow::OnCheckboxNoPreview(bool bNoPreview)
{
    Q_UNUSED(bNoPreview); // Keep the signal-compatible slot without an unused-parameter warning.
}

/// Prompts for and connects the remote OCT command server.
void MainWindow::OnConnectServer()
{
    DialogConnectServer dlg(this); // Stack-owned address dialog parented to MainWindow.
    dlg.SetServerAddress(m_client->GetUrl());
    if (dlg.exec() == QDialog::Accepted)
    {
        m_client->Connect(dlg.GetServerAddress());
        connect(m_client, SIGNAL(Error(QString)), SLOT(OnConnectError(QString)), Qt::UniqueConnection);
    }
}

/// Disconnects the remote OCT command client.
void MainWindow::OnDisconnectServer()
{
    m_client->Disconnect();
}

/// Logs file-transfer errors or displays command-server connection errors.
/// @param msg Human-readable client failure.
void MainWindow::OnConnectError(const QString &msg)
{
    if (sender() == m_clientFileTransfer) // && msg.contains("unable to write", Qt::CaseInsensitive))
    {
        qDebug() << msg;
    }
    else
        QMessageBox::warning(this, "Connection Error", msg);
}

/// Prompts for and connects the background data-transfer server.
void MainWindow::OnConnectFileServer()
{
    DialogConnectServer dlg(this); // Stack-owned address dialog reused for file transfer.
    dlg.SetServerAddress(m_clientFileTransfer->GetUrl());
    if (dlg.exec() == QDialog::Accepted)
    {
        m_clientFileTransfer->Connect(dlg.GetServerAddress());
        connect(m_clientFileTransfer, SIGNAL(Error(QString)), SLOT(OnConnectError(QString)), Qt::UniqueConnection);
    }
}

/// Disconnects file transfer and drops any queued outgoing paths.
void MainWindow::OnDisconnectFileServer()
{
    m_clientFileTransfer->Disconnect();
    m_clientFileTransfer->ClearQueue();
}

/// Starts a remote-requested recording immediately or defers it until current recorders finish.
/// @param b2ndAngle True when the remote request selects second-angle geometry/output.
void MainWindow::OnScanRequestedFromClient(bool b2ndAngle)
{
    // Store transient origin/angle properties read by `UpdateSecondAngleInfo()`.
    setProperty("request_from_client", true);
    setProperty("2nd_angle", b2ndAngle);
    qDebug() << "Received scan request from stage";
    // Start now only when both file writers are idle; otherwise remember one pending request.
    if (!m_dataRecorder->IsRecording() && !m_rawdataRecorder->IsRecording())
    {
    //    qDebug() << "Scan now";
        OnRecord();
    }
    else
        m_bScanRequestedFromClient = true;
}

/// Reissues the last client scan using the angle retained in the dynamic property.
void MainWindow::RepeatLastScan()
{
    OnScanRequestedFromClient(property("2nd_angle").toBool());
}

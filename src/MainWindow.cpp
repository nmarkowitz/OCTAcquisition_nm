#include "MainWindow.h"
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
#include <QJsonDocument>
#include <QFile>

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow),
    m_bScanning(false),
    m_bRecording(false),
    m_dataSource(NULL),
    m_bShow1DView(false),
    m_nVolumesToSave(0),
    m_nFileNumberCount(-1),
    m_bAutoTransferData(false),
    m_bMaxFrameReached(false),
    m_bScanRequestedFromClient(false),
    m_bExternalTtlSessionActive(false),
    m_bExternalTtlSourceStopped(false),
    m_bExternalTtlCompletionRequested(false),
    m_bExternalTtlRearmPending(false)
{
    ui->setupUi(this);
    ui->statusBar->hide();
    ui->widget1DView->hide();
    ui->widgetPhaseView->hide();
    ui->scrollAreaToolBox->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->frame3DViewControls->hide();
    ui->checkBoxShowMIPView->hide();
//    ui->actionPhaseCorrection->setVisible(false);
    ui->actionCalibration->setVisible(false);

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
    connect(m_panelScanPattern, SIGNAL(SettingChanged(QString)), SLOT(OnSettingChanged(QString)));
    connect(m_panelAveraging, SIGNAL(SettingChanged(QString)), SLOT(OnSettingChanged(QString)));
    connect(m_panelRecording, SIGNAL(SettingChanged(QString)), SLOT(OnSettingChanged(QString)));
    connect(m_panelProcessing, SIGNAL(SettingChanged(QString)), SLOT(OnSettingChanged(QString)));
    connect(m_panelFocusDepth, SIGNAL(SettingChanged(QString)), SLOT(OnSettingChanged(QString)));
    connect(m_panelObjectives, SIGNAL(ObjectiveChanged(int)), SLOT(OnSettingChanged()));
    connect(m_panelDataSource, SIGNAL(SourceChanged(QString)), SLOT(OnDataSourceChanged(QString)));

    connect(ui->actionStop, SIGNAL(triggered()), SLOT(ResetFileNumberCount()));

    ui->actionMode1D->setData(Global::Mode1D);
    ui->actionMode2D->setData(Global::Mode2D);
    ui->actionMode3D->setData(Global::Mode3D);
    ui->actionCalibration->setData(Global::Calibration);
    ui->actionPhaseCorrection->setData(Global::PhaseCorrection);
    QActionGroup* ag = new QActionGroup(this);
    ag->addAction(ui->actionMode1D);
    ag->addAction(ui->actionMode2D);
    ag->addAction(ui->actionMode3D);
    ag->addAction(ui->actionCalibration);
    ag->addAction(ui->actionPhaseCorrection);
    ag->setExclusive(true);
    connect(ag, SIGNAL(triggered(QAction*)), this, SLOT(OnScanMode(QAction*)));

    ui->actionPlaneXZ->setData(RenderView::VP_XZ);
    ui->actionPlaneXY->setData(RenderView::VP_XY);
    ui->actionPlaneYZ->setData(RenderView::VP_YZ);
    ag = new QActionGroup(this);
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
    QTimer* timer = new QTimer( this );
    connect( timer, SIGNAL( timeout() ), this, SLOT( OnIdle() ), Qt::QueuedConnection );
    timer->start( 500 );

    m_dataHandler = new DataStreamHandler;
    m_dataHandler->moveToThread(&m_threadDataHandler);
    m_threadDataHandler.start();
    connect(m_dataHandler, SIGNAL(DisplayDataReady(const float*,int,int)), ui->widgetView, SLOT(OnDataReady(const float*,int,int)),
            Qt::ConnectionType(Qt::UniqueConnection | Qt::QueuedConnection));

    m_dataProcessors = new DataProcessors;
    m_dataProcessors->moveToThread(&m_threadDataProcessors);
    m_threadDataProcessors.start();
    m_threadDataProcessors.setPriority(QThread::HighPriority);
    connect(m_dataHandler, SIGNAL(ProcessingRequested(const qint16*,int,int,qlonglong)),
            m_dataProcessors, SLOT(OnSourceDataAvailable(const qint16*,int,int,qlonglong)));
    connect(m_dataProcessors, SIGNAL(ProcessedDataAvailable(const float*,int,int,qlonglong, bool)),
            m_dataHandler, SLOT(OnFrameProcessed(const float*,int,int,qlonglong, bool)));

    connect(m_dataHandler, SIGNAL(MaxFrameReached()), SLOT(OnDataSourceMaxFrameReached()), Qt::QueuedConnection);

    connect(m_dataProcessors, SIGNAL(ReferenceReady()), SLOT(OnStop()));
    connect(m_dataProcessors, SIGNAL(FocusDataAvailable(float*,int)), SLOT(OnStop()));
    connect(m_dataProcessors, SIGNAL(DepthInfoAvailable(double,double)), SLOT(OnStop()));
    connect(m_dataProcessors, SIGNAL(DepthInfoAvailable(double,double)), m_panelFocusDepth, SLOT(OnDepthInfoAvailable(double,double)));
    connect(m_dataProcessors, SIGNAL(FocusDataAvailable(float*,int)), ui->widgetView, SLOT(OnSurfaceFocusDataAvailable(float*,int)));
    connect(m_dataProcessors, SIGNAL(SurfaceDataAvailable(float*,int,int,int)),
            ui->widgetView, SLOT(OnSurfaceFocusDataAvailable(float*,int,int,int)));
    connect(m_dataProcessors, SIGNAL(PhaseDataAvailable(float*,int,int)), ui->widgetPhaseView,
            SLOT(SetPhaseData(float*,int,int)));

    m_dataRecorder = new DataRecorder;
    m_dataRecorder->moveToThread(&m_threadDataRecorder);
    m_threadDataRecorder.start();
    connect(m_dataRecorder, SIGNAL(Stopped()), SLOT(OnRecorderStopped()), Qt::QueuedConnection);
    connect(m_dataRecorder, SIGNAL(Processed3DDataSaved(QString)), SLOT(On3DDataSaved(QString)), Qt::QueuedConnection);
    connect(m_dataRecorder, SIGNAL(SurfaceFindingDataAvailable(const float*,int,int,int)), ui->widgetView,
            SLOT(OnSurfaceFindingDataAvailable(const float*,int,int,int)), Qt::QueuedConnection);
    connect(m_dataRecorder, SIGNAL(MapsSaved(QStringList)), SLOT(On2DMapsSaved(QStringList)), Qt::QueuedConnection);

    m_rawdataRecorder = new DataRecorder;
    m_rawdataRecorder->moveToThread(&m_threadRawDataRecorder);
    m_threadRawDataRecorder.start();
    connect(m_rawdataRecorder, SIGNAL(Stopped()), SLOT(OnRecorderStopped()), Qt::QueuedConnection);
    connect(m_rawdataRecorder, SIGNAL(RawDataSaved(QString)), SLOT(OnRawDataSaved(QString)), Qt::QueuedConnection);

    m_dlgMessage = new QMessageBox(QMessageBox::Critical, "Error", "", QMessageBox::Ok, this, Qt::Tool|Qt::MSWindowsFixedSizeDialogHint);
    m_dlgMessage->setModal(false);
    m_dlgMessage->hide();

    m_volumeReader = new VolumeReader;
    m_volumeReader->moveToThread(&m_threadVolumeReader);
    m_threadVolumeReader.start();
    connect(this, SIGNAL(SliceRequested(int,int)), m_volumeReader, SLOT(RequestSlice(int,int)));
    connect(m_volumeReader, SIGNAL(SliceDataReady(const char*,int,int)), ui->widgetView, SLOT(OnSliceDataReady(const char*)));
    connect(ui->sliderSliceNumber, SIGNAL(valueChanged(int)), SLOT(OnSliceNumberChanged(int)));
    connect(ui->spinBoxSliceNumber, SIGNAL(valueChanged(int)), SLOT(OnSliceNumberChanged(int)));

    m_viewMaps = new WindowMapView(this);
    m_viewMaps->hide();

    QSettings s;
    QVariant v;
    v = s.value("MainWindow/Geometry");
    if (v.isValid())
        restoreGeometry(v.toByteArray());
    v = s.value("MainWindow/State");
 //   if (v.isValid())
 //       restoreState(v.toByteArray());

    v = s.value("MapView/Geometry");
    if (v.isValid())
        m_viewMaps->restoreGeometry(v.toByteArray());

    Global::mSettingsScanPattern.remove("SecondAngle");
    m_panelScanPattern->SetSettings(Global::mSettingsScanPattern);
    m_panelAveraging->SetSettings(Global::mSettingsAveraging);
    m_panelProcessing->SetSettings(Global::mSettingsProcessing);
    m_panelRecording->SetSettings(Global::mSettingsRecording);
    m_panelFocusDepth->SetSettings(Global::mSettingsFocusDepth);

    OnDataSourceChanged(m_panelDataSource->GetCurrentSource());

    // OCT client
    QString url = s.value("Application/OCTServer").toString();
    m_client = new OCTClient(url, this);
    connect(m_client, SIGNAL(ScanRequested(bool)), SLOT(OnScanRequestedFromClient(bool)), Qt::UniqueConnection);
    connect(m_client, SIGNAL(Connected(bool)), ui->actionConnectServer, SLOT(setDisabled(bool)));
    connect(m_client, SIGNAL(Connected(bool)), ui->actionDisconnectServer, SLOT(setEnabled(bool)));
    connect(ui->actionConnectServer, SIGNAL(triggered()), SLOT(OnConnectServer()));
    connect(ui->actionDisconnectServer, SIGNAL(triggered()), SLOT(OnDisconnectServer()));
    ui->actionDisconnectServer->setDisabled(true);

    // File Transfer Client
    url = s.value("Application/FileServer").toString();
    m_clientFileTransfer = new DataTransferClient(url);
    m_clientFileTransfer->moveToThread(&m_threadFileTransfer);
    m_threadFileTransfer.start();
    connect(m_clientFileTransfer, SIGNAL(Connected(bool)), ui->actionConnectFileServer, SLOT(setDisabled(bool)));
    connect(m_clientFileTransfer, SIGNAL(Connected(bool)), ui->actionDisconnectFileServer, SLOT(setEnabled(bool)));
    connect(ui->actionConnectFileServer, SIGNAL(triggered()), SLOT(OnConnectFileServer()));
    connect(ui->actionDisconnectFileServer, SIGNAL(triggered()), SLOT(OnDisconnectFileServer()));
    ui->actionDisconnectFileServer->setDisabled(true);
}

MainWindow::~MainWindow()
{
    emit TurnOnSLDRequested(false);
    OnStop();

    QSettings s;
    s.setValue("MainWindow/Geometry", this->saveGeometry());
    s.setValue("MainWindow/State", this->saveState());
    s.setValue("MapView/Geometry", m_viewMaps->saveGeometry());
    s.setValue("Application/OCTServer", m_client->GetUrl());
    s.setValue("Application/FileServer", m_clientFileTransfer->GetUrl());

    m_threadDataProcessors.quit();
    m_threadDataProcessors.wait();
    m_dataProcessors->deleteLater();

    m_threadDataRecorder.quit();
    m_threadRawDataRecorder.quit();
    m_threadDataHandler.quit();
    m_threadDataSource.quit();
    m_threadVolumeReader.quit();
    m_threadFileTransfer.quit();
    m_threadDataRecorder.wait();
    m_threadRawDataRecorder.wait();
    m_threadDataHandler.wait();
    m_threadDataSource.wait();
    m_threadVolumeReader.wait();
    m_threadFileTransfer.wait();
    m_dataRecorder->deleteLater();
    m_rawdataRecorder->deleteLater();
    m_dataHandler->deleteLater();
    QStringList names = m_mapDataSources.keys();
    foreach (QString name, names)
        m_mapDataSources[name]->deleteLater();
    m_volumeReader->deleteLater();
    m_clientFileTransfer->deleteLater();

    delete ui;
}

void MainWindow::OnDataSourceChanged(const QString &name)
{
    QString lowername = name.toLower();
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
    if (m_dataSource)
    {
        disconnect(m_dataSource, 0, this, 0);
        disconnect(m_dataSource, 0, m_dataHandler, 0);
        disconnect(m_panelDataSource, 0, m_dataSource, 0);
    }

    m_dataSource = m_mapDataSources[lowername];
    m_threadDataSource.quit();
    m_threadDataSource.wait();
    m_dataSource->moveToThread(&m_threadDataSource);
    m_threadDataSource.start();

    if (lowername == "telesto2")
    {
        emit TurnOnSLDRequested(true);
    }

    connect(m_dataSource, SIGNAL(Error(QString)), SLOT(OnError(QString)), Qt::UniqueConnection);
    connect(m_dataSource, SIGNAL(Stopped()), SLOT(ResetScanningFlag()), Qt::UniqueConnection);
    connect(m_dataSource, SIGNAL(Stopped()), SLOT(OnDataSourceStopped()),
            Qt::ConnectionType(Qt::UniqueConnection|Qt::QueuedConnection));
    connect(m_dataSource, SIGNAL(DataAvailable(const qint16*,int,int,qlonglong)),
            m_dataHandler, SLOT(OnSourceDataAvailable(const qint16*,int,int,qlonglong)),
            Qt::UniqueConnection);
    connect(m_panelDataSource, SIGNAL(Source0Activated(bool)), m_dataSource, SLOT(SetSource0(bool)), Qt::UniqueConnection);
    connect(m_panelDataSource, SIGNAL(Source1Activated(bool)), m_dataSource, SLOT(SetSource1(bool)), Qt::UniqueConnection);
    connect(m_panelDataSource, SIGNAL(ExternalTriggerChanged(bool)), m_dataSource, SLOT(SetExternalTrigger(bool)), Qt::UniqueConnection);
    connect(m_panelDataSource, SIGNAL(OutputCombinedChanged(bool)), m_dataSource, SLOT(SetOutputCombinedOnly(bool)), Qt::UniqueConnection);

    m_panelDataSource->UpdateCameraSettings(m_dataSource);
    Global::mSettingsScanPattern = m_panelScanPattern->GetSettings();
    QVariantMap z_info = m_dataSource->GetZInfo();
    Global::mSettingsScanPattern["SizeZ"] = z_info["Size"].toInt();
    Global::mSettingsScanPattern["FovZ"] = z_info["Fov"].toDouble();
    Global::mSettingsScanPattern["PixelSizeZ"] = z_info["Fov"].toDouble()*1000 / z_info["Size"].toInt();
    Global::mSettingsScanPattern["ScanY"] = m_dataSource->IsScanY();
    QVariantMap map = Global::mSettingsScanPattern;
    map["ALineExtra"] = m_dataSource->GetALineExtra();
    map["BLineExtra"] = m_dataSource->GetBLineExtra();
    m_panelScanPattern->SetSettings(map);
    Global::mSettingsScanPattern = map;
}

void MainWindow::OnSettings()
{
    DialogSettings dlg(this);
    dlg.SetSettings(Global::mSettingsGeneral);
    if (dlg.exec() == QDialog::Accepted)
    {
        Global::mSettingsGeneral = dlg.GetSettings();
        this->menuBar()->setVisible(Global::mSettingsGeneral["ShowMenuBar"].toBool());
    }
}

void MainWindow::mouseMoveEvent(QMouseEvent *e)
{
    //    qDebug() << e->pos();
    QMainWindow::mouseMoveEvent(e);
}

void MainWindow::OnIdle()
{
    if (!isVisible())
        return;

    int nScanMode = Global::ptr()->GetScanMode();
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

    ui->checkBoxShow1DView->setVisible(nScanMode == Global::Mode2D);
    ui->checkBoxShowMIPView->setVisible(nScanMode == Global::Mode3D);
    if (nScanMode != Global::Mode3D)
        m_viewMaps->hide();
    ui->checkBoxShowMIPView->setChecked(m_viewMaps->isVisible());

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
        ui->widgetView->setProperty("IsRecording", false);

    if (!ui->mainToolBar->isVisible())
        ui->mainToolBar->show();
}

void MainWindow::closeEvent(QCloseEvent *e)
{
    if (m_bScanning)
    {
        if (QMessageBox::question(this, "Quit", "Are you sure you want to stop the scan and quit?",
                                  QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
        {
            e->ignore();
            return;
        }
    }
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

void MainWindow::OnScanMode(QAction *act)
{
    int mode = act->data().toInt();
    Global::ptr()->SetScanMode(mode);
    ui->widget1DView->setVisible(mode == Global::Mode1D || (mode == Global::Mode2D && m_bShow1DView));
    ui->widgetView->setVisible(mode != Global::Mode1D);
    ui->widgetPhaseView->setVisible(mode == Global::PhaseCorrection);
    ui->frame3DViewControls->setVisible(mode == Global::Mode3D);
    ui->frameBottomBar->setVisible(mode != Global::Mode1D);

    disconnect(m_dataHandler, SIGNAL(OneDDataReady(const qint16*,const float*,int,int)),
            ui->widget1DView, SLOT(SetData(const qint16*,const float*,int,int)));
    disconnect(m_dataHandler, SIGNAL(DisplayDataReady(const float*,int,int)), ui->widgetView, SLOT(OnDataReady(const float*,int,int)));
    if (mode == Global::Mode1D || (mode == Global::Mode2D && m_bShow1DView))
        connect(m_dataHandler, SIGNAL(OneDDataReady(const qint16*,const float*,int,int)),
                    ui->widget1DView, SLOT(SetData(const qint16*,const float*,int,int)), Qt::ConnectionType(Qt::UniqueConnection | Qt::QueuedConnection));
    else
        connect(m_dataHandler, SIGNAL(DisplayDataReady(const float*,int,int)), ui->widgetView, SLOT(OnDataReady(const float*,int,int)),
                Qt::ConnectionType(Qt::UniqueConnection | Qt::QueuedConnection));
}

void MainWindow::OnViewPlane(QAction *act)
{
    ui->widgetView->SetViewPlane(act->data().toInt());
    Update3DControls();
}

void MainWindow::OnRawDataSaved(const QString &filename)
{
    if ( (m_bAutoTransferData || m_clientFileTransfer->IsConnected()) && QFile::exists(filename))
    {
        m_clientFileTransfer->SendFiles(QStringList(filename));
        if (!m_clientFileTransfer->IsConnected() && !m_clientFileTransfer->IsReconnecting())
        {
            m_clientFileTransfer->Connect();
        }
    }
}

void MainWindow::On3DDataSaved(const QString &filename)
{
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

    m_b3DFocusing = false;
}

void MainWindow::On2DMapsSaved(const QStringList &filenames_in)
{
    QStringList filenames = filenames_in;
    QString fn, fn2;
    foreach (QString strg, filenames)
    {
        if (strg.contains("_aip"))
            fn = strg;
        else if (strg.contains("_mip"))
            fn2 = strg;
    }
    if (!fn.isEmpty() && QFile::exists(fn))
        m_viewMaps->LoadMaps(fn, fn2);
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

void MainWindow::Update3DControls()
{
    int dim[3], nBytesPerPixel;
    double vs[3];
    m_volumeReader->GetVolumeInfo(dim, vs, &nBytesPerPixel);
    int nPlane = ui->widgetView->GetViewPlane();
    ui->sliderSliceNumber->setRange(0, dim[nPlane]-1);
    ui->spinBoxSliceNumber->setRange(0, dim[nPlane]-1);
    OnSliceNumberChanged(dim[nPlane]/2);
}

void MainWindow::OnSliceNumberChanged(int nSlice)
{
    emit SliceRequested(ui->widgetView->GetViewPlane(), nSlice);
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

void MainWindow::OnScan(bool autoRecordToCache)
{
    m_dataSource->SetIgnoreOverwrite(!m_client->IsConnected());
    DoScan(DataProcessor::PM_Scan, autoRecordToCache);
}

void MainWindow::UpdateSecondAngleInfo(QVariantMap& map)
{
    bool b2ndAngle = map["SecondAngle"].toBool();
    if (property("request_from_client").toBool())
    {
        b2ndAngle = property("2nd_angle").toBool();
    }
    map["SecondAngle"] = b2ndAngle;
    if (b2ndAngle)
    {
        map["SizeX"] = map["SizeX2"];
        map["FovX"] = map["FovX2"];
        map["PixelSizeX"] = map["PixelSizeX2"];
    }
}

void MainWindow::DoScan(int nProcessMode, bool autoRecordToCache)
{
    m_bScanRequestedFromClient = false;
    m_bMaxFrameReached = false;
    if (!m_dataSource->IsSourceOn(0) && !m_dataSource->IsSourceOn(1))
    {
        m_dataSource->SetSource0(true);
        m_panelDataSource->UpdateCameraSettings(m_dataSource);
    }
    QVariantMap map = Global::mSettingsScanPattern;
    map.unite(Global::mSettingsProcessing);
    map.unite(Global::mSettingsFocusDepth);
    map["FullSpeed"] = (ui->checkBoxNoPreview->isChecked());

    UpdateSecondAngleInfo(map);

    if (autoRecordToCache && Global::ptr()->GetScanMode() == Global::Mode3D)
        m_bRecording = true;

    map["Recording"] = m_bRecording;
    map["ProcessMode"] = nProcessMode;
    map["OutputFocus"] = m_b3DFocusing;
    if (!UpdateScanInfo(map))
        return;
    ui->widget1DView->Reset();
    ui->actionPlaneXZ->setChecked(true);
    m_dataHandler->Start();

    if (autoRecordToCache && m_bRecording)
    {
        map = Global::mSettingsScanPattern;
        map["OutputFocus"] = m_b3DFocusing;
        QStringList keys = Global::mSettingsAveraging.keys();
        foreach (QString key, keys)
            map[key] = Global::mSettingsAveraging[key];
        keys = Global::mSettingsGeneral.keys();
        foreach (QString key, keys)
            map[key] = Global::mSettingsGeneral[key];
        map["SaveMultiLayerMaps"] = false;
        map["RawData"] = false;
        map["Save2DMapOnly"] = false;
    //    map["Filename"] = QStandardPaths::locate(QStandardPaths::TempLocation, "", QStandardPaths::LocateDirectory) + "oct_temp3d.nii";
        map["Filename"] = "E://oct_temp3d.nii";
        map["DualSource"] = m_dataSource->IsDualSourceOn();
        map["OutputCombinedOnly"] = m_dataSource->GetOutputCombinedOnly();
        map["SecondCamera"] = m_dataSource->IsSourceOn(1);
        map["AutoStop3D"] = Global::mSettingsScanPattern["AutoStop3D"];

        UpdateSecondAngleInfo(map);

        m_dataRecorder->SetDataInfo(map);
        m_dataRecorder->SetStartFrame(m_dataHandler->GetCurrentSourceFrame()+1);
        m_dataRecorder->Start();
        connect(m_dataHandler, SIGNAL(ProcessedDataReady(const float*,int,int,qlonglong,bool)),
                m_dataRecorder, SLOT(OnProcessedDataAvailable(const float*,int,int,qlonglong,bool)),
                Qt::ConnectionType(Qt::UniqueConnection|Qt::QueuedConnection));
    }
    m_dataSource->Scan(Global::ptr()->GetScanMode());
    m_bScanning = true;
}

void MainWindow::OnRecord(bool bManualStart)
{
    qDebug() << "***** start requested. " << m_timerElapsed.elapsed() << "ms since last stop";

    m_bScanRequestedFromClient = false;
    m_bMaxFrameReached = false;
    m_dataSource->SetRecording(true);
    ui->widgetView->setProperty("IsRecording", true);
    if (m_bRecording)
    {
        qDebug() << "Still recording. Should not call record again.";
    }
    static QString last_prefix = "";
    static qlonglong last_save = 0;
    qlonglong nNum = m_nFileNumberCount;
    int nDataFormat = Global::mSettingsGeneral["StorageFormat"].toInt();

    if (ui->checkBoxNoPreview->isChecked() && (nDataFormat == 0 || nDataFormat == 2))
    {
        QMessageBox::warning(this, "Record", "To save processed images, you must uncheck \"Do not show processed images\".");
        return;
    }

    if (bManualStart)
    {
        m_bExternalTtlSessionActive = IsExternalTtlRecording();
        if (m_bExternalTtlSessionActive)
            m_dataSource->SetExternalTriggerEnabled(true);
    }
    if (m_bExternalTtlSessionActive)
    {
        m_bExternalTtlSourceStopped = false;
        m_bExternalTtlCompletionRequested = false;
        m_bExternalTtlRearmPending = false;
    }

//    qDebug() << m_dataHandler->GetCurrentSourceFrame();
    QVariantMap map = Global::mSettingsScanPattern;
    QStringList keys = Global::mSettingsGeneral.keys();
    foreach (QString key, keys)
        map[key] = Global::mSettingsGeneral[key];
    if (Global::mSettingsRecording["StopRecordingByFrame"].toBool())
        map["FrameTarget"] = Global::mSettingsRecording["NumberOfFrames"].toInt();
    int nScanMode = Global::ptr()->GetScanMode();
    if (nScanMode == Global::Mode1D){
        map["SizeX"] = 1;
        map["SizeX2"] = 1;
    }
    QString prefix = Global::mSettingsGeneral["DatasetFolder"].toString() + "/";
    prefix.replace("/", "\\");

    if (prefix != last_prefix)
    {
        nNum = -1;
        last_prefix = prefix;
    }
    if (nNum <0)
    {
        nNum = 0;
        QStringList filters;
        filters << "*.nii" << "*.raw";
        QFileInfoList list = QDir(Global::mSettingsGeneral["DatasetFolder"].toString()).entryInfoList(filters, QDir::Files, QDir::Time);
        if (list.size() > 0)
        {
            qDebug() << list[0].fileName();
            bool ok;
            QStringList strg_list = list[0].baseName().split("_", Qt::SkipEmptyParts);
            int n;
            if (strg_list.size() > 1)
            {
                n = strg_list[1].toInt(&ok);
                if (ok && n > 0)
                    nNum = n;
                else if (strg_list.size() > 2)
                {
                    n = strg_list[2].toInt(&ok);
                    if (ok && n > 0)
                        nNum = n;
                }
            }
        }
    }
    nNum++;
    m_nFileNumberCount = nNum;
    last_save = QDateTime::currentMSecsSinceEpoch();

    map["DualSource"] = m_dataSource->IsDualSourceOn();
    map["OutputCombinedOnly"] = m_dataSource->GetOutputCombinedOnly();
    map["SecondCamera"] = m_dataSource->IsSourceOn(1);
    map["AutoStop3D"] = Global::mSettingsScanPattern["AutoStop3D"];
    map["SaveComplexData"] = Global::mSettingsGeneral["SaveComplexData"];
    map["Save2DMapOnly"] = Global::mSettingsGeneral["Save2DMapOnly"];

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
    else if (nScanMode == Global::Mode3D && Global::mSettingsRecording["StopRecordingByVolume"].toBool())
    {
        if (bManualStart)
            m_nVolumesToSave = Global::mSettingsRecording["NumberOfVolumes"].toInt();
    }
    else
        m_nVolumesToSave = 0;

    if (nScanMode == Global::Mode2D && map["ScanY"].toBool())
    {
        map["SizeX"] = map["SizeY"];
        map["SizeX2"] = map["SizeY"];
    }

    int nBScanRepeats = (Global::Mode3D ? Global::mSettingsAveraging["BScanAveraging"].toInt():1);
    if (nBScanRepeats > 1)
        map["SaveComplexData"] = false;
    keys = Global::mSettingsAveraging.keys();
    foreach (QString key, keys)
        map[key] = Global::mSettingsAveraging[key];

    UpdateSecondAngleInfo(map);

    QString fn_extra;
    if (m_client->IsConnected())
        fn_extra = m_client->property("filename_string").toString();

    bool bKeepNum = true;
    if (fn_extra.contains("mosaic_"))
    {
        QStringList strs = fn_extra.split("_", Qt::SkipEmptyParts);
        if (strs.size() >= 4)
            fn_extra = strs.mid(0,4).join("_");
        bKeepNum = false;
    }
    if (nDataFormat == 0 || nDataFormat == 2)
    {
        map["RawData"] = false;
        if (bKeepNum)
            map["Filename"] = QString("%1%2processed_%3.nii").arg(prefix).arg(fn_extra.isEmpty()?"":(fn_extra)+"_").arg(nNum, 4, 10, QChar('0'));
        else
            map["Filename"] = QString("%1%2processed.nii").arg(prefix).arg(fn_extra.isEmpty()?"":(fn_extra)+"_");
        qDebug() << map["Filename"].toString();
        m_dataRecorder->SetDataInfo(map);
        m_dataRecorder->SetStartFrame(m_dataHandler->GetCurrentSourceFrame()+1);
        m_dataRecorder->Start();

        connect(m_dataHandler, SIGNAL(ProcessedDataReady(const float*,int,int,qlonglong,bool)),
                m_dataRecorder, SLOT(OnProcessedDataAvailable(const float*,int,int,qlonglong,bool)),
                Qt::ConnectionType(Qt::UniqueConnection|Qt::QueuedConnection));
    }
    if (nDataFormat == 1 || nDataFormat == 2)
    {
        map["RawData"] = true;
        map["Filename"] = QString("%1%2spectral_%3.%4").arg(prefix).arg(fn_extra.isEmpty()?"":(fn_extra)+"_")
                              .arg(nNum, 4, 10, QChar('0')).arg(map["Save12BitRaw"].toBool()?"raw":"nii");
        qDebug() << map["Filename"].toString();
        m_rawdataRecorder->SetDataInfo(map);
        m_rawdataRecorder->SetStartFrame(m_dataHandler->GetCurrentSourceFrame()+1);
        m_rawdataRecorder->Start();
//        connect(m_dataSource, SIGNAL(DataAvailable(const qint16*,int,int)),
//                m_rawdataRecorder, SLOT(OnSourceDataAvailable(const qint16*,int,int)), Qt::UniqueConnection);
        connect(m_dataHandler, SIGNAL(SourceDataBufferReady(const qint16*,int,int,qlonglong)),
                m_rawdataRecorder, SLOT(OnSourceDataAvailable(const qint16*,int,int,qlonglong)),
                Qt::ConnectionType(Qt::UniqueConnection|Qt::QueuedConnection));

        if (map["Save12BitRaw"].toBool() && bManualStart)
        {
            QFile file(prefix+"raw_info.json");
            if (file.open(QIODevice::WriteOnly | QIODevice::Text))
            {
                QVariantMap info = map;
                info.remove("Filename");
                info["StartTime"] = QDateTime::currentDateTime();
                file.write(QJsonDocument::fromVariant(info).toJson());
                file.close();
            }
            else
                qDebug() << "Could not save raw info to json file";
        }
    }
//    qDebug() << "**************start " << QDateTime::currentDateTime();
    m_bRecording = true;
    if (!m_bScanning)
        OnScan(false);

    if (bManualStart)
    {
        m_clientFileTransfer->ClearQueue();
        m_bAutoTransferData =  m_clientFileTransfer->IsConnected();
    }
}

void MainWindow::OnStop(bool bManual)
{
    qDebug() << "******stop requested " << QDateTime::currentDateTime();
    m_timerElapsed.start();
    if (bManual)
    {
        m_bExternalTtlSessionActive = false;
        m_bExternalTtlSourceStopped = false;
        m_bExternalTtlCompletionRequested = false;
        m_bExternalTtlRearmPending = false;
        if (SweptSourceDigitizer* source =
                qobject_cast<SweptSourceDigitizer*>(m_dataSource))
        {
            source->CancelExternalVolume();
        }
    }
    StopDataSource(bManual);
    StopRecorder(bManual);
}

void MainWindow::StopDataSource(bool bManual)
{
    if (bManual)
        m_dataSource->SetRecording(false);

    m_dataSource->Stop();
}

void MainWindow::StopRecorder(bool bManual)
{
    if (bManual)
    {
        m_nVolumesToSave = 0;
        m_nFileNumberCount = -1;
        m_b3DFocusing = false;
        m_dataRecorder->SetOutputFocus(false);
    }

    disconnect(m_dataHandler, SIGNAL(ProcessedDataReady(const float*,int,int,qlonglong,bool)),
               m_dataRecorder, SLOT(OnProcessedDataAvailable(const float*,int,int,qlonglong,bool)));
    disconnect(m_dataHandler, SIGNAL(SourceDataBufferReady(const qint16*,int,int,qlonglong)),
               m_rawdataRecorder, SLOT(OnSourceDataAvailable(const qint16*,int,int,qlonglong)));
    m_dataHandler->Stop();
    m_dataRecorder->Stop();
    m_rawdataRecorder->Stop();
    m_bRecording = false;
    qDebug() << "Recorder stopped";
}

void MainWindow::OnReference()
{
    if (!m_dataSource->IsSourceOn(0) && !m_dataSource->IsSourceOn(1))
    {
        m_dataSource->SetSource0(true);
        m_panelDataSource->UpdateCameraSettings(m_dataSource);
    }
    QVariantMap map = Global::mSettingsScanPattern;
    map["ProcessMode"] = DataProcessor::PM_Reference;
    if (UpdateScanInfo(map))
    {
        m_dataHandler->Start();
        m_dataSource->Scan(Global::ptr()->GetScanMode());
        m_bScanning = true;
    }
}

void MainWindow::OnSettingChanged(const QString &name)
{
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

bool MainWindow::UpdateScanInfo(const QVariantMap& info_in)
{
    QVariantMap info = info_in;
    QStringList keys = Global::mSettingsAveraging.keys();
    foreach (QString key, keys)
        info[key] = Global::mSettingsAveraging[key];
    info["Objective"] = m_panelObjectives->GetCurrentObjective();
    info["DualSource"] = m_dataSource->IsDualSourceOn();
    info["OutputCombinedOnly"] = m_dataSource->GetOutputCombinedOnly();
    info["SecondCamera"] = m_dataSource->IsSourceOn(1);
    if (qobject_cast<Telesto2*>(m_dataSource) ||
        qobject_cast<DualCamera*>(m_dataSource) ||
        qobject_cast<DualCameraMonkey*>(m_dataSource) ||
        qobject_cast<SweptSourceDigitizer*>(m_dataSource))
        info["SourceType"] = 1;
    else
        info["SourceType"] = 0;

    int nScanMode = Global::ptr()->GetScanMode();
    if (nScanMode == Global::Mode1D)
        info["SizeX"] = 1;
    if (nScanMode == Global::PhaseCorrection)
    {
        info["PhaseCorrection"] = true;
        info["SizeX"] = info["SizeX"].toInt() * 2;
    }
    if (nScanMode == Global::Mode2D && info["ScanY"].toBool())
    {
        info["SizeX"] = info["SizeY"];
    }
    int nBScanRepeats = (Global::Mode3D ? Global::mSettingsAveraging["BScanAveraging"].toInt():1);
    int nSizeX = info["SizeX"].toInt();
    info["SaveComplexData"] = Global::mSettingsGeneral["SaveComplexData"];
    if (m_bRecording && info.value("DualSource").toBool() && nScanMode == Global::Mode3D)
        info["SaveComplexData"] = true;
    if (!m_bRecording || nBScanRepeats > 1)
        info["SaveComplexData"] = false;

    if (nSizeX > 0)
    {
        if (!m_dataSource->SetScanInfo(info))
            return false;
        m_dataProcessors->SetDataInfo(info);
        m_dataHandler->SetDataInfo(info);
        ui->widgetView->SetDataInfo(info);
        ui->widget1DView->SetDataInfo(info);
        m_dataHandler->SetSizeZ(info["SizeZ"].toInt());
    }

    m_dataProcessors->SetSpectralShaping(info["SpectralShaping"].toBool(), info["ApodizationWindow"].toInt());
    return true;
}

void MainWindow::OnError(const QString &msg)
{
    const bool cancelExternalSource = m_bExternalTtlSessionActive;
    m_bExternalTtlSessionActive = false;
    m_bExternalTtlSourceStopped = false;
    m_bExternalTtlCompletionRequested = false;
    m_bExternalTtlRearmPending = false;
    if (cancelExternalSource)
    {
        if (SweptSourceDigitizer* source =
                qobject_cast<SweptSourceDigitizer*>(m_dataSource))
        {
            source->CancelExternalVolume();
        }
        StopDataSource(false);
    }
    m_dlgMessage->setText(msg);
    m_dlgMessage->show();
}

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

void MainWindow::OnCheckboxShowMapView(bool bShow)
{
    m_viewMaps->setVisible(bShow);
}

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

void MainWindow::OnDepthMeasurement()
{
    DoScan(DataProcessor::PM_DepthMeasurement, false);
}

void MainWindow::OnRecorderStopped()
{
    if (!m_dataRecorder->IsRecording() && !m_rawdataRecorder->IsRecording())
    {
        StopRecorder(false);

        if (m_bExternalTtlSessionActive)
        {
            if (!m_bExternalTtlCompletionRequested)
            {
                m_bExternalTtlCompletionRequested = true;
                if (m_nVolumesToSave > 0)
                    --m_nVolumesToSave;

                qDebug() << "External TTL tile saving completed; remaining limit="
                         << m_nVolumesToSave;

                // Recorder completion is needed when Record was pressed during
                // an existing preview and the source had no frame target.
                if (!m_bExternalTtlSourceStopped)
                {
                    SweptSourceDigitizer* source =
                        qobject_cast<SweptSourceDigitizer*>(m_dataSource);
                    if (source)
                        source->CompleteExternalVolume();
                    else
                        StopDataSource(false);
                }
            }

            TryRearmExternalTtlRecording();
            return;
        }

        int nScanMode = Global::ptr()->GetScanMode();
        if (nScanMode == Global::Mode3D) // && Global::mSettingsRecording["StopRecordingByVolume"].toBool())
        {
            qDebug() << "volumes to save" << m_nVolumesToSave;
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

void MainWindow::OnDataSourceStopped()
{
    if (m_bExternalTtlSessionActive)
    {
        // DoStop() has halted imaging, driven the response LOW, and observed
        // movement request HIGH before this signal is emitted.
        m_bScanning = false;
        m_bRecording = false;
        m_bExternalTtlSourceStopped = true;
        qDebug() << "External TTL tile acquisition completed";
        TryRearmExternalTtlRecording();
        return;
    }

    int nScanMode = Global::ptr()->GetScanMode();
    if (nScanMode == Global::Mode3D) // && Global::mSettingsRecording["StopRecordingByVolume"].toBool())
    {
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
        if (m_dataSource->GetErrorOccurred() && m_client->IsConnected())
        {
            // error occurred, re-scan current volume"
            StopRecorder(false);
            qDebug() << "repeating last scan";
            m_nFileNumberCount--;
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

void MainWindow::OnDataSourceMaxFrameReached()
{
    if (Global::ptr()->GetScanMode() != Global::Mode3D)
        return;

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

bool MainWindow::IsExternalTtlRecording() const
{
    return Global::ptr()->GetScanMode() == Global::Mode3D &&
           qobject_cast<SweptSourceDigitizer*>(m_dataSource) &&
           m_dataSource->GetExternalTrigger();
}

void MainWindow::TryRearmExternalTtlRecording()
{
    // Source and recorder completion arrive from different worker threads.
    // Whichever arrives second schedules exactly one fresh tile run.
    if (!m_bExternalTtlSessionActive ||
        m_bExternalTtlRearmPending ||
        !m_bExternalTtlSourceStopped ||
        !m_bExternalTtlCompletionRequested ||
        m_dataRecorder->IsRecording() ||
        m_rawdataRecorder->IsRecording())
    {
        return;
    }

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

    m_bExternalTtlRearmPending = true;
    QTimer::singleShot(0, this, [this]()
    {
        if (!m_bExternalTtlSessionActive)
        {
            m_bExternalTtlRearmPending = false;
            return;
        }

        m_bExternalTtlSourceStopped = false;
        m_bExternalTtlCompletionRequested = false;
        m_bExternalTtlRearmPending = false;
        qDebug() << "Re-arming external TTL recording for the next tile";
        OnRecord(false);
    });
}

void MainWindow::OnImageWindowRangeChanged(double dMin, double dMax)
{
    ui->lineEditWindowMin->blockSignals(true);
    ui->lineEditWindowMax->blockSignals(true);
    ui->lineEditWindowMin->setText(QString::number(dMin));
    ui->lineEditWindowMax->setText(QString::number(dMax));
    ui->lineEditWindowMin->blockSignals(false);
    ui->lineEditWindowMax->blockSignals(false);
}

void MainWindow::OnEditWindowLevel()
{
    if (sender() == ui->lineEditWindowMin)
    {
        bool ok;
        double val = ui->lineEditWindowMin->text().trimmed().toDouble(&ok);
        if (ok)
            ui->widgetView->SetImageWindowRangeMin(val);
    }
    else if (sender() == ui->lineEditWindowMax)
    {
        bool ok;
        double val = ui->lineEditWindowMax->text().trimmed().toDouble(&ok);
        if (ok)
            ui->widgetView->SetImageWindowRangeMax(val);
    }
}

void MainWindow::OnCheckboxNoPreview(bool bNoPreview)
{

}

void MainWindow::OnConnectServer()
{
    DialogConnectServer dlg(this);
    dlg.SetServerAddress(m_client->GetUrl());
    if (dlg.exec() == QDialog::Accepted)
    {
        m_client->Connect(dlg.GetServerAddress());
        connect(m_client, SIGNAL(Error(QString)), SLOT(OnConnectError(QString)), Qt::UniqueConnection);
    }
}

void MainWindow::OnDisconnectServer()
{
    m_client->Disconnect();
}

void MainWindow::OnConnectError(const QString &msg)
{
    if (sender() == m_clientFileTransfer) // && msg.contains("unable to write", Qt::CaseInsensitive))
    {
        qDebug() << msg;
    }
    else
        QMessageBox::warning(this, "Connection Error", msg);
}

void MainWindow::OnConnectFileServer()
{
    DialogConnectServer dlg(this);
    dlg.SetServerAddress(m_clientFileTransfer->GetUrl());
    if (dlg.exec() == QDialog::Accepted)
    {
        m_clientFileTransfer->Connect(dlg.GetServerAddress());
        connect(m_clientFileTransfer, SIGNAL(Error(QString)), SLOT(OnConnectError(QString)), Qt::UniqueConnection);
    }
}

void MainWindow::OnDisconnectFileServer()
{
    m_clientFileTransfer->Disconnect();
    m_clientFileTransfer->ClearQueue();
}

void MainWindow::OnScanRequestedFromClient(bool b2ndAngle)
{
    setProperty("request_from_client", true);
    setProperty("2nd_angle", b2ndAngle);
    qDebug() << "Received scan request from stage";
    if (!m_dataRecorder->IsRecording() && !m_rawdataRecorder->IsRecording())
    {
    //    qDebug() << "Scan now";
        OnRecord();
    }
    else
        m_bScanRequestedFromClient = true;
}

void MainWindow::RepeatLastScan()
{
    OnScanRequestedFromClient(property("2nd_angle").toBool());
}

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QThread>
#include <QMap>
#include <QElapsedTimer>
#include "DataProcessor.h"

namespace Ui {
class MainWindow;
}

class PanelScanPattern;
class PanelAveraging;
class PanelProcessing;
class PanelRecording;
class PanelObjectives;
class PanelDataSource;
class DialogSettings;
class DataSource;
class DataStreamHandler;
class DataRecorder;
class DataProcessors;
class QMessageBox;
class VolumeReader;
class PanelFocusDepth;
class WindowMapView;
class OCTClient;
class DataTransferClient;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = 0);
    ~MainWindow();

    void mouseMoveEvent(QMouseEvent* e);
    void closeEvent(QCloseEvent* e);

signals:
    void SliceRequested(int nPlane, int nSliceNumber);
    void TurnOnSLDRequested(bool bOn);
    void Request3DFocusFinding(const QString& filename);

public slots:
    void OnSettings();
    void OnScanMode(QAction* act);
    void OnViewPlane(QAction* act);
    void OnScan(bool autoRecordToCache = true);
    void OnRecord(bool bManualStart = true);
    void OnAutoRecord()
    {
        OnRecord(false);
    }

    void OnStop(bool bManual = true);
    // void OnAutoStop()
    // {
    //     OnStop(false);
    // }

    void OnReference();
    void OnFocus();
    void OnDepthMeasurement();
    void OnError(const QString& msg);
    void OnRecorderStopped();
    void On3DDataSaved(const QString& filename);
    void On2DMapsSaved(const QStringList& filenames);
    void OnRawDataSaved(const QString& filename);
    void OnCheckboxShow1DView(bool bShow);
    void OnCheckboxShowMapView(bool bShow);
    void OnCheckboxNoPreview(bool bNoPreview);
    void OnImageWindowRangeChanged(double dMin, double dMax);
    void OnEditWindowLevel();

    void OnConnectServer();
    void OnDisconnectServer();
    void OnConnectError(const QString& msg);

    void OnConnectFileServer();
    void OnDisconnectFileServer();

    void OnDataSourceMaxFrameReached();

    void StopRecorder(bool bManual = true);
    void StopDataSource(bool bManual = true);

protected slots:
    void OnIdle();
    void OnSettingChanged(const QString& name = "");
    void Update3DControls();
    void OnSliceNumberChanged(int nSlice);
    void OnDataSourceChanged(const QString& name);
    void OnDataSourceStopped();
    void ResetScanningFlag()
    {
        m_bScanning = false;
        m_bRecording = false;
    }
    void ResetFileNumberCount()
    {
        m_nFileNumberCount = -1;
    }
    void OnScanRequestedFromClient(bool b2ndAngle = false);
    void RepeatLastScan();

private:
    bool UpdateScanInfo(const QVariantMap& info);
    void DoScan(int nProcessMode, bool autoRecordToCache);
    void UpdateSecondAngleInfo(QVariantMap& map);
    bool IsExternalTtlRecording() const;
    void TryRearmExternalTtlRecording();

    Ui::MainWindow *ui;
    PanelScanPattern*   m_panelScanPattern;
    PanelAveraging*     m_panelAveraging;
    PanelProcessing*    m_panelProcessing;
    PanelRecording*     m_panelRecording;
    PanelObjectives*    m_panelObjectives;
    PanelDataSource*    m_panelDataSource;
    PanelFocusDepth*    m_panelFocusDepth;
    DataSource*         m_dataSource;
    DataStreamHandler*      m_dataHandler;
    DataRecorder*           m_dataRecorder;
    DataRecorder*           m_rawdataRecorder;
    DataProcessors*         m_dataProcessors;
    QMessageBox*            m_dlgMessage;
    VolumeReader*           m_volumeReader;
    QMap<QString, DataSource*>  m_mapDataSources;

    WindowMapView*          m_viewMaps;

    QThread             m_threadDataRecorder;
    QThread             m_threadRawDataRecorder;
    QThread             m_threadDataHandler;
    QThread             m_threadDataSource;
    QThread             m_threadDataProcessors;
    QThread             m_threadVolumeReader;

    bool                m_bScanning;
    bool                m_bRecording;
    bool                m_bShow1DView;

    int                 m_nVolumesToSave;
    OCTClient*          m_client;
    DataTransferClient* m_clientFileTransfer;
    QThread             m_threadFileTransfer;
    qlonglong           m_nFileNumberCount;

    bool                m_b3DFocusing;
    bool                m_bAutoTransferData;
    QElapsedTimer       m_timerElapsed;

    bool                m_bMaxFrameReached;
    bool                m_bScanRequestedFromClient;
    bool                m_bExternalTtlSessionActive;
    bool                m_bExternalTtlSourceStopped;
    bool                m_bExternalTtlCompletionRequested;
    bool                m_bExternalTtlRearmPending;
};

#endif // MAINWINDOW_H

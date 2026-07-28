#ifndef DATARECORDER_H
#define DATARECORDER_H

#include <QObject>
#include "NiftiWriter.h"
#include "NiftiWriter2.h"
#include <QMutex>
#include <QMap>
#include <QThread>
#include "Raw12BitWriter.h"

#define PROCESSOR_THREAD_NUM    12

class MapProcessor;

class DataRecorder : public QObject
{
    Q_OBJECT
public:
    explicit DataRecorder(QObject *parent = 0);
    ~DataRecorder();

    bool IsRecording()
    {
        return m_bRecording;
    }

signals:
    void Error(const QString& error);
    void Stopped();
    void Processed3DDataSaved(const QString& filename);
    void RawDataSaved(const QString& filename);
    void SurfaceFindingDataAvailable(const float* data, int nsize, int offset, int depth);
    void MapsSaved(const QStringList& filenames);
    void StopRequested();

public slots:
    void Start();
    void Stop();
    void OnProcessedDataAvailable(const float* buffer, int nSize, int frame_number, qlonglong scan_id, bool second_angle);
    void OnSourceDataAvailable(const qint16* buffer, int nSize, int frame_number, qlonglong scan_id);
    void SetDataInfo(const QVariantMap& map);
    void SetStartFrame(int n)
    {
        m_nStartFrame = n;
    }
    void SetOutputFocus(bool b)
    {
        m_bOutputFocus = b;
    }

    void OnVolumeProcessed(qlonglong scan_id);
    void OnMapSaved(const QStringList& filenames, qlonglong scan_id);
    void ClearMapProcessors();

private slots:
    void DoClose();

private:
    void ProcessMapWriteQueue();
    void WriteFrame(const char* buffer, int nFrameSizeInBytes, int nframe);
    void FillBuffer(const float* data, int data_size, int frame_number, qlonglong scan_id, bool second_angle);

    QString     m_strFilename;
    long long   m_nFrameCount;
    bool        m_bCropping;
    bool        m_bRecording;
    int         m_nSizeX;
    int         m_nSizeZ;
    int         m_nCropX0, m_nCropX1, m_nCropY0, m_nCropY1;
    int         m_nFrameTarget;
    bool        m_bRawData;
    bool        m_bSave12BitRaw;
    int         m_nStartFrame;
    bool        m_bEmitStopSignal;
    bool        m_bDualSource;
    bool        m_bOutputComplex;
    bool        m_bOutputCombinedOnly;
    bool        m_bOutput2DMapOnly;
    long long   m_nVolumeDataSize;
    int         m_nAScanRepeats;
    int         m_nBScanRepeats;

    bool        m_bUseSurfaceFinding;
    int         m_nSurfaceFindingDepth;
    int         m_nSurfaceFindingOffset;
    bool        m_bSaveSurfaceFinding;
    bool        m_bSaveCropped3DVolume;
    float*      m_dataFocus;
    float*      m_dataFocus2;
    bool        m_bSecondAngle;
    bool        m_bSaveCroppedByFocus;

    NiftiWriter    m_niftiWriter;
    NiftiWriter    m_mapWriter;
    NiftiHeader    m_niftiHeader;
    Raw12BitWriter m_raw12BitWriter;
    QMutex      m_mutex;

    QMap<qlonglong, MapProcessor*>    m_mapProcessors;
    QThread     m_threadMapProcessor[PROCESSOR_THREAD_NUM];
    QList<MapProcessor*>            m_processorWriteQueue;

    bool        m_bOutputFocus;
    QVariantMap m_mapDatasetInfo;
};

#endif // DATARECORDER_H

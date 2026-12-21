#ifndef MAPPROCESSOR_H
#define MAPPROCESSOR_H

#include <QObject>
#include <QVector>
#include "NiftiWriter.h"
#include "SurfaceFinder.h"

class MapProcessor : public QObject
{
    Q_OBJECT
public:
    explicit MapProcessor(QObject* parent = 0);
    ~MapProcessor();

    qlonglong   m_scanId;
    QList<float*>   m_buffers;
    float*      m_dataAIP;
    float*      m_dataMIP;
    float*      m_dataRetardance;
    float*      m_dataOrientation;
    float*      m_dataSurfaceFinding;
    float*      m_dataCropped3D;
    float*      m_dataCropped3DFocus;

    int         m_nX;
    int         m_nFrames;
    int         m_nZ;
    int         m_nDataSize;
    int         m_nCounter;
    bool        m_bDualSource;
    bool        m_bOutputComplex;
    bool        m_bOutputCombinedOnly;
    bool        m_bUseSurfaceFinding;
    bool        m_bSurfaceFinding3D;
    int         m_nSurfaceFindingDepth;
    int         m_nSurfaceFindingOffset;
    bool        m_bSaveMultipleLayers;
    int         m_nNumberOfLayers;
    int         m_nLayerDepth;
    int         m_nLayerOffset;
    bool        m_bSaveSurfaceFinding;
    bool        m_bSaveCropped3DVolume;
    bool        m_bSaveCropped3DFocusVolume;
    int         m_nFocusOffset;
    int         m_nFocusDepth;
    bool        m_bSaveCropped3DFixedVolume;
    qlonglong   m_nCropped3DSize;
    qlonglong   m_nCropped3DFocusSize;
    QString     m_strFilename;
    // Optional observer of surface-finding intermediate images (unset in the application).
    SurfaceDebugSink m_surfaceDebugSink;

    NiftiWriter    m_mapWriter;
    NiftiHeader    m_niftiHeader;

    void Allocate(int nx, int ny, int nz, int data_size);
    void Release();
    void FillFrame(int nframe, const float* data);
    void SetFocusSettings(const QVariantMap& map, float* focus_data);
    // Ends frame intake for this volume: later FillFrame calls are ignored, and every frame that
    // never arrived is processed as zeros on the worker thread so the maps are still written and
    // this processor is released. Call from the thread that calls FillFrame, or serialized with it.
    void RequestFinish();

signals:
    void FrameDataReady(int nframe);
    void VolumeProcessed(qlonglong scan_id);
    void Error(const QString& msg);
    void MapsSaved(const QStringList& filenames, qlonglong m_scanId);
    void MapSavingRequested();
    void SurfaceFindingDataAvailable(const QVector<float>&, int, int, int);
    // Queues FinishIncomplete() onto the worker thread.
    void FinishRequested();
    // The volume was finished with `missingFrames` frames left blank (zeros).
    void FramesMissing(const QString& filename, int missingFrames, qlonglong scan_id);

public slots:
    void WriteProcessedMaps();

private slots:
    void ProcessFrame(int nframe);
    void DoWriteProcessedMaps();
    void FinishIncomplete();

private:
    float*  m_dataFocus;
    QList<float*>   m_listAIP;
    QList<float*>   m_listMIP;
    float*  m_dataSurface3D;
    int     m_nFramesReceived;
    QVector<char> m_frameFilled; // Per frame: FillFrame has copied data into m_buffers.
    bool    m_bFinishRequested;  // Set by RequestFinish(); later frames are ignored.
};

#endif // MAPPROCESSOR_H

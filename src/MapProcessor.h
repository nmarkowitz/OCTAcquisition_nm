#ifndef MAPPROCESSOR_H
#define MAPPROCESSOR_H

#include <QObject>
#include <QElapsedTimer>
#include "NiftiWriter.h"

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
    float*      m_dataBirefringence;    // Fitted birefringence (dimensionless), only when saved.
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
    int         m_nOrientationMethod;   // Orientation map: 0 = 5-degree histogram mode (old), 1 = circular mean (PSOCTRec).
    bool        m_bSaveBirefringence;   // Write `_biref.nii` (dual source only).
    double      m_dBirefringenceWavelengthUm; // Centre wavelength for the birefringence fit, um.
    double      m_dOrientationKappa;    // Axis drift with depth in degrees per depth pixel (0.341 on the Linc system; 0 = none).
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

    NiftiWriter    m_mapWriter;
    NiftiHeader    m_niftiHeader;

    void Allocate(int nx, int ny, int nz, int data_size);
    void Release();
    void FillFrame(int nframe, const float* data);
    void SetFocusSettings(const QVariantMap& map, float* focus_data);
    /// Uses `surface` (one depth index per X and frame, [frame * nx + x]) instead of detecting
    /// the surface. Call after Allocate(), with m_bUseSurfaceFinding and m_bSurfaceFinding3D set.
    void SetSurface(const float* surface);

signals:
    void FrameDataReady(int nframe);
    void VolumeProcessed(qlonglong scan_id);
    void Error(const QString& msg);
    void MapsSaved(const QStringList& filenames, qlonglong m_scanId);
    void MapSavingRequested();
    void SurfaceFindingDataAvailable(const QVector<float>&, int, int, int);

public slots:
    void WriteProcessedMaps();

private slots:
    void ProcessFrame(int nframe);
    void DoWriteProcessedMaps();

private:
    float*  m_dataFocus;
    QList<float*>   m_listAIP;
    QList<float*>   m_listMIP;
    float*  m_dataSurface3D;
    int     m_nFramesReceived;
    QElapsedTimer m_surfacePreviewTimer; // Throttles the display-only surface overlay (2D preview in 3D mode, per-frame 2D surface otherwise).
};

#endif // MAPPROCESSOR_H

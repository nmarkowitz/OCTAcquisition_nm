#ifndef MAPPROCESSOR_H
#define MAPPROCESSOR_H

#include <QObject>
#include <QElapsedTimer>
#include "NiftiWriter.h"
#include <vector>

// julia_equivalency_testing copy of src/MapProcessor.h. Additions are marked
// "julia_equivalency_testing"; with m_bJuliaMaps false the class behaves exactly as src/.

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

    NiftiWriter    m_mapWriter;
    NiftiHeader    m_niftiHeader;

    void Allocate(int nx, int ny, int nz, int data_size);
    void Release();
    void FillFrame(int nframe, const float* data);
    void SetFocusSettings(const QVariantMap& map, float* focus_data);
    /// Uses `surface` (one depth index per X and frame, [frame * nx + x]) instead of detecting
    /// the surface. Call after Allocate(), with m_bUseSurfaceFinding and m_bSurfaceFinding3D set.
    void SetSurface(const float* surface);

    // ---- julia_equivalency_testing additions (off by default = application behaviour) ----
    /// The post-FFT processing of PSOCTRec-linc-human-system extract_psoct_metrics (legacy
    /// method, LincHumanSystem preset) instead of the application's maps. Needs
    /// DataProcessor::SetJuliaDepthBins(true), so that processed row r holds the 1-based Julia
    /// depth z = m_nZ/2 - r. The surface is find_surface_plane_guided (needs m_juliaNoiseFloor)
    /// unless SetSurface() gave one; either way surf = clamp(round(Int, surface), 1, nz).
    /// Windows, inclusive in z:
    ///   AIP / MIP / ret      surf .. min(nz, surf + m_nJuliaAipDepth)
    ///   legacy ori / biref   z1 = min(nz, max(1, surf + offset)) .. min(nz, z1 + depth)
    /// Writes <tile>_{surf,aip,mip,ret}_.nii, <tile>_legacy_{biref,ori}_181um_off5_.nii.
    bool        m_bJuliaMaps = false;
    std::vector<double> m_juliaNoiseFloor;      // LincHumanSystem_noise_floor_*.txt, one per z
    bool        m_bJuliaNoTissue = false;       // set when the surface finder rejects the tile
    QString     m_strJuliaSurfaceMessage;
    int         m_nJuliaTissueAlines = 0;
    int         m_nJuliaFallbackAlines = 0;
    double      m_dJuliaPlane[3] = {0, 0, 0};
    int         m_nJuliaAipDepth = 30;          // AIP_DEPTH_PX
    int         m_nJuliaOriOffset = 5;
    int         m_nJuliaOriDepth = 30;
    double      m_dJuliaOriKappaDegPerPx = 0.341; // ori_kappa_deg_per_px
    int         m_nJuliaBirefOffset = 5;        // enfaceOffset
    int         m_nJuliaBirefDepth = 30;        // enfaceDepth
    double      m_dJuliaZSizeUm = 6.02;         // AXIAL_PX_UM
    double      m_dJuliaWavelengthUm = 1.3;     // LAMBDA_UM
    float*      m_dataBiref = NULL;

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
    void ProcessFrameJulia(int nFrame); // julia_equivalency_testing
    void JuliaFindSurface();            // julia_equivalency_testing
    void DoWriteJuliaMaps();            // julia_equivalency_testing
    float*  m_dataFocus;
    QList<float*>   m_listAIP;
    QList<float*>   m_listMIP;
    float*  m_dataSurface3D;
    int     m_nFramesReceived;
    QElapsedTimer m_surfacePreviewTimer; // Throttles the display-only surface overlay (2D preview in 3D mode, per-frame 2D surface otherwise).
};

#endif // MAPPROCESSOR_H

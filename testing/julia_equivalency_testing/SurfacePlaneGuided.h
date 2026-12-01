#ifndef SURFACEPLANEGUIDED_H
#define SURFACEPLANEGUIDED_H

/// @file SurfacePlaneGuided.h
/// C++ port of the Linc human system surface finder, PSOCTRec-linc-human-system
/// src/TissueMetrics.jl: find_surface_plane_guided, with floor_corrected_db, surface_floor_rule,
/// _first_floor_hit and robust_surface_plane (parameters are that function's defaults, as
/// extract_psoct_metrics calls it). Depths are 1-based Julia indices z = 1..nz.

#include <string>
#include <vector>

struct PlaneGuidedParams
{
    int band_px = 10;
    float thr_db = 4.0f;
    int sustain = 10;
    int zmin = 30;
    int med = 7;
    int min_area = 3000;
    float tissue_db = 6.0f;
    int tissue_px = 20;
    int final_med = 5;
    int ransac_iters = 2000;
    double ransac_tol = 3.0;
    unsigned ransac_seed = 1;
};

struct PlaneGuidedResult
{
    bool ok = false;               ///< false: fewer than 500 tissue A-lines (Julia throws; no maps)
    std::vector<float> surface;    ///< [x + nx * y], depth in px of the volume (not yet rounded)
    double plane[3] = {0, 0, 0};   ///< z = p0 + p1 x + p2 y, x / y = 1-based A-line indices
    int tissueAlines = 0;
    int fallbackAlines = 0;        ///< A-lines that took the plane (no floor hit in the band)
    std::string message;
};

/// `dB` is the Julia intensity volume dBI3D_vol, column-major [x + nx * (y + ny * (z - 1))];
/// `floorDb` the noise-floor profile, one value per depth (load_noise_floor_profile).
PlaneGuidedResult FindSurfacePlaneGuided(const float* dB, int nx, int ny, int nz,
                                         const std::vector<double>& floorDb,
                                         const PlaneGuidedParams& params = PlaneGuidedParams());

/// load_noise_floor_profile: one value per line, '#' lines and blank lines skipped.
std::vector<double> LoadNoiseFloorProfile(const std::string& path);

#endif // SURFACEPLANEGUIDED_H

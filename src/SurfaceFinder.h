/// @file SurfaceFinder.h
/// Surface finding: locates the tissue surface in processed intensity data, either per B-scan as
/// frames arrive or once across a whole tile. Both finders run a coarse gradient search over the
/// search bounds, take one median reference depth, run a refined search near it, and median-filter
/// the result. All of their parameters live in SurfaceParams, which is also what the recording
/// session manifest reports, so the recorded values are the values actually used.
#ifndef SURFACEFINDER_H
#define SURFACEFINDER_H

#include <functional>
#include <vector>

/// Every parameter that affects the detected surface.
///
/// Images are processed B-scans in flipped depth: nDimX columns by processedDepth rows, where row
/// j holds FFT bin processedDepth-1-j. The search bounds count bins from zero delay, so the coarse
/// search covers rows [processedDepth-1-searchEnd, processedDepth-searchStart).
struct SurfaceParams
{
    int processedDepth;   ///< Rows per B-scan (half the raw spectral sample count).
    int searchStart;      ///< First bin searched; skips the autocorrelation artifact near zero delay.
    int searchEnd;        ///< Last bin of the coarse search.
    int refineRange;      ///< Rows below the coarse reference depth covered by the refined search.
    int smoothingWidth2D; ///< Box-blur width (X and depth) of the per-B-scan finder.
    int smoothingWidth3D; ///< Box-blur width (X, frames and depth) of the whole-tile finder.
    int medianWidth;      ///< Median-filter width applied to the detected surface.

    /// The parameters the application uses for a recording with this processed depth.
    /// The second angle uses a narrower refine range.
    static SurfaceParams ForAcquisition(int processedDepth, bool secondAngle);
};

/// Optional observer of intermediate images, for tuning and debugging. Each call passes a step
/// name and a width x height float image, row-major with rows of `width` samples. The image is
/// only valid during the call.
typedef std::function<void(const char* step, const float* image, int width, int height)>
    SurfaceDebugSink;

/// Per-B-scan surface finding.
/// @param bscan       nDimX x params.processedDepth intensity image, indexed [row * nDimX + x].
/// @param surfaceOut  Receives one surface row index per column (nDimX values).
/// @param debug       If set, receives the steps "input", "smoothed", "gradient", "max_id" and
///                    "output" (the last two as 0/1 masks), each nDimX x processedDepth.
void FindSurfacePerBScan(const float* bscan, float* surfaceOut, int nDimX,
                         const SurfaceParams& params,
                         const SurfaceDebugSink& debug = SurfaceDebugSink());

/// Whole-tile surface finding: one coarse reference depth for the entire tile, then median
/// filters along both X and frames.
/// @param frames      One pointer per B-scan, each laid out as for FindSurfacePerBScan.
/// @param surfaceOut  Receives nDimX * frames.size() values, indexed [frame * nDimX + x].
/// @param debug       If set, receives the step "output": the surface as an nDimX x frames image.
void FindSurfaceWholeTile(const std::vector<const float*>& frames, float* surfaceOut, int nDimX,
                          const SurfaceParams& params,
                          const SurfaceDebugSink& debug = SurfaceDebugSink());

#endif // SURFACEFINDER_H

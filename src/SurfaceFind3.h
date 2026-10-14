#ifndef SURFACEFIND3_H
#define SURFACEFIND3_H

#include <vector>

// Whole-tile surface finding. Same gradient search as SurfaceFind2D, but with a 10x10x10 box blur
// across X, frames and depth, one coarse surface depth for the entire tile, and 40-sample median
// filters along both X and frames.
//
// frames:      one pointer per frame; each frame is nDimY depth rows of nDimX samples
//              (the processed intensity plane passed to SurfaceFind2D).
// surface_out: nDimX * frames.size() values, indexed [frame * nDimX + x].
// nStart, nEnd, refine_range: as for SurfaceFind2D.
void SurfaceFind3D(const std::vector<const float*>& frames, float* surface_out,
                   int nDimX, int nDimY, int nStart, int nEnd, int refine_range);

#endif // SURFACEFIND3_H

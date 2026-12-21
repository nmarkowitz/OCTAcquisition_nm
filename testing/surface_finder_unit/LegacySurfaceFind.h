/// @file LegacySurfaceFind.h
/// Frozen pre-refactor surface finders, kept only as the reference for surface_finder_unit.
#ifndef LEGACYSURFACEFIND_H
#define LEGACYSURFACEFIND_H

#include <vector>

/// The original SurfaceFind2D (per B-scan).
void LegacySurfaceFind2D(const float* data_in, float* surface_out, int nDimX, int nDimY,
                         int nStart, int nEnd, int refine_range);

/// The original SurfaceFind3D (whole tile).
void LegacySurfaceFind3D(const std::vector<const float*>& frames, float* surface_out, int nDimX,
                         int nDimY, int nStart, int nEnd, int refine_range);

#endif // LEGACYSURFACEFIND_H

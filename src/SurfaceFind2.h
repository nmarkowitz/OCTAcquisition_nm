#ifndef SURFACEFIND2_H
#define SURFACEFIND2_H


void SmoothFilter2D(float* data_in, float* data_out, int nDimX, int nDimY, int len = 5);

void SurfaceFind2D(float* data_in, float* surface_out, int nDimX, int nDimY, int nStart, int nEnd, int refine_range);

#endif // SURFACEFIND2_H

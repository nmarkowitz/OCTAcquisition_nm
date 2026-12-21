/// @file SurfaceFinder.cpp
/// Per-B-scan and whole-tile surface finding. The two finders share the gradient search and the
/// parameters; their smoothing and median filters are kept exactly as they were in the original
/// SurfaceFind2D and SurfaceFind3D, so recorded surfaces are reproduced bit for bit.
#include "SurfaceFinder.h"

#include <algorithm>
#include <cmath>
#include <cstring>

SurfaceParams SurfaceParams::ForAcquisition(int processedDepth, bool secondAngle)
{
    SurfaceParams params;
    params.processedDepth = processedDepth;
    // System-specific offset that keeps the search clear of the autocorrelation artifact.
    params.searchStart = 30;
    params.searchEnd = processedDepth - 2;
    params.refineRange = secondAngle ? 100 : 250;
    params.smoothingWidth2D = 5;
    params.smoothingWidth3D = 10;
    params.medianWidth = 40;
    return params;
}

namespace
{

/// Strongest positive depth gradient plane[j-1] - plane[j] per column, for rows
/// j in [jFirst, jEnd). ids[x] is replaced only where a gradient above zero (and above any earlier
/// row's) is found, so columns without one keep the value the caller put there.
/// Row 0 has no previous row and is never a candidate.
void SearchStrongestRise(const float* plane, int nDimX, int jFirst, int jEnd, int* ids)
{
    jFirst = std::max(1, jFirst);
    for (int i = 0; i < nDimX; i++)
    {
        float maxVal = 0;
        for (int j = jFirst; j < jEnd; j++)
        {
            const float val = plane[(j - 1) * nDimX + i] - plane[j * nDimX + i];
            if (maxVal < val)
            {
                maxVal = val;
                ids[i] = j;
            }
        }
    }
}

/// First row of the coarse search (see SurfaceParams).
int CoarseFirstRow(const SurfaceParams& params)
{
    return params.processedDepth - params.searchEnd - 1;
}

/// One past the last row searched by both the coarse and the refined search.
int SearchEndRow(const SurfaceParams& params)
{
    return params.processedDepth - params.searchStart;
}

// ----- Per-B-scan finder -------------------------------------------------------------------

/// Centered len x len box blur (len/2 on each side); edge pixels average only in-range samples.
void SmoothCentered2D(const float* dataIn, float* dataOut, int nDimX, int nDimY, int len)
{
    const int nHalfLen = len / 2;
    for (int i = 0; i < nDimX; i++)
    {
        for (int j = 0; j < nDimY; j++)
        {
            double val = 0;
            int cnt = 0;
            for (int ii = i - nHalfLen; ii <= i + nHalfLen; ii++)
            {
                for (int jj = j - nHalfLen; jj <= j + nHalfLen; jj++)
                {
                    if (ii >= 0 && ii < nDimX && jj >= 0 && jj < nDimY)
                    {
                        val += dataIn[jj * nDimX + ii];
                        cnt++;
                    }
                }
            }
            dataOut[j * nDimX + i] = (float)(val / cnt);
        }
    }
}

/// Sends a 0/1 mask with one marked row per column to the debug sink.
void EmitRowMask(const SurfaceDebugSink& debug, const char* step, const int* rows, int nDimX,
                 int nDimY)
{
    std::vector<float> mask((size_t)nDimX * nDimY, 0.0f);
    for (int i = 0; i < nDimX; i++)
        mask[(size_t)rows[i] * nDimX + i] = 1;
    debug(step, mask.data(), nDimX, nDimY);
}

// ----- Whole-tile finder -------------------------------------------------------------------

/// In-place box blur of `len` samples along one axis of a [frame][depth][x] volume. The window
/// covers offsets lo..lo+len-1; out-of-range samples count as zero and the sum is always divided
/// by len.
void BoxBlur1D(float* data, int nDimX, int nDimY, int nFrames, int axis, int lo, int len)
{
    const int dims[3] = {nDimX, nDimY, nFrames};
    const long long strides[3] = {1, nDimX, (long long)nDimX * nDimY};
    // The two axes other than `axis` enumerate the lines to filter.
    const int a = (axis == 0) ? 1 : 0;
    const int b = (axis == 2) ? 1 : 2;
    const int n = dims[axis];
    const long long stride = strides[axis];
    std::vector<float> line(n);

    for (int ib = 0; ib < dims[b]; ib++)
    {
        for (int ia = 0; ia < dims[a]; ia++)
        {
            float* start = data + ia * strides[a] + ib * strides[b];
            for (int k = 0; k < n; k++)
                line[k] = start[k * stride];
            for (int k = 0; k < n; k++)
            {
                float sum = 0;
                for (int m = std::max(0, k + lo); m < std::min(n, k + lo + len); m++)
                    sum += line[m];
                start[k * stride] = sum / len;
            }
        }
    }
}

/// Median of v (reorders v). Even counts average the two middle values and round half to even.
int MedianRounded(std::vector<int>& v)
{
    const size_t mid = v.size() / 2;
    std::nth_element(v.begin(), v.begin() + mid, v.end());
    if (v.size() % 2)
        return v[mid];
    const int lower = *std::max_element(v.begin(), v.begin() + mid);
    return (int)std::nearbyint((lower + v[mid]) / 2.0);
}

} // namespace

void FindSurfacePerBScan(const float* bscan, float* surfaceOut, int nDimX,
                         const SurfaceParams& params, const SurfaceDebugSink& debug)
{
    const int nDimY = params.processedDepth;
    const int jEnd = SearchEndRow(params);

    std::vector<float> smoothed((size_t)nDimX * nDimY);
    SmoothCentered2D(bscan, smoothed.data(), nDimX, nDimY, params.smoothingWidth2D);

    if (debug)
    {
        debug("input", bscan, nDimX, nDimY);
        debug("smoothed", smoothed.data(), nDimX, nDimY);
        // The gradient image is only materialised for the sink; the search computes it inline.
        std::vector<float> gradient((size_t)nDimX * nDimY, 0.0f);
        for (int j = 1; j < nDimY; j++)
            for (int i = 0; i < nDimX; i++)
                gradient[(size_t)j * nDimX + i] =
                    smoothed[(size_t)(j - 1) * nDimX + i] - smoothed[(size_t)j * nDimX + i];
        debug("gradient", gradient.data(), nDimX, nDimY);
    }

    // Coarse search; the median of its rows is the reference depth for this B-scan.
    std::vector<int> ids(nDimX, 0);
    SearchStrongestRise(smoothed.data(), nDimX, CoarseFirstRow(params), jEnd, ids.data());
    std::sort(ids.begin(), ids.end());
    const int t = ids[nDimX / 2];

    // Refined search from refineRange above the reference. Columns without a positive gradient
    // keep the (sorted) coarse value at their index, as the original SurfaceFind2D did.
    SearchStrongestRise(smoothed.data(), nDimX, std::max(0, t - params.refineRange), jEnd,
                        ids.data());

    if (debug)
        EmitRowMask(debug, "max_id", ids.data(), nDimX, nDimY);

    // Median filter over [i - medianWidth/2, i + medianWidth/2], truncated at the edges; even
    // window counts take the upper middle value.
    const int half = params.medianWidth / 2;
    std::vector<int> window;
    std::vector<int> outRows(nDimX);
    for (int i = 0; i < nDimX; i++)
    {
        window.assign(ids.begin() + std::max(i - half, 0), ids.begin() + std::min(nDimX, i + half + 1));
        std::sort(window.begin(), window.end());
        outRows[i] = window[window.size() / 2];
        surfaceOut[i] = (float)outRows[i];
    }

    if (debug)
        EmitRowMask(debug, "output", outRows.data(), nDimX, nDimY);
}

void FindSurfaceWholeTile(const std::vector<const float*>& frames, float* surfaceOut, int nDimX,
                          const SurfaceParams& params, const SurfaceDebugSink& debug)
{
    const int nDimY = params.processedDepth;
    const int nFrames = (int)frames.size();
    const long long frameSize = (long long)nDimX * nDimY;
    const long long nColumns = (long long)nDimX * nFrames;
    if (nFrames == 0)
        return;

    std::vector<float> blur(frameSize * nFrames);
    for (int f = 0; f < nFrames; f++)
        memcpy(&blur[f * frameSize], frames[f], sizeof(float) * frameSize);

    // Box blur along X, then frames, then depth, with windows offset -w/2 .. w-1-w/2. Depth index
    // increases toward the top of the image, so its window is mirrored.
    const int w = params.smoothingWidth3D;
    BoxBlur1D(blur.data(), nDimX, nDimY, nFrames, 0, -(w / 2), w);
    BoxBlur1D(blur.data(), nDimX, nDimY, nFrames, 2, -(w / 2), w);
    BoxBlur1D(blur.data(), nDimX, nDimY, nFrames, 1, -(w - 1 - w / 2), w);

    const int jEnd = SearchEndRow(params);

    // Coarse search over the full range, then one reference depth for the whole tile.
    std::vector<int> coarse(nColumns, 0);
    for (int f = 0; f < nFrames; f++)
        SearchStrongestRise(&blur[f * frameSize], nDimX, CoarseFirstRow(params), jEnd,
                            &coarse[f * nDimX]);
    const int t = MedianRounded(coarse);

    // Refined search from refineRange above the reference; columns without an edge use t.
    std::vector<int> refined(nColumns, t);
    for (int f = 0; f < nFrames; f++)
        SearchStrongestRise(&blur[f * frameSize], nDimX, t - params.refineRange, jEnd,
                            &refined[f * nDimX]);

    // Median filters of medianWidth samples (offsets -w/2 .. w-1-w/2, truncated at the edges)
    // along X, then frames.
    const int before = params.medianWidth / 2;
    const int after = params.medianWidth - before - 1;
    std::vector<int> alongX(nColumns);
    std::vector<int> window;
    for (int f = 0; f < nFrames; f++)
    {
        for (int i = 0; i < nDimX; i++)
        {
            const std::vector<int>::const_iterator row = refined.begin() + f * nDimX;
            window.assign(row + std::max(0, i - before), row + std::min(nDimX - 1, i + after) + 1);
            alongX[f * nDimX + i] = MedianRounded(window);
        }
    }
    for (int f = 0; f < nFrames; f++)
    {
        for (int i = 0; i < nDimX; i++)
        {
            window.clear();
            for (int g = std::max(0, f - before); g <= std::min(nFrames - 1, f + after); g++)
                window.push_back(alongX[g * nDimX + i]);
            surfaceOut[f * nDimX + i] = (float)MedianRounded(window);
        }
    }

    if (debug)
        debug("output", surfaceOut, nDimX, nFrames);
}

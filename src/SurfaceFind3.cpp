#include "SurfaceFind3.h"
#include <algorithm>
#include <cmath>
#include <string.h>

// Number of samples in each box-blur pass and median-filter window.
static const int kBlurLength = 10;
static const int kMedianLength = 40;

// In-place 10-sample box blur along one axis of a [frame][depth][x] volume. The window covers
// offsets lo..lo+9; out-of-range samples count as zero and the sum is always divided by 10.
static void BoxBlur1D(float* data, int nDimX, int nDimY, int nFrames, int axis, int lo)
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
                for (int m = std::max(0, k + lo); m < std::min(n, k + lo + kBlurLength); m++)
                    sum += line[m];
                start[k * stride] = sum / kBlurLength;
            }
        }
    }
}

// Median of v (reorders v). Even counts average the two middle values and round half to even.
static int MedianRounded(std::vector<int>& v)
{
    const size_t mid = v.size() / 2;
    std::nth_element(v.begin(), v.begin() + mid, v.end());
    if (v.size() % 2)
        return v[mid];
    const int lower = *std::max_element(v.begin(), v.begin() + mid);
    return (int)std::nearbyint((lower + v[mid]) / 2.0);
}

void SurfaceFind3D(const std::vector<const float*>& frames, float* surface_out,
                   int nDimX, int nDimY, int nStart, int nEnd, int refine_range)
{
    const int nFrames = (int)frames.size();
    const long long frameSize = (long long)nDimX * nDimY;
    const long long nColumns = (long long)nDimX * nFrames;
    if (nFrames == 0)
        return;

    std::vector<float> blur(frameSize * nFrames);
    for (int f = 0; f < nFrames; f++)
        memcpy(&blur[f * frameSize], frames[f], sizeof(float) * frameSize);

    // 10x10x10 box blur: X, then frames, then depth. Windows cover offsets -5..+4; depth index
    // increases toward the top of the image here, so its window is mirrored to -4..+5.
    BoxBlur1D(blur.data(), nDimX, nDimY, nFrames, 0, -5);
    BoxBlur1D(blur.data(), nDimX, nDimY, nFrames, 2, -5);
    BoxBlur1D(blur.data(), nDimX, nDimY, nFrames, 1, -4);

    // Strongest positive gradient blur[j-1] - blur[j] per column for j in [jFirst, nDimY - nStart),
    // the same sign convention as SurfaceFind2D. Columns without a positive gradient keep ids[].
    auto search = [&](int jFirst, std::vector<int>& ids)
    {
        jFirst = std::max(1, jFirst);
        for (int f = 0; f < nFrames; f++)
        {
            const float* frame = &blur[f * frameSize];
            for (int i = 0; i < nDimX; i++)
            {
                float max_val = 0;
                for (int j = jFirst; j < nDimY - nStart; j++)
                {
                    const float val = frame[(j - 1) * nDimX + i] - frame[j * nDimX + i];
                    if (max_val < val)
                    {
                        max_val = val;
                        ids[f * nDimX + i] = j;
                    }
                }
            }
        }
    };

    // Coarse search over the full range, then one reference depth for the whole tile.
    std::vector<int> coarse(nColumns, 0);
    search(nDimY - nEnd - 1, coarse);
    const int t = MedianRounded(coarse);

    // Refined search down to refine_range below the tile surface; columns without an edge use t.
    std::vector<int> refined(nColumns, t);
    search(t - refine_range, refined);

    // 40-sample median filters (offsets -20..+19, truncated at the edges) along X, then frames.
    const int before = kMedianLength / 2;
    const int after = kMedianLength - before - 1;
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
            surface_out[f * nDimX + i] = (float)MedianRounded(window);
        }
    }
}

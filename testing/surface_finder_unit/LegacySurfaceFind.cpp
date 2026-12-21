/// @file LegacySurfaceFind.cpp
/// Frozen copy of the surface finders as they were before SurfaceFinder.cpp replaced them
/// (src/SurfaceFind2.cpp and src/SurfaceFind3.cpp). Only the first-call debug NIfTI dumps and the
/// qDebug lines were removed, and MSVC's __max/__min replaced by std::max/std::min. The unit test
/// checks that SurfaceFinder reproduces these results exactly. Do not edit the algorithms here.
#include "LegacySurfaceFind.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

static void LegacySmoothFilter2D(const float* data_in, float* data_out, int nDimX, int nDimY, int len)
{
    int nHalfLen = len/2;
    for (int i = 0; i < nDimX; i++)
    {
        for (int j = 0; j < nDimY; j++)
        {
            double val = 0;
            int cnt = 0;
            for (int ii = i-nHalfLen; ii <= i+nHalfLen; ii++)
            {
                for (int jj = j-nHalfLen; jj <= j+nHalfLen; jj++)
                {
                    if (ii >= 0 && ii < nDimX && jj >= 0 && jj < nDimY)
                    {
                        val += data_in[jj*nDimX+ii];
                        cnt++;
                    }
                }
            }
            data_out[j*nDimX+i] = (float)(val/cnt);
        }
    }
}

void LegacySurfaceFind2D(const float* data_in, float* surface_out, int nDimX, int nDimY, int nStart, int nEnd, int refine_range)
{

    // for tilted angle, change refine_range to 150
    float* data = new float[nDimX*nDimY];
    LegacySmoothFilter2D(data_in, data, nDimX, nDimY, 5); //original call to SmoothFilter2D
    //LegacySmoothFilter2D(data_in, data, nDimX, nDimY, 25);
    // find diff
    float* diff = new float[nDimX*nDimY];
    memset(diff, 0, sizeof(float)*nDimX); // Row 0 has no previous row; keep it out of the max search.
    for (int i = 0; i < nDimX; i++)
    {
        for (int j = 1; j < nDimY; j++)
        {
        //   diff[j*nDimX+i] = fabs(data[j*nDimX+i] - data[(j-1)*nDimX+i]);
            diff[j*nDimX+i] = - data[j*nDimX+i] + data[(j-1)*nDimX+i];
        }
    }


    // find max indices
    std::vector<int> max_id(nDimX);
    float* max_val = new float[nDimX];
    memset(max_val, 0, sizeof(float)*nDimX);
    for (int i = 0; i < nDimX; i++)
    {
        for (int j = nDimY-nEnd-1; j < nDimY-nStart; j++)
        {
            float val = diff[j*nDimX+i];
            if (max_val[i] < val)
            {
                max_val[i] = val;
                max_id[i] = j;
            }
        }
    }

    std::sort(max_id.begin(), max_id.end());

    int t = max_id[nDimX/2];
//    qDebug() << t;

    // find max indices using refined range
    memset(max_val, 0, sizeof(float)*nDimX);
    int j_start = t-refine_range;
    if (j_start < 0)
        j_start = 0;
    for (int i = 0; i < nDimX; i++)
    {
        for (int j = j_start; j < nDimY-nStart; j++)
        {
            float val = diff[j*nDimX+i];
            if (max_val[i] < val)
            {
                max_val[i] = val;
                max_id[i] = j;
            }
        }
    }


    // median filter max_id
    int len = 40;
    for (int i = 0; i < nDimX; i++)
    {
        auto first = max_id.begin() + std::max(i-len/2, 0);
        auto last = max_id.begin() + std::min(nDimX, i+len/2+1);
        std::vector<int> vec(first, last);
        std::sort(vec.begin(), vec.end());
        surface_out[i] = vec[vec.size()/2];
    }


    delete[] max_val;
    delete[] diff;
    delete[] data;

}

// Number of samples in each box-blur pass and median-filter window.
static const int kBlurLength = 10;
static const int kMedianLength = 40;

// In-place 10-sample box blur along one axis of a [frame][depth][x] volume. The window covers
// offsets lo..lo+9; out-of-range samples count as zero and the sum is always divided by 10.
static void LegacyBoxBlur1D(float* data, int nDimX, int nDimY, int nFrames, int axis, int lo)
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
static int LegacyMedianRounded(std::vector<int>& v)
{
    const size_t mid = v.size() / 2;
    std::nth_element(v.begin(), v.begin() + mid, v.end());
    if (v.size() % 2)
        return v[mid];
    const int lower = *std::max_element(v.begin(), v.begin() + mid);
    return (int)std::nearbyint((lower + v[mid]) / 2.0);
}

void LegacySurfaceFind3D(const std::vector<const float*>& frames, float* surface_out,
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
    LegacyBoxBlur1D(blur.data(), nDimX, nDimY, nFrames, 0, -5);
    LegacyBoxBlur1D(blur.data(), nDimX, nDimY, nFrames, 2, -5);
    LegacyBoxBlur1D(blur.data(), nDimX, nDimY, nFrames, 1, -4);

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
    const int t = LegacyMedianRounded(coarse);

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
            alongX[f * nDimX + i] = LegacyMedianRounded(window);
        }
    }
    for (int f = 0; f < nFrames; f++)
    {
        for (int i = 0; i < nDimX; i++)
        {
            window.clear();
            for (int g = std::max(0, f - before); g <= std::min(nFrames - 1, f + after); g++)
                window.push_back(alongX[g * nDimX + i]);
            surface_out[f * nDimX + i] = (float)LegacyMedianRounded(window);
        }
    }
}

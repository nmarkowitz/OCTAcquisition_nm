/// @file AlineJitterCorrection.cpp

#include "AlineJitterCorrection.h"

#include <algorithm>
#include <cmath>

namespace
{

inline int Clamp(int i, int n)
{
    return std::min(n - 1, std::max(0, i));
}

} // namespace

/// Julia `highpass`: subtracts the mean of the samples within 15 of each sample (truncated at edges).
void AlineJitterCorrection::Highpass(const float* in, float* out, int n)
{
    m_prefix.resize(n + 1);
    m_prefix[0] = 0;
    for (int i = 0; i < n; i++)
        m_prefix[i + 1] = m_prefix[i] + in[i];
    for (int i = 0; i < n; i++)
    {
        const int lo = std::max(0, i - kHighpassHalfWidth);
        const int hi = std::min(n - 1, i + kHighpassHalfWidth);
        out[i] = float(in[i] - (m_prefix[hi + 1] - m_prefix[lo]) / (hi - lo + 1));
    }
}

/// Julia `template`: highpassed mean of each channel after undoing the current shifts.
void AlineJitterCorrection::Template(const float* bscan, int nSamples, int nX, int nChannels)
{
    m_mean.assign(size_t(nSamples) * nChannels, 0.0);
    for (int c = 0; c < nChannels; c++)
    {
        double* mean = &m_mean[size_t(c) * nSamples];
        for (int x = 0; x < nX; x++)
        {
            const float* line = bscan + (size_t(c) * nX + x) * nSamples;
            const int s = m_shifts[x];
            for (int i = 0; i < nSamples; i++)
                mean[i] += line[Clamp(i + s, nSamples)];
        }
    }
    m_line.resize(nSamples);
    m_template.resize(size_t(nSamples) * nChannels);
    for (int c = 0; c < nChannels; c++)
    {
        for (int i = 0; i < nSamples; i++)
            m_line[i] = float(m_mean[size_t(c) * nSamples + i] / nX);
        Highpass(m_line.data(), &m_template[size_t(c) * nSamples], nSamples);
    }
}

/// Julia `find_shifts`: the shift k in -3..3 (first maximum) that best lines the highpassed original
/// A-line up with the shifted template, co and cross scored together.
void AlineJitterCorrection::FindShifts(int nSamples, int nX, int nChannels)
{
    for (int x = 0; x < nX; x++)
    {
        int best = -kMaxShift;
        double bestScore = -INFINITY;
        for (int k = -kMaxShift; k <= kMaxShift; k++)
        {
            // dot(shift(template, k), line) with shift(v, k)[i] = v[clamp(i - k)].
            double score = 0;
            for (int c = 0; c < nChannels; c++)
            {
                const float* t = &m_template[size_t(c) * nSamples];
                const float* line = &m_highpassed[(size_t(c) * nX + x) * nSamples];
                for (int i = 0; i < nSamples; i++)
                    score += double(t[Clamp(i - k, nSamples)]) * line[i];
            }
            if (score > bestScore)
            {
                bestScore = score;
                best = k;
            }
        }
        m_shifts[x] = best;
    }
}

int AlineJitterCorrection::Apply(float* bscan, int nSamples, int nX, bool dualSource)
{
    if (nSamples < 2 * kHighpassHalfWidth + 2 || nX < 1)
        return 0;
    const int nChannels = dualSource ? 2 : 1;
    const int nColumns = nChannels * nX;

    // Shifts are always scored against the original A-lines, as in the Julia code.
    m_highpassed.resize(size_t(nSamples) * nColumns);
    for (int column = 0; column < nColumns; column++)
        Highpass(bscan + size_t(column) * nSamples, &m_highpassed[size_t(column) * nSamples], nSamples);

    m_shifts.assign(nX, 0);
    Template(bscan, nSamples, nX, nChannels);
    FindShifts(nSamples, nX, nChannels);
    Template(bscan, nSamples, nX, nChannels); // Second pass, cleaner average.
    FindShifts(nSamples, nX, nChannels);

    // Julia `undo_shifts`: out = shift(line, -s), i.e. out[i] = line[clamp(i + s)].
    int moved = 0;
    m_line.resize(nSamples);
    for (int x = 0; x < nX; x++)
    {
        const int s = m_shifts[x];
        if (s == 0)
            continue;
        moved++;
        for (int c = 0; c < nChannels; c++)
        {
            float* line = bscan + (size_t(c) * nX + x) * nSamples;
            std::copy(line, line + nSamples, m_line.begin());
            for (int i = 0; i < nSamples; i++)
                line[i] = m_line[Clamp(i + s, nSamples)];
        }
    }
    return moved;
}

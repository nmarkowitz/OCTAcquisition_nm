/// @file AlineJitterCorrection.h
/// Realigns A-lines whose spectra start a sample or two late (live port of the Julia jitter fix).

#ifndef ALINEJITTERCORRECTION_H
#define ALINEJITTERCORRECTION_H

#include <vector>

/// Works on one B-scan of float spectra laid out [sample, column]. A dual-source B-scan holds nX co
/// columns followed by nX cross columns; a co/cross pair always gets the same shift. One instance
/// per DataProcessor: the work buffers are reused between B-scans and are not shared across threads.
class AlineJitterCorrection
{
public:
    static const int kMaxShift = 3; // Shifts searched over -3..3 samples.
    static const int kHighpassHalfWidth = 15; // Envelope = centred 31-sample mean.

    /// Finds each A-line's shift against the B-scan's mean spectrum (two passes) and shifts it back,
    /// in place, repeating the edge sample.
    /// @return Number of A-line positions that were moved.
    int Apply(float* bscan, int nSamples, int nX, bool dualSource);

    /// Shifts found by the last Apply call, one per A-line position (for tests and diagnostics).
    const std::vector<int>& Shifts() const { return m_shifts; }

private:
    void Highpass(const float* in, float* out, int n);
    void Template(const float* bscan, int nSamples, int nX, int nChannels);
    void FindShifts(int nSamples, int nX, int nChannels);

    std::vector<float> m_highpassed; // Highpassed original columns, [sample, column].
    std::vector<float> m_template; // Highpassed mean spectrum per channel, [sample, channel].
    std::vector<double> m_mean;
    std::vector<double> m_prefix;
    std::vector<float> m_line;
    std::vector<int> m_shifts;
};

#endif // ALINEJITTERCORRECTION_H

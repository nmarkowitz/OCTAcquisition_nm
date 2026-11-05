/// @file ArtifactReconstruction.cpp
/// C++ port of the Julia spectral reconstruction that removes fixed-pattern artifact lines. Index
/// conventions follow the Julia code with 0-based indices; all arithmetic is double precision.

#include "ArtifactReconstruction.h"

#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>
#include <cmath>
#include <numeric>

#include "AlineJitterCorrection.h"
#include "fftw3.h"

namespace
{

const int kHighpassHalfWidth = 15; // Envelope removed by a centered 31-sample mean.
const int kMaxShift = 3; // A-line jitter searched over -3..3 samples.

/// Reads a flat JSON array of numbers.
bool ReadNumbers(const QJsonObject& root, const char* key, QVector<double>* values)
{
    const QJsonArray array = root.value(QLatin1String(key)).toArray();
    values->clear();
    foreach (const QJsonValue& value, array)
        values->append(value.toDouble());
    return !values->isEmpty();
}

/// Julia `highpass`: subtracts the mean of the samples within 15 of each sample (truncated).
void Highpass(const double* in, double* out, int n, std::vector<double>& prefix)
{
    prefix.resize(n + 1);
    prefix[0] = 0;
    for (int i = 0; i < n; i++)
        prefix[i + 1] = prefix[i] + in[i];
    for (int i = 0; i < n; i++)
    {
        const int lo = std::max(0, i - kHighpassHalfWidth);
        const int hi = std::min(n - 1, i + kHighpassHalfWidth);
        out[i] = in[i] - (prefix[hi + 1] - prefix[lo]) / (hi - lo + 1);
    }
}

/// Julia `shift(v, -s)`: moves an A-line back by its jitter s, repeating the edge sample.
inline double Unshifted(const short* aline, int i, int s, int n)
{
    return aline[std::min(n - 1, std::max(0, i + s))];
}

/// Spectral column `column` (0..2nX-1) of B-scan `frame`.
inline const short* Aline(const short* spectral, int nSamples, int nX, int frame, int column)
{
    return spectral + ((long long)frame * 2 * nX + column) * nSamples;
}

/// Julia `template`: highpassed mean co and cross spectra after undoing the current shifts.
void Template(const short* spectral, int nSamples, int nX, int nFrames, const std::vector<int>& shifts,
              std::vector<double>* templateCo, std::vector<double>* templateCross)
{
    // Sum each B-scan separately, then add them in order, so results do not depend on threading.
    std::vector<double> perFrame((size_t)nFrames * 2 * nSamples, 0.0);
#pragma omp parallel for schedule(static)
    for (int y = 0; y < nFrames; y++)
    {
        double* sum = &perFrame[(size_t)y * 2 * nSamples];
        for (int x = 0; x < nX; x++)
        {
            const int s = shifts[(size_t)y * nX + x];
            const short* co = Aline(spectral, nSamples, nX, y, x);
            const short* cross = Aline(spectral, nSamples, nX, y, nX + x);
            for (int i = 0; i < nSamples; i++)
            {
                sum[i] += Unshifted(co, i, s, nSamples);
                sum[nSamples + i] += Unshifted(cross, i, s, nSamples);
            }
        }
    }
    std::vector<double> mean(2 * nSamples, 0.0);
    for (int y = 0; y < nFrames; y++)
        for (int i = 0; i < 2 * nSamples; i++)
            mean[i] += perFrame[(size_t)y * 2 * nSamples + i];
    const double count = (double)nX * nFrames;
    for (int i = 0; i < 2 * nSamples; i++)
        mean[i] /= count;

    std::vector<double> prefix;
    templateCo->resize(nSamples);
    templateCross->resize(nSamples);
    Highpass(&mean[0], templateCo->data(), nSamples, prefix);
    Highpass(&mean[nSamples], templateCross->data(), nSamples, prefix);
}

/// Julia `find_shifts`: per A-line, the shift k in -3..3 (first maximum) that best aligns the
/// highpassed co and cross spectra with the shifted templates. Always reads the original spectra.
std::vector<int> FindShifts(const short* spectral, int nSamples, int nX, int nFrames,
                            const std::vector<double>& templateCo,
                            const std::vector<double>& templateCross)
{
    std::vector<int> shifts((size_t)nFrames * nX);
#pragma omp parallel
    {
        std::vector<double> co(nSamples), cross(nSamples), work(nSamples), prefix;
#pragma omp for schedule(static)
        for (int y = 0; y < nFrames; y++)
        {
            for (int x = 0; x < nX; x++)
            {
                const short* coLine = Aline(spectral, nSamples, nX, y, x);
                const short* crossLine = Aline(spectral, nSamples, nX, y, nX + x);
                for (int i = 0; i < nSamples; i++)
                    work[i] = coLine[i];
                Highpass(work.data(), co.data(), nSamples, prefix);
                for (int i = 0; i < nSamples; i++)
                    work[i] = crossLine[i];
                Highpass(work.data(), cross.data(), nSamples, prefix);

                int best = -kMaxShift;
                double bestScore = -INFINITY;
                for (int k = -kMaxShift; k <= kMaxShift; k++)
                {
                    // dot(shift(template, k), line), with shift(v, k)[i] = v[clamp(i - k)].
                    double score = 0;
                    for (int i = 0; i < nSamples; i++)
                    {
                        const int src = std::min(nSamples - 1, std::max(0, i - k));
                        score += templateCo[src] * co[i] + templateCross[src] * cross[i];
                    }
                    if (score > bestScore)
                    {
                        bestScore = score;
                        best = k;
                    }
                }
                shifts[(size_t)y * nX + x] = best;
            }
        }
    }
    return shifts;
}

} // namespace

std::vector<int> FindArtifactShifts(const short* spectral, int nSamples, int nX, int nFrames)
{
    // Two passes, the second against the template of the realigned spectra.
    std::vector<int> shifts((size_t)nFrames * nX, 0);
    std::vector<double> templateCo, templateCross;
    Template(spectral, nSamples, nX, nFrames, shifts, &templateCo, &templateCross);
    shifts = FindShifts(spectral, nSamples, nX, nFrames, templateCo, templateCross);
    Template(spectral, nSamples, nX, nFrames, shifts, &templateCo, &templateCross);
    shifts = FindShifts(spectral, nSamples, nX, nFrames, templateCo, templateCross);
    return shifts;
}

std::vector<int> FindLiveShifts(const short* spectral, int nSamples, int nX, int nFrames,
                                double* msPerBscan)
{
    std::vector<int> shifts((size_t)nFrames * nX, 0);
    double totalNs = 0;
#pragma omp parallel reduction(+ : totalNs)
    {
        // One corrector per thread, like one per DataProcessor in the application.
        AlineJitterCorrection corrector;
        std::vector<float> bscan((size_t)2 * nX * nSamples);
#pragma omp for schedule(static)
        for (int y = 0; y < nFrames; y++)
        {
            // The application corrects its float copy of the B-scan (Bscan_Orig) in place.
            const short* in = Aline(spectral, nSamples, nX, y, 0);
            std::copy(in, in + bscan.size(), bscan.begin());
            QElapsedTimer timer;
            timer.start();
            corrector.Apply(bscan.data(), nSamples, nX, true);
            totalNs += (double)timer.nsecsElapsed();
            const std::vector<int>& found = corrector.Shifts();
            std::copy(found.begin(), found.end(), shifts.begin() + (size_t)y * nX);
        }
    }
    if (msPerBscan)
        *msPerBscan = nFrames > 0 ? totalNs / 1e6 / nFrames : 0;
    return shifts;
}

bool ReadSpectralCalibration(const QString& jsonPath, SpectralCalibration* calibration,
                             QString* error)
{
    QFile file(jsonPath);
    if (!file.open(QIODevice::ReadOnly))
    {
        *error = QString("cannot read calibration %1").arg(jsonPath);
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (!document.isObject())
    {
        *error = QString("cannot parse %1: %2").arg(jsonPath, parseError.errorString());
        return false;
    }
    const QJsonObject root = document.object();
    if (!ReadNumbers(root, "nonuniform_phase", &calibration->nonuniformPhase) ||
        !ReadNumbers(root, "uniform_phase", &calibration->uniformPhase))
    {
        *error = QString("%1 has no nonuniform_phase/uniform_phase").arg(jsonPath);
        return false;
    }
    calibration->dispersion.clear();
    foreach (const QJsonValue& value, root.value("dispersion_coefficients").toArray())
    {
        const QJsonArray pair = value.toArray();
        calibration->dispersion.push_back(
            std::complex<double>(pair.at(0).toDouble(), pair.at(1).toDouble()));
    }
    if (calibration->dispersion.empty())
    {
        *error = QString("%1 has no dispersion_coefficients").arg(jsonPath);
        return false;
    }
    return true;
}

bool ReconstructArtifactCorrected(const short* spectral, int nSamples, int nX, int nFrames,
                                  int nDepth, const SpectralCalibration& calibration,
                                  const std::vector<int>& shifts, std::vector<float>* volume,
                                  QString* error)
{
    const int n = nSamples;
    if (calibration.nonuniformPhase.size() != n || calibration.uniformPhase.size() != n ||
        (int)calibration.dispersion.size() < n)
    {
        *error = QString("calibration has %1/%2 phase samples and %3 dispersion coefficients; "
                         "the spectra have %4 samples")
                     .arg(calibration.nonuniformPhase.size())
                     .arg(calibration.uniformPhase.size())
                     .arg(calibration.dispersion.size())
                     .arg(n);
        return false;
    }
    if (nDepth > n)
    {
        *error = QString("depth %1 exceeds the %2 spectral samples").arg(nDepth).arg(n);
        return false;
    }
    if (shifts.size() != (size_t)nFrames * nX)
    {
        *error = QString("%1 A-line shifts given for %2 A-line positions")
                     .arg(shifts.size()).arg((qlonglong)nFrames * nX);
        return false;
    }

    // 1. Linear interpolation from the measured k positions to the even ones, set up once.
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        return calibration.nonuniformPhase[a] < calibration.nonuniformPhase[b];
    });
    std::vector<double> kSorted(n);
    for (int i = 0; i < n; i++)
        kSorted[i] = calibration.nonuniformPhase[order[i]];
    std::vector<int> left(n);
    std::vector<double> weight(n);
    for (int i = 0; i < n; i++)
    {
        const double k = calibration.uniformPhase[i];
        // searchsortedlast: last index with kSorted <= k, clamped to a valid interval.
        const int last = (int)(std::upper_bound(kSorted.begin(), kSorted.end(), k) - kSorted.begin()) - 1;
        left[i] = std::min(n - 2, std::max(0, last));
        weight[i] = (k - kSorted[left[i]]) / (kSorted[left[i] + 1] - kSorted[left[i]]);
    }

    // 2. A-line jitter: `shifts` comes from the caller (whole tile, live per B-scan, or none).

    // 3. Background: each realigned A-line position's mean spectrum over all B-scans.
    std::vector<double> background((size_t)2 * nX * n, 0.0);
#pragma omp parallel for schedule(static)
    for (int column = 0; column < 2 * nX; column++)
    {
        double* mean = &background[(size_t)column * n];
        const int x = column % nX;
        for (int y = 0; y < nFrames; y++)
        {
            const short* line = Aline(spectral, n, nX, y, column);
            const int s = shifts[(size_t)y * nX + x];
            for (int i = 0; i < n; i++)
                mean[i] += Unshifted(line, i, s, n);
        }
        for (int i = 0; i < n; i++)
            mean[i] /= nFrames;
    }

    // 4. Resample, correct dispersion, FFT, and keep the first nDepth bins of co + cross power.
    volume->assign((size_t)nX * nDepth * nFrames, 0.0f);
    fftw_complex* planIn = fftw_alloc_complex(n);
    fftw_complex* planOut = fftw_alloc_complex(n);
    const fftw_plan plan = fftw_plan_dft_1d(n, planIn, planOut, FFTW_FORWARD, FFTW_ESTIMATE);
    fftw_free(planIn);
    fftw_free(planOut);

#pragma omp parallel
    {
        // fftw_execute_dft is thread-safe; fftw_alloc keeps the plan's alignment.
        fftw_complex* in = fftw_alloc_complex(n);
        fftw_complex* out = fftw_alloc_complex(n);
        std::vector<double> sorted(n), power(nDepth);
#pragma omp for schedule(static)
        for (int y = 0; y < nFrames; y++)
        {
            float* frame = volume->data() + (size_t)y * nX * nDepth;
            for (int x = 0; x < nX; x++)
            {
                std::fill(power.begin(), power.end(), 0.0);
                const int s = shifts[(size_t)y * nX + x];
                for (int column = x; column < 2 * nX; column += nX)
                {
                    const short* line = Aline(spectral, n, nX, y, column);
                    const double* mean = &background[(size_t)column * n];
                    for (int i = 0; i < n; i++)
                        sorted[i] = Unshifted(line, order[i], s, n) - mean[order[i]];
                    for (int i = 0; i < n; i++)
                    {
                        const double even = sorted[left[i]] * (1 - weight[i]) +
                                            sorted[left[i] + 1] * weight[i];
                        in[i][0] = even * calibration.dispersion[i].real();
                        in[i][1] = even * calibration.dispersion[i].imag();
                    }
                    fftw_execute_dft(plan, in, out);
                    for (int z = 0; z < nDepth; z++)
                        power[z] += out[z][0] * out[z][0] + out[z][1] * out[z][1];
                }
                // The application stores depth bottom-up: processed index j holds bin nDepth-1-j.
                for (int z = 0; z < nDepth; z++)
                    frame[(size_t)(nDepth - 1 - z) * nX + x] = (float)(10 * std::log10(power[z]));
            }
        }
        fftw_free(in);
        fftw_free(out);
    }
    fftw_destroy_plan(plan);
    return true;
}

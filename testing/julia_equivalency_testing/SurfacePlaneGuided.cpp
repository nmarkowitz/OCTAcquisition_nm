/// @file SurfacePlaneGuided.cpp
/// Port of TissueMetrics.jl find_surface_plane_guided (PSOCTRec-linc-human-system). Each step
/// names the Julia function it reproduces. Known deviation: the RANSAC start of
/// robust_surface_plane draws its 3-point samples from std::mt19937 instead of Julia's
/// MersenneTwister(1) stream; the Tukey IRLS refinement that follows converges to the same
/// plane from any good start (|dp| < 1e-4), so the plane, and the surface, normally agree.

#include "SurfacePlaneGuided.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>
#include <random>

namespace
{

/// Julia round(Int, v): nearest, ties to even.
inline int JuliaRound(double v)
{
    return static_cast<int>(std::nearbyint(v));
}

/// Statistics.median of a small sample (destroys the order of `v`): middle element, or the
/// mean of the two middle elements (Statistics.middle(a, b) = a/2 + b/2) for an even count.
template <typename T>
T Median(std::vector<T>& v)
{
    const size_t n = v.size();
    std::sort(v.begin(), v.end());
    if (n % 2)
        return v[n / 2];
    return v[n / 2 - 1] / T(2) + v[n / 2] / T(2);
}

/// Solves the 3x3 system A p = b by Gaussian elimination with partial pivoting (as Julia's `\`
/// on a dense 3x3 matrix, LU with partial pivoting). Returns false when singular.
bool Solve3(double A[3][3], double b[3], double p[3])
{
    int perm[3] = {0, 1, 2};
    double M[3][4];
    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
            M[i][j] = A[i][j];
        M[i][3] = b[i];
    }
    for (int k = 0; k < 3; ++k)
    {
        int pivot = k;
        for (int i = k + 1; i < 3; ++i)
            if (std::fabs(M[i][k]) > std::fabs(M[pivot][k]))
                pivot = i;
        if (M[pivot][k] == 0)
            return false;
        if (pivot != k)
        {
            for (int j = 0; j < 4; ++j)
                std::swap(M[k][j], M[pivot][j]);
            std::swap(perm[k], perm[pivot]);
        }
        for (int i = k + 1; i < 3; ++i)
        {
            const double f = M[i][k] / M[k][k];
            for (int j = k; j < 4; ++j)
                M[i][j] -= f * M[k][j];
        }
    }
    for (int i = 2; i >= 0; --i)
    {
        double s = M[i][3];
        for (int j = i + 1; j < 3; ++j)
            s -= M[i][j] * p[j];
        p[i] = s / M[i][i];
    }
    return true;
}

double Det3(const double A[3][3])
{
    return A[0][0] * (A[1][1] * A[2][2] - A[1][2] * A[2][1]) -
           A[0][1] * (A[1][0] * A[2][2] - A[1][2] * A[2][0]) +
           A[0][2] * (A[1][0] * A[2][1] - A[1][1] * A[2][0]);
}

/// _first_floor_hit on one A-line of c (`line[z - 1]`, z 1-based): the first z in [z0, z1] with
/// c[z] > thr and median(c[z .. z + sustain - 1]) > thr; 0 when none.
int FirstFloorHit(const double* line, int z0, int z1, float thr, int sustain, std::vector<double>& scratch)
{
    for (int z = z0; z <= z1; ++z)
    {
        if (!(line[z - 1] > thr))
            continue;
        scratch.assign(line + z - 1, line + z - 1 + sustain);
        if (Median(scratch) > thr)
            return z;
    }
    return 0;
}

} // namespace

std::vector<double> LoadNoiseFloorProfile(const std::string& path)
{
    std::vector<double> values;
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line))
    {
        const size_t first = line.find_first_not_of(" \t\r\n");
        if (first == std::string::npos || line[first] == '#')
            continue;
        values.push_back(std::stod(line.substr(first)));
    }
    return values;
}

PlaneGuidedResult FindSurfacePlaneGuided(const float* dB, int nx, int ny, int nz,
                                         const std::vector<double>& floorDb,
                                         const PlaneGuidedParams& P)
{
    PlaneGuidedResult result;
    if (int(floorDb.size()) != nz)
    {
        result.message = "the noise-floor profile has " + std::to_string(floorDb.size()) +
                         " depth px, the volume " + std::to_string(nz);
        return result;
    }
    const size_t nxy = size_t(nx) * ny, nvox = nxy * nz;
    const float nan = std::numeric_limits<float>::quiet_NaN();

    // ---- floor_corrected_db: c = Float32(dB) - Float32(floor(z)), then imfilter with
    // Kernel.gaussian((2, 2, 2)) (9 taps per axis, exp(-x^2 / 8) normalised, Float64), border
    // "replicate". The dense 3D kernel is the product of the three 1D ones, so filtering axis by
    // axis gives the same result. The last pass writes c A-line by A-line: cA[(x + nx y) nz + z-1].
    double g[9], gsum = 0;
    for (int k = -4; k <= 4; ++k)
        gsum += (g[k + 4] = std::exp(-double(k * k) / (2.0 * 2 * 2)));
    for (double& w : g)
        w /= gsum;
    std::vector<double> a(nvox), b(nvox);
    for (int z = 0; z < nz; ++z)
    {
        const float f = float(floorDb[z]);
        for (size_t i = 0; i < nxy; ++i)
            a[i + nxy * z] = double(dB[i + nxy * z] - f);
    }
    for (int z = 0; z < nz; ++z) // along x
        for (int y = 0; y < ny; ++y)
        {
            const double* in = &a[size_t(nx) * (y + size_t(ny) * z)];
            double* out = &b[size_t(nx) * (y + size_t(ny) * z)];
            for (int x = 0; x < nx; ++x)
            {
                double s = 0;
                for (int k = -4; k <= 4; ++k)
                    s += g[k + 4] * in[std::min(nx - 1, std::max(0, x + k))];
                out[x] = s;
            }
        }
    for (int z = 0; z < nz; ++z) // along y
        for (int y = 0; y < ny; ++y)
            for (int x = 0; x < nx; ++x)
            {
                double s = 0;
                for (int k = -4; k <= 4; ++k)
                    s += g[k + 4] * b[x + size_t(nx) * (std::min(ny - 1, std::max(0, y + k)) + size_t(ny) * z)];
                a[x + size_t(nx) * (y + size_t(ny) * z)] = s;
            }
    for (int y = 0; y < ny; ++y) // along z, into the A-line layout
        for (int x = 0; x < nx; ++x)
        {
            double* out = &b[(x + size_t(nx) * y) * nz];
            for (int z = 0; z < nz; ++z)
            {
                double s = 0;
                for (int k = -4; k <= 4; ++k)
                    s += g[k + 4] * a[x + size_t(nx) * y + nxy * std::min(nz - 1, std::max(0, z + k))];
                out[z] = s;
            }
        }
    std::vector<double>().swap(a);
    const std::vector<double>& c = b;
    auto line = [&](int x, int y) { return &c[(x + size_t(nx) * y) * nz]; };

    std::vector<double> scratch;

    // ---- surface_floor_rule ----
    std::vector<float> raw(nxy, nan);
    for (int y = 0; y < ny; ++y)
        for (int x = 0; x < nx; ++x)
        {
            const int z = FirstFloorHit(line(x, y), P.zmin, nz - P.sustain, P.thr_db, P.sustain, scratch);
            if (z)
                raw[x + size_t(nx) * y] = float(z);
        }
    // Small connected detections (label_components: 4-connectivity) become NaN.
    {
        std::vector<int> label(nxy, 0), stack;
        std::vector<int> counts(1, 0);
        int next = 0;
        for (size_t i = 0; i < nxy; ++i)
        {
            if (std::isnan(raw[i]) || label[i])
                continue;
            ++next;
            counts.push_back(0);
            stack.assign(1, int(i));
            label[i] = next;
            while (!stack.empty())
            {
                const int v = stack.back();
                stack.pop_back();
                ++counts[next];
                const int x = v % nx, y = v / nx;
                const int nb[4][2] = {{x - 1, y}, {x + 1, y}, {x, y - 1}, {x, y + 1}};
                for (const auto& q : nb)
                {
                    if (q[0] < 0 || q[0] >= nx || q[1] < 0 || q[1] >= ny)
                        continue;
                    const size_t j = q[0] + size_t(nx) * q[1];
                    if (!std::isnan(raw[j]) && !label[j])
                    {
                        label[j] = next;
                        stack.push_back(int(j));
                    }
                }
            }
        }
        for (size_t i = 0; i < nxy; ++i)
            if (label[i] && counts[label[i]] < P.min_area)
                raw[i] = nan;
    }
    // med x med median that ignores NaN (window clipped at the edges), on non-NaN A-lines only.
    std::vector<float> sB(raw);
    {
        const int h = P.med / 2;
        std::vector<float> v;
        for (int y = 0; y < ny; ++y)
            for (int x = 0; x < nx; ++x)
            {
                if (std::isnan(raw[x + size_t(nx) * y]))
                    continue;
                v.clear();
                for (int yy = std::max(0, y - h); yy <= std::min(ny - 1, y + h); ++yy)
                    for (int xx = std::max(0, x - h); xx <= std::min(nx - 1, x + h); ++xx)
                    {
                        const float s = raw[xx + size_t(nx) * yy];
                        if (!std::isnan(s))
                            v.push_back(s);
                    }
                sB[x + size_t(nx) * y] = Median(v);
            }
    }

    // ---- tissue A-lines: surface found and mean(c) over tissue_px below it > tissue_db ----
    std::vector<int> I; // linear indices (x fastest, as findall)
    for (int y = 0; y < ny; ++y)
        for (int x = 0; x < nx; ++x)
        {
            const float s = sB[x + size_t(nx) * y];
            if (!std::isfinite(s))
                continue;
            const int z = JuliaRound(s);
            const int zEnd = std::min(nz, z + P.tissue_px - 1);
            double sum = 0;
            for (int k = z; k <= zEnd; ++k)
                sum += line(x, y)[k - 1];
            if (sum / (zEnd - z + 1) > P.tissue_db)
                I.push_back(x + nx * y);
        }

    // ---- robust_surface_plane ----
    const int n = int(I.size());
    result.tissueAlines = n;
    if (n < 500)
    {
        result.message = "only " + std::to_string(n) + " tissue A-lines (< 500), no plane fitted";
        return result;
    }
    std::vector<double> X1(n), X2(n), Z(n);
    for (int i = 0; i < n; ++i)
    {
        X1[i] = double(I[i] % nx + 1);
        X2[i] = double(I[i] / nx + 1);
        Z[i] = sB[I[i]];
    }
    double best[3] = {0, 0, 0};
    {
        std::mt19937 rng(P.ransac_seed);
        std::uniform_int_distribution<int> pick(0, n - 1);
        int bestCount = -1;
        for (int it = 0; it < P.ransac_iters; ++it)
        {
            const int k[3] = {pick(rng), pick(rng), pick(rng)};
            double A[3][3], rhs[3], p[3];
            for (int r = 0; r < 3; ++r)
            {
                A[r][0] = 1;
                A[r][1] = X1[k[r]];
                A[r][2] = X2[k[r]];
                rhs[r] = Z[k[r]];
            }
            if (std::fabs(Det3(A)) < 1e-6 || !Solve3(A, rhs, p))
                continue;
            int inliers = 0;
            for (int i = 0; i < n; ++i)
                if (std::fabs(p[0] + p[1] * X1[i] + p[2] * X2[i] - Z[i]) < P.ransac_tol)
                    ++inliers;
            if (inliers > bestCount)
            {
                std::copy(p, p + 3, best);
                bestCount = inliers;
            }
        }
    }
    double p[3] = {best[0], best[1], best[2]};
    {
        std::vector<double> r(n), w(n), tmp(n);
        for (int it = 0; it < 30; ++it)
        {
            for (int i = 0; i < n; ++i)
                r[i] = Z[i] - (p[0] + p[1] * X1[i] + p[2] * X2[i]);
            tmp = r;
            const double medR = Median(tmp);
            for (int i = 0; i < n; ++i)
                tmp[i] = std::fabs(r[i] - medR);
            const double sigma = 1.4826 * Median(tmp) + 1e-3;
            int kept = 0;
            for (int i = 0; i < n; ++i)
            {
                const double u = r[i] / (4.685 * sigma);
                w[i] = std::fabs(u) < 1 ? (1 - u * u) * (1 - u * u) : 0.0;
                kept += w[i] > 0;
            }
            if (kept < 100)
                break;
            double A[3][3] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, rhs[3] = {0, 0, 0}, p2[3];
            for (int i = 0; i < n; ++i)
            {
                const double xr[3] = {1, X1[i], X2[i]};
                for (int a1 = 0; a1 < 3; ++a1)
                {
                    for (int a2 = 0; a2 < 3; ++a2)
                        A[a1][a2] += xr[a1] * w[i] * xr[a2];
                    rhs[a1] += xr[a1] * w[i] * Z[i];
                }
            }
            if (!Solve3(A, rhs, p2))
                break;
            const double change = std::max({std::fabs(p2[0] - p[0]), std::fabs(p2[1] - p[1]), std::fabs(p2[2] - p[2])});
            std::copy(p2, p2 + 3, p);
            if (change < 1e-4)
                break;
        }
    }
    std::copy(p, p + 3, result.plane);

    // ---- floor rule within band_px of the plane; the plane where nothing is found ----
    std::vector<float> f(nxy);
    for (int y = 0; y < ny; ++y)
        for (int x = 0; x < nx; ++x)
        {
            const float sC = float(p[0] + p[1] * (x + 1) + p[2] * (y + 1));
            const int zc = JuliaRound(sC);
            const int z0 = std::max(1, zc - P.band_px);
            const int z1 = std::min(nz - P.sustain, zc + P.band_px);
            const int z = FirstFloorHit(line(x, y), z0, z1, P.thr_db, P.sustain, scratch);
            if (z)
                f[x + size_t(nx) * y] = float(z);
            else
            {
                f[x + size_t(nx) * y] = sC;
                ++result.fallbackAlines;
            }
        }

    // ---- final final_med x final_med median, border "replicate" (mapwindow) ----
    result.surface = f;
    if (P.final_med > 1)
    {
        const int h = P.final_med / 2;
        std::vector<float> v;
        for (int y = 0; y < ny; ++y)
            for (int x = 0; x < nx; ++x)
            {
                v.clear();
                for (int dy = -h; dy <= h; ++dy)
                    for (int dx = -h; dx <= h; ++dx)
                        v.push_back(f[std::min(nx - 1, std::max(0, x + dx)) +
                                      size_t(nx) * std::min(ny - 1, std::max(0, y + dy))]);
                result.surface[x + size_t(nx) * y] = Median(v);
            }
    }
    result.ok = true;
    return result;
}

// julia_equivalency_testing copy of src/DataProcessor.cpp. Changes are marked
// "julia_equivalency_testing" and are all off by default (application behaviour):
//   SetPerAlineBackground   Julia per-A-line-position background instead of the B-scan mean
//   SetJuliaInterpolation   Julia interp_kspace! (linear + linear extrapolation, double knots)
//   SetJuliaDepthBins       FFT bins 0..N/2-1 (Julia 1:N/2) instead of 1..N/2
#include "DataProcessor.h"
#include "SpectralCalibration.h"
#include "Spline3_float.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <utility>
#include <time.h>
# include <omp.h>
# include <iomanip>
# include <cstdlib>
#include "Spline3_float.h"
#include <QDebug>
#include <QFile>
#include <QMutexLocker>
#include <QDateTime>
#include "SurfaceFind2.h"
#include <QElapsedTimer>

#ifndef PI
#define PI      3.1415926535
#endif

//inline float fast_log2 (float val)
//{
//   int * const    exp_ptr = reinterpret_cast <int *> (&val);
//   int            x = *exp_ptr;
//   const int      log_2 = ((x >> 23) & 255) - 128;
//   x &= ~(255 << 23);
//   x += 127 << 23;
//   *exp_ptr = x;

//   val = ((-1.0f/3) * val + 2) * val - 2.0f/3;   // (1)

//   return (val + log_2);
//}

//inline float fast_log10 (const float &val)
//{
//   return (fast_log2 (val) * 0.3010299957f);
//}

#define fast_log10(x)  log10(x)

/*
 * OnSourceDataReceived(...) takes input data
 * ProcessFrame(...) produces final result
 *
*/
DataProcessor::DataProcessor(QObject *parent) :
    QObject(parent),
    m_nFrames(1),
    m_nSizeZ(1152),
    m_nSizeX(512),
    Bscan_Orig(NULL),
    Bscan_New(NULL),
    Profile(NULL),
    CropProfile(NULL),
    out(NULL),
    Bscan_dispcomp(NULL),
    DispComp(NULL),
    m_nCropBegin(0),
    m_nCropEnd(1151),
    m_nMode(PM_Reference),
    m_nThreads(1),
    m_bReferenceReady(false),
    m_bPreCacheReady(false),
    DispCoeff(-0.0001),
    m_outBuffer(NULL),
    m_bBusy(false),
    m_bSpectralShaping(false),
    m_bUseLog(true),
    m_bSpectralCalibrationLoaded(false),
    m_nSpectralShapingMethod(0),
    m_bDualSource(false),
    m_bSecondCamera(false),
    z_pixel_size(2.9),
    intended_depth(50),
    error_depth(5),
    threshold_depth_step(10),
    threshold_surface_diff(5.5),
    Fit_Focus(NULL),
    Fit_Surface(NULL),
    PhaseData(NULL),
    m_bOutputPhase(false),
    plan(NULL),
    plan2(NULL),
    m_bOutputComplex(false),
    m_nAScanRepeats(1)
{
    Initialize();
    connect(this, SIGNAL(DataReceived(const qint16*,int,int,qlonglong)), SLOT(OnSourceDataReceived(const qint16*,int,int,qlonglong)));
}

DataProcessor::~DataProcessor()
{
    DeallocateAll();
}

void DataProcessor::DeallocateAll()
{
    fftwf_free(Lambda_Old);
    Lambda_Old = 0;
    fftwf_free(Lambda_New);
    Lambda_New = 0;
    fftwf_free(Bscan_Orig);
    Bscan_Orig = 0;
    fftwf_free(Bscan_New);
    Bscan_New = 0;
    fftwf_free(Profile);
    Profile = 0;
    fftwf_free(CropProfile);
    CropProfile = 0;
    fftwf_free(MeanBscan);
    MeanBscan = 0;
    fftwf_free(Reference);
    Reference = 0;
    fftwf_free(XC);
    XC = 0;
    fftwf_free(out);
    out = 0;
    fftwf_free(Bscan_dispcomp);
    Bscan_dispcomp = 0;
    fftwf_free(DispComp);
    DispComp = 0;
    fftwf_free(SpectralCorrection);
    SpectralCorrection = 0;
    free(Interval_0);
    Interval_0 = 0;
    delete[] m_outBuffer;
    m_outBuffer = 0;
    fftwf_free(Fit_Focus);
    Fit_Focus = 0;
    fftwf_free(Fit_Surface);
    Fit_Surface = 0;
    fftwf_free(PhaseData);
    PhaseData = 0;

    fftwf_destroy_plan(plan);
    plan = 0;
    fftwf_destroy_plan(plan2);
    plan2 = 0;
}

void DataProcessor::Initialize()
{
    int N = m_nSizeZ * (m_bDualSource?2:1);

    /* Never change */
    Lambda_Old = (float*) fftwf_malloc( sizeof(float) * N);
    Lambda_New = (float*) fftwf_malloc( sizeof(float) * N);
    MeanBscan = (float*) fftwf_malloc( sizeof(float) * N);
    Reference = (float*) fftwf_malloc( sizeof(float) * N);
    XC = (float*) fftwf_malloc( sizeof(float) * N);
    Interval_0 = (int*) malloc( sizeof(int) * N);
    SpectralCorrection = (float*)  fftwf_malloc( sizeof(float) * N);
    DispComp = (fftwf_complex*) fftwf_malloc( sizeof(fftwf_complex) * N * 2);

    Reallocate();
}

void DataProcessor::Reallocate()
{
    int N = m_nSizeZ;
    int M = m_nSizeX * (m_bDualSource?2:1);

    /* change with the number of Ascan M in a Bscan */
    if (Profile)
        fftwf_free(Profile);

    if (m_outBuffer)
        delete[] m_outBuffer;

    if (m_bDualSource)
    {
        if (m_bOutputComplex)
        {
            Profile = (float*) fftwf_malloc( sizeof(float) * (N / 2) * (m_bOutputCombinedOnly ? M*5/2 : M*7/2));
            m_outBuffer = new float[N/2*(m_bOutputCombinedOnly ? M*5/2 : M*7/2)];
        }
        else
        {
            Profile = (float*) fftwf_malloc( sizeof(float) * (N / 2) * (m_bOutputCombinedOnly ? M/2 : M*3/2));
            m_outBuffer = new float[N/2*(m_bOutputCombinedOnly ? M/2 : M*3/2)];
        }
    }
    else
    {
        Profile = (float*) fftwf_malloc( sizeof(float) * (N / 2) * (m_bOutputComplex?M*3:M) );
        m_outBuffer = new float[N/2*(m_bOutputComplex?M*3:M)];
    }

    if (m_bOutputComplex)
        m_outBuffer = new float[N/2*(m_bDualSource?M*7/2:M*3)];
    else
        m_outBuffer = new float[N/2*(m_bDualSource?M*3/2:M)];

    if (Bscan_Orig)
        fftwf_free(Bscan_Orig);
    Bscan_Orig = (float*) fftwf_malloc( sizeof(float) * N * M);

    if (Bscan_New)
        fftwf_free(Bscan_New);
    Bscan_New = (float*) fftwf_malloc( sizeof(float) * N * M);

    if (Bscan_dispcomp)
        fftwf_free(Bscan_dispcomp);
    Bscan_dispcomp = (fftwf_complex*) fftwf_malloc( sizeof(fftwf_complex) * N * M);

    if (CropProfile)
        fftwf_free(CropProfile);
    CropProfile = (float*) fftwf_malloc( sizeof(float) * (m_nCropEnd-m_nCropBegin+1) * M);

    if (out)
        fftwf_free(out);
    out = (fftwf_complex*) fftwf_malloc( sizeof(fftwf_complex) * N * M);

    if (Fit_Focus)
        fftwf_free(Fit_Focus);
    Fit_Focus = (float*) fftwf_malloc( sizeof(float) * M);

    if (Fit_Surface)
        fftwf_free(Fit_Surface);
    Fit_Surface = (float*) fftwf_malloc( sizeof(float) * M);

    if (PhaseData)
        fftwf_free(PhaseData);
    PhaseData = (float*) fftwf_malloc( sizeof(float) * M * 2);

    m_bReferenceReady = false;
    m_bPreCacheReady = true;

    fftwf_destroy_plan(plan);
    fftwf_destroy_plan(plan2);
    plan2 = 0;
    N = m_nSizeZ;
    M = m_nSizeX;
    plan = fftwf_plan_many_dft(1, &N, M, Bscan_dispcomp, NULL, 1, N, out, NULL, 1, N,1, FFTW_ESTIMATE);
    if (m_bDualSource)
    {
        plan2 = fftwf_plan_many_dft(1, &N, M, Bscan_dispcomp+N*M, NULL, 1, N, out+N*M, NULL, 1, N,1, FFTW_ESTIMATE);
    }
    PreCache();
}

void DataProcessor::ReceiveData(const qint16 *data, int nSize, int nFrame, qlonglong nScanId)
{
    emit DataReceived(data, nSize, nFrame, nScanId);
}

void DataProcessor::OnSourceDataReceived(const qint16* data, int nSize, int nFrame, qlonglong nScanId)
{
    QElapsedTimer t;
    t.start();
    // Just copying the data, flip operation removed (JG 5/13/26)
    for (int i = 0; i < nSize; i++) {
        Bscan_Orig[i] = data[i];
    }
    m_nFrame = nFrame;
    m_nScanId = nScanId;
    Process();
 //   qDebug() << "Process time" << t.elapsed();
}

void DataProcessor::SetMode(int nMode)
{
    m_nMode = nMode;

    // reset reference flag so next data_in will be used to compute a new reference
    if (nMode == PM_Reference)
        m_bReferenceReady = false;
}

void DataProcessor::SetDataInfo(const QVariantMap& info)
{
    int nSizeX = info["SizeX"].toInt();
    int nSizeZ = info["SizeZ"].toInt();
    bool dualSourceChanged = (info["DualSource"].toBool() != m_bDualSource) ||
            (info["OutputCombinedOnly"].toBool() != m_bOutputCombinedOnly);
    bool outputComplexChanged = (info["SaveComplexData"].toBool() != m_bOutputComplex);
    m_bDualSource = info["DualSource"].toBool();
    m_bSecondCamera = info["SecondCamera"].toBool();
    m_nSourceType = info["SourceType"].toInt();
    z_pixel_size = info["ZPixelSize"].toDouble();
    intended_depth = info["IntendedDepth"].toDouble();
    error_depth = info["ErrorDepth"].toDouble();
    threshold_surface_diff = info["ThresholdSurfaceDiff"].toDouble();
    threshold_depth_step = info["ThresholdDepthStep"].toDouble();
    m_bOutputPhase = info["PhaseCorrection"].toBool();
    m_bOutputFocus = info["OutputFocus"].toBool();
    if (info["AScanAveraging"].toInt() >= 1)
        m_nAScanRepeats = info["AScanAveraging"].toInt();
    if (m_nAScanRepeats > 1)
        nSizeX = m_nAScanRepeats;
    m_bOutputComplex = info["SaveComplexData"].toBool();
    m_bOutputCombinedOnly = info["OutputCombinedOnly"].toBool();
    if (nSizeZ != m_nSizeZ || dualSourceChanged)
    {
        m_nSizeZ = nSizeZ;
        m_nSizeX = nSizeX;
        DeallocateAll();
        Initialize();
    //    Reallocate();
    }
    else if (nSizeX != m_nSizeX || outputComplexChanged)
    {
        m_nSizeX = nSizeX;
        Reallocate();
    }
}

/*
void DataProcessor::SetDispersionCoefficient(float val)
{
    if (val != DispCoeff)
    {
        DispCoeff = val;
        EvaluateDispersionCoefficient();
    }
}
*/

void DataProcessor::ReadDispComp(const QString &fn)
{
    QFile file(fn);
    if (!fn.isEmpty() && file.open(QIODevice::ReadOnly))
    {
        QString strg = file.readAll();
        QStringList list = strg.split(QRegExp("\\s+"), QString::SkipEmptyParts);
        int nsize = qMin(list.size(), m_nSizeZ*2*(m_bDualSource?2:1));
        for (int i = 0; i < nsize; i++)
        {
             DispComp[i/2][i%2] = list[i].toFloat();
        }
    }
    else
    {
        int nsize = m_nSizeZ * (m_bDualSource?2:1) * 2;
        for (int i = 0; i < nsize; i++)
        {
            DispComp[i/2][i%2] = 1;
        }
    }
}

void DataProcessor::CopyDispComp(DataProcessor *src)
{
    int nsize = m_nSizeZ*(m_bDualSource?2:1);
    for (int i = 0; i < nsize; i++)
    {
        DispComp[i][0] = src->DispComp[i][0];
        DispComp[i][1] = src->DispComp[i][1];
    }
//    for (int i = 0; i < m_nSizeZ; i++)
//    {
//        PMFComp[i][0] = src->PMFComp[i][0];
//        PMFComp[i][1] = src->PMFComp[i][1];
//    }
}

void DataProcessor::UpdateReference(float* Bscan)
{
    int N = m_nSizeZ;
    int M = m_nSizeX;
    Mean_Bscan(N, M, Bscan, &Reference);

    UpdateSpectralShaping(Reference);
}

void DataProcessor::UpdateSpectralShaping(float* bscan)
{
    int N = m_nSizeZ;
    float* g = (float*)fftwf_malloc( sizeof(float) * N * (m_bDualSource?2:1));
    float* ref_cal = (float*)fftwf_malloc( sizeof(float) * N * (m_bDualSource?2:1));
    if (m_nSpectralShapingMethod == 0)
        GenerateGaussian(N, &g);
    else
        GenerateHanning(N, &g);
    LinInterp_Eval (N, 1, XC, Interval_0, bscan,  &ref_cal);
    GenerateSpectralCorrection(N, ref_cal, g, &SpectralCorrection);
    fftwf_free(g);
    fftwf_free(ref_cal);
}

void DataProcessor::CopyReference(DataProcessor *src)
{
    memcpy(Reference, src->Reference, sizeof(float)*m_nSizeZ * (m_bDualSource?2:1));
    memcpy(SpectralCorrection, src->SpectralCorrection, sizeof(float)*m_nSizeZ * (m_bDualSource?2:1));
}

/*
void DataProcessor::EvaluateDispersionCoefficient()
{
    int N = m_nSizeZ;
    int M = m_nSizeX;
    Resample_Lambda (N, DispCoeff, &Lambda_Old, &Lambda_New);
    LinInterp_Cache (N, Lambda_Old, Lambda_New, &XC, &Interval_0);
    LinInterp_Eval (N, M, XC, Interval_0, Bscan_Orig,  &Bscan_New);
    PerformFFT_Bscan(N, M, Bscan_New, &out, &Profile);
//    float Sharpness = GetSharpness(N, M, Profile);
}
*/

void DataProcessor::PreCache()
{
    int N = m_nSizeZ;
    int M = m_nSizeX;

    Resample_Lambda (N, DispCoeff, &Lambda_Old, &Lambda_New);

    //    /* for cubic interpoation */
    //    std::vector < Spline3 > S(m_nThreads);
    //    for (int i = 0; i < m_nThreads; i++)
    //    {
    //        S[i].preCacheX(N,Lambda_Old);
    //        S[i].preCacheXnew(N,Lambda_New);
    //    }



    /* for linear interpoation */
    //JG 6/25/26 commented out, loading from python pre-calib
    LinInterp_Cache (N, Lambda_Old, Lambda_New, &XC, &Interval_0);

}

void DataProcessor::Process()
{
    m_bBusy = true;
    if (m_nMode == PM_Reference)
    {
        if (true) // !m_bReferenceReady)
        {
            UpdateReference(Bscan_Orig);
            m_bReferenceReady = true;
            emit ReferenceReady();
        }
    }
    else
    {
        if (!m_bPreCacheReady)
        {
            PreCache();
            m_bPreCacheReady = true;
        }
        ProcessFrame();
    }
    m_bBusy = false;
}

void DataProcessor::ProcessFrame()
{
    int N = m_nSizeZ;
    int M = m_nSizeX;

    /* Realign A-lines that start a sample or two late */
    if (m_bAlineJitterCorrection)
        m_alineJitter.Apply(Bscan_Orig, N, M, m_bDualSource);

    /* Mean Ascan and substract mean spectrum*/
    SubtractReference();

    /* Interpolate data*/
    if (!m_juliaMeasuredKnots.empty()) // julia_equivalency_testing: Julia interp_kspace!
        JuliaInterp_Eval(N, M, Bscan_Orig, Bscan_New);
    else
    LinInterp_Eval (N, M, XC, Interval_0, Bscan_Orig, &Bscan_New); //k-clock not fully linear, added fitted coefficients to generic (JG 6/24/26)
    // For swept source system, k-clock means we are already linear in k-space so no interpolation needed (JG 5/13/26)
    //memcpy(Bscan_New, Bscan_Orig, N * M * sizeof(float)* (m_bDualSource?2:1));
    /* Performing the Fourier Transform of 1 Bscan to get the profile */
    /* Profile is the data to be displayed */
    PerformDispersionCompensation (N, M, Bscan_New, DispComp, &Bscan_dispcomp);
    if (m_bSpectralShaping)
    {
        SpectralShaping_complex(N, M, &Bscan_dispcomp, SpectralCorrection);
    }
    PerformFFT_Bscan_complex(N, M, Bscan_dispcomp, &out, &Profile );

    FillBuffer();

    if (m_nMode == PM_Focus || m_bOutputFocus)
        ReferenceFocusFitting();
    else if (m_nMode == PM_DepthMeasurement)
        SurfaceFitting();

    int nframes = m_bDualSource ? (m_bOutputComplex?(m_bOutputCombinedOnly?5:7):3) : (m_bOutputComplex?3:1);
    emit DataAvailable(m_outBuffer, N*M/2*nframes, m_nFrame, m_nScanId);
}

void DataProcessor::FillBuffer()
{
    int row, col;
    int nZ = m_nSizeZ/2;
    int nX = m_nSizeX;
    if (m_nAScanRepeats > 1)
        nX = m_nAScanRepeats;
    int nCount = nX*nZ;
    int n = nCount;
    int nOffset = (m_bOutputCombinedOnly?0:2);
    for (int i = 0; i < nCount; i++)
    {
        row = nZ-1-i%nZ;
        col = i/nZ;
        if (!m_bDualSource)
        {
            m_outBuffer[row*nX+col] = Profile[i];
            if (m_bOutputComplex)
            {
                m_outBuffer[row*nX+col+n] = Profile[i+n];
                m_outBuffer[row*nX+col+n*2] = Profile[i+n*2];
            }
        }
        else
        {
            m_outBuffer[row*nX+col] = Profile[i];
            if (!m_bOutputCombinedOnly)
            {
                m_outBuffer[row*nX+col+n] = Profile[n+i];
                m_outBuffer[row*nX+col+n*2] = Profile[n*2+i];
            }
            if (m_bOutputComplex)
            {
                m_outBuffer[row*nX+col+n*(1+nOffset)] = Profile[n*(1+nOffset)+i];
                m_outBuffer[row*nX+col+n*(2+nOffset)] = Profile[n*(2+nOffset)+i];
                m_outBuffer[row*nX+col+n*(3+nOffset)] = Profile[n*(3+nOffset)+i];
                m_outBuffer[row*nX+col+n*(4+nOffset)] = Profile[n*(4+nOffset)+i];
            }
        }
    }
//    float* temp = new float[nX*nZ];
//    memcpy(temp, m_outBuffer, sizeof(float)*nX*nZ);
//    SmoothFilter2D(temp, m_outBuffer, nX, nZ, 5);
}

// ---- julia_equivalency_testing additions ----

void DataProcessor::SetPerAlineBackground(const float* background)
{
    if (!background)
    {
        m_perAlineBackground.clear();
        return;
    }
    const size_t count = size_t(m_nSizeZ) * m_nSizeX * (m_bDualSource ? 2 : 1);
    m_perAlineBackground.assign(background, background + count);
}

void DataProcessor::SetJuliaInterpolation(const std::vector<double>& measuredKnots,
                                          const std::vector<double>& uniformKnots)
{
    m_juliaMeasuredKnots = measuredKnots;
    m_juliaUniformKnots = uniformKnots;
    m_juliaInterval.clear();
    m_juliaWeight.clear();
    const int N = int(measuredKnots.size());
    if (N < 2 || int(uniformKnots.size()) != N)
    {
        m_juliaMeasuredKnots.clear();
        m_juliaUniformKnots.clear();
        return;
    }
    // Interpolations.jl needs ascending knots; interp_kspace! reverses knots and data together
    // when the measured axis descends. Interpolating on the original order is the same thing.
    const bool descending = measuredKnots[0] > measuredKnots[N - 1];
    m_juliaInterval.resize(N);
    m_juliaWeight.resize(N);
    for (int i = 0; i < N; ++i)
    {
        const double x = uniformKnots[i];
        // Interval k with knots[k] <= x <= knots[k+1] (in ascending order); outside the knots
        // the end interval is extended (extrapolate(..., Line())).
        int k = 0;
        while (k < N - 2 && (descending ? x < measuredKnots[k + 1] : x > measuredKnots[k + 1]))
            ++k;
        m_juliaInterval[i] = k;
        m_juliaWeight[i] = (x - measuredKnots[k]) / (measuredKnots[k + 1] - measuredKnots[k]);
    }
}

void DataProcessor::JuliaInterp_Eval(int N, int M, const float* in, float* out)
{
    const int channels = m_bDualSource ? 2 : 1;
    for (int j = 0; j < M * channels; ++j)
    {
        const float* y = in + size_t(j) * N;
        float* o = out + size_t(j) * N;
        for (int i = 0; i < N; ++i)
        {
            const int k = m_juliaInterval[i];
            const double w = m_juliaWeight[i];
            // Float32 samples with Float64 knots: Julia evaluates in Float64, stores Float32.
            o[i] = float(double(y[k]) * (1.0 - w) + double(y[k + 1]) * w);
        }
    }
}

// ---- end of julia_equivalency_testing additions ----

void DataProcessor::SubtractReference()
{
    int N = m_nSizeZ;
    int M = m_nSizeX;
    if (!m_perAlineBackground.empty()) // julia_equivalency_testing: per-A-line background
    {
        const size_t count = size_t(N) * M * (m_bDualSource ? 2 : 1);
        for (size_t v = 0; v < count; ++v)
            Bscan_Orig[v] -= m_perAlineBackground[v];
        return;
    }
    if (M < 2)
        Subtract_Reference(N, M, &Bscan_Orig, Reference);
    else
    {
        //        Subtract_Reference(N, M, &Bscan_Orig, Reference);
        Mean_Bscan(N, M, Bscan_Orig, &MeanBscan);
        Subtract_Reference(N, M, &Bscan_Orig, MeanBscan);
    }
}

/***************************************************************************/
/***************************************************************************/
/*
void DataProcessor::PerformFFT_Bscan (int N, int M, float* Bscan, fftwf_complex** out, float** Profile)
{
    unsigned int i;
    unsigned int j;
    fftwf_plan p;
    int *n = &N;
    int *inembed = NULL;
    int *onembed = NULL;

    p = fftwf_plan_many_dft_r2c(1, n, M, Bscan, inembed, 1, N, (*out), onembed, 1, N/2, FFTW_ESTIMATE);
    fftwf_execute(p);

    for ( i = 0; i < (N/2 ) *M; i++ )
    {
        if (m_bUseLog)
            (*Profile)[ i ] = 10*log10 ( pow ( (*out)[i][0] , 2.0 )  +  pow ( (*out)[i][1] , 2.0 ) );
        else
            (*Profile)[ i ] =  ( pow ( (*out)[i][0] , 2.0 )  +  pow ( (*out)[i][1] , 2.0 ) );
    }

    fftwf_destroy_plan(p);

}
*/

#define MAX_LENGTH 10000
#ifndef M_PI
#define M_PI    3.1415926535
#endif

void unwrap(float* p, int N)
// ported from matlab (Dec 2002)
{
    float dp[MAX_LENGTH];
    float dps[MAX_LENGTH];
    float dp_corr[MAX_LENGTH];
    float cumsum[MAX_LENGTH];
    float cutoff = M_PI;               /* default value in matlab */
    int j;

    assert(N <= MAX_LENGTH);

    // incremental phase variation
    // MATLAB: dp = diff(p, 1, 1);
    for (j = 0; j < N-1; j++)
        dp[j] = p[j+1] - p[j];

    // equivalent phase variation in [-pi, pi]
    // MATLAB: dps = mod(dp+dp,2*pi) - pi;
    for (j = 0; j < N-1; j++)
        dps[j] = (dp[j]+M_PI) - floor((dp[j]+M_PI) / (2*M_PI))*(2*M_PI) - M_PI;

    // preserve variation sign for +pi vs. -pi
    // MATLAB: dps(dps==pi & dp>0,:) = pi;
    for (j = 0; j < N-1; j++)
        if ((dps[j] == -M_PI) && (dp[j] > 0))
            dps[j] = M_PI;

    // incremental phase correction
    // MATLAB: dp_corr = dps - dp;
    for (j = 0; j < N-1; j++)
        dp_corr[j] = dps[j] - dp[j];

    // Ignore correction when incremental variation is smaller than cutoff
    // MATLAB: dp_corr(abs(dp)<cutoff,:) = 0;
    for (j = 0; j < N-1; j++)
        if (fabs(dp[j]) < cutoff)
            dp_corr[j] = 0;

    // Find cumulative sum of deltas
    // MATLAB: cumsum = cumsum(dp_corr, 1);
    cumsum[0] = dp_corr[0];
    for (j = 1; j < N-1; j++)
        cumsum[j] = cumsum[j-1] + dp_corr[j];

    // Integrate corrections and add to P to produce smoothed phase values
    // MATLAB: p(2:m,:) = p(2:m,:) + cumsum(dp_corr,1);
    for (j = 1; j < N; j++)
        p[j] += cumsum[j-1];
}

void DataProcessor::PerformFFT_Bscan_complex (int N, int M, fftwf_complex* Bscan, fftwf_complex** out, float** Profile)
{
    unsigned int i;
    unsigned int j;
    unsigned int k;

    fftwf_execute(plan);

    if (m_bDualSource)
        fftwf_execute(plan2);

    k = 0;
    int nOffset = M*N/2;
    int nFrameOffset = (m_bOutputCombinedOnly ? 0 : 2);
    for ( j = 0; j < M; j++ )
    {
//        if (m_nBScanRepeats > 1 && j >= M/m_nBScanRepeats)
//            break;
        for ( i = 0; i < (N/2 ); i++ )
        {
//            if (m_nBScanRepeats > 1)
            if (false)
            {
                if (!m_bDualSource)
                    (*Profile)[ k ] = 10*fast_log10 ( ((*out)[(j+1)*N-1-i ][0] - (*out)[(j+M/2+1)*N-1-i ][0]) * ((*out)[(j+1)*N-1-i ][0] - (*out)[(j+M/2+1)*N-1-i ][0])
                        + ((*out)[(j+1)*N-1-i ][1] - (*out)[(j+M/2+1)*N-1-i ][1]) * ((*out)[(j+1)*N-1-i ][1] - (*out)[(j+M/2+1)*N-1-i ][1]) );
                else
                {
                    float f1 =  ((*out)[(j+1)*N-1-i ][0] - (*out)[(j+M/2+1)*N-1-i ][0]) * ((*out)[(j+1)*N-1-i ][0] - (*out)[(j+M/2+1)*N-1-i ][0])
                            + ((*out)[(j+1)*N-1-i ][1] - (*out)[(j+M/2+1)*N-1-i ][1]) * ((*out)[(j+1)*N-1-i ][1] - (*out)[(j+M/2+1)*N-1-i ][1]);
                    float f2 = ((*out)[(j+1)*N-1-i + nOffset*2 ][0] - (*out)[(j+M/2+1)*N-1-i + nOffset*2 ][0]) * ((*out)[(j+1)*N-1-i + nOffset*2 ][0] - (*out)[(j+M/2+1)*N-1-i + nOffset*2 ][0])  +
                        ((*out)[(j+1)*N-1-i + nOffset*2 ][1] - (*out)[(j+M/2+1)*N-1-i + nOffset*2 ][1]) * ((*out)[(j+1)*N-1-i + nOffset*2 ][1] - (*out)[(j+M/2+1)*N-1-i + nOffset*2 ][1]);
                    (*Profile)[ k ] = 10*fast_log10(f1 + f2);
                    if (m_bUseLog)
                    {
                        (*Profile)[ k + nOffset ] = 10*fast_log10(f1);
                        (*Profile)[ k + nOffset*2] = 10*fast_log10(f2);
                    }
                    else
                    {
                        (*Profile)[ k + nOffset ] = f1;
                        (*Profile)[ k + nOffset*2] = f2;
                    }
                }
            }
            else
            {
                // julia_equivalency_testing: this plan is FFTW_BACKWARD, and backward[m] equals
                // the forward FFT (Julia fft) at bin (N - m) mod N. The application reads
                // m = N-1-i, i.e. forward bin i+1 (bins 1..N/2); with m_bJuliaDepthBins it reads
                // m = (N-i) mod N, i.e. forward bin i (bins 0..N/2-1, Julia's 1:N/2).
                const unsigned int bin = m_bJuliaDepthBins ? j*N + (N - i) % N : (j+1)*N-1-i;
                if (!m_bDualSource)
                {
                    if (m_bUseLog)
                        (*Profile)[ k ] = 10*fast_log10 ( (*out)[bin ][0] * (*out)[bin ][0]  +  (*out)[bin ][1] * (*out)[bin ][1] );
                    else
                        (*Profile)[ k ] =  ( (*out)[bin ][0] * (*out)[bin ][0]  +  (*out)[bin ][1] * (*out)[bin ][1] );

                    if (m_bOutputComplex)
                    {
                        (*Profile)[nOffset+k] = (*out)[bin ][0];
                        (*Profile)[nOffset*2+k] = (*out)[bin ][1];
                    }
                }
                else
                {
                    float f1 =  ( (*out)[bin ][0] * (*out)[bin ][0]  +  (*out)[bin ][1] * (*out)[bin ][1] );
                    float f2 = ( (*out)[bin + nOffset*2 ][0] * (*out)[bin + nOffset*2 ][0]  +
                           (*out)[bin + nOffset*2 ][1]*(*out)[bin + nOffset*2 ][1] );
                    if (m_bUseLog)
                    {
                        (*Profile)[ k ] = 10*fast_log10(f1 + f2);
                        if (!m_bOutputCombinedOnly)
                        {
                            (*Profile)[ k + nOffset ] = 10*fast_log10(f1);
                            (*Profile)[ k + nOffset*2] = 10*fast_log10(f2);
                        }
                    }
                    else
                    {
                        (*Profile)[ k ] = f1 + f2;
                        if (!m_bOutputCombinedOnly)
                        {
                            (*Profile)[ k + nOffset ] = f1;
                            (*Profile)[ k + nOffset*2] = f2;
                        }
                    }

                    if (m_bOutputComplex)
                    {
                        (*Profile)[nOffset*(1+nFrameOffset)+k] = (*out)[bin ][0];
                        (*Profile)[nOffset*(2+nFrameOffset)+k] = (*out)[bin ][1];
                        (*Profile)[nOffset*(3+nFrameOffset)+k] = (*out)[bin + nOffset*2 ][0];
                        (*Profile)[nOffset*(4+nFrameOffset)+k] = (*out)[bin + nOffset*2 ][1];
                    }
                }
            }
            k = k+1;
        }
    }

    if (m_bOutputPhase)
    {
        for ( j = 0; j < M-1; j++)
        {
            double sum[2] = {0, 0};
            for ( i = 0; i < (N/2); i++)
            {
                sum[0] += (*out)[(j+1)*N-1-i ][0] * (*out)[(j+1+1)*N-1-i ][0] + (*out)[(j+1)*N-1-i ][1] * (*out)[(j+1+1)*N-1-i ][1];
                sum[1] += -(*out)[(j+1)*N-1-i ][0] * (*out)[(j+1+1)*N-1-i ][1] + (*out)[(j+1+1)*N-1-i ][0] * (*out)[(j+1)*N-1-i ][1];
            }
            PhaseData[j] = atan2(sum[1], sum[0]);
        }
        unwrap(PhaseData, M/2-1);
        unwrap(PhaseData+M/2, M/2-1);
        emit PhaseDataAvailable(PhaseData, M, m_nFrame);
    }
}

void DataProcessor::Resample_Lambda(int N, float DispCoeff, float** Lambda_Old,
                                    float** Lambda_New)
{
    // switch (m_nSourceType)
    // {
    // case 1:
    //     Resample_Lambda_dual_cam(N, DispCoeff, Lambda_Old, Lambda_New);
    //     break;
    // default:
    //     Resample_Lambda_generic(N, DispCoeff, Lambda_Old, Lambda_New);
    //     break;
    // }
    // Ensure we use for Swept source system
    Resample_Lambda_SweptSource(N, DispCoeff, Lambda_Old, Lambda_New);
}


void DataProcessor::Resample_Lambda_dual_cam (int N, float DispCoeff, float** Lambda_Old,
                                              float** Lambda_New)
{
    unsigned int i;
    double a1,b1,c1,a2,b2,c2, Lambda_OldMax, Lambda_OldMin, Delta;
    float* Lambda_Old1 = new float[N], *Lambda_Old2 = new float[N];

//    // for camera-1
////    // 2nd order fit  nov 2021
    c1 = -3.1172*pow(10,-06);
    b1 = 0.124;
    a1 = 1177.617;


//    // for camera-2
////    // 2nd order fit nov 2021
    c2 = -2.9868*pow(10, -06);
    b2 = 0.1238;
    a2 = 1177.65995;

    /* recalibration on 113020 */
    // for camera-1
    // linear fit  dec 2020
  //  b1 = 0.117748540955;
   // a1 = 1180.004652343380;
    // linear fit  nov 2021
  // b1 = 0.11778;
   // a1 = 1180.0192;

    // for camera-2
   // linear fit dec 2020
  // b2 = 0.117742380895;
   // a2 = 1180.024593714790;
    // linear fit  nov 2021
  // b2 = 0.1178371;
  //  a2 = 1179.95832;

    for ( i = 0; i < N; i++ )
    {
//        // 2nd order fit
        Lambda_Old1[i] = 2.0*PI/(pow(10.0, -9)*(a1 + b1 * pow(i+1.0,1) + c1 * pow(i+1.0,2)));
        Lambda_Old2[i] = 2.0*PI / (pow(10.0, -9)*(a2 + b2 * pow(i + 1.0, 1) + c2 * pow(i + 1.0, 2)));
        // linear fit
       // Lambda_Old1[i] = 2.0*PI/(pow(10.0, -9)*(a1 + b1 * (i+1.0)));
      //  Lambda_Old2[i] = 2.0*PI / (pow(10.0, -9)*(a2 + b2 * (i+1.0)));
    }


    if (Lambda_Old1[0] <= Lambda_Old2[0])
        Lambda_OldMax = Lambda_Old1[0];
    else
        Lambda_OldMax = Lambda_Old2[0];

    if (Lambda_Old1[N-1] >= Lambda_Old2[N-1])
        Lambda_OldMin = Lambda_Old1[N-1];
    else
        Lambda_OldMin = Lambda_Old2[N - 1];

    Delta = (Lambda_OldMin - Lambda_OldMax) / (N-1);

    (*Lambda_New)[0] =Lambda_OldMax;

    for ( i = 1; i < N; i++ )
    {
        (*Lambda_New)[i] = (*Lambda_New)[i-1] + Delta;
    }

    if (!IsDualSource() && IsSecondCamera())
        memcpy(*Lambda_Old, Lambda_Old2, sizeof(float)*N);
    else
        memcpy(*Lambda_Old, Lambda_Old1, sizeof(float)*N);

    if (IsDualSource())
    {
        memcpy((*Lambda_Old)+N, Lambda_Old2, sizeof(float)*N);
        for ( i = 0; i < N; i++ )
        {
            (*Lambda_New)[i+N] = (*Lambda_New)[i];
        }
    }

    delete[] Lambda_Old1;
    delete[] Lambda_Old2;
}
void DataProcessor::Resample_Lambda_SweptSource(int N, float DispCoeff, float** Lambda_Old, float** Lambda_New)
{
    Q_UNUSED(DispCoeff);

    // Load the phase axes used by swept-source interpolation. If the workstation calibration is
    // unavailable or has a different length, use identity coordinates and report that exact choice
    // through GetReconstructionState() so the manifest still reproduces live processing.
    QVector<float> measuredPhase;
    QVector<float> uniformPhase;
    QString calibrationError;
    m_bSpectralCalibrationLoaded = SpectralCalibration::LoadInterpolationAxes(
        m_nSizeZ, &measuredPhase, &uniformPhase, &calibrationError);
    if (!m_bSpectralCalibrationLoaded)
    {
        qWarning() << calibrationError << "Using identity spectral interpolation.";
        measuredPhase.resize(m_nSizeZ);
        uniformPhase.resize(m_nSizeZ);
        for (int sample = 0; sample < m_nSizeZ; ++sample)
        {
            measuredPhase[sample] = sample;
            uniformPhase[sample] = sample;
        }
    }

    // Copy the first channel's measured and target axes into the FFTW-owned processing buffers.
    for (int sample = 0; sample < m_nSizeZ; ++sample)
    {
        (*Lambda_Old)[sample] = measuredPhase[sample];
        (*Lambda_New)[sample] = uniformPhase[sample];
    }

    // Both digitizer channels currently share one swept-source calibration curve.
    if (IsDualSource())
    {
        for (int sample = 0; sample < m_nSizeZ; ++sample)
        {
            (*Lambda_Old)[sample + N] = measuredPhase[sample];
            (*Lambda_New)[sample + N] = uniformPhase[sample];
        }
    }
}

QVariantMap DataProcessor::GetReconstructionState() const
{
    QVariantMap state;
    state["aline_jitter_correction_enabled"] = m_bAlineJitterCorrection;
    state["sample_count"] = m_nSizeZ;
    state["dual_source"] = m_bDualSource;
    state["reference_ready"] = m_bReferenceReady;
    state["spectral_shaping_enabled"] = m_bSpectralShaping;
    state["spectral_shaping_method"] = m_nSpectralShapingMethod;
    state["log_intensity_output"] = m_bUseLog;

    // Serialize the exact interpolation coordinates currently cached by this processor. This also
    // captures identity fallback and guarantees the metadata describes the values actually used.
    QVariantList measuredCoordinates;
    QVariantList uniformCoordinates;
    measuredCoordinates.reserve(m_nSizeZ);
    uniformCoordinates.reserve(m_nSizeZ);
    for (int sample = 0; sample < m_nSizeZ; ++sample)
    {
        measuredCoordinates.append(static_cast<double>(Lambda_Old[sample]));
        uniformCoordinates.append(static_cast<double>(Lambda_New[sample]));
    }
    state["measured_nonuniform_wavenumber_phase_coordinate"] = measuredCoordinates;
    state["uniform_wavenumber_phase_coordinate"] = uniformCoordinates;
    state["spectral_sampling_coordinate_source"] =
        m_bSpectralCalibrationLoaded
            ? SpectralCalibration::CalibrationId()
            : "identity_coordinates_used_by_live_processor";

    // Preserve the exact complex multiplier used for every spectral sample. Each nested list is
    // [real, imaginary]; when two sources are active, all channel-1 coefficients precede channel 2.
    const int dispersionCoefficientCount = m_nSizeZ * (m_bDualSource ? 2 : 1);
    QVariantList dispersionCoefficients;
    dispersionCoefficients.reserve(dispersionCoefficientCount);
    for (int sample = 0; sample < dispersionCoefficientCount; ++sample)
    {
        QVariantList coefficient;
        coefficient.append(static_cast<double>(DispComp[sample][0]));
        coefficient.append(static_cast<double>(DispComp[sample][1]));
        // Wrap the pair explicitly. Calling append(coefficient) selects QList's concatenation
        // overload and would flatten the two values into the top-level coefficient array.
        dispersionCoefficients.append(QVariant(coefficient));
    }
    state["dispersion_coefficients"] = dispersionCoefficients;

    // Reference-derived arrays are meaningful only after the operator has captured a reference.
    if (m_bReferenceReady)
    {
        const int valueCount = m_nSizeZ * (m_bDualSource ? 2 : 1);
        QVariantList referenceValues;
        QVariantList shapingValues;
        referenceValues.reserve(valueCount);
        shapingValues.reserve(valueCount);
        for (int sample = 0; sample < valueCount; ++sample)
        {
            referenceValues.append(static_cast<double>(Reference[sample]));
            shapingValues.append(static_cast<double>(SpectralCorrection[sample]));
        }
        state["reference_spectrum"] = referenceValues;
        state["spectral_shaping_correction"] = shapingValues;
    }
    return state;
}

/***************************************************************************/
/***************************************************************************/

void DataProcessor::Resample_Lambda_generic(int N, float DispCoeff, float** Lambda_Old,
                                            float** Lambda_New)
{
    unsigned int i;
    float Delta;
    double a,b,c,d,e;

//    a = -0.023027;
//    b = 0.0014222;
//   c = -5.2475 * pow(10,-7);
//    d = 1.4272 * pow(10,-10);
//    e = -3.0765 * pow(10,-14);
    // a = 0.00056064;
    // b = 0.0013815;
    // c = -4.9967 * pow(10,-7);
    // d = 1.1992 * pow(10,-10);
    // e = -1.9745 * pow(10,-14);
    // a = 1.013088311023628e+01; Attempt 1 JG
    // b = 1.812286541341087e+00;
    // c = 6.376638964680675e-06;
    // d = -1.074855047143880e-08;
    // e = 5.127790349079668e-12;
    a = 4.607963288321004e+00; // Attempt 2 JG
    b = 5.532853515063028e-01;
    c = 2.013365758540857e-06;
    d = -9.184321574635957e-10;
    e = -1.740427769796688e-13;


    for ( i = 0; i < N; i++ )
    {
        (*Lambda_Old)[i] = a + b * (i+1.0) + c * (i+1.0)*(i+1) + d * (i+1.0)*(i+1)*(i+1) + e * (i+1.0)*(i+1)*(i+1)*(i+1);
    }


    Delta = ((*Lambda_Old)[N-1] - (*Lambda_Old)[0] ) / (N-1);

    (*Lambda_New)[0] = (*Lambda_Old)[0];

    for ( i = 1; i < N; i++ )
    {
        (*Lambda_New)[i] = (*Lambda_New)[i-1] + Delta;
    }

    if (m_bDualSource)
    {
        for ( i = 0; i < N; i++ )
        {
            (*Lambda_Old)[i+N] = a + b * (i+1.0) + c * (i+1.0)*(i+1) + d * (i+1.0)*(i+1)*(i+1) + e * (i+1.0)*(i+1)*(i+1)*(i+1);
        }


        Delta = ((*Lambda_Old)[N+N-1] - (*Lambda_Old)[N] ) / (N-1);

        (*Lambda_New)[N] = (*Lambda_Old)[N];

        for ( i = 1; i < N; i++ )
        {
            (*Lambda_New)[i+N] = (*Lambda_New)[i+N-1] + Delta;
        }
    }
}

/***************************************************************************/
/*                       This one should be added                          */
/***************************************************************************/

void DataProcessor::GenerateGaussian (int N, float** Gaussian)
{
    unsigned int i;

    for ( i = 0; i < N; i++ )
    {
        (*Gaussian)[i] = exp( - 2 * pow(i-N/2.0,2.0) / pow(N /2.0,2.0)  );
        if (m_bDualSource)
            (*Gaussian)[i+N] = (*Gaussian)[i];
    }
}

void DataProcessor::GenerateHanning (int N, float** Hanning)
{
    unsigned int i;
    float pi = atan(1)*4;

    for ( i = 0; i < N; i++ )
    {
        (*Hanning)[i] = 0.5 * ( 1 - cos( 2 * pi * i / (N-1)) );
        if (m_bDualSource)
            (*Hanning)[i+N] = (*Hanning)[i];
    }
}


/***************************************************************************/
/***************************************************************************/


float DataProcessor::FindMax1D (int N, float* Spectra)
{
    float Max_Intensity = Spectra[39];
    unsigned int i;
    for(i = 40; i < N ; i++)
    {
        if( Spectra[i] > Max_Intensity )
        {
            Max_Intensity = Spectra[i];
        }
    }
    return(Max_Intensity);
}


/***************************************************************************/
/***************************************************************************/

void DataProcessor::GenerateSpectralCorrection (int N, float* Reference_Cal, float*
                                                Gaussian, float** sc)
{
    unsigned int i;
    float maxRef;
    maxRef = FindMax1D (N, Reference_Cal);

    for (i = 0; i < 5; i++)
        (*sc)[i] = 0;

    for ( i = 5; i < N; i++ )
    {
        (*sc)[i] = Gaussian[i] / Reference_Cal[i] * maxRef;
    }

    if (m_bDualSource)
    {
        maxRef = FindMax1D (N, Reference_Cal+N);

        for (i = 0; i < 5; i++)
            (*sc)[i+N] = 0;

        for ( i = 5; i < N; i++ )
        {
            (*sc)[i+N] = Gaussian[i+N] / Reference_Cal[i+N] * maxRef;
        }
    }
}

/***************************************************************************/
/***************************************************************************/


void DataProcessor::SpectralShaping_complex (int N, int M,  fftwf_complex** Bscan_cal, float* sc)
{
    unsigned int i;
    unsigned int j;

    for (i = 0; i <N ; i++)
    {
        for (j = 0; j< M; j++)
        {
            (*Bscan_cal)[j * N + i][0] = (*Bscan_cal)[j * N + i][0] * sc[i] ;
            (*Bscan_cal)[j * N + i][1] = (*Bscan_cal)[j * N + i][1] * sc[i] ;
        }
    }
    if (m_bDualSource)
    {
        int nOffset = N*M;
        for (i = 0; i <N ; i++)
        {
            for (j = 0; j< M; j++)
            {
                (*Bscan_cal)[j * N + i + nOffset][0] = (*Bscan_cal)[j * N + i + nOffset][0] * sc[i+N] ;
                (*Bscan_cal)[j * N + i + nOffset][1] = (*Bscan_cal)[j * N + i + nOffset][1] * sc[i+N] ;
            }
        }
    }
}

/***************************************************************************/
/***************************************************************************/

//void DataProcessor::SpectralShaping (int N, int M, float** Bscan_cal, float* SpectralCorrection)
//{
//    unsigned int i;
//    unsigned int j;

//    for (i = 0; i <N ; i++)
//    {
//        for (j = 0; j< M; j++)
//        {
//            (*Bscan_cal)[j * N + i] = (*Bscan_cal)[j * N + i] * SpectralCorrection[i] ;
//        }
//    }
//}

void DataProcessor::PerformDispersionCompensation (int N, int M, float* Bscan_cal, fftwf_complex* DispComp, fftwf_complex** Bscan_dispcomp)
{
    unsigned int i;
    unsigned int j;

    for (i = 0; i <N ; i++)
    {
        for (j = 0; j< M; j++)
        {
            (*Bscan_dispcomp)[j * N + i][0] = Bscan_cal[j * N + i] * DispComp[i][0] ;
            (*Bscan_dispcomp)[j * N + i][1] = Bscan_cal[j * N + i] * DispComp[i][1] ;
        }
    }
    if (m_bDualSource)
    {
        int nOffset = N*M;
        for (i = 0; i <N ; i++)
        {
            for (j = 0; j< M; j++)
            {
                (*Bscan_dispcomp)[j * N + i + nOffset][0] = Bscan_cal[j * N + i + nOffset] * DispComp[i+N][0] ;
                (*Bscan_dispcomp)[j * N + i + nOffset][1] = Bscan_cal[j * N + i + nOffset] * DispComp[i+N][1] ;
            }
        }
    }
}


/***************************************************************************/
/***************************************************************************/

//void DataProcessor::Crop_Profile (int N, int M, int P, int z_begin, int z_end, float* Profile, float** CropProfile)
//{
//    unsigned int i;
//    unsigned int j;

//    for ( j = 0; j < M; j++ )
//    {
//        for ( i = 0; i < z_end-z_begin + 1 ; i++ )
//        {
//            (*CropProfile)[j * (z_end-z_begin+1) +i] = Profile[ j * (N / 2) + z_begin + i ];
//        }
//    }
//}


/***************************************************************************/
/***************************************************************************/

void DataProcessor::Mean_Bscan (int N, int M, float* Bscan_New, float** MeanBscan_New)
{
    unsigned int i;
    unsigned int j;

    for (i = 0; i < N ; i++)
    {
        (*MeanBscan_New)[i]=0.0;
        for (j = 0; j < M; j++)
        {
            (*MeanBscan_New)[i] += Bscan_New[ j * N + i];
        }
        (*MeanBscan_New)[i] /= M;
    }
    if (m_bDualSource)
    {
        for (i = 0; i < N ; i++)
        {
            (*MeanBscan_New)[i+N]=0.0;
            for (j = 0; j < M; j++)
            {
                (*MeanBscan_New)[i+N] += Bscan_New[ j * N + i + N*M];
            }
            (*MeanBscan_New)[i+N] /= M;
        }
    }
}


/***************************************************************************/
/***************************************************************************/

void DataProcessor::Subtract_Reference (int N, int M, float** Bscan_New, float* Reference)
{
    unsigned int i;
    unsigned int j;

    for (i = 0; i <N ; i++)
    {
        for (j = 0; j< M; j++)
        {
            (*Bscan_New)[j * N + i] = (*Bscan_New)[j * N + i] - Reference[i] ;
        }
    }
    if (m_bDualSource)
    {
        int nOffset = N*M;
        for (i = 0; i <N ; i++)
        {
            for (j = 0; j< M; j++)
            {
                (*Bscan_New)[j * N + i + nOffset] = (*Bscan_New)[j * N + i + nOffset] - Reference[i+N] ;
            }
        }
    }
}


/***************************************************************************/
/***************************************************************************/

//float DataProcessor::GetSharpness (int N, int M, float* Profile)
//{
//    // Entropy method
//    unsigned int i;
//    float E =0.0;
//    float a = 0.0;
//    float eps = pow(2,-52);
//    float* Img;
//    Img = (float*) fftwf_malloc( sizeof(float) * N * M / 2);

//    for ( i = 0; i < N * M / 2; i++)
//    {
//        Img[i] = pow ( Profile[i] ,2);
//        a = a + Img[i];
//    }
//    for ( i = 0; i < N * M / 2; i++)
//    {
//        Img[i] = Img[i] / a;
//        E = E + Img[i] * log ( Img[i] + eps );
//    }

//    fftwf_free(Img);

//    if (E<0)
//    {return -(1/E);}
//    else
//    {
//        return (1/E);
//    }
//}


/***************************************************************************/
/***************************************************************************/

/*
void DataProcessor::LinInterp_Cache (int N, float* Lambda_Old, float* Lambda_New, float** XC, int** Interval_0)
{

    unsigned int i,j;

    for ( j = 0; j< N; j++)
    {
        // determine intervals
        (*Interval_0)[j] = N-1;
        for ( i = 0; i < N-1; i++ )
        {
            if ( Lambda_New[j] <= Lambda_Old[i +1] )
            {
                (*Interval_0)[j] = i;
                break;
            }
        }
    }

    (*XC)[0]=0.0;
    (*XC)[N-1]=0.0;
    for ( j = 1; j< N-2; j++)
    {
        (*XC)[j] = ( Lambda_New[j] - Lambda_Old[ (*Interval_0)[j] ] ) / (Lambda_Old[ (*Interval_0)[j] + 1 ] - Lambda_Old[ (*Interval_0)[j] ]);
    }

    if (m_bDualSource)
    {
        for ( j = 0; j< N; j++)
        {
            // determine intervals
            (*Interval_0)[j+N] = N-1;
            for ( i = 0; i < N-1; i++ )
            {
                if ( Lambda_New[j+N] <= Lambda_Old[i+1+N] )
                {
                    (*Interval_0)[j+N] = i;
                    break;
                }
            }
        }

        (*XC)[N]=0.0;
        (*XC)[N+N-1]=0.0;
        for ( j = 1; j< N-2; j++)
        {
            (*XC)[j+N] = ( Lambda_New[j+N] - Lambda_Old[ (*Interval_0)[j+N] + N ] ) / (Lambda_Old[ (*Interval_0)[j+N] + 1 + N ] - Lambda_Old[ (*Interval_0)[j+N] + N]);
        }
    }
}
*/

void DataProcessor::LinInterp_Cache (int N, float* Lambda_Old, float* Lambda_New,
        float** XC, int** Interval_0)
{

    unsigned int i,j;
    for ( j = 0; j< N; j++)
    {
        // determine intervals
        (*Interval_0)[j] = N-1;
        for ( i = 0; i < N-1; i++ )
        {
            if (Lambda_Old[0] > Lambda_Old[N-1])
            {
                if ( Lambda_New[j] >= Lambda_Old[i +1] )
                {
                    (*Interval_0)[j] = i;
                    break;
                }
            }
            else
            {
                if ( Lambda_New[j] <= Lambda_Old[i +1] )
                {
                    (*Interval_0)[j] = i;
                    break;
                }

            }
        }
    }

    (*XC)[0]=0.0;
    (*XC)[N-1]=0.0;
    for ( j = 1; j< N-1; j++)
    {
        (*XC)[j] = ( Lambda_New[j] - Lambda_Old[ (*Interval_0)[j] ] ) /
                (Lambda_Old[ (*Interval_0)[j] + 1 ] - Lambda_Old[ (*Interval_0)[j] ]);
    }

    if (m_bDualSource)
    {
        for ( j = 0; j< N; j++)
        {
            // determine intervals
            (*Interval_0)[j+N] = N-1;
            for ( i = 0; i < N-1; i++ )
            {
                if (Lambda_Old[N] > Lambda_Old[2*N-1])
                {
                    if ( Lambda_New[j+N] >= Lambda_Old[i+1+N] )
                    {
                        (*Interval_0)[j+N] = i;
                        break;
                    }
                }
                else
                {
                    if ( Lambda_New[j+N] <= Lambda_Old[i+1+N] )
                    {
                        (*Interval_0)[j+N] = i;
                        break;
                    }

                }
            }
        }

        (*XC)[N]=0.0;
        (*XC)[N-1+N]=0.0;
        for ( j = 1; j< N-1; j++)
        {
            (*XC)[j+N] = ( Lambda_New[j+N] - Lambda_Old[ (*Interval_0)[j+N] + N ] ) /
                    (Lambda_Old[ (*Interval_0)[j+N] + 1 + N ] - Lambda_Old[ (*Interval_0)[j+N] + N]);
        }
    }
}

/***************************************************************************/
/***************************************************************************/

void DataProcessor::LinInterp_Eval (int N, int M, float* XC, int* Interval_0, float* Bscan_Orig,  float** Bscan_New)
{
    unsigned int j;
    for ( j = 0; j< M; j++)
    {
        unsigned int i;
        for ( i = 0; i < N; i++ )
        {
            (*Bscan_New)[ j*N + i] = Bscan_Orig[ j*N + Interval_0[i] ] + ( Bscan_Orig[ j*N + Interval_0[i] +1 ] - Bscan_Orig[ j*N + Interval_0[i] ]) * XC[i];

        }
    }
    if (m_bDualSource)
    {
        int noffset = N*M;
        for ( j = 0; j< M; j++)
        {
            unsigned int i;
            for ( i = 0; i < N; i++ )
            {
//                (*Bscan_New)[ j*N + i + noffset] = Bscan_Orig[ j*N + Interval_0[i] + noffset ] +
//                        ( Bscan_Orig[ j*N + Interval_0[i] +1 + noffset ] - Bscan_Orig[ j*N + Interval_0[i] + noffset ]) * XC[i+N];
                (*Bscan_New)[ j*N + i + noffset] = Bscan_Orig[ j*N + Interval_0[i+N] + noffset ] +
                        ( Bscan_Orig[ j*N + Interval_0[i+N] +1 + noffset ] - Bscan_Orig[ j*N + Interval_0[i+N] + noffset ]) * XC[i+N];

            }
        }
    }
}


/***************************************************************************/
/***************************************************************************/

void DataProcessor::CubicInterp_Eval (int N, int M, std::vector< Spline3 > & S, float* Bscan_Orig,  float* Bscan_New)
{
    unsigned int j;
#pragma omp parallel for
    for ( j = 0; j < M; j++ )
    {
        unsigned int id_thread = omp_get_thread_num();
        S[id_thread].interp( N, &Bscan_Orig[ j*N ] );
        S[id_thread].eval( N,  &Bscan_Orig[ j*N ],  &Bscan_New[ j*N ] );
    }

}





/***************************************************************************/
/***************************************************************************/



float DataProcessor::determinant(float matrix[4][4],int size)
{
    float s=1,det=0,m_minor[4][4];
    int i,j,m,n,c;
    if (size==1)
    {
        return (matrix[0][0]);
    }
    else
    {
        det=0;
        for (c=0;c<size;c++)
        {
            m=0;
            n=0;
            for (i=0;i<size;i++)
            {
                for (j=0;j<size;j++)
                {
                    m_minor[i][j]=0;
                    if (i != 0 && j != c)
                    {
                        m_minor[m][n]=matrix[i][j];
                        if (n<(size-2))
                            n++;
                        else
                        {
                            n=0;
                            m++;
                        }
                    }
                }
            }
            det=det + s * (matrix[0][c] * determinant(m_minor,size-1));
            s=-1 * s;
        }
    }

    return (det);
}

/*calculate cofactor of matrix*/
void DataProcessor::cofactor(float matrix[4][4],int size,float  m_inverse[4][4])
{
    float m_cofactor[4][4],matrix_cofactor[4][4];
    int p,q,m,n,i,j;
    for (q=0;q<size;q++)
    {
        for (p=0;p<size;p++)
        {
            m=0;
            n=0;
            for (i=0;i<size;i++)
            {
                for (j=0;j<size;j++)
                {
                    if (i != q && j != p)
                    {
                        m_cofactor[m][n]=matrix[i][j];

                        if (n<(size-2))
                            n++;
                        else
                        {
                            n=0;
                            m++;
                        }
                    }
                }
            }
            matrix_cofactor[q][p]=pow(-1,q + p) * determinant(m_cofactor,size-1);
        }
    }
    transpose(matrix,matrix_cofactor,size, m_inverse);
}

/*Finding transpose of cofactor of matrix*/
void DataProcessor::transpose(float matrix[4][4],float matrix_cofactor[4][4],int size,float m_inverse[4][4])
{
    int i,j;
    float m_transpose[4][4],d;//m_inverse[4][4];

    for (i=0;i<size;i++)
    {
        for (j=0;j<size;j++)
        {
            m_transpose[i][j]=matrix_cofactor[j][i];
        }
    }
    d=determinant(matrix,size);
    for (i=0;i<size;i++)
    {
        for (j=0;j<size;j++)
        {
            m_inverse[i][j]=m_transpose[i][j] / d;
        }
    }
}



/***************************************************************************/
/***************************************************************************/

//void DataProcessor::FindMax (int N, int M, float* Profile, float** Max_Depth)
//{
//    /* Find the maximum in a Bscan for each Ascan */
//    unsigned int i;
//    unsigned int j;
//    float Max_Intensity;
//    for ( j = 0; j< M; j++)
//    {
//        (*Max_Depth)[j] = 1;
//        Max_Intensity = Profile[ j*(N/2) ];
//        for(i = 1; i < N/2 ; i++)
//        {
//            if( Profile[ j*(N/2) + i] > Max_Intensity )
//            {
//                Max_Intensity = Profile[j*(N/2) + i];
//                (*Max_Depth)[j] = 1.0*i;
//            }
//        }
//    }
//}

/***************************************************************************/
/***************************************************************************/

void DataProcessor::Fit_poly3 (int N, int M, int offset, float* Max_Depth, float** Fit_Focus)
/* Fit a 3rd order polynomial to a curve */
{
    int order_fit = 3;
    int r,c,i;
    float matrix_A[4][4];
    float matrix_A_inverse[4][4];
    for ( r = 0; r < order_fit+1 ; r++ )
    {
        for ( c = 0; c < order_fit+1 ; c++ )
        {
            matrix_A[r][c]=0;
            for ( i = offset; i < M-offset; i++ )
            {
                matrix_A[r][c] += pow (i,r+c);
            }
        }
    }
    cofactor(matrix_A,order_fit+1,matrix_A_inverse);

    float* matrix_B = new float[order_fit+1];
    for ( r = 0; r < order_fit+1 ; r++ )
    {
        matrix_B[r]=0;
        for ( i = offset; i < M-offset; i++ )
        {
            matrix_B[r] += pow (i,r) * Max_Depth[i];
        }
    }

    float Fit_coeff[4];
    for ( r = 0; r < order_fit+1 ; r++ )
    {
        Fit_coeff[r]=0;
        for ( c = 0; c < order_fit+1 ; c++ )
        {
            Fit_coeff[r] += matrix_A_inverse[r][c] * matrix_B[c];
        }
    }

    for (i = 0; i<M; i++)
    {
        (*Fit_Focus)[i] = Fit_coeff[0] + Fit_coeff[1] * i +  Fit_coeff[2] * pow (i,2) +  Fit_coeff[3] * pow (i,3);
    }
    delete[] matrix_B;
}



/***************************************************************************/
/***************************************************************************/

void DataProcessor::Convolution2D (int N, int M, int size, float* Profile, float** ProfileConv)
/* Calculate the 2D mean image averaged over [size x size] area */
{
    int r;
    int i,j,c;
    //#pragma omp parallel for
    for ( r= size; r < N/2 - size; r++ )
    {
        //int i,j,c;
        for ( c = size ; c < M - size; c++ )
        {

            float accumulation = 0;
            float weightsum = 0;
            float k =0;
            for ( i = -size; i <= size; i++ )
            {
                for ( j = -size; j <= size; j++ )
                {
                    k += Profile[(c+j) * N/2 + (r+i) ];// (r+i, c+j);
                }
            }

            (*ProfileConv)[(c) * N/2 + (r) ] = k;
        }
    }

}

void FindMax2D (int N, int M, float* Profile, float** Max_Depth)
{
    /* Find the maximum in a Bscan for each Ascan */
    unsigned int i;
    unsigned int j;
    int DC_offset = 20;
    float Max_Intensity;
    for ( j = 0; j< M; j++)
    {
        (*Max_Depth)[j] = 0;
        Max_Intensity = Profile[ j*(N/2) + DC_offset];
        for(i = DC_offset + 1; i < N/2 ; i++)
        {
            if( Profile[ j*(N/2) + i] > Max_Intensity )
            {
                Max_Intensity = Profile[j*(N/2) + i];
                (*Max_Depth)[j] = i;
            }
        }
    }
}

void DataProcessor::ReferenceFocusFitting()
{
    int M = m_nSizeX;
    int N = m_nSizeZ;
    /* Reference Focus Fitting */
    float* Focus_Depth;
    Focus_Depth = (float*) fftwf_malloc( sizeof(float) * M);
    int offset = 5;

    float* ProfileConv;
    ProfileConv = (float*) fftwf_malloc( sizeof(float) * (N / 2) * M);
    int size = 3;
    Convolution2D (N, M, size, Profile, &ProfileConv);

    FindMax2D (N, M, ProfileConv, &Focus_Depth); /* Find the maximum for each Ascan of a Bscan */
    Fit_poly3 (N, M, offset, Focus_Depth, &Fit_Focus);

    fftwf_free(ProfileConv);
    if (m_bOutputFocus)
    {
        memcpy(m_outBuffer, Fit_Focus, sizeof(float)*M);
    }
    fftwf_free(Focus_Depth);
    if (!m_bOutputFocus)
        emit FocusDataAvailable(Fit_Focus, M);
}

void DataProcessor::FocusFitting3D(float *data_in, int nx, int nz, int ny, float *focus_data_out)
{
    float* Focus_Depth = (float*) fftwf_malloc( sizeof(float) * nx);
    int offset = 5;

    float* ProfileConv = (float*) fftwf_malloc( sizeof(float) * nz * nx);
    int size = 3;

    for (int i = 0; i < ny; i++)
    {
        Convolution2D (nz*2, nx, size, data_in + i*nx*nz, &ProfileConv);
        FindMax2D (nz*2, nx, ProfileConv, &Focus_Depth); /* Find the maximum for each Ascan of a Bscan */
        float* p = focus_data_out+i*nx;
        Fit_poly3 (nz*2, nx, offset, Focus_Depth, &p);
        emit FocusFittingProgress(i*50/ny);
    }

    fftwf_free(ProfileConv);
    fftwf_free(Focus_Depth);

    Focus_Depth = (float*) fftwf_malloc( sizeof(float) * ny);
    for (int i = 0; i < nx; i++)
    {
        for (int j = 0; j < ny; j++)
            Focus_Depth[j] = focus_data_out[j*nx+i];
        Fit_poly3 (nx*2, ny, offset, Focus_Depth, &Focus_Depth);
        for (int j = 0; j < ny; j++)
            focus_data_out[j*nx+i] = Focus_Depth[j];
        emit FocusFittingProgress(50+i*50/nx);
    }

    fftwf_free(Focus_Depth);
}

void DataProcessor::FocusFittingOnY(float *data_in, int nx, int ny, float *data_out)
{
    int offset = 5;
    float* Focus_Depth = (float*) fftwf_malloc( sizeof(float) * ny);
    for (int i = 0; i < nx; i++)
    {
        for (int j = 0; j < ny; j++)
            Focus_Depth[j] = data_in[j*nx+i];
        Fit_poly3 (nx*2, ny, offset, Focus_Depth, &Focus_Depth);
        for (int j = 0; j < ny; j++)
            data_out[j*nx+i] = Focus_Depth[j];
    }
    fftwf_free(Focus_Depth);
}

void Diff_Profile (int N, int M, float* ProfileConv, float** ProfileDiff)
{
    int r,c;

    for ( c = 0 ; c < M; c++ )
    {
        for ( r= 0; r < N/2 - 1; r++ )
        {
            (*ProfileDiff)[ c*N/2 + r] = pow(10.0, ProfileConv[ c*N/2 + r +1]/10.0) - pow(10.0, ProfileConv[ c*N/2 + r]/10.0);
        }
    }
}

void _medianfilter(float* signal, float* result, int N)
{
    int Size = 5;
    int WinSize = 2 * Size + 1;
    float* window = new float[WinSize];

    //   Move window through all elements of the signal
    for (int i = Size; i < N - Size; ++i)
    {
        //   Pick up window elements
        for (int j = 0; j < WinSize; ++j)
            window[j] = signal[i - Size + j];
        //   Order elements (only half of them)
        for (int j = 0; j < Size+1; ++j)
        {
            //   Find position of minimum element
            int min = j;
            for (int k = j + 1; k < WinSize; ++k)
                if (window[k] < window[min])
                    min = k;
            //   Put found minimum element in its place
            const float temp = window[j];
            window[j] = window[min];
            window[min] = temp;
        }
        //   Get result - the middle element
        result[i - Size] = window[Size];
    }
    delete[] window;
}

//   1D MEDIAN FILTER wrapper
//     signal - input signal
//     result - output signal
//     N      - length of the signal
void medianfilter(float* signal, float* result, int N)
{

    int Size = 5;
    int WinSize = 2 * Size + 1;

    //   Check arguments
    if (!signal || N < 1)
        return;
    //   Treat special case N = 1
    if (N == 1)
    {
        if (result)
            result[0] = signal[0];
        return;
    }
    //   Allocate memory for signal extension
    float* extension = new float[N + 2 * Size];
    //   Check memory allocation
    if (!extension)
        return;
    //   Create signal extension
    memcpy(extension + Size, signal, N * sizeof(float));
    for (int i = 0; i < Size; ++i)
    {
        extension[i] = signal[1 - i];
        extension[N + Size + i] = signal[N - 1 - i];
    }
    //   Call median filter implementation
    _medianfilter(extension, result ? result : signal, N + 2*Size);
    //   Free memory
    delete[] extension;
}

/***************************************************************************/
/***************************************************************************/
void sortingArray (int num, int* array, int* SortedIndex)
{

    int i, j, temp;
    for (i = 0; i < num; i++)
        SortedIndex[ i ] = i;

    for (i = 0; i < num; i++)
    {
        for (j = 0; j < (num - i - 1); j++)
        {
            if (array[j] > array[j + 1])
            {
                temp = array[j];
                array[j] = array[j + 1];
                array[j + 1] = temp;
                temp = SortedIndex[j];
                SortedIndex[j] = SortedIndex[j + 1];
                SortedIndex[j + 1] = temp;
            }
        }
    }

}

float FindMin1D (int M, float* Depth,  unsigned int* Lim_Surf)
{
    float Min_Depth = Depth[Lim_Surf[0]];
//    qDebug() << "Initial result of FindMin1D" << Min_Depth;
    unsigned int i;
    for(i = Lim_Surf[0]+1; i < Lim_Surf[1]  ; i++)
    {
//        qDebug() << i << Depth[i];
        if( Depth[i] < Min_Depth )
        {
//            qDebug() << "Moment of truth" << i << Depth[i];
            Min_Depth = Depth[i];
        }
    }
//    qDebug() << "Final result of FindMin1D" << Min_Depth;
    return(Min_Depth);
}

void FindSurface (int N, int M, float threshSurfaceDiff, float threshDepthStep, float* Profile, float** Surface, unsigned  int* Lim_Surf)
{
    unsigned int i;
    unsigned int j,k,l;
    int DC_offset = 50;

    unsigned int k_start, k_end, l_start, l_end;

    int Diff_Depth;
    int* Diff_Depth_Threshold = new int[M];
    unsigned int* lst1 = new unsigned int[M];
    unsigned int* lst2 = new unsigned int[M];

    /* Find the surface for each A-line depnding on threshSurfaceDiff*/
    for ( j = 0; j< M; j++)
    {
        (*Surface)[j] = N / 2;
        for(i = DC_offset ; i < N/2-1; i++)
        {
            if( Profile[ j*(N/2) + i] >  threshSurfaceDiff)
            {
                (*Surface)[j] = i;
                break;
            }

        }
    }

    /* find continuous segments of surface
if the identified surface exhibits a depth step greater than
threshDepthStep, then there is a discontinuity */

    for ( j = 0; j< M-1; j++)
    {
        Diff_Depth = fabs((*Surface)[j+1] - (*Surface)[j]) - threshDepthStep;
        //printf ( "  %i\n", Diff_Depth);
        if (Diff_Depth  < 0 )
            Diff_Depth_Threshold[j] = 1;
        else
            Diff_Depth_Threshold[j] = 0;
    }


    k = 1 ;
    l = 1 ;
    for ( j = 0; j < M-1; j++)
    {
        Diff_Depth = Diff_Depth_Threshold[j+1] - Diff_Depth_Threshold[j];

        if (Diff_Depth  == -1)
        {
            lst1[k] = j;
            k = k+1;
            //printf ( "  %i\n", lst1[k-1]);
        }
        else
        { if (Diff_Depth  == 1)
            {
                lst2[l] = j;
                l = l+1;
                //		printf ( "  %i\n", lst2[l-1]);
            }
        }
    }


    k_start = 1;
    k_end = k-1;
    l_start = 1;
    l_end = l-1;

    if (lst1[k_start] <  lst2[l_start])
    {lst2[0] = 0;
        l_start = 0;}

    if (lst1[k_end] <  lst2[l_end])
    {lst1[k_end + 1] = M-1;
        k_end = k_end+1;}


    int* nums = new int[l_end - l_start + 1];


    for (i = 0; i <  l_end - l_start + 1; i++)
    {
        nums[i] = lst1[ k_start + i ] - lst2[ l_start + i ];
    }

    int* SortedIndex = new int[l_end - l_start + 1];
    sortingArray (l_end - l_start+1,  nums, SortedIndex);

    int Idx;
    float meanSurface;
    for (i = 0; i < l_end - l_start+ 1; i++)
    {
        meanSurface = 0;
        Idx = SortedIndex[l_end - l_start -i];
        Lim_Surf[0] = lst2[Idx + l_start]+1;
        Lim_Surf[1] = lst1[Idx + k_start];

        for (j = Lim_Surf[0]; j < Lim_Surf[1]+1; j++)
        {
            meanSurface = meanSurface + (*Surface)[j] / (Lim_Surf[1]-Lim_Surf[0]+1);
        }
        if (meanSurface < N /2)
        {break;}
    }
    //printf ( "  %i  %i\n", Lim_Surf[0], Lim_Surf[1]);
    delete[] Diff_Depth_Threshold;
    delete[] lst1;
    delete[] lst2;
    delete[] nums;
    delete[] SortedIndex;
}

void DataProcessor::SurfaceFitting()
{
    float zpixel_size = z_pixel_size;
    float Intended_Depth = intended_depth / z_pixel_size;
    float Error_Depth = error_depth / z_pixel_size;
    float Min_Depth;
    float z_movement;
    float z_movement_prelim;
    int M = m_nSizeX;
    int N = m_nSizeZ;
    char cmd[500];

    /* Surface Fitting */
    float* ProfileDiff;
    ProfileDiff = (float*) fftwf_malloc( sizeof(float) * (N / 2) * M);
    float* Surface_Depth;
    Surface_Depth = (float*) fftwf_malloc( sizeof(float) * M);
    float* Surface_Depth_Filt;
    Surface_Depth_Filt = (float*) fftwf_malloc( sizeof(float) * M);
    float* New_Fit_Surface;
    New_Fit_Surface = (float*) fftwf_malloc( sizeof(float) * M);
//    float* ProfileConv;
//    ProfileConv = (float*) fftwf_malloc( sizeof(float) * (N / 2) * M);

    float threshSurfaceDiff = pow(10.0, threshold_surface_diff);
    float threshDepthStep = threshold_depth_step;
    unsigned int Lim_Surf[2];
    Lim_Surf[0] = 0;
    Lim_Surf[1] = M-1;
    int offset = 5;
    int size = 3;
//    Convolution2D (N, M, size, Profile, &ProfileConv);
    Diff_Profile (N, M, Profile, &ProfileDiff);
//    FindMax2D (N, M, ProfileDiff, &Surface_Depth); /* Find the maximum for each Ascan of a Bscan */
//    medianfilter(Surface_Depth, Surface_Depth_Filt, M);
//    Fit_poly3 (N, M, offset, Surface_Depth_Filt, &Fit_Surface);
    FindSurface (N, M, threshSurfaceDiff, threshDepthStep, ProfileDiff, &Fit_Surface, Lim_Surf);

    /* Distance between Surface and Focus */
    float* Depth;
    Depth = (float*) fftwf_malloc( sizeof(float) * M);

    float Mean_Depth =0;
    float Mean_Surface =0;
    float Mean_Surface_Excluded =0;
    for (int i = Lim_Surf[0]; i < Lim_Surf[1]; i++ )
    {
        Depth[i] = Fit_Focus[i] - Fit_Surface[i];
        Mean_Depth +=  Depth[i] / (Lim_Surf[1] - Lim_Surf[0]+1 );
        Mean_Surface +=  Fit_Surface[i] / (Lim_Surf[1] - Lim_Surf[0]+1 );
    }

    int Count_Excluded = 0;
    for (int i = 0; i < Lim_Surf[0]; i++ )
    {
        if (Fit_Surface[i] < 500)
        {
        Mean_Surface_Excluded +=  Fit_Surface[i];
        Count_Excluded +=1;
        }
    }
    for (int i = Lim_Surf[1]; i < M; i++ )
    {
        if (Fit_Surface[i] < 500)
        {
        Mean_Surface_Excluded +=  Fit_Surface[i];
        Count_Excluded +=1;
        }
    }
    Mean_Surface_Excluded = Mean_Surface_Excluded / Count_Excluded;

    /* Compare mean depth with intended depth */
    qDebug() << "Mean Surface" << Mean_Surface ;
    qDebug() << "Mean Surface Excluded" << Mean_Surface_Excluded << Count_Excluded ;
    qDebug() << "Mean depth" << Mean_Depth ;
    qDebug() << "Intended depth" << Intended_Depth ;
    qDebug() << "Limits" << Lim_Surf[0] <<  Lim_Surf[1] ;

    //
    if (Mean_Surface > 350)
    {
        if ((Count_Excluded > 20) && (Mean_Surface_Excluded < 200))
        {
            z_movement = 0;
            cmd[0]=0;
            sprintf(cmd, "E:\\src\\OCTAcquisition\\send_OCTdone.exe zHigh");
            system(cmd);
            qDebug() << "zHigh" ;
        }

        else
        {
            z_movement = 0;
            cmd[0]=0;
            sprintf(cmd, "E:\\src\\OCTAcquisition\\send_OCTdone.exe zLow");
            system(cmd);
            qDebug() << "zLow";
        }
    }
    else
    {
        if (Mean_Surface < 70)
        {
            z_movement = 0;
            cmd[0]=0;
            sprintf(cmd, "E:\\src\\OCTAcquisition\\send_OCTdone.exe zHigh");
            system(cmd);
            qDebug() << "zHigh" ;
        }
        else
        {
            if (( Mean_Depth >= Intended_Depth - Error_Depth) && ( Mean_Depth <= Intended_Depth + Error_Depth))
            {
                Min_Depth = FindMin1D(M,Depth,Lim_Surf);
                if (Min_Depth < 0)
                {
                    qDebug() << "Hello 1" << Min_Depth;
                    z_movement = - Min_Depth * zpixel_size;
                    cmd[0]=0;
                    sprintf(cmd, "E:\\src\\OCTAcquisition\\send_OCTdone.exe z%.0f", z_movement);
                    system(cmd);
                }
                else
                {
                    qDebug() << "Hello 2";
                    z_movement = 0;
                    cmd[0]=0;
                    sprintf(cmd, "E:\\src\\OCTAcquisition\\send_OCTdone.exe z%.0f", z_movement);
                    system(cmd);
                }
            }
            else
            {
                z_movement_prelim = Intended_Depth - Mean_Depth;
                qDebug() << "z_prelim" << z_movement_prelim ;

                for (int i = Lim_Surf[0]; i < Lim_Surf[1]; i++ )
                {
                    New_Fit_Surface[i] = Fit_Surface[i] - z_movement_prelim;
                    Depth[i] = Fit_Focus[i] - New_Fit_Surface[i];
                }
                Min_Depth = FindMin1D(M,Depth,Lim_Surf);
                if (Min_Depth < 0)
                {
                    z_movement = (z_movement_prelim - Min_Depth) * zpixel_size;
                    qDebug() << "Hello 3" << z_movement_prelim << Min_Depth;
                    cmd[0]=0;
                    sprintf(cmd, "E:\\src\\OCTAcquisition\\send_OCTdone.exe z%.0f", z_movement);
                    system(cmd);
                }
                else
                {
                    z_movement = z_movement_prelim * zpixel_size;
                    qDebug() << "Hello 4" << z_movement_prelim << Min_Depth;
                    cmd[0]=0;
                    sprintf(cmd, "E:\\src\\OCTAcquisition\\send_OCTdone.exe z%.0f", z_movement);
                    system(cmd);
                }
            }
        }
    }
    qDebug() <<  z_movement;

    // send msg. replace 0 with a string with z#### (no space and micrometer without decimals)
    //cmd[0]=0;
    //sprintf(cmd, "E:\\src\\OCTAcquisition\\send_OCTdone.exe z%.0f", z_movement);
    //system(cmd);

    fftwf_free(Surface_Depth);
    fftwf_free(Surface_Depth_Filt);
    fftwf_free(New_Fit_Surface);
    fftwf_free(ProfileDiff);
//    fftwf_free(ProfileConv);
    emit DepthInfoAvailable(z_movement, Mean_Depth*zpixel_size);
    emit SurfaceDataAvailable(Fit_Surface, M, Lim_Surf[0], Lim_Surf[1]);
}

///***************************************************************************/
///***************************************************************************/

//void DataProcessor::Diff_Profile (int N, int M, float* ProfileConv, float** ProfileDiff)
//{
//    int r,c;

//    for ( c = 0 ; c < M; c++ )
//    {
//        for ( r= 5; r < N/2 - 1; r++ )
//        {
//            (*ProfileDiff)[ c*N/2 + r] = ProfileConv[ c*N/2 + r +1] - ProfileConv[ c*N/2 + r];
//        }
//    }

//}



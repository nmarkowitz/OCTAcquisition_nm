#ifndef DataProcessor_H
#define DataProcessor_H

#include <QObject>
#include "fftw3.h"
#include "AlineJitterCorrection.h"
#include <QMutex>
#include <QVariantMap>
#include <vector>

// julia_equivalency_testing copy of src/DataProcessor.h. Additions are marked
// "julia_equivalency_testing"; with them all off the class behaves exactly as src/.

class Spline3;

class DataProcessor : public QObject
{
    Q_OBJECT
public:
    explicit DataProcessor(QObject *parent = 0);
    virtual ~DataProcessor();

    enum PROCESS_MODE { PM_Reference = 0, PM_Scan, PM_Focus, PM_DepthMeasurement };

//    void PerformFFT_Bscan (int, int, float*,fftwf_complex**,.0.0.0.0.0.0.0. float**);
    void PerformFFT_Bscan_complex (int N, int M, fftwf_complex* Bscan, fftwf_complex** out, float** Profile);

    int GetMode()
    {
        return m_nMode;
    }

    void CopyReference(DataProcessor* src);

    void ReadDispComp(const QString& fn);

    void CopyDispComp(DataProcessor* src);

    bool IsDualSource()
    {
        return m_bDualSource;
    }

    bool IsSecondCamera()
    {
        return m_bSecondCamera;
    }

    void FocusFitting3D(float* data_in, int nx, int nz, int ny, float* focus_data_out);

    void FocusFittingOnY(float* data_in, int nx, int ny, float* data_out);

protected:
//    void Crop_Profile (int, int, int, int, int, float*, float**);
//    float GetSharpness (int, int, float*);
    virtual void Resample_Lambda (int, float, float**, float** );
    void Resample_Lambda_generic (int, float, float**, float** );
    void Resample_Lambda_dual_cam (int, float, float**, float** );
    void Resample_Lambda_SweptSource(int , float, float**, float**);
    void Mean_Bscan (int, int, float*, float**);
    void Subtract_Reference (int, int, float**, float*);

    void LinInterp_Cache (int, float*, float*, float**, int**);
    void LinInterp_Eval (int, int, float*, int*, float* ,  float**);
    void CubicInterp_Eval (int, int, std::vector < Spline3 > & , float*,  float*);

//    void FindMax (int, int, float*, float**);
    void Fit_poly3 (int, int, int, float* , float**);
    float determinant(float[4][4],int);
    void cofactor(float[4][4],int,float[4][4]);
    void transpose(float[4][4],float[4][4],int,float[4][4]);
    void Convolution2D (int, int, int, float*, float**);
//    void Diff_Profile (int, int, float*, float**);

protected:

signals:
    void ReferenceReady();
    void DataAvailable(const float* buffer, int nSize, int nFrame, qlonglong nScanId);
    void DataReceived(const qint16* data, int nSize, int nFrame, qlonglong nScanId);
    void Error(const QString& msg);
    void DepthInfoAvailable(double z_movement, double depth);
    void FocusDataAvailable(float* data, int nsize);
    void SurfaceDataAvailable(float* data, int nsize, int nStart, int nEnd);
    void PhaseDataAvailable(float* data, int nsize, int nFrame);
    void FocusFittingProgress(int n);

public slots:
    /// Returns the live reference-dependent values needed to reproduce this processor's output.
    /// @return A portable map containing readiness, reference, and spectral-shaping arrays.
    QVariantMap GetReconstructionState() const;
    void UpdateReference(float* Bscan_Orig);
    void Process();
    void SetDataInfo(const QVariantMap& info);
//    void SetDispersionCoefficient(float val);
    void SetMode(int nMode);
    void ReceiveData(const qint16* data, int nSize, int nFrame, qlonglong nScanId);
    void SetAlineJitterCorrection(bool value)
    {
        m_bAlineJitterCorrection = value;
    }
    void SetSpectralShaping(bool value, int nMethod)
    {
        m_bSpectralShaping = value;
        m_nSpectralShapingMethod = nMethod;
        UpdateSpectralShaping(Reference);
    }
    void SetUseLog(bool useLog)
    {
        m_bUseLog = useLog;
    }
    void UpdateSpectralShaping(float* bscan);

    // ---- julia_equivalency_testing additions (all off by default = application behaviour) ----
    /// Julia background (`background=:per_aline_over_bscans`): subtract `background` instead of the
    /// current B-scan's mean spectrum. Layout matches one raw B-scan: [channel][A-line][sample],
    /// i.e. `N * M * (dual ? 2 : 1)` floats, the mean of each A-line position over all B-scans.
    /// Pass NULL to return to the application's per-B-scan mean subtraction.
    void SetPerAlineBackground(const float* background);
    /// Julia k-space resampling (`interp_kspace!`): gridded linear interpolation with linear
    /// extrapolation (Interpolations.jl Gridded(Linear()) + Line()) on the given knots, used for
    /// both channels, instead of LinInterp_Cache/LinInterp_Eval (which pin the end samples to
    /// XC = 0, so the last uniform sample takes the second-to-last measured one). Knots are kept
    /// in double precision as Julia reads them from the JSON. Empty vectors turn it off.
    void SetJuliaInterpolation(const std::vector<double>& measuredKnots,
                               const std::vector<double>& uniformKnots);
    /// Julia depth bins: keep FFT bins 0..N/2-1 (z_julia = 1..N/2) instead of the application's
    /// bins 1..N/2. With it, processed row r holds z_julia = N/2 - r (1-based); without it,
    /// row r holds z_julia = N/2 - r + 1.
    void SetJuliaDepthBins(bool value) { m_bJuliaDepthBins = value; }

protected slots:
    void OnSourceDataReceived(const qint16* data, int nSize, int nFrame, qlonglong nScanId);

private:
    void Initialize();
    void DeallocateAll();
    void Reallocate();
//    void EvaluateDispersionCoefficient();
    void SubtractReference();
    void PreCache();
    void ProcessFrame();
    void FillBuffer();
    float FindMax1D (int N, float* Spectra);
//    void SpectralShaping (int N, int M, float** Bscan_cal, float*
//                          SpectralCorrection);
    void SpectralShaping_complex (int N, int M,  fftwf_complex** Bscan_cal, float* SpectralCorrection);
    void GenerateSpectralCorrection (int N, float* Reference_Cal, float*
                                     Gaussian, float** SpectralCorrection);
    void GenerateGaussian (int N, float** Gaussian);
    void GenerateHanning (int N, float** Hanning);
    void PerformDispersionCompensation (int N, int M, float* Bscan_cal, fftwf_complex* DispComp, fftwf_complex** Bscan_dispcomp);

    void ReferenceFocusFitting();
    void SurfaceFitting();

    int     m_nSizeZ;
    int     m_nSizeX;
    int     m_nFrames;

    int     m_nCropBegin;
    int     m_nCropEnd;

    float* Profile;
    float* Bscan_Orig;

    /* Never change */
    float* Lambda_Old;
    float* Lambda_New;
    float* MeanBscan;
    float* Reference;
    float* XC;
    float* SpectralCorrection;
    int* Interval_0;

    /* change with the number of Ascan M in a Bscan */
    float* Bscan_New;
    float* CropProfile;
    fftwf_complex *out;
    fftwf_complex* Bscan_dispcomp;
    fftwf_complex* DispComp;
    fftwf_plan plan, plan2;

    float DispCoeff;

    int     m_nMode;
    bool    m_bReferenceReady;
    bool    m_bPreCacheReady;
    int     m_nThreads;
    float*  m_outBuffer;
    int     m_nFrame;
    int     m_nQueneID;
    bool    m_bBusy;

    bool    m_bSpectralShaping;
    bool    m_bAlineJitterCorrection = false;
    AlineJitterCorrection m_alineJitter;
    bool    m_bUseLog;
    bool    m_bSpectralCalibrationLoaded; // True when the live axes came from external calibration data.
    int     m_nSpectralShapingMethod;
    bool    m_bDualSource;
    bool    m_bSecondCamera;
    int     m_nSourceType;
    bool    m_bOutputPhase;
    int     m_nAScanRepeats;
    bool    m_bOutputCombinedOnly;

    float   z_pixel_size;
    float   intended_depth;
    float   error_depth;
    float   threshold_surface_diff;
    float   threshold_depth_step;
    float*  Fit_Focus;
    float*  Fit_Surface;
    float*  PhaseData;
    qlonglong     m_nScanId;

    bool    m_bOutputComplex;
    bool    m_bOutputFocus;

    // julia_equivalency_testing additions
    std::vector<float>  m_perAlineBackground;   // empty = application mean-spectrum subtraction
    std::vector<double> m_juliaMeasuredKnots;   // empty = application interpolation
    std::vector<double> m_juliaUniformKnots;
    std::vector<int>    m_juliaInterval;        // [i]: left knot of uniform sample i
    std::vector<double> m_juliaWeight;          // [i]: weight of the right knot
    bool    m_bJuliaDepthBins = false;
    void JuliaInterp_Eval(int N, int M, const float* in, float* out);
};

#endif // DataProcessor_H

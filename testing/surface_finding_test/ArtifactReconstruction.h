/// @file ArtifactReconstruction.h
/// Rebuilds a processed intensity volume from a recorded *_spectral.nii file with the A-line
/// jitter and fixed-pattern background correction (surface_finding_test --artifact [--jitter]).

#ifndef ARTIFACTRECONSTRUCTION_H
#define ARTIFACTRECONSTRUCTION_H

#include <QString>
#include <QVector>

#include <complex>
#include <vector>

/// k-space resampling and dispersion coefficients from a recording_session_*.json file.
struct SpectralCalibration
{
    QVector<double> nonuniformPhase; // Where each spectral sample actually sits in k.
    QVector<double> uniformPhase; // Evenly spaced k positions to resample onto.
    std::vector<std::complex<double> > dispersion; // One correction per sample (first source).
};

/// Reads the calibration arrays from a recording-session JSON file.
/// @return False with a message in `error` when the file or one of its arrays is missing.
bool ReadSpectralCalibration(const QString& jsonPath, SpectralCalibration* calibration,
                             QString* error);

/// Whole-tile A-line jitter, as in the Julia code: each A-line's shift (-3..3 samples) against the
/// mean spectrum of the whole tile, in two passes.
/// spectral:  int16 samples [sample, column, B-scan]; columns are nX co A-lines then nX cross.
/// @return One shift per A-line position, indexed [frame * nX + x].
std::vector<int> FindArtifactShifts(const short* spectral, int nSamples, int nX, int nFrames);

/// Live A-line jitter: runs the application's AlineJitterCorrection (src/) on each B-scan by
/// itself, against that B-scan's own mean spectrum, as DataProcessor does during acquisition.
/// msPerBscan: optional; receives the mean AlineJitterCorrection::Apply time per B-scan.
/// @return One shift per A-line position, indexed [frame * nX + x].
std::vector<int> FindLiveShifts(const short* spectral, int nSamples, int nX, int nFrames,
                                double* msPerBscan);

/// Reconstructs 10*log10(|co|^2 + |cross|^2) from a dual-source spectral volume, following the
/// Julia reconstruction that removes the fixed-pattern lines above the tissue:
///   1. each A-line is shifted back by its jitter in `shifts` (from FindArtifactShifts,
///      FindLiveShifts, or all zero for no correction);
///   2. each A-line position's mean spectrum over all B-scans is subtracted;
///   3. spectra are resampled onto uniform k, dispersion corrected and Fourier transformed.
///
/// spectral:  int16 samples [sample, column, B-scan]; columns are nX co A-lines then nX cross.
/// volume:    receives nX * nDepth * nFrames floats in the *_processed.nii layout [x, depth, frame],
///            with depth index increasing toward the top of the image like the application.
/// @return False with a message in `error` when the dimensions or calibration do not match.
bool ReconstructArtifactCorrected(const short* spectral, int nSamples, int nX, int nFrames,
                                  int nDepth, const SpectralCalibration& calibration,
                                  const std::vector<int>& shifts, std::vector<float>* volume,
                                  QString* error);

#endif // ARTIFACTRECONSTRUCTION_H

/// @file SpectralCalibration.h
/// Declares the shared loader for the swept-source spectral interpolation calibration. Both the
/// live processor and the per-recording JSON manifest use this loader so they cannot silently
/// describe different interpolation coordinates.
#ifndef SPECTRALCALIBRATION_H
#define SPECTRALCALIBRATION_H

#include <QString>
#include <QVector>

/// Loads and validates the two phase-coordinate arrays used for linear spectral interpolation.
class SpectralCalibration
{
public:
    /// Reads the measured and uniformly sampled phase axes for one A-line.
    /// @param sampleCount Number of spectral samples expected in each coordinate array.
    /// @param measuredPhase Receives the measured, nonuniform phase coordinate.
    /// @param uniformPhase Receives the uniformly spaced target phase coordinate.
    /// @param error Receives a human-readable failure reason when supplied.
    /// @return True only when both arrays contain exactly `sampleCount` finite float values.
    static bool LoadInterpolationAxes(int sampleCount,
                                      QVector<float>* measuredPhase,
                                      QVector<float>* uniformPhase,
                                      QString* error = 0);

    /// Returns a stable label stored in scan manifests to identify this calibration generation.
    static QString CalibrationId();

private:
    /// Reads one headerless float32 calibration array and validates its shape and values.
    static bool LoadFloatArray(const QString& fileName,
                               int sampleCount,
                               QVector<float>* values,
                               QString* error);
};

#endif // SPECTRALCALIBRATION_H

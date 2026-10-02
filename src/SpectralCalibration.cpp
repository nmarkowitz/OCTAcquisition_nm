/// @file SpectralCalibration.cpp
/// Implements one validated source of swept-source interpolation data for processing and metadata.
#include "SpectralCalibration.h"

#include <QFile>
#include <QtGlobal>
#include <cmath>
#include <cstring>

namespace {
// These workstation calibration assets are read only on the acquisition computer. Their numerical
// contents are embedded directly in every run manifest, so reconstruction computers need no files.

// QString filePath_Old = "D:\\SweptSourcePreliminaryData\\2026_09_16_Thorlabs_9010_1meter_Oil_Redo\\output\\intpX.bin";
// QString filePath_New = "D:\\SweptSourcePreliminaryData\\2026_09_16_Thorlabs_9010_1meter_Oil_Redo\\output\\intpXp.bin";
const char kMeasuredPhasePath[] =
    "D:\\SweptSourcePreliminaryData\\2026_09_16_Thorlabs_9010_1meter_Oil_Redo\\output\\intpX.bin";
const char kUniformPhasePath[] =
    "D:\\SweptSourcePreliminaryData\\2026_09_16_Thorlabs_9010_1meter_Oil_Redo\\output\\intpXp.bin";
}

QString SpectralCalibration::CalibrationId()
{
    return "swept-source-phase-calibration-2026-06-18-many-peaks";
}

bool SpectralCalibration::LoadInterpolationAxes(int sampleCount,
                                                QVector<float>* measuredPhase,
                                                QVector<float>* uniformPhase,
                                                QString* error)
{
    if (!measuredPhase || !uniformPhase || sampleCount < 2)
    {
        if (error)
            *error = "Interpolation calibration requires two output arrays and at least two samples.";
        return false;
    }

    QVector<float> measured;
    QVector<float> uniform;
    if (!LoadFloatArray(QString::fromLatin1(kMeasuredPhasePath), sampleCount, &measured, error) ||
        !LoadFloatArray(QString::fromLatin1(kUniformPhasePath), sampleCount, &uniform, error))
    {
        return false;
    }

    *measuredPhase = measured;
    *uniformPhase = uniform;
    return true;
}

bool SpectralCalibration::LoadFloatArray(const QString& fileName,
                                         int sampleCount,
                                         QVector<float>* values,
                                         QString* error)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly))
    {
        if (error)
            *error = QString("Could not open spectral interpolation calibration: %1")
                         .arg(file.errorString());
        return false;
    }

    const QByteArray bytes = file.readAll();
    const qint64 expectedBytes = static_cast<qint64>(sampleCount) * sizeof(float);
    if (bytes.size() != expectedBytes)
    {
        if (error)
        {
            *error = QString("Spectral interpolation calibration contains %1 bytes; expected %2 bytes "
                             "for %3 float32 samples.")
                         .arg(bytes.size()).arg(expectedBytes).arg(sampleCount);
        }
        return false;
    }

    values->resize(sampleCount);
    std::memcpy(values->data(), bytes.constData(), static_cast<size_t>(expectedBytes));
    for (int sample = 0; sample < sampleCount; ++sample)
    {
        if (!std::isfinite(static_cast<double>(values->at(sample))))
        {
            if (error)
                *error = QString("Spectral interpolation calibration sample %1 is not finite.").arg(sample);
            values->clear();
            return false;
        }
    }
    return true;
}

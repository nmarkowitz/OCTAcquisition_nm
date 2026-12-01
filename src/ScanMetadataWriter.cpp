/// @file ScanMetadataWriter.cpp
/// Writes a deliberately small, portable description of one OCT acquisition. The manifest keeps
/// only source identity, reconstructed geometry, the exact live spectral calibration, and the
/// settings required to reproduce AIP/MIP en-face projections.
#include "ScanMetadataWriter.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QtGlobal>

namespace
{
/// Converts the application's scan-mode integer to a stable JSON label.
QString ScanModeName(int scanMode)
{
    switch (scanMode)
    {
    case 0:
        return "1D";
    case 1:
        return "2D";
    case 2:
        return "3D";
    case 3:
        return "calibration";
    case 4:
        return "phase_correction";
    default:
        return "unknown";
    }
}

/// Builds one named X/Y/Z object without relying on an undocumented array order.
QJsonObject AxisValues(double x, double y, double z)
{
    QJsonObject values;
    values["x"] = x;
    values["y"] = y;
    values["z"] = z;
    return values;
}

/// Describes exactly how MapProcessor chooses the depth interval and reduces it to AIP/MIP.
QJsonObject EnFaceSettings(const QVariantMap& settings, int processedDepth,
                           const QVariantMap& liveProcessingState)
{
    const bool useSurfaceFinding = settings.value("UseSurfaceFinding").toBool();

    QJsonObject enFace;
    enFace["input_values"] =
        liveProcessingState.value("log_intensity_output").toBool() ? "10_log10_power" : "power";
    enFace["aip_operation"] = "arithmetic_mean";
    enFace["mip_operation"] = "maximum";
    enFace["surface_finding_enabled"] = useSurfaceFinding;

    if (useSurfaceFinding)
    {
        // These constants are the active SurfaceFind2D and MapProcessor parameters.
        enFace["surface_search_start_pixel"] = 10;
        enFace["surface_search_end_pixel"] = 700;
        enFace["surface_refinement_range_pixels"] =
            settings.value("SecondAngle").toBool() ? 100 : 250;
        const bool surface3D = settings.value("SurfaceFinding3D").toBool();
        enFace["surface_finding_method"] = surface3D ? "SurfaceFind3D_tile" : "SurfaceFind2D_bscan";
        enFace["surface_smoothing_window_pixels"] = surface3D ? 10 : 5;
        enFace["surface_median_filter_width_pixels"] = 40;
        enFace["surface_median_filter_axes"] = surface3D ? "x,y" : "x";
        enFace["surface_offset_pixels"] = settings.value("SurfaceFindingOffset").toInt();
        enFace["projection_depth_pixels"] = settings.value("SurfaceFindingDepth").toInt();
        enFace["projection_end"] = "detected_surface - surface_offset_pixels";
        enFace["projection_start"] = "max(0, projection_end - projection_depth_pixels)";
    }
    else
    {
        // MapProcessor excludes the final 50 axial samples and projects the preceding 300.
        enFace["projection_start_pixel"] = processedDepth - 350;
        enFace["projection_end_pixel"] = processedDepth - 50;
    }

    // The orientation method and its depth drift apply to both the surface and fixed windows.
    enFace["orientation_method"] =
        settings.value("OrientationMethod", 0).toInt() == 1 ? "circular_mean" : "histogram_5deg";
    enFace["orientation_kappa_deg_per_px"] = settings.value("OrientationKappa", 0.0).toDouble();
    enFace["orientation_depth_index"] = "processed_depth + 1 - row";

    // The birefringence map is fitted over the same window as retardance.
    if (settings.value("SaveBirefringence", false).toBool())
    {
        enFace["birefringence"] =
            "least-squares slope of (90 - retardance)/360 * wavelength vs depth over the window";
        enFace["birefringence_wavelength_um"] =
            settings.value("BirefringenceWavelengthUm", 1.31).toDouble();
    }

    // Multilayer maps use a separately measured focus surface and are emitted only when selected.
    if (settings.value("SaveMultiLayerMaps").toBool() && !settings.value("OutputFocus").toBool())
    {
        QJsonObject layers;
        layers["count"] = settings.value("FocusLayerCount").toInt();
        layers["depth_pixels"] = settings.value("FocusLayerDepth").toInt();
        layers["offset_pixels"] = settings.value("FocusLayerOffset").toInt();
        layers["projection_depth_pixels"] = settings.value("FocusDepth").toInt();
        enFace["focus_relative_layers"] = layers;
    }

    return enFace;
}

/// Confirms that a nested QVariant list contains one finite [real, imaginary] pair per coefficient.
bool ValidateDispersionCoefficients(const QVariantList& coefficients, int expectedCount,
                                    QString* error)
{
    if (coefficients.size() != expectedCount)
    {
        if (error)
        {
            *error =
                QString("The active processor supplied %1 dispersion coefficients; expected %2.")
                    .arg(coefficients.size())
                    .arg(expectedCount);
        }
        return false;
    }

    for (int index = 0; index < coefficients.size(); ++index)
    {
        const QVariantList pair = coefficients[index].toList();
        if (pair.size() != 2 || !qIsFinite(pair[0].toDouble()) || !qIsFinite(pair[1].toDouble()))
        {
            if (error)
                *error =
                    QString("Dispersion coefficient %1 is not a finite [real, imaginary] pair.")
                        .arg(index);
            return false;
        }
    }
    return true;
}

} // namespace

bool ScanMetadataWriter::Write(const QString& manifestFileName, int scanMode,
                               const QVariantMap& liveProcessingState,
                               const QVariantList& recordingUnits, QString* error)
{
    if (recordingUnits.isEmpty())
    {
        if (error)
            *error = "A recording manifest requires at least one recording unit.";
        return false;
    }

    // A compact session manifest has one geometry, so use the first unit and reject incompatible
    // spectral layouts appended by an automatic rearm.
    const QVariantMap firstUnit = recordingUnits.first().toMap();
    const QVariantMap settings = firstUnit.value("effective_settings").toMap();
    const int spectralSampleCount = settings.value("SizeZ").toInt();
    const bool dualSource = settings.value("DualSource").toBool();
    for (int unitIndex = 1; unitIndex < recordingUnits.size(); ++unitIndex)
    {
        const QVariantMap unitSettings =
            recordingUnits[unitIndex].toMap().value("effective_settings").toMap();
        if (unitSettings.value("DataSourceName") != settings.value("DataSourceName") ||
            unitSettings.value("SizeZ") != settings.value("SizeZ") ||
            unitSettings.value("DualSource") != settings.value("DualSource"))
        {
            if (error)
                *error = "One compact manifest cannot describe recording units with different "
                         "sources or spectral layouts.";
            return false;
        }
    }

    const QVariantList nonuniformPhase =
        liveProcessingState.value("measured_nonuniform_wavenumber_phase_coordinate").toList();
    const QVariantList uniformPhase =
        liveProcessingState.value("uniform_wavenumber_phase_coordinate").toList();
    if (spectralSampleCount < 2 || nonuniformPhase.size() != spectralSampleCount ||
        uniformPhase.size() != spectralSampleCount)
    {
        if (error)
            *error =
                "The active processor did not supply complete uniform and nonuniform phase axes.";
        return false;
    }

    const QVariantList dispersionCoefficients =
        liveProcessingState.value("dispersion_coefficients").toList();
    const int expectedCoefficientCount = spectralSampleCount * (dualSource ? 2 : 1);
    /*
    if (!ValidateDispersionCoefficients(dispersionCoefficients, expectedCoefficientCount, error))
    {
        return false;
    }
    */

    // The processed volume retains half of the FFT depth. X/Y dimensions are the requested scan
    // grid; non-3D modes contain no en-face Y grid, so Y is represented by one plane.
    const int processedDepth = spectralSampleCount / 2;
    const int sizeX = settings.value("SizeX").toInt();
    const int sizeY = scanMode == 2 ? settings.value("SizeY").toInt() : 1;
    const double pixelSizeXUm = settings.value("PixelSizeX").toDouble();
    const double pixelSizeYUm = settings.value("PixelSizeY").toDouble();
    const double pixelSizeZUm = settings.value("PixelSizeZ").toDouble();

    QJsonObject root;
    root["schema_version"] = 3;
    root["source_used"] = settings.value("DataSourceName").toString();
    root["scan_mode"] = ScanModeName(scanMode);
    root["dispersion_coefficients"] = QJsonArray::fromVariantList(dispersionCoefficients);
    root["nonuniform_phase"] = QJsonArray::fromVariantList(nonuniformPhase);
    root["uniform_phase"] = QJsonArray::fromVariantList(uniformPhase);
    root["aline_jitter_correction"] =
        liveProcessingState.value("aline_jitter_correction_enabled").toBool();

    // Report the reconstructed-volume geometry used by AIP/MIP. Calculating FOV from the stored
    // sizes and spacings keeps all three geometry fields internally consistent.
    root["fov_mm"] = AxisValues(sizeX * pixelSizeXUm / 1000.0, sizeY * pixelSizeYUm / 1000.0,
                                processedDepth * pixelSizeZUm / 1000.0);
    root["size_pixels"] = AxisValues(sizeX, sizeY, processedDepth);
    QJsonObject lateralPixelSize;
    lateralPixelSize["x"] = pixelSizeXUm;
    lateralPixelSize["y"] = pixelSizeYUm;
    root["pixel_size_micrometers"] = lateralPixelSize;
    root["z_pixel_size"] = pixelSizeZUm;
    root["en_face"] = EnFaceSettings(settings, processedDepth, liveProcessingState);

    // QSaveFile writes to a temporary sibling and atomically replaces the manifest on commit.
    QSaveFile file(manifestFileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        if (error)
            *error = QString("Could not create scan manifest: %1").arg(file.errorString());
        return false;
    }

    const QByteArray json = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(json) != json.size() || !file.commit())
    {
        if (error)
            *error = QString("Could not commit scan manifest: %1").arg(file.errorString());
        return false;
    }
    return true;
}

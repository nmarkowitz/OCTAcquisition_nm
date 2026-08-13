/// @file ScanMetadataWriter.cpp
/// Builds a versioned, portable description of one OCT recording. Calibration arrays are expanded
/// as JSON numbers so analysis on another computer needs only the scan data and this manifest.
#include "ScanMetadataWriter.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegExp>
#include <QSaveFile>
#include <QSysInfo>
#include <QTextStream>
#include <QtGlobal>
#include <cstring>

namespace {
QJsonArray FloatArrayToJson(const QVector<float>& values)
{
    QJsonArray array;
    for (int index = 0; index < values.size(); ++index)
        array.append(static_cast<double>(values[index]));
    return array;
}

QString ScanModeName(int scanMode)
{
    switch (scanMode)
    {
    case 0: return "1D";
    case 1: return "2D";
    case 2: return "3D";
    case 3: return "calibration";
    case 4: return "phase_correction";
    default: return "unknown";
    }
}

QJsonArray LoadDispersionCompensation(const QVariantMap& objective,
                                      const QString& configPath,
                                      int sampleCount,
                                      bool dualSource,
                                      QString* sourceStatus)
{
    const int coefficientCount = sampleCount * (dualSource ? 2 : 1);
    QVector<double> scalarValues;
    const QString relativeName = objective.value("dispersion_compensation").toString();
    QFile file(configPath + relativeName);

    if (!relativeName.isEmpty() && file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        const QStringList tokens = QString::fromUtf8(file.readAll())
                                       .split(QRegExp("\\s+"), QString::SkipEmptyParts);
        const int scalarCount = qMin(tokens.size(), coefficientCount * 2);
        scalarValues.reserve(scalarCount);
        for (int index = 0; index < scalarCount; ++index)
            scalarValues.append(tokens[index].toDouble());
        *sourceStatus = "loaded_selected_objective_coefficients";
    }
    else
    {
        *sourceStatus = relativeName.isEmpty()
                            ? "identity_selected_by_objective"
                            : "identity_used_because_selected_file_was_unavailable";
    }

    QJsonArray coefficients;
    for (int sample = 0; sample < coefficientCount; ++sample)
    {
        const int realIndex = sample * 2;
        const double real = realIndex < scalarValues.size() ? scalarValues[realIndex] : 1.0;
        const double imaginary = realIndex + 1 < scalarValues.size() ? scalarValues[realIndex + 1] : 1.0;
        QJsonArray pair;
        pair.append(real);
        pair.append(imaginary);
        coefficients.append(pair);
    }
    return coefficients;
}

QJsonArray ProcessingSteps()
{
    QJsonArray steps;
    steps.append("Interpret each recorded spectral A-line as SizeZ samples in acquisition order.");
    steps.append("For multi-A-line frames, calculate the mean spectrum across the frame and subtract it from every A-line; 1D processing uses the separately acquired reference spectrum.");
    steps.append("Linearly interpolate each spectrum from measured_nonuniform_wavenumber_phase_coordinate to uniform_wavenumber_phase_coordinate using adjacent bracketing samples.");
    steps.append("Multiply every interpolated real spectral sample by its stored [real, imaginary] complex dispersion coefficient.");
    steps.append("If SpectralShaping is enabled, apply the selected Gaussian or Hanning reference-derived spectral correction.");
    steps.append("Execute the length-SizeZ complex FFT in the FFTW backward direction and retain one half of the axial result.");
    steps.append("Calculate intensity as real^2 + imaginary^2 and, for normal processed output, store 10*log10(intensity).");
    steps.append("Reverse the retained axial sample order and transpose each frame into the NIfTI layout described by the effective settings.");
    return steps;
}

QJsonObject EnFaceRecipe(const QVariantMap& effectiveSettings)
{
    QJsonObject recipe;
    recipe["surface_finding_enabled"] = effectiveSettings.value("UseSurfaceFinding").toBool();
    QJsonArray surfaceSteps;
    surfaceSteps.append("Smooth each processed B-scan with a 5 by 5 moving-mean filter.");
    surfaceSteps.append("Calculate the axial edge response as the preceding-depth value minus the current-depth value.");
    surfaceSteps.append("Find each lateral column's strongest positive edge in the configured coarse search interval.");
    surfaceSteps.append("Use the median coarse depth across the B-scan to define a second, angle-dependent refined search interval.");
    surfaceSteps.append("Find the strongest refined edge in each column, then apply a 40-column moving median to the resulting depth indices.");
    recipe["surface_algorithm"] = "SurfaceFind2D coarse-to-refined axial edge search";
    recipe["surface_algorithm_steps"] = surfaceSteps;
    recipe["surface_search_start_index"] = 10;
    recipe["surface_search_end_index"] = 700;
    recipe["surface_refine_range_first_angle"] = 250;
    recipe["surface_refine_range_second_angle"] = 100;
    recipe["projection_end_index"] = "surface_index - SurfaceFindingOffset when surface finding is enabled; otherwise retained_depth - 50";
    recipe["projection_start_index"] = "max(0, projection_end_index - SurfaceFindingDepth) when surface finding is enabled; otherwise retained_depth - 350";
    recipe["aip_operation"] = "arithmetic mean of processed log-intensity samples for start <= depth < end";
    recipe["mip_operation"] = "maximum processed log-intensity sample for start <= depth < end";
    recipe["en_face_axes"] = "fast-axis sample X by recorded B-scan/frame Y";
    return recipe;
}

bool LoadFocusDepthMap(const QVariantMap& settings,
                       bool secondAngle,
                       QJsonObject* result,
                       QString* error)
{
    const int aScanRepeats = qMax(1, settings.value("AScanAveraging").toInt());
    const int bScanRepeats = qMax(1, settings.value("BScanAveraging").toInt());
    const int storedWidth = aScanRepeats > 1
                                ? aScanRepeats : settings.value("SizeX").toInt();
    int storedFrameDimension = settings.value("SizeY").toInt() * bScanRepeats;
    if (bScanRepeats > 1)
        storedFrameDimension = bScanRepeats;
    if (aScanRepeats > 1)
        storedFrameDimension = settings.value("SizeX").toInt();
    const int valueCount = storedWidth * storedFrameDimension;

    QFile file(secondAngle ? "e://focus2nd.nii" : "e://focus.nii");
    if (!file.open(QIODevice::ReadOnly))
    {
        if (error)
            *error = "Focus-relative cropping requires its previously measured focus-depth map, "
                     "but that external input could not be opened.";
        return false;
    }

    // Match DataRecorder's NIfTI-1 byte offset: 348 header bytes plus four extension bytes.
    const qint64 dataOffset = 352;
    const qint64 requiredBytes = static_cast<qint64>(valueCount) * sizeof(float);
    if (!file.seek(dataOffset) || file.bytesAvailable() < requiredBytes)
    {
        if (error)
            *error = "The focus-depth input does not contain enough float32 values for this run.";
        return false;
    }

    const QByteArray bytes = file.read(requiredBytes);
    QVector<float> values(valueCount);
    std::memcpy(values.data(), bytes.constData(), static_cast<size_t>(requiredBytes));
    (*result)["lateral_sample_count"] = storedWidth;
    (*result)["frame_count"] = storedFrameDimension;
    (*result)["value_order"] = "frame-major, then lateral sample";
    (*result)["focus_depth_index_by_frame_and_lateral_sample"] = FloatArrayToJson(values);
    return true;
}

bool EmbedFileBytes(const QString& path,
                    const QString& domainRole,
                    QJsonObject* result,
                    QString* error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        if (error)
            *error = QString("Could not embed required external input for %1: %2")
                         .arg(domainRole, file.errorString());
        return false;
    }

    QJsonObject embedded;
    embedded["content_encoding"] = "base64";
    embedded["content_bytes_base64"] =
        QString::fromLatin1(file.readAll().toBase64());
    (*result)[domainRole] = embedded;
    return true;
}

bool EmbedSourceSpecificInputs(const QVariantMap& settings,
                               QJsonObject* result,
                               QString* error)
{
    const QString source = settings.value("DataSourceName").toString().toLower();
    if (source == "dual camera monkey")
    {
        return EmbedFileBytes(
            "E:\\src\\OCTAcquisition\\src\\resource\\config\\W_Cobra-S_8Tap_10-bit_FreeRun_and_GenerateLT_MX4.ccf",
            "camera_link_frame_grabber_configuration", result, error);
    }
    if (source == "simulator")
    {
        return EmbedFileBytes("E:/data/081115/test_spectral_004.nii",
                              "simulated_spectral_acquisition_input", result, error) &&
               EmbedFileBytes("E:/test_data/test_spectral_002.nii",
                              "simulated_reference_spectrum_input", result, error);
    }
    if (source == "dual camera simulator")
    {
        // These are the four inputs selected by the active `if (1)` branch in
        // DataSourceSimulatorDual. Keep the scientific JSON roles independent of
        // the historical workstation filenames used by that simulator.
        return EmbedFileBytes("E:/Acquisition_code/Acquisition_loop_2camera_triggered/052015/2DichroicQwp850M_0.dat",
                              "simulated_channel_1_spectral_input", result, error) &&
               EmbedFileBytes("E:/Acquisition_code/Acquisition_loop_2camera_triggered/052015/2DichroicQwp850C_0.dat",
                              "simulated_channel_2_spectral_input", result, error) &&
               EmbedFileBytes("E:/Acquisition_code/Acquisition_loop_2camera_triggered/051915/Ref2DichroicQwp22p5M.dat",
                              "simulated_channel_1_reference_input", result, error) &&
               EmbedFileBytes("E:/Acquisition_code/Acquisition_loop_2camera_triggered/051915/Ref2DichroicQwp22p5C.dat",
                              "simulated_channel_2_reference_input", result, error);
    }
    return true;
}
}

bool ScanMetadataWriter::Write(const QString& manifestFileName,
                               int scanMode,
                               const QString& sessionStartedUtc,
                               const QVariantMap& groupedSettings,
                               const QVariantMap& liveProcessingState,
                               const QVariantMap& objective,
                               const QString& configPath,
                               const QVariantList& recordingUnits,
                               QString* error)
{
    if (recordingUnits.isEmpty())
    {
        if (error)
            *error = "A recording session manifest requires at least one recording unit.";
        return false;
    }

    const QVariantMap firstUnit = recordingUnits.first().toMap();
    const QVariantMap effectiveSettings = firstUnit.value("effective_settings").toMap();
    const int sampleCount = effectiveSettings.value("SizeZ").toInt();
    bool referenceRequired = scanMode == 0;
    QVariantMap primaryFocusSettings;
    QVariantMap secondaryFocusSettings;
    for (int unitIndex = 0; unitIndex < recordingUnits.size(); ++unitIndex)
    {
        const QVariantMap unit = recordingUnits[unitIndex].toMap();
        const QVariantMap unitSettings = unit.value("effective_settings").toMap();
        if (unitSettings.value("SizeZ").toInt() != sampleCount ||
            unitSettings.value("DualSource").toBool() !=
                effectiveSettings.value("DualSource").toBool())
        {
            if (error)
                *error = "All recording units in one session must use the same spectral calibration layout.";
            return false;
        }
        referenceRequired = referenceRequired ||
                            unitSettings.value("SpectralShaping").toBool();
        if (unitSettings.value("SaveCroppedVolumeFocus").toBool())
        {
            if (unitSettings.value("SecondAngle").toBool())
                secondaryFocusSettings = unitSettings;
            else
                primaryFocusSettings = unitSettings;
        }
    }
    const QVariantList measuredPhase = liveProcessingState.value(
        "measured_nonuniform_wavenumber_phase_coordinate").toList();
    const QVariantList uniformPhase = liveProcessingState.value(
        "uniform_wavenumber_phase_coordinate").toList();
    if (measuredPhase.size() != sampleCount || uniformPhase.size() != sampleCount)
    {
        if (error)
            *error = "The active processor did not provide complete spectral interpolation coordinates.";
        return false;
    }

    if (referenceRequired && !liveProcessingState.value("reference_ready").toBool())
    {
        if (error)
            *error = "This run requires a captured reference spectrum before recording so its "
                     "processing can be reproduced.";
        return false;
    }
    if (referenceRequired &&
        liveProcessingState.value("sample_count").toInt() != sampleCount)
    {
        if (error)
            *error = "The captured reference spectrum does not match the run's spectral sample count.";
        return false;
    }

    QJsonObject root;
    root["schema_name"] = "oct_recording_session";
    root["schema_version"] = 2;
    root["session_started_utc"] = sessionStartedUtc;
    root["manifest_updated_utc"] =
        QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);

    QJsonObject application;
    application["name"] = QCoreApplication::applicationName();
    application["version"] = QCoreApplication::applicationVersion();
    application["qt_version"] = QString::fromLatin1(qVersion());
    application["host_os"] = QSysInfo::prettyProductName();
    root["application"] = application;

    QJsonObject session;
    session["scan_mode_code"] = scanMode;
    session["scan_mode"] = ScanModeName(scanMode);
    session["recording_unit_count"] = recordingUnits.size();
    session["recording_units"] = QJsonArray::fromVariantList(recordingUnits);
    root["recording_session"] = session;

    root["settings"] = QJsonObject::fromVariantMap(groupedSettings);
    QVariantMap opticalConfiguration = objective;
    // The manifest embeds the selected complex coefficients below, so omit the workstation file
    // selector and retain only the optical configuration's actual descriptive parameters.
    opticalConfiguration.remove("dispersion_compensation");
    root["selected_optical_configuration"] =
        QJsonObject::fromVariantMap(opticalConfiguration);

    QJsonObject reconstruction;
    reconstruction["input_sample_count_per_a_line"] = sampleCount;
    reconstruction["input_sample_byte_order"] = QSysInfo::ByteOrder == QSysInfo::LittleEndian
                                                      ? "little_endian" : "big_endian";
    reconstruction["ordered_processing_steps"] = ProcessingSteps();
    reconstruction["reference_subtraction_strategy"] = scanMode == 0
        ? "subtract embedded_external_inputs.reference_and_spectral_shaping.reference_spectrum from the single A-line"
        : "calculate and subtract each frame's mean spectrum across its A-lines";

    QJsonObject interpolation;
    interpolation["coordinate_source"] =
        liveProcessingState.value("spectral_sampling_coordinate_source").toString();
    interpolation["coordinate_meaning"] = "unwrapped phase difference measured between reflectors at two depths; proportional to sampled wavenumber";
    interpolation["method"] = "piecewise_linear";
    interpolation["measured_nonuniform_wavenumber_phase_coordinate"] =
        QJsonArray::fromVariantList(measuredPhase);
    interpolation["uniform_wavenumber_phase_coordinate"] =
        QJsonArray::fromVariantList(uniformPhase);

    QString dispersionStatus;
    QJsonObject dispersion;
    dispersion["coefficient_order"] = "one [real, imaginary] multiplier per spectral sample; channel 2 follows channel 1 when DualSource is true";
    dispersion["complex_multiplier_by_spectral_sample"] = LoadDispersionCompensation(
        objective, configPath, sampleCount, effectiveSettings.value("DualSource").toBool(),
        &dispersionStatus);
    dispersion["source_status"] = dispersionStatus;
    reconstruction["en_face_projection"] = EnFaceRecipe(effectiveSettings);
    root["reconstruction"] = reconstruction;

    // Collect every file-backed numerical input under names that describe its scientific role.
    // No downstream analysis needs to know or recreate the acquisition workstation's filenames.
    QJsonObject embeddedInputs;
    embeddedInputs["spectral_sampling_phase_coordinates"] = interpolation;
    embeddedInputs["complex_dispersion_multipliers"] = dispersion;
    embeddedInputs["reference_and_spectral_shaping"] =
        QJsonObject::fromVariantMap(liveProcessingState);

    if (!primaryFocusSettings.isEmpty())
    {
        QJsonObject focusMap;
        if (!LoadFocusDepthMap(primaryFocusSettings, false, &focusMap, error))
            return false;
        embeddedInputs["primary_angle_focus_depth_map"] = focusMap;
    }
    if (!secondaryFocusSettings.isEmpty())
    {
        QJsonObject focusMap;
        if (!LoadFocusDepthMap(secondaryFocusSettings, true, &focusMap, error))
            return false;
        embeddedInputs["secondary_angle_focus_depth_map"] = focusMap;
    }
    if (!EmbedSourceSpecificInputs(effectiveSettings, &embeddedInputs, error))
        return false;
    root["embedded_external_inputs"] = embeddedInputs;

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

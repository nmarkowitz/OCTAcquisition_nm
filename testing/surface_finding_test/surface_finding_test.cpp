/// @file surface_finding_test.cpp
/// Offline test harness for the application's surface finding. Each recorded *_processed.nii
/// volume is fed frame by frame into the real `MapProcessor` (src/MapProcessor.cpp), which calls
/// `FindSurfacePerBScan` (src/SurfaceFinder.cpp), or `FindSurfaceWholeTile` with --surface-3d,
/// and writes its maps exactly as during acquisition:
///
///     <name>_processed.nii                  copy of the input volume (skip with --no-copy-processed)
///     <name>_processed_surface_finding.nii  detected surface depth index per X/frame
///     <name>_processed_mip.nii              maximum-intensity projection above the surface
///     <name>_processed_aip.nii              average-intensity projection (always written by the app)
///
/// With --artifact, the intensity volume is instead rebuilt from the tile's *_spectral.nii with the
/// A-line jitter and fixed-pattern background correction (ArtifactReconstruction.cpp), using the
/// calibration in a recording_session_*.json, and that volume is written as <name>_processed.nii.
///
/// With --surface-debug, the surface finder's intermediate images are also written, for the first
/// B-scan of each tile (whole-tile finding: the final surface), as
/// <name>_processed_surface_debug_<step>.nii.

#include <QCoreApplication>
#include <QCommandLineParser>
#include <QDebug>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>

#include <cstdio>
#include <cstring>
#include <vector>

#include "ArtifactReconstruction.h"
#include "MapProcessor.h"
#include "NiftiWriter.h"
#include "nifti1_io.h"

namespace
{

const char* kProcessedSuffix = "_processed.nii";
const char* kSpectralSuffix = "_spectral.nii";

struct Settings
{
    QDir outputDir;
    bool useSurfaceFinding;
    bool surface3D;
    int depth;
    int offset;
    bool secondAngle;
    bool copyProcessed;
    bool artifact;
    bool surfaceDebug; // Write the surface finder's intermediate images (--surface-debug).
    SpectralCalibration calibration; // Used with --artifact.
};

/// Writes one float image as a width x height x 1 NIfTI volume.
void WriteDebugImage(const QString& path, const float* data, int width, int height)
{
    NiftiHeader h;
    NiftiWriter writer;
    writer.InitializeHeader(&h, NIFTI_FTYPE_NIFTI1_1);
    h.datatype = DT_FLOAT;
    h.dim[0] = 3;
    h.dim[1] = width;
    h.dim[2] = height;
    h.dim[3] = 1;
    h.pixdim[0] = 3;
    h.pixdim[1] = 1;
    h.pixdim[2] = 1;
    h.pixdim[3] = 1;
    if (!writer.Open(qPrintable(QDir::toNativeSeparators(path)), h))
        fprintf(stderr, "    cannot write %s\n", qPrintable(path));
    else
        writer.WriteDataBlock(data, qlonglong(width) * height * sizeof(float));
    writer.Close();
}

/// Parses tile selections such as "1 3 5-8" or "1,2,10".
QSet<int> ParseTiles(const QStringList& tokens, bool* ok)
{
    QSet<int> tiles;
    *ok = true;
    foreach (const QString& token, tokens)
    {
        foreach (const QString& part, token.split(',', Qt::SkipEmptyParts))
        {
            const QStringList range = part.trimmed().split('-');
            bool okLow = false;
            bool okHigh = false;
            const int low = range[0].toInt(&okLow);
            const int high = range.size() == 2 ? range[1].toInt(&okHigh) : low;
            if (!okLow || (range.size() == 2 && !okHigh) || range.size() > 2)
            {
                *ok = false;
                return tiles;
            }
            for (int tile = low; tile <= high; ++tile)
                tiles.insert(tile);
        }
    }
    return tiles;
}

/// Runs one processed volume through MapProcessor and returns true when the maps were written.
bool ProcessVolume(const QString& inputPath, const Settings& settings)
{
    const QFileInfo inputInfo(inputPath);
    // With --artifact only the header is needed; the intensities are rebuilt from the spectra.
    nifti_image* image = nifti_image_read(qPrintable(QDir::toNativeSeparators(inputPath)),
                                          settings.artifact ? 0 : 1);
    if (!image)
    {
        fprintf(stderr, "    cannot read %s\n", qPrintable(inputPath));
        return false;
    }
    if (image->datatype != DT_FLOAT || image->nx <= 0 || image->ny <= 0 || image->nz <= 0 ||
        image->nt > 1)
    {
        fprintf(stderr, "    expected a 3D float volume [x, depth, frame]\n");
        nifti_image_free(image);
        return false;
    }

    // Processed volumes are stored as [x, depth, frame]; one frame is depth rows of X samples,
    // the same layout DataRecorder passes to MapProcessor::FillFrame during acquisition.
    const int sizeX = image->nx;
    const int processedDepth = image->ny;
    const int frameCount = image->nz;
    const int frameSize = sizeX * processedDepth;
    const float* volume = static_cast<const float*>(image->data);

    // The application writes derived maps next to the processed file, named from its path.
    const QString outputProcessed = settings.outputDir.absoluteFilePath(inputInfo.fileName());

    std::vector<float> rebuilt;
    if (settings.artifact)
    {
        QString spectralPath = inputInfo.absoluteFilePath();
        spectralPath.chop(int(strlen(kProcessedSuffix)));
        spectralPath += kSpectralSuffix;
        nifti_image* spectral = nifti_image_read(qPrintable(QDir::toNativeSeparators(spectralPath)), 1);
        if (!spectral)
        {
            fprintf(stderr, "    cannot read %s\n", qPrintable(spectralPath));
            nifti_image_free(image);
            return false;
        }
        // The header says unsigned 16-bit, but the samples are signed. Each B-scan holds sizeX co
        // A-lines followed by sizeX cross A-lines.
        QString error;
        bool ok = spectral->nbyper == 2 && spectral->ny == 2 * sizeX && spectral->nz == frameCount;
        if (!ok)
            error = QString("spectral volume is %1 x %2 x %3 with %4 bytes/sample; expected samples x %5 x %6")
                        .arg(spectral->nx).arg(spectral->ny).arg(spectral->nz).arg(spectral->nbyper)
                        .arg(2 * sizeX).arg(frameCount);
        else
            ok = ReconstructArtifactCorrected(static_cast<const short*>(spectral->data), spectral->nx,
                                              sizeX, frameCount, processedDepth, settings.calibration,
                                              &rebuilt, &error);
        nifti_image_free(spectral);
        if (!ok)
        {
            fprintf(stderr, "    %s\n", qPrintable(error));
            nifti_image_free(image);
            return false;
        }
        volume = rebuilt.data();

        if (settings.copyProcessed)
        {
            // Write the rebuilt volume under the processed header; nifti does not own the buffer.
            image->data = rebuilt.data();
            QFile::remove(outputProcessed);
            if (nifti_set_filenames(image, qPrintable(QDir::toNativeSeparators(outputProcessed)), 0, 0) == 0)
                nifti_image_write(image);
            else
                fprintf(stderr, "    cannot write %s\n", qPrintable(outputProcessed));
            image->data = NULL;
        }
    }
    else if (settings.copyProcessed &&
             QFileInfo(outputProcessed).absoluteFilePath() != inputInfo.absoluteFilePath())
    {
        QFile::remove(outputProcessed);
        if (!QFile::copy(inputPath, outputProcessed))
            fprintf(stderr, "    cannot copy processed volume to %s\n", qPrintable(outputProcessed));
    }

    QStringList savedFiles;
    {
        // Configure the processor the same way DataRecorder::FillBuffer does for single-source,
        // non-complex intensity data.
        MapProcessor processor;
        processor.m_scanId = 0;
        processor.m_bOutputCombinedOnly = false;
        processor.m_bUseSurfaceFinding = settings.useSurfaceFinding;
        processor.m_bSurfaceFinding3D = settings.surface3D;
        processor.m_nSurfaceFindingDepth = settings.depth;
        processor.m_nSurfaceFindingOffset = settings.offset;
        processor.m_bSaveSurfaceFinding = true;
        processor.m_bSaveCropped3DVolume = false;
        processor.m_bOutputComplex = false;
        processor.m_bDualSource = false;
        // MapProcessor expects the raw spectral sample count; processed depth is half of it.
        processor.Allocate(sizeX, frameCount, processedDepth * 2, frameSize);

        QObject::connect(&processor, &MapProcessor::Error,
                         [](const QString& msg) { fprintf(stderr, "    error: %s\n", qPrintable(msg)); });
        QObject::connect(&processor, &MapProcessor::MapsSaved,
                         [&savedFiles](const QStringList& files, qlonglong) { savedFiles = files; });

        processor.m_strFilename = QDir::toNativeSeparators(outputProcessed);
        processor.m_niftiHeader = nifti_convert_nim2nhdr(image);
        // An empty settings map disables multilayer and focus/fixed cropped outputs.
        processor.SetFocusSettings(QVariantMap(), NULL);
        processor.setProperty("SecondAngle", settings.secondAngle);

        // Keep only the first B-scan's intermediate images: the per-B-scan finder reports its five
        // steps once per frame, so the first "output" step closes the set.
        bool debugDone = false;
        if (settings.surfaceDebug)
        {
            QString debugBase = outputProcessed;
            debugBase.chop(4); // ".nii"
            processor.m_surfaceDebugSink = [debugBase, &debugDone](const char* step,
                                                                    const float* image, int width,
                                                                    int height) {
                if (debugDone)
                    return;
                const QString path = QString("%1_surface_debug_%2.nii").arg(debugBase, step);
                WriteDebugImage(path, image, width, height);
                printf("    wrote %s\n", qPrintable(QDir::toNativeSeparators(path)));
                if (strcmp(step, "output") == 0)
                    debugDone = true;
            };
        }

        // FillFrame queues ProcessFrame; deliver each frame before copying the next to bound
        // memory and keep the frame order of a live acquisition. The last frame writes the maps.
        for (int frame = 0; frame < frameCount; ++frame)
        {
            processor.FillFrame(frame, volume + static_cast<qlonglong>(frame) * frameSize);
            QCoreApplication::processEvents();
        }
        QCoreApplication::processEvents();
    }

    nifti_image_free(image);

    if (savedFiles.isEmpty())
    {
        fprintf(stderr, "    no maps were written\n");
        return false;
    }
    if (settings.copyProcessed)
        printf("    wrote %s\n", qPrintable(QDir::toNativeSeparators(outputProcessed)));
    foreach (const QString& file, savedFiles)
        printf("    wrote %s\n", qPrintable(file));
    return true;
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName("surface_finding_test");

    // Keep the app's qDebug chatter (one line per frame) out of the console unless requested.
    const bool verbose = app.arguments().contains("--verbose");
    if (!verbose)
        qInstallMessageHandler([](QtMsgType type, const QMessageLogContext&, const QString& msg) {
            if (type != QtDebugMsg && type != QtInfoMsg)
                fprintf(stderr, "%s\n", qPrintable(msg));
        });

    QCommandLineParser parser;
    parser.setApplicationDescription(
        "Runs MapProcessor and the surface finder from src/ on recorded *_processed.nii volumes.");
    parser.addHelpOption();
    parser.addPositionalArgument("files", "Explicit *_processed.nii files (overrides --input-dir).",
                                 "[files...]");
    QCommandLineOption inputDirOption("input-dir", "Directory containing *_processed.nii files.",
                                      "dir", "F:/Data_10_01_2026/2026_10_01_Test_w_Bill_normal");
    QCommandLineOption outputDirOption("output-dir",
                                       "Output directory (default: testing/output/<input dir name>).",
                                       "dir");
    QCommandLineOption tilesOption("tiles", "Tile numbers, e.g. 1,3,5-8 (repeatable; default all).",
                                   "tiles");
    QCommandLineOption depthOption("depth", "SurfaceFindingDepth: projection depth in samples.",
                                   "n", "70");
    QCommandLineOption offsetOption("offset", "SurfaceFindingOffset: samples above the surface.",
                                    "n", "15");
    QCommandLineOption secondAngleOption("second-angle",
                                         "Process as the second acquisition angle (refine range 100).");
    QCommandLineOption surface3DOption("surface-3d",
                                       "Use whole-tile surface finding (FindSurfaceWholeTile).");
    QCommandLineOption surfaceDebugOption("surface-debug",
                                          "Also write the surface finder's intermediate images for "
                                          "the first B-scan of each tile.");
    QCommandLineOption noSurfaceOption("no-surface-finding",
                                       "Disable surface finding (fixed projection window).");
    QCommandLineOption noCopyOption("no-copy-processed",
                                    "Do not copy the input processed.nii to the output directory.");
    QCommandLineOption artifactOption("artifact",
                                      "Rebuild intensities from *_spectral.nii with the A-line jitter and "
                                      "fixed-pattern background correction before surface finding.");
    QCommandLineOption calibrationOption("calibration",
                                         "recording_session_*.json with the k-space and dispersion "
                                         "calibration for --artifact (default: first one in the input directory).",
                                         "json");
    QCommandLineOption verboseOption("verbose", "Show the application's qDebug output.");
    parser.addOptions({inputDirOption, outputDirOption, tilesOption, depthOption, offsetOption,
                       secondAngleOption, surface3DOption, noSurfaceOption, noCopyOption,
                       artifactOption, calibrationOption, verboseOption, surfaceDebugOption});
    parser.process(app);

    Settings settings;
    bool okDepth = false;
    bool okOffset = false;
    settings.depth = parser.value(depthOption).toInt(&okDepth);
    settings.offset = parser.value(offsetOption).toInt(&okOffset);
    if (!okDepth || !okOffset || settings.depth <= 0)
    {
        fprintf(stderr, "Invalid --depth or --offset.\n");
        return 1;
    }
    settings.useSurfaceFinding = !parser.isSet(noSurfaceOption);
    settings.secondAngle = parser.isSet(secondAngleOption);
    settings.surface3D = parser.isSet(surface3DOption);
    settings.copyProcessed = !parser.isSet(noCopyOption);
    settings.artifact = parser.isSet(artifactOption);
    settings.surfaceDebug = parser.isSet(surfaceDebugOption);

    // Collect the selected inputs.
    QStringList inputs;
    const QDir inputDir(parser.value(inputDirOption));
    if (!parser.positionalArguments().isEmpty())
    {
        inputs = parser.positionalArguments();
    }
    else
    {
        bool okTiles = true;
        const QSet<int> tiles = ParseTiles(parser.values(tilesOption), &okTiles);
        if (!okTiles)
        {
            fprintf(stderr, "Invalid --tiles value.\n");
            return 1;
        }
        const QRegularExpression tilePattern("_tile-(\\d+)_");
        const QStringList names = inputDir.entryList(QStringList() << QString("*") + kProcessedSuffix,
                                                     QDir::Files, QDir::Name);
        foreach (const QString& name, names)
        {
            const QRegularExpressionMatch match = tilePattern.match(name);
            if (tiles.isEmpty() || (match.hasMatch() && tiles.contains(match.captured(1).toInt())))
                inputs << inputDir.absoluteFilePath(name);
        }
    }
    if (inputs.isEmpty())
    {
        fprintf(stderr, "No *_processed.nii files selected.\n");
        return 1;
    }

    if (settings.artifact)
    {
        QString calibrationPath = parser.value(calibrationOption);
        if (calibrationPath.isEmpty())
        {
            const QDir calibrationDir = QFileInfo(inputs.first()).dir();
            const QStringList sessions = calibrationDir.entryList(
                QStringList() << "recording_session_*.json", QDir::Files, QDir::Name);
            if (sessions.isEmpty())
            {
                fprintf(stderr, "--artifact needs --calibration: no recording_session_*.json in %s\n",
                        qPrintable(QDir::toNativeSeparators(calibrationDir.absolutePath())));
                return 1;
            }
            calibrationPath = calibrationDir.absoluteFilePath(sessions.first());
        }
        QString error;
        if (!ReadSpectralCalibration(calibrationPath, &settings.calibration, &error))
        {
            fprintf(stderr, "%s\n", qPrintable(error));
            return 1;
        }
        printf("Calibration: %s\n", qPrintable(QDir::toNativeSeparators(calibrationPath)));
    }

    // Default output: testing/output/<dataset> next to this harness's source directory.
    QString outputPath = parser.value(outputDirOption);
    if (outputPath.isEmpty())
    {
        const QString base = QDir(QStringLiteral(TESTING_DIR)).absoluteFilePath("output");
        const QString dataset = parser.positionalArguments().isEmpty()
            ? inputDir.dirName() : QFileInfo(inputs.first()).dir().dirName();
        outputPath = QDir(base).absoluteFilePath(dataset + (settings.artifact ? "_artifact" : ""));
    }
    settings.outputDir = QDir(outputPath);
    if (!settings.outputDir.mkpath("."))
    {
        fprintf(stderr, "Cannot create output directory %s\n", qPrintable(outputPath));
        return 1;
    }

    printf("Writing to %s\n", qPrintable(QDir::toNativeSeparators(settings.outputDir.absolutePath())));
    printf("Settings: depth=%d offset=%d second_angle=%s surface_finding=%s artifact=%s\n",
           settings.depth, settings.offset, settings.secondAngle ? "yes" : "no",
           settings.useSurfaceFinding ? (settings.surface3D ? "3d" : "2d") : "off",
           settings.artifact ? "yes" : "no");

    int failures = 0;
    for (int index = 0; index < inputs.size(); ++index)
    {
        printf("[%d/%d] %s\n", index + 1, inputs.size(), qPrintable(QFileInfo(inputs[index]).fileName()));
        fflush(stdout);
        QElapsedTimer timer;
        timer.start();
        if (!ProcessVolume(inputs[index], settings))
            ++failures;
        printf("    done in %.1f s\n", timer.elapsed() / 1000.0);
        fflush(stdout);
    }

    if (failures)
        fprintf(stderr, "%d of %d volumes failed.\n", failures, inputs.size());
    return failures ? 1 : 0;
}

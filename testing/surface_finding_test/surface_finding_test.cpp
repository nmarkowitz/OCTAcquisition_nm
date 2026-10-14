/// @file surface_finding_test.cpp
/// Offline test harness for the application's surface finding. Each recorded *_processed.nii
/// volume is fed frame by frame into the real `MapProcessor` (src/MapProcessor.cpp), which calls
/// `SurfaceFind2D` (src/SurfaceFind2.cpp), or `SurfaceFind3D` (src/SurfaceFind3.cpp) with
/// --surface-3d, and writes its maps exactly as during acquisition:
///
///     <name>_processed.nii                  copy of the input volume (skip with --no-copy-processed)
///     <name>_processed_surface_finding.nii  detected surface depth index per X/frame
///     <name>_processed_mip.nii              maximum-intensity projection above the surface
///     <name>_processed_aip.nii              average-intensity projection (always written by the app)
///
/// Note that SurfaceFind2D also writes its intermediate maps for the first frame it processes to
/// e:\temp\surface_find_*.nii, as it does in the application.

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

#include "MapProcessor.h"
#include "nifti1_io.h"

namespace
{

const char* kProcessedSuffix = "_processed.nii";

struct Settings
{
    QDir outputDir;
    bool useSurfaceFinding;
    bool surface3D;
    int depth;
    int offset;
    bool secondAngle;
    bool copyProcessed;
};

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
    nifti_image* image = nifti_image_read(qPrintable(QDir::toNativeSeparators(inputPath)), 1);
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
    if (settings.copyProcessed &&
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
        "Runs MapProcessor/SurfaceFind2D from src/ on recorded *_processed.nii volumes.");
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
                                       "Use whole-tile surface finding (SurfaceFind3D).");
    QCommandLineOption noSurfaceOption("no-surface-finding",
                                       "Disable surface finding (fixed projection window).");
    QCommandLineOption noCopyOption("no-copy-processed",
                                    "Do not copy the input processed.nii to the output directory.");
    QCommandLineOption verboseOption("verbose", "Show the application's qDebug output.");
    parser.addOptions({inputDirOption, outputDirOption, tilesOption, depthOption, offsetOption,
                       secondAngleOption, surface3DOption, noSurfaceOption, noCopyOption, verboseOption});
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

    // Default output: testing/output/<dataset> next to this harness's source directory.
    QString outputPath = parser.value(outputDirOption);
    if (outputPath.isEmpty())
    {
        const QString base = QDir(QStringLiteral(TESTING_DIR)).absoluteFilePath("output");
        const QString dataset = parser.positionalArguments().isEmpty()
            ? inputDir.dirName() : QFileInfo(inputs.first()).dir().dirName();
        outputPath = QDir(base).absoluteFilePath(dataset);
    }
    settings.outputDir = QDir(outputPath);
    if (!settings.outputDir.mkpath("."))
    {
        fprintf(stderr, "Cannot create output directory %s\n", qPrintable(outputPath));
        return 1;
    }

    printf("Writing to %s\n", qPrintable(QDir::toNativeSeparators(settings.outputDir.absolutePath())));
    printf("Settings: depth=%d offset=%d second_angle=%s surface_finding=%s\n", settings.depth,
           settings.offset, settings.secondAngle ? "yes" : "no",
           settings.useSurfaceFinding ? (settings.surface3D ? "3d" : "2d") : "off");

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

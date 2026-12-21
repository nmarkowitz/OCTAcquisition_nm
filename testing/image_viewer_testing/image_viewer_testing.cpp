/// @file image_viewer_testing.cpp
/// Offline test harness for the live image viewer used during 3D acquisition. A recorded
/// *_spectral.nii volume is replayed frame by frame through the application's own code:
///
///     spectral frame (qint16)
///         -> DataProcessor (src/DataProcessor.cpp)        reference subtraction, k-resampling,
///                                                         dispersion compensation, FFT, log
///         -> RenderView::OnDataReady (src/RenderView.cpp) live B-scan view in Global::Mode3D
///         -> MapProcessor (src/MapProcessor.cpp)          optional surface-finding overlay, as
///                                                         shown while recording
///
/// Every rendered view is captured from the VTK render window and written to a Motion-JPEG AVI.
/// By default frames are replayed on the acquisition clock (Speed / (SizeX + ALineExtra) B-scans
/// per second) and sampled at the video rate like a monitor refresh, so the video runs at the same
/// speed and skips the same kind of frames as the live view; --every-frame shows every B-scan.
/// When the matching *_processed.nii recorded by the system is present, each reconstructed frame
/// is also compared with it, which shows whether the replay used the same processing parameters.
///
/// Processing parameters come from the recording_session_*.json written next to the data
/// (interpolation phase axes and dispersion coefficients), or from the workstation calibration
/// files exactly as the live application loads them when no session JSON is available.
/// Display settings (pixel aspect ratio, fixed-crop guide lines, spectral shaping, surface finding)
/// default to the application's saved settings, which are only read, never written.

#include <QApplication>
#include <QCommandLineParser>
#include <QDebug>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QTemporaryFile>
#include <QTextStream>

#include <cmath>
#include <cstdio>

#include <vtkImageData.h>
#include <vtkRenderWindow.h>
#include <vtkSmartPointer.h>
#include <vtkWindowToImageFilter.h>

#include "DataProcessor.h"
#include "DataStructures.h"
#include "Global.h"
#include "MapProcessor.h"
#include "MjpegAviWriter.h"
#include "RenderView.h"
#include "nifti1_io.h"

namespace
{

/// Values recorded by ScanMetadataWriter in recording_session_*.json.
struct SessionMetadata
{
    QString path;
    int sizeX = 0;
    QVector<float> measuredPhase;
    QVector<float> uniformPhase;
    QVector<float> dispersion;  // interleaved real, imaginary
};

/// DataProcessor whose spectral interpolation axes can be replaced with the ones recorded in the
/// session JSON. Everything else is the application's processing code unchanged.
class SessionDataProcessor : public DataProcessor
{
public:
    QVector<float> m_measuredPhase;
    QVector<float> m_uniformPhase;

protected:
    void Resample_Lambda(int N, float dispCoeff, float** lambdaOld, float** lambdaNew) override
    {
        if (m_measuredPhase.size() != N || m_uniformPhase.size() != N)
        {
            DataProcessor::Resample_Lambda(N, dispCoeff, lambdaOld, lambdaNew);
            return;
        }
        // Same layout as Resample_Lambda_SweptSource: both channels share one calibration curve.
        for (int sample = 0; sample < N; ++sample)
        {
            (*lambdaOld)[sample] = m_measuredPhase[sample];
            (*lambdaNew)[sample] = m_uniformPhase[sample];
            if (IsDualSource())
            {
                (*lambdaOld)[sample + N] = m_measuredPhase[sample];
                (*lambdaNew)[sample + N] = m_uniformPhase[sample];
            }
        }
    }
};

/// Returns the newest recording_session_*.json in the directory, or an empty string.
QString FindSessionMetadata(const QDir& dir)
{
    const QFileInfoList files = dir.entryInfoList(QStringList() << "recording_session_*.json",
                                                  QDir::Files, QDir::Name);
    return files.isEmpty() ? QString() : files.last().absoluteFilePath();
}

QVector<float> ToFloatVector(const QJsonArray& array)
{
    QVector<float> values;
    values.reserve(array.size());
    foreach (const QJsonValue& value, array)
        values << float(value.toDouble());
    return values;
}

bool LoadSessionMetadata(const QString& path, SessionMetadata* metadata, QString* error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        *error = file.errorString();
        return false;
    }
    QJsonParseError parseError;
    const QJsonObject root = QJsonDocument::fromJson(file.readAll(), &parseError).object();
    if (parseError.error != QJsonParseError::NoError)
    {
        *error = parseError.errorString();
        return false;
    }
    metadata->path = path;
    metadata->sizeX = root["size_pixels"].toObject()["x"].toInt();
    metadata->measuredPhase = ToFloatVector(root["nonuniform_phase"].toArray());
    metadata->uniformPhase = ToFloatVector(root["uniform_phase"].toArray());
    foreach (const QJsonValue& pair, root["dispersion_coefficients"].toArray())
    {
        const QJsonArray coefficient = pair.toArray();
        metadata->dispersion << float(coefficient.at(0).toDouble())
                             << float(coefficient.at(1).toDouble());
    }
    return true;
}

/// Writes dispersion coefficients in the whitespace-separated text format read by
/// DataProcessor::ReadDispComp, so the processor loads them through its normal path.
bool WriteDispersionFile(const QVector<float>& values, QTemporaryFile* file)
{
    if (!file->open())
        return false;
    QTextStream out(file);
    out.setRealNumberPrecision(9);
    for (int i = 0; i + 1 < values.size(); i += 2)
        out << values[i] << ' ' << values[i + 1] << '\n';
    out.flush();
    file->close();
    return true;
}

/// Parses "first-last" or "first" (0-based, inclusive).
bool ParseFrameRange(const QString& text, int frameCount, int* first, int* last)
{
    if (text.isEmpty())
    {
        *first = 0;
        *last = frameCount - 1;
        return frameCount > 0;
    }
    const QStringList parts = text.split('-');
    bool okFirst = false;
    bool okLast = true;
    *first = parts[0].toInt(&okFirst);
    *last = parts.size() == 2 ? parts[1].toInt(&okLast) : *first;
    return okFirst && okLast && parts.size() <= 2 && *first >= 0 && *first <= *last &&
           *last < frameCount;
}

/// Reads one frame of a 3D NIfTI volume into `buffer`, which must hold nx*ny voxels.
bool ReadNiftiFrame(nifti_image* image, int frame, void* buffer)
{
    int start[7] = { 0, 0, frame, 0, 0, 0, 0 };
    int size[7] = { image->nx, image->ny, 1, 1, 1, 1, 1 };
    void* data = buffer;
    return nifti_read_subregion_image(image, start, size, &data) ==
           image->nx * image->ny * image->nbyper;
}

/// Running agreement statistics between replayed and recorded processed frames.
struct Comparison
{
    int frames = 0;
    double sumCorrelation = 0;
    double worstCorrelation = 1;
    int worstFrame = -1;
    double sumRms = 0;
    double maxAbs = 0;

    void Add(int frame, const float* replay, const float* recorded, int count)
    {
        double sa = 0, sb = 0, saa = 0, sbb = 0, sab = 0, sdd = 0, frameMax = 0;
        for (int i = 0; i < count; ++i)
        {
            const double a = replay[i];
            const double b = recorded[i];
            sa += a;
            sb += b;
            saa += a * a;
            sbb += b * b;
            sab += a * b;
            sdd += (a - b) * (a - b);
            frameMax = qMax(frameMax, std::fabs(a - b));
        }
        const double cov = sab - sa * sb / count;
        const double var = std::sqrt((saa - sa * sa / count) * (sbb - sb * sb / count));
        const double correlation = var > 0 ? cov / var : 1.0;
        ++frames;
        sumCorrelation += correlation;
        sumRms += std::sqrt(sdd / count);
        maxAbs = qMax(maxAbs, frameMax);
        if (frames == 1 || correlation < worstCorrelation)
        {
            worstCorrelation = correlation;
            worstFrame = frame;
        }
    }
};

/// Copies the render window's back buffer (RGB, bottom-up rows) into a top-down QImage.
QImage GrabRenderWindow(vtkWindowToImageFilter* grabber)
{
    grabber->Modified();
    grabber->Update();
    vtkImageData* image = grabber->GetOutput();
    int dim[3];
    image->GetDimensions(dim);
    const unsigned char* pixels = static_cast<const unsigned char*>(image->GetScalarPointer());
    if (!pixels || dim[0] <= 0 || dim[1] <= 0)
        return QImage();
    const int components = image->GetNumberOfScalarComponents();
    QImage frame(dim[0], dim[1], QImage::Format_RGB888);
    for (int y = 0; y < dim[1]; ++y)
    {
        const unsigned char* src = pixels + qlonglong(dim[1] - 1 - y) * dim[0] * components;
        uchar* dst = frame.scanLine(y);
        for (int x = 0; x < dim[0]; ++x, src += components, dst += 3)
        {
            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
        }
    }
    return frame;
}

/// Accepts on/off/true/false/1/0; returns false for anything else.
bool ParseSwitch(const QString& text, bool* value)
{
    const QString t = text.toLower();
    if (t == "on" || t == "true" || t == "1" || t == "yes")
        *value = true;
    else if (t == "off" || t == "false" || t == "0" || t == "no")
        *value = false;
    else
        return false;
    return true;
}

} // namespace

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("image_viewer_testing");

    // Keep the app's qDebug chatter out of the console unless requested.
    const bool verbose = app.arguments().contains("--verbose");
    if (!verbose)
        qInstallMessageHandler([](QtMsgType type, const QMessageLogContext&, const QString& msg) {
            if (type != QtDebugMsg && type != QtInfoMsg)
                fprintf(stderr, "%s\n", qPrintable(msg));
        });

    QCommandLineParser parser;
    parser.setApplicationDescription(
        "Replays a recorded *_spectral.nii through DataProcessor and the live RenderView in 3D mode\n"
        "and writes the displayed B-scans to a Motion-JPEG AVI.");
    const QCommandLineOption helpOption = parser.addHelpOption();
    parser.addPositionalArgument("spectral", "Recorded spectral volume (*_spectral.nii or .nii.gz).");
    QCommandLineOption outputOption("output",
        "Output video (default: testing/output/image_viewer/<name>.avi).", "file.avi");
    QCommandLineOption metadataOption("metadata",
        "Session JSON with calibration/dispersion (default: newest recording_session_*.json next "
        "to the spectral file).", "json");
    QCommandLineOption noMetadataOption("no-metadata",
        "Ignore session JSON; use the workstation calibration files like the live application.");
    QCommandLineOption dispersionOption("dispersion",
        "Dispersion compensation text file (overrides the session JSON coefficients).", "txt");
    QCommandLineOption sizeXOption("size-x",
        "A-lines per B-scan per channel (default: session JSON, then *_processed.nii).", "n");
    QCommandLineOption singleSourceOption("single-source",
        "Treat each spectral frame as one channel (default: inferred from the frame width).");
    QCommandLineOption framesOption("frames", "Frame range to replay, 0-based inclusive, e.g. 0-99.",
                                    "first-last");
    QCommandLineOption stepOption("step", "Replay every n-th frame.", "n", "1");
    QCommandLineOption fpsOption("fps",
        "Video frame rate; in real-time mode this plays the role of the monitor refresh rate.",
        "n", "60");
    QCommandLineOption bscanRateOption("bscan-rate",
        "B-scans per second during acquisition (default: Speed / (SizeX + ALineExtra) from the "
        "application settings).", "Hz");
    QCommandLineOption everyFrameOption("every-frame",
        "Write one video frame per B-scan instead of replaying at acquisition speed.");
    QCommandLineOption viewSizeOption("view-size", "Viewer size in pixels.", "WxH", "1000x700");
    QCommandLineOption qualityOption("jpeg-quality", "JPEG quality of video frames (1-100).", "n", "90");
    QCommandLineOption windowMinOption("window-min",
        "Display window minimum (default: auto range from the first frame, as live).", "value");
    QCommandLineOption windowMaxOption("window-max", "Display window maximum.", "value");
    QCommandLineOption aspectOption("pixel-aspect",
        "Draw true pixel aspect ratio: on|off (default: application setting).", "on|off");
    QCommandLineOption shapingOption("spectral-shaping",
        "off|gaussian|hanning (default: application setting). The reference spectrum is the mean "
        "of the first replayed frame, since the live reference is not recorded.", "mode");
    QCommandLineOption surfaceOption("surface-finding",
        "Overlay MapProcessor surface finding as while recording: on|off (default: application "
        "setting). Also writes the AIP/MIP/surface maps next to the video.", "on|off");
    QCommandLineOption depthOption("depth", "SurfaceFindingDepth (default: application setting).", "n");
    QCommandLineOption offsetOption("offset", "SurfaceFindingOffset (default: application setting).", "n");
    QCommandLineOption surface3DOption("surface-3d",
        "Use whole-tile surface finding (FindSurfaceWholeTile). The overlay then appears only after the "
        "last replayed frame, as live (default: application setting SurfaceFinding3D).");
    QCommandLineOption surface2DOption("surface-2d", "Use per-B-scan surface finding (FindSurfacePerBScan).");
    QCommandLineOption noCompareOption("no-compare", "Skip comparison with *_processed.nii.");
    QCommandLineOption verboseOption("verbose", "Show the application's qDebug output.");
    parser.addOptions({outputOption, metadataOption, noMetadataOption, dispersionOption, sizeXOption,
                       singleSourceOption, framesOption, stepOption, fpsOption, bscanRateOption,
                       everyFrameOption, viewSizeOption,
                       qualityOption, windowMinOption, windowMaxOption, aspectOption, shapingOption,
                       surfaceOption, depthOption, offsetOption, surface3DOption, surface2DOption,
                       noCompareOption, verboseOption});
    // QCommandLineParser::process shows help and errors in a message box for GUI applications on
    // Windows; print them to the console instead.
    if (!parser.parse(app.arguments()))
    {
        fprintf(stderr, "%s\n", qPrintable(parser.errorText()));
        return 1;
    }
    if (parser.isSet(helpOption))
    {
        printf("%s", qPrintable(parser.helpText()));
        return 0;
    }

    if (parser.positionalArguments().size() != 1)
    {
        fprintf(stderr, "Specify exactly one spectral file. See --help.\n");
        return 1;
    }
    const QFileInfo spectralInfo(parser.positionalArguments().first());
    const QString spectralPath = spectralInfo.absoluteFilePath();

    // ---- Spectral volume: [SizeZ samples, A-lines (x channels), frames], 16-bit samples. ----
    nifti_image* spectral = nifti_image_read(qPrintable(QDir::toNativeSeparators(spectralPath)), 0);
    if (!spectral)
    {
        fprintf(stderr, "Cannot read %s\n", qPrintable(spectralPath));
        return 1;
    }
    if ((spectral->datatype != DT_UINT16 && spectral->datatype != DT_INT16) || spectral->nx <= 0 ||
        spectral->ny <= 0 || spectral->nz <= 0 || spectral->nt > 1)
    {
        fprintf(stderr, "Expected a 3D 16-bit spectral volume [samples, A-lines, frames].\n");
        return 1;
    }
    const int sizeZ = spectral->nx;
    const int lineCount = spectral->ny;
    const int frameCount = spectral->nz;
    const int processedDepth = sizeZ / 2;

    // ---- Session metadata. ----
    SessionMetadata metadata;
    if (!parser.isSet(noMetadataOption))
    {
        const QString metadataPath = parser.isSet(metadataOption)
            ? parser.value(metadataOption) : FindSessionMetadata(spectralInfo.dir());
        QString error;
        if (!metadataPath.isEmpty() && !LoadSessionMetadata(metadataPath, &metadata, &error))
        {
            fprintf(stderr, "Cannot read session metadata %s: %s\n", qPrintable(metadataPath),
                    qPrintable(error));
            return 1;
        }
    }

    // ---- Recorded processed volume for comparison and geometry. ----
    QString processedPath = spectralPath;
    processedPath.replace(QRegularExpression("_spectral(\\.nii(\\.gz)?)$"), "_processed\\1");
    nifti_image* processed = NULL;
    if (processedPath != spectralPath && QFileInfo::exists(processedPath))
        processed = nifti_image_read(qPrintable(QDir::toNativeSeparators(processedPath)), 0);

    // ---- Geometry: A-lines per channel and dual-source layout. ----
    int sizeX = 0;
    if (parser.isSet(sizeXOption))
        sizeX = parser.value(sizeXOption).toInt();
    else if (metadata.sizeX > 0)
        sizeX = metadata.sizeX;
    else if (processed)
        sizeX = processed->nx;
    else
        sizeX = parser.isSet(singleSourceOption) ? lineCount : lineCount / 2;
    const bool dualSource = !parser.isSet(singleSourceOption) && lineCount == 2 * sizeX;
    if (sizeX <= 0 || lineCount != sizeX * (dualSource ? 2 : 1))
    {
        fprintf(stderr, "Spectral frames have %d A-lines, which does not match size-x %d.\n",
                lineCount, sizeX);
        return 1;
    }
    if (processed && (processed->datatype != DT_FLOAT || processed->nx != sizeX ||
                      processed->ny != processedDepth || processed->nz < frameCount))
    {
        fprintf(stderr, "Ignoring %s: geometry does not match the spectral volume.\n",
                qPrintable(processedPath));
        nifti_image_free(processed);
        processed = NULL;
    }
    const bool compare = processed && !parser.isSet(noCompareOption);

    int firstFrame = 0;
    int lastFrame = 0;
    if (!ParseFrameRange(parser.value(framesOption), frameCount, &firstFrame, &lastFrame))
    {
        fprintf(stderr, "Invalid --frames; the volume has frames 0-%d.\n", frameCount - 1);
        return 1;
    }
    const int step = qMax(1, parser.value(stepOption).toInt());
    const int fps = qMax(1, parser.value(fpsOption).toInt());
    const QStringList viewSize = parser.value(viewSizeOption).toLower().split('x');
    const int viewWidth = viewSize.size() == 2 ? viewSize[0].toInt() : 0;
    const int viewHeight = viewSize.size() == 2 ? viewSize[1].toInt() : 0;
    if (viewWidth < 16 || viewHeight < 16)
    {
        fprintf(stderr, "Invalid --view-size.\n");
        return 1;
    }

    // ---- Application settings. ----
    // Global reads the application's saved settings (QSettings "MGH"/"OCT") in its constructor and
    // writes them back only in its destructor, so it is intentionally never deleted here.
    Global* global = new Global;
    Q_UNUSED(global);
    Global::ptr()->SetScanMode(Global::Mode3D);

    if (parser.isSet(aspectOption))
    {
        bool value = false;
        if (!ParseSwitch(parser.value(aspectOption), &value))
        {
            fprintf(stderr, "Invalid --pixel-aspect.\n");
            return 1;
        }
        Global::mSettingsGeneral["DrawPixelAspectRatio"] = value;
    }

    bool spectralShaping = Global::mSettingsProcessing["SpectralShaping"].toBool();
    int apodization = Global::mSettingsProcessing["ApodizationWindow"].toInt();
    if (parser.isSet(shapingOption))
    {
        const QString mode = parser.value(shapingOption).toLower();
        spectralShaping = (mode != "off");
        if (mode == "gaussian")
            apodization = SettingsProcessing::Gaussian;
        else if (mode == "hanning")
            apodization = SettingsProcessing::Hanning;
        else if (mode != "off")
        {
            fprintf(stderr, "Invalid --spectral-shaping.\n");
            return 1;
        }
    }

    bool useSurfaceFinding = Global::mSettingsGeneral["UseSurfaceFinding"].toBool();
    if (parser.isSet(surfaceOption) && !ParseSwitch(parser.value(surfaceOption), &useSurfaceFinding))
    {
        fprintf(stderr, "Invalid --surface-finding.\n");
        return 1;
    }
    const int surfaceDepth = parser.isSet(depthOption)
        ? parser.value(depthOption).toInt() : Global::mSettingsGeneral["SurfaceFindingDepth"].toInt();
    const int surfaceOffset = parser.isSet(offsetOption)
        ? parser.value(offsetOption).toInt() : Global::mSettingsGeneral["SurfaceFindingOffset"].toInt();
    if (parser.isSet(surface3DOption) && parser.isSet(surface2DOption))
    {
        fprintf(stderr, "Pass only one of --surface-2d and --surface-3d.\n");
        return 1;
    }
    bool surface3D = Global::mSettingsGeneral["SurfaceFinding3D"].toBool();
    if (parser.isSet(surface3DOption))
        surface3D = true;
    else if (parser.isSet(surface2DOption))
        surface3D = false;

    // ---- Timing. ----
    // The digitizer clocks one galvo sample per A-line at Speed kHz, and each B-scan line also
    // carries ALineExtra flyback samples (SweptSourceDigitizer / DataSource::SetScanInfo).
    const bool everyFrame = parser.isSet(everyFrameOption);
    const double speedKHz = Global::mSettingsAveraging["Speed"].toDouble();
    const int aLineExtra = Global::mSettingsScanPattern["ALineExtra"].toInt();
    double bscanRate = 0;
    if (parser.isSet(bscanRateOption))
        bscanRate = parser.value(bscanRateOption).toDouble();
    else if (speedKHz > 0)
        bscanRate = speedKHz * 1000.0 / (sizeX + aLineExtra);
    if (!everyFrame && bscanRate <= 0)
    {
        fprintf(stderr, "Cannot determine the B-scan rate; pass --bscan-rate or --every-frame.\n");
        return 1;
    }

    // ---- Output. ----
    QString outputPath = parser.value(outputOption);
    QString baseName = spectralInfo.fileName();
    baseName.remove(QRegularExpression("\\.nii(\\.gz)?$"));
    if (outputPath.isEmpty())
        outputPath = QDir(QStringLiteral(TESTING_DIR)).absoluteFilePath("output/image_viewer/" +
                                                                       baseName + ".avi");
    const QFileInfo outputInfo(outputPath);
    if (!outputInfo.dir().mkpath("."))
    {
        fprintf(stderr, "Cannot create %s\n", qPrintable(outputInfo.absolutePath()));
        return 1;
    }

    printf("Spectral:   %s\n", qPrintable(QDir::toNativeSeparators(spectralPath)));
    printf("Geometry:   %d samples x %d A-lines%s x %d frames -> B-scan %d x %d\n", sizeZ, sizeX,
           dualSource ? " x 2 channels" : "", frameCount, sizeX, processedDepth);
    printf("Metadata:   %s\n", metadata.path.isEmpty()
           ? "none (workstation calibration files)" : qPrintable(QDir::toNativeSeparators(metadata.path)));
    printf("Replay:     frames %d-%d step %d\n", firstFrame, lastFrame, step);
    printf("Display:    pixel aspect %s, spectral shaping %s, surface finding %s\n",
           Global::mSettingsGeneral["DrawPixelAspectRatio"].toBool() ? "on" : "off",
           spectralShaping ? (apodization == SettingsProcessing::Hanning ? "hanning" : "gaussian") : "off",
           useSurfaceFinding ? qPrintable(QString("%1 (depth %2, offset %3)")
                                          .arg(surface3D ? "3d" : "2d").arg(surfaceDepth).arg(surfaceOffset)) : "off");
    if (everyFrame)
        printf("Timing:     one video frame per B-scan at %d fps\n", fps);
    else
        printf("Timing:     %.1f B-scans/s%s, shown at %d fps refresh (%.2f s for %d frames)\n",
               bscanRate, parser.isSet(bscanRateOption) ? "" : qPrintable(
                   QString(" (Speed %1 kHz, %2+%3 samples per line)")
                   .arg(speedKHz).arg(sizeX).arg(aLineExtra)),
               fps, (lastFrame - firstFrame + 1) / bscanRate, lastFrame - firstFrame + 1);
    printf("Compare:    %s\n", compare ? qPrintable(QDir::toNativeSeparators(processedPath)) : "off");
    fflush(stdout);

    // ---- Scan info as MainWindow::UpdateScanInfo hands it to the processors and the view. ----
    QVariantMap info;
    info["SizeX"] = sizeX;
    info["SizeY"] = frameCount;
    info["SizeZ"] = sizeZ;
    info["PixelSizeX"] = spectral->dx * 1000.0;
    info["PixelSizeZ"] = spectral->dy * 1000.0;
    info["PixelSizeY"] = spectral->dz * 1000.0;
    info["AScanAveraging"] = 1;
    info["BScanAveraging"] = 1;
    info["DualSource"] = dualSource;
    info["OutputCombinedOnly"] = false;
    info["SecondCamera"] = dualSource;
    info["SourceType"] = 1;
    // Recording a dual-source 3D scan forces complex output (MainWindow::UpdateScanInfo), and the
    // surface overlay only appears while recording; MapProcessor expects that 7-plane layout.
    const bool outputComplex = useSurfaceFinding && dualSource;
    info["SaveComplexData"] = outputComplex;
    info["SpectralShaping"] = spectralShaping;
    info["ApodizationWindow"] = apodization;
    foreach (const QString& key, Global::mSettingsFocusDepth.keys())
        info[key] = Global::mSettingsFocusDepth[key];

    // ---- Processor. ----
    SessionDataProcessor processor;
    if (!metadata.path.isEmpty())
    {
        if (metadata.measuredPhase.size() == sizeZ && metadata.uniformPhase.size() == sizeZ)
        {
            processor.m_measuredPhase = metadata.measuredPhase;
            processor.m_uniformPhase = metadata.uniformPhase;
        }
        else
            fprintf(stderr, "Session phase axes do not have %d samples; using workstation calibration.\n",
                    sizeZ);
    }
    processor.SetDataInfo(info);

    QTemporaryFile dispersionFile(QDir::temp().absoluteFilePath("image_viewer_testing_XXXXXX.txt"));
    QString dispersionPath;
    if (parser.isSet(dispersionOption))
        dispersionPath = parser.value(dispersionOption);
    else if (!metadata.dispersion.isEmpty())
    {
        if (!WriteDispersionFile(metadata.dispersion, &dispersionFile))
        {
            fprintf(stderr, "Cannot write temporary dispersion file.\n");
            return 1;
        }
        dispersionPath = dispersionFile.fileName();
    }
    else
        fprintf(stderr, "No dispersion coefficients (no session JSON or --dispersion); using none.\n");
    processor.ReadDispComp(dispersionPath);

    const int spectralFrameSize = sizeZ * lineCount;
    QVector<qint16> spectralFrame(spectralFrameSize);
    QVector<float> displayBuffer;
    int processedFrameNumber = -1;
    // DataStreamHandler copies each processed frame into its own ring before the view sees it.
    QObject::connect(&processor, &DataProcessor::DataAvailable,
                     [&](const float* buffer, int size, int frame, qlonglong) {
                         displayBuffer.resize(size);
                         memcpy(displayBuffer.data(), buffer, sizeof(float) * size);
                         processedFrameNumber = frame;
                     });

    if (spectralShaping)
    {
        // The live reference is acquired separately and not recorded; use the first frame's mean.
        if (!ReadNiftiFrame(spectral, firstFrame, spectralFrame.data()))
        {
            fprintf(stderr, "Cannot read frame %d.\n", firstFrame);
            return 1;
        }
        processor.SetMode(DataProcessor::PM_Reference);
        processor.ReceiveData(spectralFrame.constData(), spectralFrameSize, firstFrame, 0);
    }
    processor.SetMode(DataProcessor::PM_Scan);
    processor.SetSpectralShaping(spectralShaping, apodization);

    // ---- Viewer. ----
    RenderView view;
    view.setWindowTitle(QString("image_viewer_testing - %1").arg(spectralInfo.fileName()));
    view.resize(viewWidth, viewHeight);
    view.SetDataInfo(info);
    view.SetViewPlane(RenderView::VP_XZ);
    view.setProperty("IsRecording", useSurfaceFinding);
    view.show();
    QApplication::processEvents();

    const bool hasWindowMin = parser.isSet(windowMinOption);
    const bool hasWindowMax = parser.isSet(windowMaxOption);

    // ---- Surface finding, wired as DataRecorder -> MainWindow wire it while recording. ----
    const int replayCount = (lastFrame - firstFrame) / step + 1;
    MapProcessor* mapProcessor = NULL;
    QStringList savedMaps;
    if (useSurfaceFinding)
    {
        mapProcessor = new MapProcessor;
        mapProcessor->m_scanId = 0;
        mapProcessor->m_bOutputCombinedOnly = false;
        mapProcessor->m_bUseSurfaceFinding = true;
        mapProcessor->m_bSurfaceFinding3D = surface3D;
        mapProcessor->m_nSurfaceFindingDepth = surfaceDepth;
        mapProcessor->m_nSurfaceFindingOffset = surfaceOffset;
        mapProcessor->m_bSaveSurfaceFinding = true;
        mapProcessor->m_bSaveCropped3DVolume = false;
        mapProcessor->m_bOutputComplex = outputComplex;
        mapProcessor->m_bDualSource = dualSource;
        const int planes = dualSource ? (outputComplex ? 7 : 3) : 1;
        const int processedFrameSize = sizeX * processedDepth * planes;
        mapProcessor->Allocate(sizeX, replayCount, sizeZ, processedFrameSize);
        QObject::connect(mapProcessor, &MapProcessor::SurfaceFindingDataAvailable,
                         &view, &RenderView::OnSurfaceFindingDataAvailable);
        QObject::connect(mapProcessor, &MapProcessor::Error,
                         [](const QString& msg) { fprintf(stderr, "map error: %s\n", qPrintable(msg)); });
        QObject::connect(mapProcessor, &MapProcessor::MapsSaved,
                         [&savedMaps](const QStringList& files, qlonglong) { savedMaps = files; });

        // Maps are named from the processed filename, as during acquisition.
        mapProcessor->m_strFilename = QDir::toNativeSeparators(
            outputInfo.dir().absoluteFilePath(QString(baseName).remove("_spectral") + "_processed.nii"));
        nifti_1_header header = nifti_convert_nim2nhdr(spectral);
        header.datatype = DT_FLOAT;
        header.bitpix = 32;
        header.dim[1] = sizeX;
        header.dim[2] = processedDepth;
        header.dim[3] = replayCount;
        mapProcessor->m_niftiHeader = header;
        mapProcessor->SetFocusSettings(QVariantMap(), NULL);
        mapProcessor->setProperty("SecondAngle", false);
    }

    // ---- Video capture. ----
    vtkSmartPointer<vtkWindowToImageFilter> grabber = vtkSmartPointer<vtkWindowToImageFilter>::New();
    grabber->SetInput(view.GetRenderWindow());
    grabber->SetInputBufferTypeToRGB();
    grabber->ReadFrontBufferOff();
    MjpegAviWriter video;
    QSize videoSize;

    QVector<float> recordedFrame(compare ? sizeX * processedDepth : 0);
    Comparison comparison;
    QElapsedTimer timer;
    timer.start();
    int failures = 0;
    qlonglong videoTick = 0;  // video frames written so far; tick k is shown at time k / fps
    int shownFrames = 0;      // B-scans that appear in at least one video frame

    for (int frame = firstFrame, index = 0; frame <= lastFrame; frame += step, ++index)
    {
        if (!view.isVisible())
        {
            fprintf(stderr, "Viewer closed; stopping.\n");
            break;
        }
        if (!ReadNiftiFrame(spectral, frame, spectralFrame.data()))
        {
            fprintf(stderr, "Cannot read frame %d.\n", frame);
            ++failures;
            break;
        }

        processedFrameNumber = -1;
        processor.ReceiveData(spectralFrame.constData(), spectralFrameSize, frame, 0);
        if (processedFrameNumber != frame)
        {
            fprintf(stderr, "DataProcessor produced no output for frame %d.\n", frame);
            ++failures;
            break;
        }

        // Same call the live view receives from DataStreamHandler::DisplayDataReady.
        view.OnDataReady(displayBuffer.constData(), displayBuffer.size(), frame);
        if (index == 0 && (hasWindowMin || hasWindowMax))
        {
            // Like typing into the window min/max boxes after the first frame auto-ranged.
            if (hasWindowMin)
                view.SetImageWindowRangeMin(parser.value(windowMinOption).toDouble());
            if (hasWindowMax)
                view.SetImageWindowRangeMax(parser.value(windowMaxOption).toDouble());
        }

        if (mapProcessor)
        {
            mapProcessor->FillFrame(index, displayBuffer.constData());
            QApplication::processEvents();  // runs the queued ProcessFrame, which emits the overlay
        }

        if (compare && ReadNiftiFrame(processed, frame, recordedFrame.data()))
            comparison.Add(frame, displayBuffer.constData(), recordedFrame.constData(),
                           recordedFrame.size());

        // Number of video frames that show this B-scan. Live, the view repaints at the monitor rate
        // and shows the newest frame that has arrived, so at high B-scan rates most frames are
        // never displayed; a B-scan is visible from its arrival until the next one arrives.
        int repeats = 1;
        if (!everyFrame)
        {
            const bool lastReplayed = (frame + step > lastFrame);
            const double nextArrival = (frame + step - firstFrame) / bscanRate;
            const qlonglong endTick = qlonglong(std::ceil(nextArrival * fps - 1e-9));
            repeats = int(qMax<qlonglong>(endTick - videoTick, lastReplayed ? 1 : 0));
        }
        if (repeats > 0)
        {
            QApplication::processEvents();
            QImage image = GrabRenderWindow(grabber);
            if (image.isNull())
            {
                fprintf(stderr, "Cannot capture the viewer for frame %d.\n", frame);
                ++failures;
                break;
            }
            if (!videoSize.isValid())
            {
                // MJPEG decoders prefer even dimensions.
                videoSize = QSize(image.width() & ~1, image.height() & ~1);
                if (!video.Open(outputInfo.absoluteFilePath(), videoSize.width(), videoSize.height(),
                                fps, qBound(1, parser.value(qualityOption).toInt(), 100)))
                {
                    fprintf(stderr, "Cannot create video: %s\n", qPrintable(video.ErrorString()));
                    return 1;
                }
            }
            if (image.size() != videoSize)
                image = image.size().width() >= videoSize.width() && image.size().height() >= videoSize.height()
                    ? image.copy(QRect(QPoint(0, 0), videoSize))
                    : image.scaled(videoSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
            bool ok = true;
            for (int r = 0; r < repeats && ok; ++r)
                ok = video.WriteFrame(image);
            if (!ok)
            {
                fprintf(stderr, "Cannot write video frame: %s\n", qPrintable(video.ErrorString()));
                ++failures;
                break;
            }
            videoTick += repeats;
            ++shownFrames;
        }
        else
            QApplication::processEvents();

        if ((index + 1) % 25 == 0 || frame + step > lastFrame)
        {
            printf("    %d/%d frames (%.1f s)\n", index + 1, replayCount, timer.elapsed() / 1000.0);
            fflush(stdout);
        }
    }

    if (mapProcessor)
    {
        QApplication::processEvents();
        delete mapProcessor;
    }
    const int written = video.FrameCount();
    if (written > 0)
        video.Close();

    if (written > 0)
    {
        printf("Wrote %s (%d frames, %dx%d, %d fps, %.2f s)\n",
               qPrintable(QDir::toNativeSeparators(outputInfo.absoluteFilePath())), written,
               videoSize.width(), videoSize.height(), fps, double(written) / fps);
        if (!everyFrame)
            printf("    %d of %d replayed B-scans were on screen at a refresh\n", shownFrames,
                   replayCount);
    }
    foreach (const QString& file, savedMaps)
        printf("Wrote %s\n", qPrintable(file));
    if (comparison.frames > 0)
    {
        printf("Comparison with recorded processed volume over %d frames:\n", comparison.frames);
        printf("    mean correlation %.6f, worst %.6f (frame %d)\n",
               comparison.sumCorrelation / comparison.frames, comparison.worstCorrelation,
               comparison.worstFrame);
        printf("    mean RMS difference %.4g, max abs difference %.4g\n",
               comparison.sumRms / comparison.frames, comparison.maxAbs);
        if (comparison.sumCorrelation / comparison.frames < 0.999)
            printf("    The replay does not match the recording; check --metadata/--dispersion.\n");
    }

    nifti_image_free(spectral);
    if (processed)
        nifti_image_free(processed);
    return (failures || written == 0) ? 1 : 0;
}

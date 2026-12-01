/// @file julia_equivalency_test.cpp
/// Rebuilds a recording's en-face maps with the application's DataProcessor and MapProcessor,
/// using the julia_equivalency_testing copies in this folder (src/ is not changed).
///
///   --pipeline legacy   the application as it is (every Julia switch off), configured as the
///                       recording was (session JSON). Its maps equal the app's own saved maps:
///                       spectral_####_processed_{aip,mip,retardance,orientation,surface_finding}.nii
///   --pipeline julia    PSOCTRec-linc-human-system (run_linc_human_system_legacy.jl step 1):
///                       spectral2complex(...; system_type = "LincHumanSystem") then
///                       extract_psoct_metrics(...; ["legacy"], AIP_DEPTH_PX = 30, 6.02f0, 1.3f0).
///         spectral2complex (DataProcessor copy):
///           background   each A-line position's mean raw spectrum over all B-scans, per channel
///           resampling   interp_kspace! on the calibration JSON's knots, same for both channels
///           dispersion   the first N dispersion_coefficients pairs, both channels
///           depth        forward FFT bins 0..N/2-1 (Julia z = 1..N/2), autocorr_cut 0, no flip
///           jitter       off: Julia's align_jitter is not ported (--jitter on = the app's own)
///         extract_psoct_metrics (MapProcessor copy, ProcessFrameJulia):
///           surface      find_surface_plane_guided with the noise-floor profile
///                        (SurfacePlaneGuided.cpp), or --surface-map
///           maps         <tile>_{surf,aip,mip,ret}_.nii, <tile>_legacy_{biref,ori}_181um_off5_.nii
///                        tiles the surface finder rejects (< 500 tissue A-lines) get no maps and
///                        are listed in <out>/no_tissue.txt, as in Julia
///       --complex replaces spectral2complex by a Julia complex volume (dim1 = J1 re, J1 im,
///       J2 re, J2 im; dim2 = B-scan; dim3 = depth, as spectral2complex returns and
///       run_linc_human_system_legacy.jl saves for its reference tiles), so only the post-FFT
///       processing is compared.

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTextStream>
#include <QVariantMap>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#include "DataProcessor.h"
#include "MapProcessor.h"
#include "SurfacePlaneGuided.h"
#include "nifti1_io.h"

#ifndef LINC_JULIA_DIR
#define LINC_JULIA_DIR "C:/Users/Ayman/Documents/PSOCT_Julia/PSOCTRec-linc-human-system/PSOCTRec-linc-human-system"
#endif

namespace
{

const char* kLincCalibration = LINC_JULIA_DIR "/src/CalibrationData/LincHumanSystem_calibration_20261001.json";
const char* kLincNoiseFloor = LINC_JULIA_DIR "/src/CalibrationData/LincHumanSystem_noise_floor_20261003.txt";

QVector<float> g_measuredPhase; // nonuniform_phase, for the application's Resample_Lambda
QVector<float> g_uniformPhase;  // uniform_phase

/// DataProcessor with the interpolation axes from the JSON instead of the workstation's files.
class RecordedDataProcessor : public DataProcessor
{
protected:
    void Resample_Lambda(int N, float, float** lambdaOld, float** lambdaNew) override
    {
        for (int copy = 0; copy < (IsDualSource() ? 2 : 1); ++copy)
            for (int i = 0; i < N; ++i)
            {
                (*lambdaOld)[i + copy * N] = g_measuredPhase[i];
                (*lambdaNew)[i + copy * N] = g_uniformPhase[i];
            }
    }
};

[[noreturn]] void Fail(const QString& message)
{
    fprintf(stderr, "error: %s\n", qPrintable(message));
    exit(1);
}

QString TileName(const QString& dir, int tile, const char* suffix)
{
    return QDir(dir).filePath(QString("spectral_%1%2.nii").arg(tile, 4, 10, QChar('0')).arg(suffix));
}

QJsonObject ReadJson(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        Fail("cannot read " + path);
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &error);
    if (!doc.isObject())
        Fail(path + ": " + error.errorString());
    return doc.object();
}

QList<int> ParseTiles(const QString& spec)
{
    QList<int> tiles;
    for (const QString& part : spec.split(',', QString::SkipEmptyParts))
    {
        const QStringList ends = part.split('-');
        const int a = ends[0].toInt(), b = ends.size() > 1 ? ends[1].toInt() : a;
        if (a < 1 || b < a)
            Fail("bad --tiles " + spec);
        for (int t = a; t <= b; ++t)
            tiles << t;
    }
    return tiles;
}

/// load_recording_calibration: N measured knots, N target knots, 4N dispersion numbers of which
/// the first N (re, im) pairs are used for both channels; unit modulus, monotonic knots.
struct Calibration
{
    std::vector<double> measured, uniform;
    std::vector<double> dispRe, dispIm;
};

Calibration LoadCalibration(const QString& path)
{
    const QJsonObject json = ReadJson(path);
    Calibration c;
    for (const QJsonValue v : json["nonuniform_phase"].toArray())
        c.measured.push_back(v.toDouble());
    for (const QJsonValue v : json["uniform_phase"].toArray())
        c.uniform.push_back(v.toDouble());
    std::vector<double> flat;
    for (const QJsonValue v : json["dispersion_coefficients"].toArray())
    {
        if (v.isArray())
        {
            flat.push_back(v.toArray()[0].toDouble());
            flat.push_back(v.toArray()[1].toDouble());
        }
        else
            flat.push_back(v.toDouble());
    }
    const size_t N = c.measured.size();
    if (N < 2 || c.uniform.size() != N || flat.size() != 4 * N)
        Fail(QString("%1 has %2 nonuniform, %3 uniform, %4 dispersion numbers (expected N, N, 4N)")
                 .arg(path).arg(N).arg(c.uniform.size()).arg(flat.size()));
    bool up = true, down = true;
    for (size_t i = 1; i < N; ++i)
    {
        up = up && c.measured[i] > c.measured[i - 1];
        down = down && c.measured[i] < c.measured[i - 1];
    }
    if (!up && !down)
        Fail(path + ": nonuniform_phase is not strictly monotonic");
    for (size_t i = 0; i < N; ++i)
    {
        c.dispRe.push_back(flat[2 * i]);
        c.dispIm.push_back(flat[2 * i + 1]);
        if (std::fabs(std::hypot(flat[2 * i], flat[2 * i + 1]) - 1) > 1e-6)
            Fail(path + ": dispersion_coefficients are not unit modulus");
    }
    return c;
}

/// A per-tile file: `source` is a pattern with "####" for the tile number, or a folder holding
/// exactly one file whose name contains the tile number and `key`.
QString TileFile(const QString& source, int tile, const QString& key)
{
    const QString number = QString("%1").arg(tile, 4, 10, QChar('0'));
    if (source.contains("####"))
        return QString(source).replace("####", number);
    const QDir dir(source);
    const QStringList hits = dir.entryList(QStringList() << QString("*%1*%2*.nii*").arg(number, key), QDir::Files);
    if (hits.size() != 1)
        Fail(QString("%1: expected one *%2*%3*.nii* file, found %4").arg(source, number, key).arg(hits.size()));
    return dir.filePath(hits[0]);
}

/// NIfTI values as double, whatever the stored type.
std::vector<double> ReadValues(nifti_image* im, const QString& path)
{
    std::vector<double> values(im->nvox);
    for (size_t i = 0; i < im->nvox; ++i)
    {
        switch (im->datatype)
        {
        case DT_FLOAT32: values[i] = static_cast<const float*>(im->data)[i]; break;
        case DT_FLOAT64: values[i] = static_cast<const double*>(im->data)[i]; break;
        case DT_INT16: values[i] = static_cast<const short*>(im->data)[i]; break;
        case DT_INT32: values[i] = static_cast<const int*>(im->data)[i]; break;
        case DT_INT64: values[i] = double(static_cast<const long long*>(im->data)[i]); break;
        default: Fail(path + ": unsupported NIfTI datatype");
        }
        if (im->scl_slope != 0 && (im->scl_slope != 1 || im->scl_inter != 0))
            values[i] = values[i] * im->scl_slope + im->scl_inter;
    }
    return values;
}

/// A surface map (e.g. Julia's <tile>_surf_.nii) as [frame * nX + x]. "xy" = [A-line, B-scan]
/// (Julia's maps and the application's), "yx" = transposed.
std::vector<float> LoadSurfaceMap(const QString& source, int tile, int nX, int nFrames, const QString& axes)
{
    const QString path = TileFile(source, tile, "surf");
    nifti_image* im = nifti_image_read(qPrintable(QDir::toNativeSeparators(path)), 1);
    if (!im || im->nvox != size_t(nX) * nFrames)
        Fail(QString("%1: expected %2 x %3 values").arg(path).arg(nX).arg(nFrames));
    const std::vector<double> values = ReadValues(im, path);
    const bool transposed = axes == "yx";
    std::vector<float> surface(size_t(nX) * nFrames);
    for (int y = 0; y < nFrames; ++y)
        for (int x = 0; x < nX; ++x)
            surface[size_t(y) * nX + x] = float(transposed ? values[size_t(x) * nFrames + y] : values[size_t(y) * nX + x]);
    nifti_image_free(im);
    return surface;
}

} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    QString dataDir, jsonPath, outDir, tileSpec, pipeline = "legacy", calibrationPath, surfaceSource,
            surfaceAxes = "xy", jitterOption, complexSource, noiseFloorPath = kLincNoiseFloor;
    int secondAngleFrom = -1;
    const QStringList args = app.arguments();
    for (int i = 1; i < args.size(); ++i)
    {
        const QString a = args[i];
        auto next = [&]() {
            if (i + 1 >= args.size())
                Fail("missing value for " + a);
            return args[++i];
        };
        if (a == "--data") dataDir = next();
        else if (a == "--json") jsonPath = next();
        else if (a == "--out") outDir = next();
        else if (a == "--tiles") tileSpec = next();
        else if (a == "--pipeline") pipeline = next();
        else if (a == "--calibration") calibrationPath = next();
        else if (a == "--noise-floor") noiseFloorPath = next();
        else if (a == "--surface-map") surfaceSource = next();
        else if (a == "--surface-map-axes") surfaceAxes = next();
        else if (a == "--complex") complexSource = next();
        else if (a == "--second-angle-from") secondAngleFrom = next().toInt();
        else if (a == "--jitter") jitterOption = next();
        else if (a == "--help" || a == "-h")
        {
            printf("usage: julia_equivalency_test --data DIR --json SESSION.json --tiles 1-5,10 --out DIR\n"
                   "    [--pipeline legacy|julia]\n"
                   "  julia pipeline:\n"
                   "    [--calibration CAL.json]      default: the Linc repo's LincHumanSystem_calibration_20261001.json\n"
                   "    [--noise-floor FLOOR.txt]     default: the Linc repo's LincHumanSystem_noise_floor_20261003.txt\n"
                   "    [--surface-map DIR|PATTERN]   use this surface (e.g. Julia's tiles/<view>) instead of\n"
                   "                                  find_surface_plane_guided; PATTERN has #### for the tile\n"
                   "    [--surface-map-axes xy|yx]    xy (default) = [A-line, B-scan] as Julia and the app write\n"
                   "    [--complex DIR|PATTERN]       Julia complex volume(s) instead of the raw spectra\n"
                   "    [--jitter on|off]             default off (Julia's align_jitter is not ported)\n"
                   "  legacy pipeline: [--second-angle-from N] [--jitter on|off]\n");
            return 0;
        }
        else Fail("unknown option " + a + " (see --help)");
    }
    if (dataDir.isEmpty() || jsonPath.isEmpty() || outDir.isEmpty() || tileSpec.isEmpty())
        Fail("--data, --json, --tiles and --out are required (see --help)");
    if (pipeline != "legacy" && pipeline != "julia")
        Fail("--pipeline must be legacy or julia");
    if (surfaceAxes != "yx" && surfaceAxes != "xy")
        Fail("--surface-map-axes must be xy or yx");
    const bool julia = pipeline == "julia";
    if (!julia && !complexSource.isEmpty())
        Fail("--complex needs --pipeline julia");
    if (calibrationPath.isEmpty())
        calibrationPath = julia ? QString(kLincCalibration) : jsonPath;
    const QList<int> tiles = ParseTiles(tileSpec);

    // Recording settings and calibration.
    const QJsonObject json = ReadJson(jsonPath);
    const Calibration cal = LoadCalibration(calibrationPath);
    for (double v : cal.measured) g_measuredPhase << float(v);
    for (double v : cal.uniform) g_uniformPhase << float(v);
    const int sampleCount = int(cal.measured.size());
    const QJsonObject enFace = json["en_face"].toObject();
    const int enfaceDepth = enFace["projection_depth_pixels"].toInt();
    const int enfaceOffset = enFace["surface_offset_pixels"].toInt();
    const bool surfaceFinding = enFace["surface_finding_enabled"].toBool();
    const bool surface3D = enFace["surface_finding_method"].toString() == "SurfaceFind3D_tile";
    bool jitter = julia ? false : json["aline_jitter_correction"].toBool();
    if (!jitterOption.isEmpty())
        jitter = jitterOption == "on";
    const double dzUm = json["z_pixel_size"].toDouble();
    std::vector<double> noiseFloor;
    if (julia && surfaceSource.isEmpty())
    {
        noiseFloor = LoadNoiseFloorProfile(noiseFloorPath.toStdString());
        if (int(noiseFloor.size()) != sampleCount / 2)
            Fail(QString("%1 has %2 depth values, the volume %3").arg(noiseFloorPath).arg(noiseFloor.size()).arg(sampleCount / 2));
    }

    // DataProcessor reads dispersion coefficients from a text file of "re im" pairs (both
    // channels). legacy: the JSON's pairs as recorded; julia: the first N pairs for both.
    QTemporaryDir tempDir;
    const QString dispPath = tempDir.filePath("dispersion.txt");
    {
        QFile f(dispPath);
        f.open(QIODevice::WriteOnly | QIODevice::Text);
        QTextStream s(&f);
        if (julia)
        {
            s.setRealNumberPrecision(17);
            for (int copy = 0; copy < 2; ++copy)
                for (int i = 0; i < sampleCount; ++i)
                    s << cal.dispRe[i] << " " << cal.dispIm[i] << "\n";
        }
        else
        {
            s.setRealNumberPrecision(9); // as app_maps / the recording
            for (const QJsonValue v : json["dispersion_coefficients"].toArray())
                s << v.toArray()[0].toDouble() << " " << v.toArray()[1].toDouble() << "\n";
        }
    }
    QDir().mkpath(outDir);
    printf("pipeline %s: %d tiles, calibration %s\n", qPrintable(pipeline), tiles.size(),
           qPrintable(QFileInfo(calibrationPath).fileName()));
    if (julia)
        printf("  input %s, jitter %d, surface %s\n",
               complexSource.isEmpty() ? "raw spectra" : qPrintable("complex " + complexSource), jitter,
               surfaceSource.isEmpty() ? qPrintable("plane-guided, " + QFileInfo(noiseFloorPath).fileName())
                                       : qPrintable(surfaceSource + " (" + surfaceAxes + ")"));
    else
        printf("  jitter %d, surface finding %d (3D %d), en-face window surface-%d .. -%d\n", jitter,
               surfaceFinding, surface3D, enfaceOffset, enfaceOffset + enfaceDepth);
    fflush(stdout);

    for (const int tile : tiles)
    {
        // Header geometry for the maps comes from the application's processed volume.
        nifti_image* processedHeader =
            nifti_image_read(qPrintable(QDir::toNativeSeparators(TileName(dataDir, tile, "_processed"))), 0);
        if (!processedHeader)
            Fail("cannot read the header of " + TileName(dataDir, tile, "_processed"));

        // Input: raw spectra int16 [sample, column, B-scan] (each B-scan: channel 1 A-lines, then
        // channel 2), or a Julia complex volume [4 nx, B-scan, depth] float32.
        nifti_image* raw = NULL;
        nifti_image* complexVolume = NULL;
        int nX, nFrames;
        if (complexSource.isEmpty())
        {
            const QString rawPath = TileName(dataDir, tile, "");
            raw = nifti_image_read(qPrintable(QDir::toNativeSeparators(rawPath)), 1);
            if (!raw || raw->nbyper != 2 || raw->nx != sampleCount || raw->ny % 2)
                Fail("cannot read 16-bit spectra from " + rawPath);
            nX = raw->ny / 2;
            nFrames = raw->nz;
        }
        else
        {
            const QString path = TileFile(complexSource, tile, "complex");
            complexVolume = nifti_image_read(qPrintable(QDir::toNativeSeparators(path)), 1);
            if (!complexVolume || complexVolume->datatype != DT_FLOAT32 || complexVolume->nx % 4 ||
                complexVolume->nz != sampleCount / 2)
                Fail(path + ": expected a float32 [4 nx, B-scans, " + QString::number(sampleCount / 2) + "] volume");
            nX = complexVolume->nx / 4;
            nFrames = complexVolume->ny;
        }
        const size_t bscanSize = size_t(sampleCount) * 2 * nX;
        const int nDepth = sampleCount / 2;
        const int planeSize = nDepth * nX;
        const int frameSize = planeSize * 5; // combined intensity + ch1 re/im + ch2 re/im

        QStringList saved;
        bool noTissue = false;
        QString planeInfo;
        {
            MapProcessor mp;
            mp.m_scanId = tile;
            mp.m_bOutputCombinedOnly = true;
            mp.m_bUseSurfaceFinding = julia ? false : surfaceFinding;
            mp.m_bSurfaceFinding3D = julia ? false : surface3D;
            mp.m_nSurfaceFindingDepth = enfaceDepth;
            mp.m_nSurfaceFindingOffset = enfaceOffset;
            mp.m_bSaveSurfaceFinding = true;
            mp.m_bSaveCropped3DVolume = false;
            mp.m_bOutputComplex = true;
            mp.m_bDualSource = true;
            mp.m_bJuliaMaps = julia;
            mp.m_juliaNoiseFloor = noiseFloor;
            mp.Allocate(nX, nFrames, sampleCount, frameSize);
            std::vector<float> givenSurface;
            if (julia && !surfaceSource.isEmpty())
            {
                givenSurface = LoadSurfaceMap(surfaceSource, tile, nX, nFrames, surfaceAxes);
                mp.SetSurface(givenSurface.data());
            }
            QObject::connect(&mp, &MapProcessor::Error,
                             [](const QString& m) { fprintf(stderr, "    %s\n", qPrintable(m)); });
            QObject::connect(&mp, &MapProcessor::MapsSaved,
                             [&saved](const QStringList& files, qlonglong) { saved = files; });
            mp.m_strFilename = QDir::toNativeSeparators(TileName(outDir, tile, "_processed"));
            mp.m_niftiHeader = nifti_convert_nim2nhdr(processedHeader);
            mp.SetFocusSettings(QVariantMap(), NULL);
            mp.setProperty("SecondAngle", secondAngleFrom > 0 && tile >= secondAngleFrom);

            if (complexVolume)
            {
                // Julia volume -> processed frame layout, Julia depth z at row nDepth - z.
                const float* V = static_cast<const float*>(complexVolume->data);
                std::vector<float> frame(frameSize, 0.0f);
                for (int y = 0; y < nFrames; ++y)
                {
                    for (int z = 1; z <= nDepth; ++z)
                        for (int k = 0; k < 4; ++k)
                            for (int x = 0; x < nX; ++x)
                                frame[size_t(planeSize) * (1 + k) + size_t(nDepth - z) * nX + x] =
                                    V[(k * nX + x) + size_t(4 * nX) * (y + size_t(nFrames) * (z - 1))];
                    mp.FillFrame(y, frame.data());
                    QCoreApplication::processEvents();
                }
            }
            else
            {
                RecordedDataProcessor dp;
                QVariantMap info;
                info["SizeX"] = nX;
                info["SizeZ"] = sampleCount;
                info["DualSource"] = true;
                info["SecondCamera"] = false;
                info["SourceType"] = 1;
                info["SaveComplexData"] = true;
                info["OutputCombinedOnly"] = true;
                info["AScanAveraging"] = 1;
                info["PhaseCorrection"] = false;
                info["OutputFocus"] = false;
                info["ZPixelSize"] = dzUm;
                dp.SetDataInfo(info);
                dp.ReadDispComp(dispPath);
                dp.SetUseLog(true);
                dp.SetAlineJitterCorrection(jitter);
                dp.SetMode(DataProcessor::PM_Scan);
                const qint16* samples = static_cast<const qint16*>(raw->data);
                if (julia)
                {
                    // ref = mean(Float32.(Raw), dims=3): each A-line position's mean over B-scans.
                    std::vector<double> sum(bscanSize, 0.0);
                    for (int frame = 0; frame < nFrames; ++frame)
                    {
                        const qint16* b = samples + size_t(frame) * bscanSize;
                        for (size_t v = 0; v < bscanSize; ++v)
                            sum[v] += b[v];
                    }
                    std::vector<float> background(bscanSize);
                    for (size_t v = 0; v < bscanSize; ++v)
                        background[v] = float(sum[v] / nFrames);
                    dp.SetPerAlineBackground(background.data());
                    dp.SetJuliaInterpolation(cal.measured, cal.uniform);
                    dp.SetJuliaDepthBins(true);
                }
                QObject::connect(&dp, &DataProcessor::DataAvailable,
                                 [&](const float* buffer, int nSize, int nFrame, qlonglong) {
                                     if (nSize != frameSize)
                                         Fail(QString("processed frame has %1 floats, expected %2").arg(nSize).arg(frameSize));
                                     mp.FillFrame(nFrame, buffer);
                                     QCoreApplication::processEvents();
                                 });
                for (int frame = 0; frame < nFrames; ++frame)
                    dp.ReceiveData(samples + size_t(frame) * bscanSize, int(bscanSize), frame, tile);
            }
            QCoreApplication::processEvents();
            noTissue = mp.m_bJuliaNoTissue;
            if (julia && surfaceSource.isEmpty() && mp.m_nJuliaTissueAlines > 0)
                planeInfo = QString(", plane z = %1 + %2 x + %3 y, %4 tissue A-lines, plane fallback on %5")
                                .arg(mp.m_dJuliaPlane[0], 0, 'f', 2).arg(mp.m_dJuliaPlane[1], 0, 'f', 4)
                                .arg(mp.m_dJuliaPlane[2], 0, 'f', 4).arg(mp.m_nJuliaTissueAlines)
                                .arg(mp.m_nJuliaFallbackAlines);
        }
        if (noTissue)
        {
            QFile list(QDir(outDir).filePath("no_tissue.txt"));
            list.open(QIODevice::Append | QIODevice::Text);
            QTextStream(&list) << QFileInfo(TileName(dataDir, tile, "")).completeBaseName() << "\n";
            printf("tile %d: no tissue (surface finder), no maps\n", tile);
        }
        else
        {
            const int expected = julia ? 6 : 5;
            if (saved.size() < expected)
                Fail(QString("tile %1: MapProcessor wrote %2 maps, expected %3").arg(tile).arg(saved.size()).arg(expected));
            printf("tile %d done (%d maps%s)\n", tile, saved.size(), qPrintable(planeInfo));
        }
        fflush(stdout);
        nifti_image_free(processedHeader);
        if (raw)
            nifti_image_free(raw);
        if (complexVolume)
            nifti_image_free(complexVolume);
    }
    return 0;
}

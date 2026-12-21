/// @file surface_finder_unit.cpp
/// Unit tests for the surface finder (src/SurfaceFinder.cpp) and for the surface-finding values
/// written to the recording session manifest (src/ScanMetadataWriter.cpp). They need no recorded
/// data and no hardware:
///
///   - synthetic B-scans with a known surface must give that surface back;
///   - both finders must reproduce the pre-refactor finders (LegacySurfaceFind.cpp) exactly;
///   - the manifest must record the parameters the finder actually uses.

#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QVariantList>
#include <QVariantMap>
#include <QtTest>

#include <cmath>
#include <cstdlib>
#include <vector>

#include "LegacySurfaceFind.h"
#include "ScanMetadataWriter.h"
#include "SurfaceFinder.h"

namespace
{

/// Small deterministic generator, so test data is identical on every compiler and platform.
class Lcg
{
  public:
    explicit Lcg(unsigned seed) : m_state(seed) {}
    /// Uniform value in [0, 1).
    float Next()
    {
        m_state = m_state * 1664525u + 1013904223u;
        return (m_state >> 8) * (1.0f / 16777216.0f);
    }

  private:
    unsigned m_state;
};

/// A synthetic tile in flipped depth: rows below the surface row are bright tissue, rows from the
/// surface up are dark. Frames are stored [frame][row][x], as MapProcessor passes them.
struct Tile
{
    int nX;
    int depth;
    int frames;
    std::vector<float> data;
    std::vector<int> surface; ///< True surface row, indexed [frame * nX + x].

    const float* Frame(int f) const { return &data[(size_t)f * nX * depth]; }
    std::vector<const float*> FramePointers() const
    {
        std::vector<const float*> frames_;
        for (int f = 0; f < frames; f++)
            frames_.push_back(Frame(f));
        return frames_;
    }
};

/// Builds a tile whose surface is a line tilting 10 rows across X, starting at `baseRow`. `noise` is the amplitude
/// of uniform noise; `edgeFraction` is the fraction of columns that have an edge at all (the rest
/// are pure noise, which exercises the finders' no-edge fallbacks).
Tile MakeTile(int nX, int depth, int frames, int baseRow, float noise, float edgeFraction,
              unsigned seed)
{
    Tile tile;
    tile.nX = nX;
    tile.depth = depth;
    tile.frames = frames;
    tile.data.resize((size_t)nX * depth * frames);
    tile.surface.resize((size_t)nX * frames);
    Lcg rng(seed);
    for (int f = 0; f < frames; f++)
    {
        for (int x = 0; x < nX; x++)
        {
            // A plain tilt: the 40-column median filter preserves it, while a wavier surface would
            // be smoothed away by design.
            const int row = baseRow + (x * 10) / std::max(1, nX);
            const bool hasEdge = rng.Next() < edgeFraction;
            tile.surface[(size_t)f * nX + x] = row;
            for (int j = 0; j < depth; j++)
            {
                const float tissue = (hasEdge && j < row) ? 20.0f : 0.0f;
                tile.data[((size_t)f * depth + j) * nX + x] = tissue + noise * rng.Next();
            }
        }
    }
    return tile;
}

/// Parameters as MapProcessor uses them, for a given processed depth.
SurfaceParams Params(int depth, bool secondAngle)
{
    return SurfaceParams::ForAcquisition(depth, secondAngle);
}

/// Runs the per-B-scan finder over every frame of a tile.
std::vector<float> PerBScan(const Tile& tile, const SurfaceParams& params)
{
    std::vector<float> out((size_t)tile.nX * tile.frames);
    for (int f = 0; f < tile.frames; f++)
        FindSurfacePerBScan(tile.Frame(f), &out[(size_t)f * tile.nX], tile.nX, params);
    return out;
}

/// Runs the frozen original per-B-scan finder with the arguments MapProcessor used to pass.
std::vector<float> LegacyPerBScan(const Tile& tile, const SurfaceParams& params)
{
    std::vector<float> out((size_t)tile.nX * tile.frames);
    for (int f = 0; f < tile.frames; f++)
        LegacySurfaceFind2D(tile.Frame(f), &out[(size_t)f * tile.nX], tile.nX, tile.depth, 30,
                            tile.depth - 2, params.refineRange);
    return out;
}

/// Empty if the two surfaces are identical, otherwise a description of the first difference.
QString FirstDifference(const std::vector<float>& actual, const std::vector<float>& expected)
{
    if (actual.size() != expected.size())
        return QString("sizes differ: %1 vs %2").arg(actual.size()).arg(expected.size());
    for (size_t i = 0; i < actual.size(); i++)
        if (actual[i] != expected[i])
            return QString("column %1: %2 vs original %3").arg(i).arg(actual[i]).arg(expected[i]);
    return QString();
}

/// Writes a minimal manifest and returns its "en_face" object.
QJsonObject WriteManifestEnFace(int spectralSamples, bool secondAngle, bool surface3D)
{
    QVariantMap settings;
    settings["SizeZ"] = spectralSamples;
    settings["SizeX"] = 64;
    settings["SizeY"] = 8;
    settings["DualSource"] = false;
    settings["DataSourceName"] = "Simulator";
    settings["UseSurfaceFinding"] = true;
    settings["SurfaceFinding3D"] = surface3D;
    settings["SecondAngle"] = secondAngle;
    settings["SurfaceFindingOffset"] = 15;
    settings["SurfaceFindingDepth"] = 70;

    QVariantMap unit;
    unit["effective_settings"] = settings;

    QVariantList phase;
    for (int i = 0; i < spectralSamples; i++)
        phase << double(i);
    QVariantMap live;
    live["measured_nonuniform_wavenumber_phase_coordinate"] = phase;
    live["uniform_wavenumber_phase_coordinate"] = phase;

    QTemporaryDir dir;
    const QString path = dir.filePath("recording_session_test.json");
    QString error;
    if (!ScanMetadataWriter::Write(path, 2, live, QVariantList() << unit, &error))
    {
        qWarning() << "manifest write failed:" << error;
        return QJsonObject();
    }
    QFile file(path);
    file.open(QIODevice::ReadOnly);
    return QJsonDocument::fromJson(file.readAll()).object().value("en_face").toObject();
}

} // namespace

class SurfaceFinderTest : public QObject
{
    Q_OBJECT

  private slots:
    // ----- The parameters recorded data was processed with --------------------------------
    void acquisitionParameters()
    {
        const SurfaceParams p = Params(768, false);
        QCOMPARE(p.processedDepth, 768);
        QCOMPARE(p.searchStart, 30);
        QCOMPARE(p.searchEnd, 766);
        QCOMPARE(p.refineRange, 250);
        QCOMPARE(p.smoothingWidth2D, 5);
        QCOMPARE(p.smoothingWidth3D, 10);
        QCOMPARE(p.medianWidth, 40);
        QCOMPARE(Params(768, true).refineRange, 100);
    }

    // ----- Known surfaces ---------------------------------------------------------------
    void perBScanFindsKnownSurface()
    {
        const Tile tile = MakeTile(128, 256, 3, 150, 2.0f, 1.0f, 1);
        const std::vector<float> found = PerBScan(tile, Params(tile.depth, false));
        // The box blur spreads a sharp step over a few rows, so allow a small offset.
        for (size_t i = 0; i < found.size(); i++)
            QVERIFY2(std::abs(found[i] - tile.surface[i]) <= 4,
                     qPrintable(QString("column %1: found %2, true %3").arg(i).arg(found[i]).arg(tile.surface[i])));
    }

    void wholeTileFindsKnownSurface()
    {
        const Tile tile = MakeTile(96, 256, 12, 150, 2.0f, 1.0f, 2);
        std::vector<float> found((size_t)tile.nX * tile.frames);
        FindSurfaceWholeTile(tile.FramePointers(), found.data(), tile.nX, Params(tile.depth, false));
        for (size_t i = 0; i < found.size(); i++)
            QVERIFY2(std::abs(found[i] - tile.surface[i]) <= 4,
                     qPrintable(QString("column %1: found %2, true %3").arg(i).arg(found[i]).arg(tile.surface[i])));
    }

    // ----- Same results as the original finders -----------------------------------------
    void perBScanMatchesOriginal_data()
    {
        QTest::addColumn<int>("nX");
        QTest::addColumn<int>("depth");
        QTest::addColumn<int>("frames");
        QTest::addColumn<float>("noise");
        QTest::addColumn<float>("edgeFraction");
        QTest::addColumn<bool>("secondAngle");
        QTest::newRow("clean") << 128 << 256 << 2 << 1.0f << 1.0f << false;
        QTest::newRow("noisy") << 101 << 256 << 3 << 25.0f << 1.0f << false;
        QTest::newRow("second angle") << 64 << 512 << 2 << 5.0f << 1.0f << true;
        QTest::newRow("missing edges") << 80 << 200 << 2 << 3.0f << 0.5f << false;
        QTest::newRow("no edges") << 33 << 128 << 2 << 3.0f << 0.0f << false;
        QTest::newRow("narrow") << 7 << 96 << 2 << 3.0f << 1.0f << true;
        QTest::newRow("flat") << 40 << 96 << 1 << 0.0f << 0.0f << false;
    }

    void perBScanMatchesOriginal()
    {
        QFETCH(int, nX);
        QFETCH(int, depth);
        QFETCH(int, frames);
        QFETCH(float, noise);
        QFETCH(float, edgeFraction);
        QFETCH(bool, secondAngle);
        const Tile tile = MakeTile(nX, depth, frames, depth / 2, noise, edgeFraction, nX * 31u + depth);
        const SurfaceParams params = Params(depth, secondAngle);
        const QString diff = FirstDifference(PerBScan(tile, params), LegacyPerBScan(tile, params));
        QVERIFY2(diff.isEmpty(), qPrintable(diff));
    }

    void wholeTileMatchesOriginal_data() { perBScanMatchesOriginal_data(); }

    void wholeTileMatchesOriginal()
    {
        QFETCH(int, nX);
        QFETCH(int, depth);
        QFETCH(int, frames);
        QFETCH(float, noise);
        QFETCH(float, edgeFraction);
        QFETCH(bool, secondAngle);
        const Tile tile = MakeTile(nX, depth, frames + 4, depth / 2, noise, edgeFraction, nX * 17u + depth);
        const SurfaceParams params = Params(depth, secondAngle);
        std::vector<float> found((size_t)tile.nX * tile.frames);
        std::vector<float> legacy(found.size());
        FindSurfaceWholeTile(tile.FramePointers(), found.data(), tile.nX, params);
        LegacySurfaceFind3D(tile.FramePointers(), legacy.data(), tile.nX, tile.depth, 30,
                            tile.depth - 2, params.refineRange);
        const QString diff = FirstDifference(found, legacy);
        QVERIFY2(diff.isEmpty(), qPrintable(diff));
    }

    // ----- Debug output -----------------------------------------------------------------
    void debugSinkReportsStepsWithoutChangingResult()
    {
        const Tile tile = MakeTile(64, 128, 1, 70, 2.0f, 1.0f, 3);
        const SurfaceParams params = Params(tile.depth, false);

        QStringList steps;
        std::vector<float> outputMask;
        SurfaceDebugSink sink = [&](const char* step, const float* image, int width, int height) {
            steps << step;
            QCOMPARE(width, tile.nX);
            QCOMPARE(height, tile.depth);
            if (QString(step) == "output")
                outputMask.assign(image, image + (size_t)width * height);
        };

        std::vector<float> withSink(tile.nX);
        std::vector<float> withoutSink(tile.nX);
        FindSurfacePerBScan(tile.Frame(0), withSink.data(), tile.nX, params, sink);
        FindSurfacePerBScan(tile.Frame(0), withoutSink.data(), tile.nX, params);

        QCOMPARE(steps, QStringList() << "input" << "smoothed" << "gradient" << "max_id" << "output");
        QVERIFY(FirstDifference(withSink, withoutSink).isEmpty());
        for (int x = 0; x < tile.nX; x++)
            QCOMPARE(outputMask[(size_t)withSink[x] * tile.nX + x], 1.0f);
    }

    // ----- Recording session manifest ---------------------------------------------------
    void manifestRecordsParametersInUse_data()
    {
        QTest::addColumn<bool>("secondAngle");
        QTest::addColumn<bool>("surface3D");
        QTest::newRow("per B-scan") << false << false;
        QTest::newRow("whole tile") << false << true;
        QTest::newRow("second angle") << true << false;
    }

    void manifestRecordsParametersInUse()
    {
        QFETCH(bool, secondAngle);
        QFETCH(bool, surface3D);
        const int spectralSamples = 1536;
        const QJsonObject enFace = WriteManifestEnFace(spectralSamples, secondAngle, surface3D);
        QVERIFY(!enFace.isEmpty());

        const SurfaceParams p = Params(spectralSamples / 2, secondAngle);
        QCOMPARE(enFace.value("surface_search_start_pixel").toInt(), p.searchStart);
        QCOMPARE(enFace.value("surface_search_end_pixel").toInt(), p.searchEnd);
        QCOMPARE(enFace.value("surface_refinement_range_pixels").toInt(), p.refineRange);
        QCOMPARE(enFace.value("surface_smoothing_window_pixels").toInt(),
                 surface3D ? p.smoothingWidth3D : p.smoothingWidth2D);
        QCOMPARE(enFace.value("surface_median_filter_width_pixels").toInt(), p.medianWidth);
    }
};

QTEST_GUILESS_MAIN(SurfaceFinderTest)
#include "surface_finder_unit.moc"

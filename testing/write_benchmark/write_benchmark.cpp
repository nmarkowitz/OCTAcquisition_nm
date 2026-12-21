// Write benchmark: pushes synthetic frames through the application's real DataRecorder (raw and
// processed, each on its own high-priority thread, exactly as MainWindow wires them) and reports,
// per tile, how long the tile took, how far the writers lagged behind acquisition, how much
// private memory OCT's code holds, and whether frames would have been overwritten in the ring.
//
// No hardware is touched: frames come from a timer-paced producer thread.
//
//   write_benchmark --output-dir E:\bench --tiles 50
//   write_benchmark --help

#include <QCoreApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QThread>
#include <QTimer>
#include <QAtomicInt>
#include <QVector>
#include <cstdio>
#include <cstring>

#include "DataRecorder.h"
#include "Global.h"
#include "ProcessMemory.h"

namespace
{

// Settings for one benchmark run, filled from the command line.
struct BenchmarkConfig
{
    int sizeX = 512;          // A-lines per B-scan (app default).
    int sizeY = 512;          // B-scans per tile (app default).
    int sizeZ = 1024;         // Spectral samples per A-line (app default).
    bool dualSource = true;   // PS-OCT: two sources, co and cross A-lines per B-scan.
    bool writeRaw = true;
    bool writeProcessed = true;
    bool surfaceFinding = true;
    double frameRate = 0;     // B-scans per second; 0 means "as fast as possible".
    int tiles = 50;
    int ringFrames = 2000;    // SOURCE_BUFFER_SIZE / PROCESSED_BUFFER_SIZE in DataStreamHandler.
    double tileLimitSeconds = 3.7;
    QString outputDir;
    bool keepFiles = false;
};

// Floats per processed frame: 7 planes for dual source, 1 for single source.
qlonglong ProcessedFrameFloats(const BenchmarkConfig& c)
{
    return qlonglong(c.dualSource ? 7 : 1) * c.sizeX * (c.sizeZ / 2);
}

// int16 samples per raw frame: co + cross A-lines for dual source.
qlonglong RawFrameSamples(const BenchmarkConfig& c)
{
    return qlonglong(c.sizeZ) * c.sizeX * (c.dualSource ? 2 : 1);
}

} // namespace

// Produces one tile of frames at a fixed rate on its own thread, the way DataStreamHandler hands
// frames to the recorders. A small pool of buffers is reused for the frame contents; the ring the
// app would use (ringFrames slots) is tracked by counting frames each recorder has not consumed yet.
class FrameProducer : public QObject
{
    Q_OBJECT
public:
    explicit FrameProducer(const BenchmarkConfig& config) : m_config(config)
    {
        const int poolSize = 16; // Distinct buffers; the contents only need to look like data.
        for (int i = 0; i < poolSize; ++i)
        {
            QVector<qint16> raw(int(RawFrameSamples(config)));
            QVector<float> processed(int(ProcessedFrameFloats(config)));
            // A bright band at a tilted depth, so surface finding has something to find.
            for (int k = 0; k < raw.size(); ++k)
                raw[k] = qint16((k * 7 + i) & 0x0FFF);
            const int depth = config.sizeZ / 2;
            for (int x = 0; x < config.sizeX; ++x)
                for (int z = 0; z < depth; ++z)
                    processed[z * config.sizeX + x] =
                        (z > depth / 2 + (x + i) % 20) ? 60.0f : 20.0f;
            m_rawPool << raw;
            m_processedPool << processed;
        }
    }

    QAtomicInt rawPending;        // Frames handed to the raw recorder and not yet consumed.
    QAtomicInt processedPending;  // Same for the processed recorder.
    QAtomicInt overruns;          // Frames whose ring slot would have been recycled unconsumed.

public slots:
    void OnRawConsumed() { rawPending.fetchAndAddOrdered(-1); }
    void OnProcessedConsumed() { processedPending.fetchAndAddOrdered(-1); }

    // Emits frames startFrame .. startFrame+count-1 for scan scanId, paced to the frame rate.
    void ProduceTile(int startFrame, int count, qlonglong scanId)
    {
        QElapsedTimer clock;
        clock.start();
        const double periodMs = m_config.frameRate > 0 ? 1000.0 / m_config.frameRate : 0;
        for (int i = 0; i < count; ++i)
        {
            // Wait until this frame is due, like an acquisition that runs at a fixed line rate.
            if (periodMs > 0)
            {
                const qint64 due = qint64(i * periodMs);
                const qint64 wait = due - clock.elapsed();
                if (wait > 0)
                    QThread::msleep(ulong(wait));
            }
            const int slot = i % m_rawPool.size();
            const int frame = startFrame + i;
            if (m_config.writeRaw)
            {
                if (rawPending.fetchAndAddOrdered(1) + 1 > m_config.ringFrames)
                    overruns.fetchAndAddOrdered(1);
                emit RawFrame(m_rawPool[slot].constData(), int(RawFrameSamples(m_config)),
                              frame, scanId);
            }
            if (m_config.writeProcessed)
            {
                if (processedPending.fetchAndAddOrdered(1) + 1 > m_config.ringFrames)
                    overruns.fetchAndAddOrdered(1);
                emit ProcessedFrame(m_processedPool[slot].constData(),
                                    int(ProcessedFrameFloats(m_config)), frame, scanId, false);
            }
        }
        emit TileProduced();
    }

signals:
    void RawFrame(const qint16* buffer, int nSize, int frameNumber, qlonglong scanId);
    void ProcessedFrame(const float* buffer, int nSize, int frameNumber, qlonglong scanId,
                        bool secondAngle);
    void TileProduced();

private:
    BenchmarkConfig m_config;
    QVector<QVector<qint16> > m_rawPool;
    QVector<QVector<float> > m_processedPool;
};

namespace
{

bool g_verbose = false; // --verbose: pass the recorders' qDebug output through.

// Drops qDebug/qInfo chatter from the recorder code unless --verbose; keeps warnings and errors.
void MessageFilter(QtMsgType type, const QMessageLogContext&, const QString& msg)
{
    if (!g_verbose && (type == QtDebugMsg || type == QtInfoMsg))
        return;
    fprintf(stderr, "%s\n", qPrintable(msg));
}

// Waits, while processing events, until done() is true or the timeout passes.
template <typename Done>
bool WaitFor(Done done, int timeoutMs)
{
    QElapsedTimer timer;
    timer.start();
    while (!done())
    {
        if (timer.elapsed() > timeoutMs)
            return false;
        QCoreApplication::processEvents(QEventLoop::AllEvents, 5);
        QThread::msleep(1);
    }
    return true;
}

// Builds the settings map MainWindow would give DataRecorder::SetDataInfo for one tile.
QVariantMap RecorderSettings(const BenchmarkConfig& c, bool raw, const QString& filename)
{
    QVariantMap map;
    map["RawData"] = raw;
    map["Save12BitRaw"] = false;
    map["Compression"] = false;
    map["SizeX"] = c.sizeX;
    map["SizeY"] = c.sizeY;
    map["SizeZ"] = c.sizeZ;
    map["PixelSizeX"] = 1.0 * 1000 / c.sizeX;
    map["PixelSizeY"] = 1.0 * 1000 / c.sizeY;
    map["PixelSizeZ"] = 3.65 * 1000 / c.sizeZ;
    map["AScanAveraging"] = 1;
    map["BScanAveraging"] = 1;
    map["DualSource"] = c.dualSource;
    map["OutputCombinedOnly"] = false;
    map["AutoStop3D"] = true;
    map["SaveComplexData"] = false;
    map["Save2DMapOnly"] = false;
    map["UseSurfaceFinding"] = c.surfaceFinding;
    map["SurfaceFinding3D"] = false;
    map["SurfaceFindingDepth"] = 70;
    map["SurfaceFindingOffset"] = 15;
    map["SaveSurfaceFinding"] = c.surfaceFinding;
    map["Filename"] = filename;
    return map;
}

// Least-squares slope of y over x (MiB per tile).
double Slope(const QVector<double>& x, const QVector<double>& y)
{
    const int n = x.size();
    if (n < 2)
        return 0;
    double sx = 0, sy = 0, sxx = 0, sxy = 0;
    for (int i = 0; i < n; ++i)
    {
        sx += x[i];
        sy += y[i];
        sxx += x[i] * x[i];
        sxy += x[i] * y[i];
    }
    const double d = n * sxx - sx * sx;
    return d == 0 ? 0 : (n * sxy - sx * sy) / d;
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);

    QCommandLineParser parser;
    parser.setApplicationDescription(
        "Write benchmark for OCT's DataRecorder. Synthetic frames, default acquisition sizes.\n"
        "Pass/fail targets: every tile <= tile limit, private memory flat after the first tiles,\n"
        "zero ring overruns.");
    parser.addHelpOption();
    parser.addOption({"output-dir", "Folder to write tiles to; use the acquisition drive.", "DIR"});
    parser.addOption({"tiles", "Number of tiles (default 50).", "N", "50"});
    parser.addOption({"frame-rate", "B-scans per second; default Speed 76 kHz / SizeX. "
                                    "0 writes as fast as possible.", "FPS"});
    parser.addOption({"mode", "raw, processed or both (default both).", "MODE", "both"});
    parser.addOption({"single-source", "Single source instead of dual (PS-OCT) frames."});
    parser.addOption({"no-surface-finding", "Skip surface finding in the map processors."});
    parser.addOption({"size", "SizeX,SizeY,SizeZ (default 512,512,1024).", "X,Y,Z"});
    parser.addOption({"ring-frames", "Ring slots per stream (default 2000).", "N", "2000"});
    parser.addOption({"tile-limit", "Pass limit for one tile, seconds (default 3.7).", "S", "3.7"});
    parser.addOption({"keep", "Keep the written files (they are deleted after each tile by default)."});
    parser.addOption({"verbose", "Show the recorders' debug output."});
    parser.process(app);
    g_verbose = parser.isSet("verbose");
    qInstallMessageHandler(MessageFilter);
    // Surface results are queued as QVector<float>, as registered in MainWindow.
    qRegisterMetaType<QVector<float> >("QVector<float>");

    BenchmarkConfig config;
    config.tiles = parser.value("tiles").toInt();
    config.ringFrames = parser.value("ring-frames").toInt();
    config.tileLimitSeconds = parser.value("tile-limit").toDouble();
    config.dualSource = !parser.isSet("single-source");
    config.surfaceFinding = !parser.isSet("no-surface-finding");
    config.keepFiles = parser.isSet("keep");
    const QString mode = parser.value("mode");
    config.writeRaw = (mode == "raw" || mode == "both");
    config.writeProcessed = (mode == "processed" || mode == "both");
    if (parser.isSet("size"))
    {
        const QStringList s = parser.value("size").split(',');
        if (s.size() == 3)
        {
            config.sizeX = s[0].toInt();
            config.sizeY = s[1].toInt();
            config.sizeZ = s[2].toInt();
        }
    }
    config.frameRate = parser.isSet("frame-rate") ? parser.value("frame-rate").toDouble()
                                                  : 76000.0 / config.sizeX;
#ifdef TESTING_DIR
    config.outputDir = parser.value("output-dir").isEmpty()
        ? QString(TESTING_DIR) + "/output/write_benchmark" : parser.value("output-dir");
#else
    config.outputDir = parser.value("output-dir");
#endif
    if (config.outputDir.isEmpty() || (!config.writeRaw && !config.writeProcessed) ||
        config.tiles <= 0)
    {
        parser.showHelp(1);
    }
    QDir().mkpath(config.outputDir);
    const QDir outDir(config.outputDir);

    // Global holds the scan mode DataRecorder reads. It is never deleted on purpose: its
    // destructor saves the application's QSettings, which a benchmark must not touch.
    Global* global = new Global;
    global->SetScanMode(Global::Mode3D);

    // Recorders on their own high-priority threads, as in MainWindow.
    QThread rawThread, processedThread, producerThread;
    DataRecorder rawRecorder, processedRecorder;
    rawRecorder.moveToThread(&rawThread);
    processedRecorder.moveToThread(&processedThread);
    rawThread.start(QThread::HighPriority);
    processedThread.start(QThread::HighPriority);

    FrameProducer producer(config);
    producer.moveToThread(&producerThread);
    producerThread.start(QThread::HighPriority);

    // Frames are queued to the recorder threads; consumption is reported directly.
    QObject::connect(&producer, &FrameProducer::RawFrame,
                     &rawRecorder, &DataRecorder::OnSourceDataAvailable, Qt::QueuedConnection);
    QObject::connect(&producer, &FrameProducer::ProcessedFrame,
                     &processedRecorder, &DataRecorder::OnProcessedDataAvailable,
                     Qt::QueuedConnection);
    QObject::connect(&rawRecorder, &DataRecorder::FrameConsumed,
                     &producer, &FrameProducer::OnRawConsumed, Qt::DirectConnection);
    QObject::connect(&processedRecorder, &DataRecorder::FrameConsumed,
                     &producer, &FrameProducer::OnProcessedConsumed, Qt::DirectConnection);

    // Completion flags. Passing &app as context queues each lambda onto this (main) thread.
    bool rawStopped = false, processedStopped = false, produced = false;
    QStringList errors;
    QObject::connect(&rawRecorder, &DataRecorder::Stopped, &app, [&]() { rawStopped = true; });
    QObject::connect(&processedRecorder, &DataRecorder::Stopped, &app,
                     [&]() { processedStopped = true; });
    QObject::connect(&producer, &FrameProducer::TileProduced, &app, [&]() { produced = true; });
    QObject::connect(&rawRecorder, &DataRecorder::Error, &app, [&](const QString& e) { errors << e; });
    QObject::connect(&processedRecorder, &DataRecorder::Error, &app,
                     [&](const QString& e) { errors << e; });
    int missingMapFrames = 0;
    QObject::connect(&processedRecorder, &DataRecorder::MapFramesMissing, &app,
                     [&](const QString&, int n) { missingMapFrames += n; });

    const double rawMB = config.writeRaw ? RawFrameSamples(config) * 2.0 * config.sizeY / 1e6 : 0;
    const double processedMB = config.writeProcessed
        ? (ProcessedFrameFloats(config) / (config.dualSource ? 7 : 1)) * 4.0 * config.sizeY / 1e6
        : 0;

    QFile csvFile(outDir.filePath("write_benchmark.csv"));
    csvFile.open(QIODevice::WriteOnly | QIODevice::Text);
    QTextStream csv(&csvFile);
    csv << "tile,tile_time_s,write_lag_s,written_mb,mb_per_s,private_memory_mib,"
           "active_map_processors,ring_overruns\n";
    printf("Writing %d tiles of %dx%dx%d (%s), %.1f MB raw + %.1f MB processed per tile, "
           "%.1f B-scans/s, to %s\n",
           config.tiles, config.sizeX, config.sizeY, config.sizeZ,
           config.dualSource ? "dual source" : "single source", rawMB, processedMB,
           config.frameRate, qPrintable(QDir::toNativeSeparators(config.outputDir)));
    printf("%5s %8s %8s %8s %10s %8s %8s\n", "tile", "tile_s", "lag_s", "MB/s", "mem_MiB",
           "maps", "overrun");

    QVector<double> tileNumbers, memory;
    double worstTile = 0;
    int totalOverruns = 0;
    int frameNumber = 0; // Absolute frame counter, continuing across tiles like the source does.

    for (int tile = 1; tile <= config.tiles; ++tile)
    {
        const QString rawName = outDir.filePath(QString("bench_%1.nii").arg(tile, 4, 10, QChar('0')));
        const QString processedName =
            outDir.filePath(QString("bench_%1_processed.nii").arg(tile, 4, 10, QChar('0')));
        QFile::remove(rawName);
        QFile::remove(processedName);

        // Configure and start the recorders the way MainWindow::OnRecord does (direct calls).
        rawStopped = !config.writeRaw;
        processedStopped = !config.writeProcessed;
        produced = false;
        if (config.writeRaw)
        {
            rawRecorder.SetDataInfo(RecorderSettings(config, true, rawName));
            rawRecorder.SetStartFrame(frameNumber);
            rawRecorder.Start();
        }
        if (config.writeProcessed)
        {
            processedRecorder.SetDataInfo(RecorderSettings(config, false, processedName));
            processedRecorder.SetStartFrame(frameNumber);
            processedRecorder.Start();
        }

        QElapsedTimer tileTimer;
        tileTimer.start();
        QMetaObject::invokeMethod(&producer, "ProduceTile", Qt::QueuedConnection,
                                  Q_ARG(int, frameNumber), Q_ARG(int, config.sizeY),
                                  Q_ARG(qlonglong, qlonglong(tile)));
        frameNumber += config.sizeY;

        WaitFor([&]() { return produced; }, 600000);
        const qint64 producedMs = tileTimer.elapsed();
        if (!WaitFor([&]() { return rawStopped && processedStopped; }, 600000))
        {
            printf("Tile %d: recorders did not finish within 10 minutes\n", tile);
            return 2;
        }
        const double tileSeconds = tileTimer.elapsed() / 1000.0;
        const double lagSeconds = (tileTimer.elapsed() - producedMs) / 1000.0;

        // Let the queued DoClose run so the files are closed and renamed before measuring.
        WaitFor([&]() { return (!config.writeRaw || QFile::exists(rawName)) &&
                               (!config.writeProcessed || QFile::exists(processedName)); },
                60000);

        const int overruns = producer.overruns.fetchAndStoreOrdered(0);
        const int activeMaps = processedRecorder.ActiveMapProcessorCount();
        const double memoryMiB = ProcessPrivateMemoryMiB();
        const double mbPerSecond = (rawMB + processedMB) / tileSeconds;
        totalOverruns += overruns;
        worstTile = qMax(worstTile, tileSeconds);
        tileNumbers << tile;
        memory << memoryMiB;

        printf("%5d %8.3f %8.3f %8.1f %10.1f %8d %8d\n", tile, tileSeconds, lagSeconds,
               mbPerSecond, memoryMiB, activeMaps, overruns);
        fflush(stdout);
        csv << tile << ',' << tileSeconds << ',' << lagSeconds << ',' << (rawMB + processedMB)
            << ',' << mbPerSecond << ',' << memoryMiB << ',' << activeMaps << ',' << overruns
            << '\n';
        csv.flush();

        if (!config.keepFiles)
        {
            QFile::remove(rawName);
            QFile::remove(processedName);
        }
    }

    // Let the map processors finish, then measure memory once more.
    WaitFor([&]() { return processedRecorder.ActiveMapProcessorCount() == 0; }, 600000);
    const double finalMemory = ProcessPrivateMemoryMiB();
    if (!config.keepFiles)
    {
        // Map files (AIP, MIP, surface...) share the tile's name stem.
        foreach (const QFileInfo& f, outDir.entryInfoList(QStringList() << "bench_*", QDir::Files))
            QFile::remove(f.absoluteFilePath());
        QDir(outDir.filePath("temp")).removeRecursively();
    }

    // Memory slope after the first few tiles, when the steady state has been reached.
    const int warmup = qMin(5, tileNumbers.size() - 1);
    const double slope = Slope(tileNumbers.mid(warmup), memory.mid(warmup));
    const bool timeOk = worstTile <= config.tileLimitSeconds;
    const bool memoryOk = slope <= 50.0; // MiB per tile; a leak shows as a steady climb.
    const bool overrunOk = totalOverruns == 0;

    printf("\nWorst tile: %.3f s (limit %.2f s) %s\n", worstTile, config.tileLimitSeconds,
           timeOk ? "PASS" : "FAIL");
    printf("Memory slope after tile %d: %.1f MiB/tile; after maps finished: %.1f MiB %s\n",
           warmup + 1, slope, finalMemory, memoryOk ? "PASS" : "FAIL");
    printf("Ring overruns: %d %s\n", totalOverruns, overrunOk ? "PASS" : "FAIL");
    if (missingMapFrames > 0)
        printf("Map frames written blank: %d\n", missingMapFrames);
    foreach (const QString& e, errors)
        printf("Recorder error: %s\n", qPrintable(e));
    printf("Per-tile results: %s\n",
           qPrintable(QDir::toNativeSeparators(csvFile.fileName())));

    rawThread.quit();
    processedThread.quit();
    producerThread.quit();
    rawThread.wait();
    processedThread.wait();
    producerThread.wait();
    Q_UNUSED(global);
    return (timeOk && memoryOk && overrunOk && errors.isEmpty()) ? 0 : 1;
}

#include "write_benchmark.moc"

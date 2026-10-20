/// @file live_pipeline_benchmark.cpp
/// Offline benchmark of the live display path during a scan. A recorded *_spectral.nii is fed at the
/// acquisition B-scan rate through the application's own threading, exactly as MainWindow wires it:
///
///     feeder thread (stands in for the digitizer; emits DataAvailable like a DataSource)
///         -> DataStreamHandler (src/DataStreamHandler.cpp)  own thread; raw copy, ProcessingRequested
///         -> DataProcessors (src/DataProcessors.cpp)        coordinator thread + NUM_OF_PROCESSORS
///                                                           DataProcessor worker threads
///         -> DataStreamHandler::OnFrameProcessed            processed copy, DisplayDataReady
///         -> RenderView::OnDataReady (src/RenderView.cpp)   GUI thread, shown on screen
///
/// No hardware is opened. Each second it prints how far behind the newest source frame each stage
/// is, so a growing delay can be traced to the stage where frames queue up. Optional --record also
/// copies every raw/processed frame to recorder-like consumer threads, as recording does.

#include <QApplication>
#include <QCommandLineParser>
#include <QDebug>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMutex>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QTextStream>
#include <QThread>
#include <QTimer>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

#include "DataProcessor.h"
#include "DataProcessors.h"
#include "DataStreamHandler.h"
#include "Global.h"
#include "MapProcessor.h"
#include "RenderView.h"
#include "nifti1_io.h"

namespace
{

QElapsedTimer g_clock;  // Shared monotonic clock; nsecsElapsed() is safe to read from any thread.
std::atomic<int> g_overloaded(0);

qint64 NowNs()
{
    return g_clock.nsecsElapsed();
}

/// Per-frame timestamps (ns since start, 0 = not reached) for each pipeline stage.
struct FrameTimes
{
    std::vector<std::atomic<qint64>> emitted;    // feeder emitted DataAvailable
    std::vector<std::atomic<qint64>> copied;     // handler copied the raw frame
    std::vector<std::atomic<qint64>> processed;  // a worker finished (coordinator received it)
    std::vector<std::atomic<qint64>> handled;    // handler copied the processed frame

    explicit FrameTimes(int n) : emitted(n), copied(n), processed(n), handled(n)
    {
        for (int i = 0; i < n; ++i)
            emitted[i] = copied[i] = processed[i] = handled[i] = 0;
    }
};

/// Stands in for the digitizer: emits preloaded frames at the B-scan rate from its own thread.
///
/// With tiles, frame numbers restart at 0 and the scan ID changes for every tile, and between tiles
/// the feeder pauses (stage move) and asks the GUI thread to Stop()/Start() the handler, as
/// MainWindow does for each external-TTL tile.
class Feeder : public QThread
{
    Q_OBJECT
public:
    Feeder(const std::vector<std::vector<qint16>>& frames, double rate, int total, int tileFrames,
           int gapMs, FrameTimes* times)
        : m_frames(frames), m_rate(rate), m_total(total),
          m_tileFrames(tileFrames > 0 ? tileFrames : total), m_gapMs(gapMs), m_times(times) {}
    std::atomic<bool> m_stop{false};
    std::atomic<int> m_emitted{0};
    std::atomic<int> m_tile{0};

signals:
    void DataAvailable(const qint16* data, int nsize, int frame_number, qlonglong scan_id);
    void TileStarting(int tile);

protected:
    void run() override
    {
        qint64 start = NowNs();
        for (int k = 0; k < m_total && !m_stop; ++k)
        {
            const int tile = k / m_tileFrames;
            const int frame = k % m_tileFrames;
            if (frame == 0 && tile > 0)
            {
                QThread::msleep(m_gapMs);
                emit TileStarting(tile);  // blocking: the GUI thread restarts the handler
                start = NowNs();
            }
            m_tile = tile;
            const qint64 due = start + qint64(frame * 1e9 / m_rate);
            while (NowNs() < due && !m_stop)
            {
                const qint64 waitUs = (due - NowNs()) / 1000;
                if (waitUs > 1500)
                    QThread::usleep(1000);
                else
                    QThread::yieldCurrentThread();
            }
            const std::vector<qint16>& f = m_frames[k % m_frames.size()];
            m_times->emitted[k] = NowNs();
            emit DataAvailable(f.data(), int(f.size()), frame, tile + 1);
            m_emitted = k + 1;
        }
    }

private:
    const std::vector<std::vector<qint16>>& m_frames;
    double m_rate;
    int m_total;
    int m_tileFrames;
    int m_gapMs;
    FrameTimes* m_times;
};

/// Consumes every frame on its own thread with one memcpy, like a recorder buffering frames. The
/// processed one also feeds a MapProcessor per tile exactly as DataRecorder::FillBuffer does
/// (same settings, round-robin over map threads), whose surface overlay goes to the view.
class RecorderStub : public QObject
{
    Q_OBJECT
public:
    std::vector<char> m_sink;
    bool m_maps = false;
    QVariantMap m_info;
    nifti_1_header m_header;
    QString m_mapBase;
    int m_frames = 0;
    QThread* m_mapThreads = nullptr;
    int m_mapThreadCount = 0;
    RenderView* m_view = nullptr;
    FrameTimes* m_times = nullptr;
    int m_tileFrames = 0;
    int m_total = 0;
    std::atomic<int> m_filled{0};
    std::atomic<int> m_overlays{0};
    std::vector<double> m_overlayLatencyMs;  // overlay emitted -> its source frame's age
    QMutex m_overlayMutex;
public slots:
    void OnRaw(const qint16* p, int n, int, qlonglong) { Copy(p, n * sizeof(qint16)); }
    void OnProcessed(const float* p, int n, int frame, qlonglong scan, bool second)
    {
        Copy(p, n * sizeof(float));
        if (!m_maps)
            return;
        if (scan != m_scan)
        {
            m_scan = scan;
            m_overlayInTile = std::make_shared<std::atomic<int>>(0);
            MapProcessor* mp = new MapProcessor;
            mp->moveToThread(&m_mapThreads[(m_mapCounter++) % m_mapThreadCount]);
            mp->m_bOutputCombinedOnly = false;
            mp->m_bUseSurfaceFinding = m_info["UseSurfaceFinding"].toBool();
            mp->m_bSurfaceFinding3D = m_info["SurfaceFinding3D"].toBool();
            mp->m_nSurfaceFindingDepth = m_info["SurfaceFindingDepth"].toInt();
            mp->m_nSurfaceFindingOffset = m_info["SurfaceFindingOffset"].toInt();
            mp->m_bSaveSurfaceFinding = false;
            mp->m_bSaveCropped3DVolume = false;
            mp->m_bOutputComplex = m_info["SaveComplexData"].toBool();
            mp->m_bDualSource = true;
            mp->Allocate(m_info["SizeX"].toInt(), m_frames, m_info["SizeZ"].toInt(), n);
            QObject::connect(mp, SIGNAL(VolumeProcessed(qlonglong)), mp, SLOT(deleteLater()));
            QObject::connect(mp, SIGNAL(SurfaceFindingDataAvailable(QVector<float>,int,int,int)),
                             m_view, SLOT(OnSurfaceFindingDataAvailable(QVector<float>,int,int,int)),
                             Qt::QueuedConnection);
            // Per-B-scan surface finding emits one overlay per frame in order, so overlay j of a
            // tile belongs to frame j; its age shows how far behind the map thread is.
            const qlonglong tileScan = scan;
            std::shared_ptr<std::atomic<int>> counter = m_overlayInTile;
            QObject::connect(mp, &MapProcessor::SurfaceFindingDataAvailable, mp,
                             [this, tileScan, counter](const QVector<float>&, int, int, int) {
                                 ++m_overlays;
                                 const qlonglong k = (tileScan - 1) * m_tileFrames + (*counter)++;
                                 if (k >= 0 && k < m_total && m_times->emitted[k])
                                 {
                                     QMutexLocker lock(&m_overlayMutex);
                                     m_overlayLatencyMs.push_back((NowNs() - m_times->emitted[k]) / 1e6);
                                 }
                             }, Qt::DirectConnection);
            mp->m_scanId = scan;
            mp->m_strFilename = m_mapBase;
            mp->m_niftiHeader = m_header;
            mp->SetFocusSettings(QVariantMap(), NULL);
            mp->setProperty("SecondAngle", second);
            m_mp = mp;
        }
        if (frame >= 0 && frame < m_frames)
        {
            m_mp->FillFrame(frame, p);
            ++m_filled;
        }
    }
private:
    qlonglong m_scan = -1;
    int m_mapCounter = 0;
    MapProcessor* m_mp = nullptr;
    std::shared_ptr<std::atomic<int>> m_overlayInTile;
    void Copy(const void* p, size_t bytes)
    {
        if (m_sink.size() < bytes)
            m_sink.resize(bytes);
        memcpy(m_sink.data(), p, bytes);
    }
};

/// The application's RenderView, timing when each received frame is actually painted.
class TimedView : public RenderView
{
public:
    int m_received = -1;
    int m_painted = -1;
    qint64 m_lastPaintNs = 0;
    std::vector<qint64> m_paintLatencyMs;  // emitted -> painted, per painted frame
    std::vector<double> m_paintCostMs;     // time spent inside paintEvent
    std::vector<double> m_onDataCostMs;    // time spent inside OnDataReady
    int m_paints = 0;
    const FrameTimes* m_times = nullptr;

    void paintEvent(QPaintEvent* e) override
    {
        const qint64 t0 = NowNs();
        RenderView::paintEvent(e);
        const qint64 t1 = NowNs();
        m_paintCostMs.push_back((t1 - t0) / 1e6);
        ++m_paints;
        if (m_received >= 0 && m_received != m_painted)
        {
            m_painted = m_received;
            m_paintLatencyMs.push_back((t1 - m_times->emitted[m_received]) / 1000000);
        }
    }
};

QVector<float> ToFloatVector(const QJsonArray& array)
{
    QVector<float> values;
    foreach (const QJsonValue& value, array)
        values << float(value.toDouble());
    return values;
}

/// Dispersion pairs from the newest recording_session_*.json next to the data, if any.
QVector<float> SessionDispersion(const QDir& dir)
{
    const QFileInfoList files = dir.entryInfoList(QStringList() << "recording_session_*.json",
                                                  QDir::Files, QDir::Name);
    QVector<float> values;
    if (files.isEmpty())
        return values;
    QFile file(files.last().absoluteFilePath());
    if (!file.open(QIODevice::ReadOnly))
        return values;
    foreach (const QJsonValue& pair,
             QJsonDocument::fromJson(file.readAll()).object()["dispersion_coefficients"].toArray())
        values << float(pair.toArray().at(0).toDouble()) << float(pair.toArray().at(1).toDouble());
    return values;
}

double Percentile(std::vector<double> v, double p)
{
    if (v.empty())
        return 0;
    std::sort(v.begin(), v.end());
    return v[std::min(v.size() - 1, size_t(p * (v.size() - 1) + 0.5))];
}

} // namespace

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("live_pipeline_benchmark");
    g_clock.start();

    const bool verbose = app.arguments().contains("--verbose");
    qInstallMessageHandler([](QtMsgType type, const QMessageLogContext&, const QString& msg) {
        if (msg == "overloaded")
            ++g_overloaded;
        else if (type != QtDebugMsg && type != QtInfoMsg)
            fprintf(stderr, "%s\n", qPrintable(msg));
    });
    Q_UNUSED(verbose);

    QCommandLineParser parser;
    parser.setApplicationDescription(
        "Feeds a recorded *_spectral.nii through DataStreamHandler, DataProcessors and RenderView\n"
        "at the acquisition B-scan rate and reports where the live display falls behind.");
    const QCommandLineOption helpOption = parser.addHelpOption();
    parser.addPositionalArgument("spectral", "Recorded spectral volume (*_spectral.nii).");
    QCommandLineOption secondsOption("seconds", "How long to feed frames.", "s", "20");
    QCommandLineOption rateOption("bscan-rate",
        "B-scans per second (default: Speed / (SizeX + ALineExtra) from the application settings).", "Hz");
    QCommandLineOption complexOption("complex",
        "Complex 7-plane output, as when recording a dual-source 3D scan (default: preview layout).");
    QCommandLineOption recordOption("record",
        "Also copy every raw and processed frame on two recorder-like threads, as recording does.");
    QCommandLineOption tileOption("tile-frames",
        "Frames per tile; between tiles the handler is stopped and restarted as for each TTL tile "
        "(default: one continuous scan).", "n", "0");
    QCommandLineOption gapOption("tile-gap", "Pause between tiles (stage move).", "ms", "300");
    QCommandLineOption preloadOption("preload", "Frames kept in memory and replayed in a loop.", "n", "64");
    QCommandLineOption viewSizeOption("view-size", "Viewer size in pixels.", "WxH", "1000x700");
    QCommandLineOption verboseOption("verbose", "Unused; kept for symmetry with the other harnesses.");
    parser.addOptions({secondsOption, rateOption, complexOption, recordOption, tileOption, gapOption,
                       preloadOption,
                       viewSizeOption, verboseOption});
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
    nifti_image* spectral = nifti_image_read(qPrintable(QDir::toNativeSeparators(spectralInfo.absoluteFilePath())), 0);
    if (!spectral || (spectral->datatype != DT_UINT16 && spectral->datatype != DT_INT16))
    {
        fprintf(stderr, "Cannot read a 16-bit spectral volume from %s\n", qPrintable(spectralInfo.filePath()));
        return 1;
    }
    const int sizeZ = spectral->nx;
    const int lineCount = spectral->ny;
    const int sizeX = lineCount / 2;  // dual source: channel 1 then channel 2
    const int fileFrames = spectral->nz;
    const int preload = qBound(1, parser.value(preloadOption).toInt(), fileFrames);

    std::vector<std::vector<qint16>> frames(preload, std::vector<qint16>(size_t(sizeZ) * lineCount));
    for (int i = 0; i < preload; ++i)
    {
        int start[7] = { 0, 0, i, 0, 0, 0, 0 };
        int size[7] = { sizeZ, lineCount, 1, 1, 1, 1, 1 };
        void* data = frames[i].data();
        if (nifti_read_subregion_image(spectral, start, size, &data) != sizeZ * lineCount * 2)
        {
            fprintf(stderr, "Cannot read frame %d\n", i);
            return 1;
        }
    }

    // Global reads the saved application settings; never deleted so they are never written back.
    new Global;
    qRegisterMetaType<QVector<float> >("QVector<float>");  // as in the MainWindow constructor
    Global::ptr()->SetScanMode(Global::Mode3D);

    double rate = parser.value(rateOption).toDouble();
    if (rate <= 0)
    {
        const double speedKHz = Global::mSettingsAveraging["Speed"].toDouble();
        rate = speedKHz * 1000.0 / (sizeX + Global::mSettingsScanPattern["ALineExtra"].toInt());
    }
    const int seconds = qMax(1, parser.value(secondsOption).toInt());
    const int total = int(rate * seconds);
    const bool outputComplex = parser.isSet(complexOption);
    const bool record = parser.isSet(recordOption);
    const int tileFrames = qMax(0, parser.value(tileOption).toInt());
    const int tileGapMs = qMax(0, parser.value(gapOption).toInt());

    // Dispersion: the session JSON next to the data, written where DataProcessors expects the
    // objective's file (Global::mConfigPath + objective["dispersion_compensation"]).
    QTemporaryFile dispersionFile(QDir::temp().absoluteFilePath("live_pipeline_benchmark_XXXXXX.txt"));
    const QVector<float> dispersion = SessionDispersion(spectralInfo.dir());
    if (!dispersion.isEmpty() && dispersionFile.open())
    {
        QTextStream out(&dispersionFile);
        out.setRealNumberPrecision(9);
        for (int i = 0; i + 1 < dispersion.size(); i += 2)
            out << dispersion[i] << ' ' << dispersion[i + 1] << '\n';
        out.flush();
        dispersionFile.close();
    }
    QVariantMap objective;
    objective["dispersion_compensation"] = dispersion.isEmpty() ? QString() : dispersionFile.fileName();
    Global::mObjectives = QVariantList() << objective;
    Global::mConfigPath = QString();

    // Scan info as MainWindow::OnScan / UpdateScanInfo assemble it.
    QVariantMap info = Global::mSettingsScanPattern;
    info.unite(Global::mSettingsProcessing);
    info.unite(Global::mSettingsFocusDepth);
    foreach (const QString& key, Global::mSettingsAveraging.keys())
        info[key] = Global::mSettingsAveraging[key];
    info["SizeX"] = sizeX;
    info["SizeY"] = tileFrames > 0 ? tileFrames : total;
    info["SizeZ"] = sizeZ;
    info["AScanAveraging"] = 1;
    info["BScanAveraging"] = 1;
    info["Objective"] = 0;
    info["DualSource"] = true;
    info["OutputCombinedOnly"] = false;
    info["SecondCamera"] = true;
    info["SourceType"] = 1;
    info["SaveComplexData"] = outputComplex;
    info["ProcessMode"] = DataProcessor::PM_Scan;
    info["OutputFocus"] = false;
    info["FrameTarget"] = 0;

    printf("Spectral:   %s\n", qPrintable(QDir::toNativeSeparators(spectralInfo.absoluteFilePath())));
    printf("Geometry:   %d samples x %d A-lines x 2 channels; %d frames preloaded\n", sizeZ, sizeX, preload);
    printf("Feed:       %.1f B-scans/s for %d s (%d frames), %s output%s\n", rate, seconds, total,
           outputComplex ? "complex 7-plane" : "3-plane preview", record ? ", recorder copies on" : "");
    if (tileFrames > 0)
        printf("Tiles:      %d frames each, %d ms between tiles, handler restarted per tile\n",
               tileFrames, tileGapMs);
    printf("Threads:    %d DataProcessor workers, %d logical CPUs\n", NUM_OF_PROCESSORS,
           QThread::idealThreadCount());
    fflush(stdout);

    FrameTimes times(total);

    // ---- Threads, as in the MainWindow constructor. ----
    QThread threadHandler, threadProcessors, threadRawRecorder, threadRecorder;
    DataStreamHandler* handler = new DataStreamHandler;
    handler->moveToThread(&threadHandler);
    threadHandler.start();
    DataProcessors* processors = new DataProcessors;
    processors->moveToThread(&threadProcessors);
    threadProcessors.start();
    threadProcessors.setPriority(QThread::HighPriority);

    TimedView view;
    view.m_times = &times;
    const QStringList viewSize = parser.value(viewSizeOption).toLower().split('x');
    view.resize(viewSize.value(0).toInt(), viewSize.value(1).toInt());
    view.setWindowTitle("live_pipeline_benchmark");

    QObject::connect(handler, SIGNAL(DisplayDataReady(const float*,int,int)), &view,
                     SLOT(OnDataReady(const float*,int,int)),
                     Qt::ConnectionType(Qt::UniqueConnection | Qt::QueuedConnection));
    QObject::connect(handler, SIGNAL(ProcessingRequested(const qint16*,int,int,qlonglong)),
                     processors, SLOT(OnSourceDataAvailable(const qint16*,int,int,qlonglong)));
    QObject::connect(processors, SIGNAL(ProcessedDataAvailable(const float*,int,int,qlonglong, bool)),
                     handler, SLOT(OnFrameProcessed(const float*,int,int,qlonglong, bool)));

    // Stage timestamps; direct connections run in the emitting thread and only store a time.
    // Frames are indexed across tiles as (scan ID - 1) * tile frames + frame number.
    const int tf = tileFrames > 0 ? tileFrames : total;
    auto stamp = [tf, total](std::vector<std::atomic<qint64>>& stage, int frame, qlonglong scan) {
        const qlonglong k = (scan - 1) * tf + frame;
        if (frame >= 0 && k >= 0 && k < total)
            stage[size_t(k)] = NowNs();
    };
    QObject::connect(handler, &DataStreamHandler::SourceDataBufferReady,
                     [&times, stamp](const qint16*, int, int frame, qlonglong scan) {
                         stamp(times.copied, frame, scan);
                     });
    QObject::connect(processors, &DataProcessors::ProcessedDataAvailable,
                     [&times, stamp](const float*, int, int frame, qlonglong scan, bool) {
                         stamp(times.processed, frame, scan);
                     });
    QObject::connect(handler, &DataStreamHandler::ProcessedDataReady,
                     [&times, stamp](const float*, int, int frame, qlonglong scan, bool) {
                         stamp(times.handled, frame, scan);
                     });
    Feeder feeder(frames, rate, total, tileFrames, tileGapMs, &times);
    // Runs on the GUI thread right after RenderView::OnDataReady for the same frame. The display
    // signal carries no scan ID, so the frame is taken to belong to the tile being fed.
    std::vector<qint64> receiveLatencyMs;
    QObject::connect(handler, &DataStreamHandler::DisplayDataReady, &view,
                     [&view, &times, &receiveLatencyMs, &feeder, tf, total](const float*, int, int frame) {
                         const int k = feeder.m_tile * tf + frame;
                         if (k < 0 || k >= total || times.emitted[k] == 0)
                             return;
                         view.m_received = k;
                         receiveLatencyMs.push_back((NowNs() - times.emitted[k]) / 1000000);
                     }, Qt::QueuedConnection);

    RecorderStub rawRecorder, processedRecorder;
    QThread mapThreads[12];  // DataRecorder's PROCESSOR_THREAD_NUM pool
    QTemporaryDir mapDir(QDir::temp().absoluteFilePath("live_pipeline_benchmark_maps_XXXXXX"));
    if (record)
    {
        processedRecorder.m_maps = true;
        processedRecorder.m_info = info;
        foreach (const QString& key, QStringList() << "UseSurfaceFinding" << "SurfaceFinding3D"
                 << "SurfaceFindingDepth" << "SurfaceFindingOffset")
            processedRecorder.m_info[key] = Global::mSettingsGeneral[key];
        processedRecorder.m_frames = tf;
        processedRecorder.m_tileFrames = tf;
        processedRecorder.m_total = total;
        processedRecorder.m_times = &times;
        processedRecorder.m_view = &view;
        processedRecorder.m_mapThreads = mapThreads;
        processedRecorder.m_mapThreadCount = 12;
        for (QThread& t : mapThreads)
            t.start();
        processedRecorder.m_mapBase = QDir::toNativeSeparators(mapDir.filePath("benchmark_processed.nii"));
        nifti_1_header header = nifti_convert_nim2nhdr(spectral);
        header.datatype = DT_FLOAT;
        header.bitpix = 32;
        header.dim[1] = sizeX;
        header.dim[2] = sizeZ / 2;
        header.dim[3] = tf;
        processedRecorder.m_header = header;
        printf("Maps:       MapProcessor per tile, surface finding %s%s (depth %d, offset %d)\n",
               processedRecorder.m_info["UseSurfaceFinding"].toBool() ? "on" : "off",
               processedRecorder.m_info["SurfaceFinding3D"].toBool() ? " 3D" : " per B-scan",
               processedRecorder.m_info["SurfaceFindingDepth"].toInt(),
               processedRecorder.m_info["SurfaceFindingOffset"].toInt());
        fflush(stdout);
        rawRecorder.moveToThread(&threadRawRecorder);
        processedRecorder.moveToThread(&threadRecorder);
        threadRawRecorder.start();
        threadRecorder.start();
        QObject::connect(handler, SIGNAL(SourceDataBufferReady(const qint16*,int,int,qlonglong)),
                         &rawRecorder, SLOT(OnRaw(const qint16*,int,int,qlonglong)), Qt::QueuedConnection);
        QObject::connect(handler, SIGNAL(ProcessedDataReady(const float*,int,int,qlonglong,bool)),
                         &processedRecorder, SLOT(OnProcessed(const float*,int,int,qlonglong,bool)),
                         Qt::QueuedConnection);
    }

    // UpdateScanInfo, then OnScan's handler Start, from the GUI thread like the application.
    processors->SetDataInfo(info);
    handler->SetDataInfo(info);
    view.SetDataInfo(info);
    handler->SetSizeZ(sizeZ);
    processors->SetSpectralShaping(false, 0);
    handler->Start();
    view.show();
    QApplication::processEvents();

    QObject::connect(&feeder, SIGNAL(DataAvailable(const qint16*,int,int,qlonglong)), handler,
                     SLOT(OnSourceDataAvailable(const qint16*,int,int,qlonglong)), Qt::QueuedConnection);
    // MainWindow calls Stop() when the source stops and Start() from OnScan on the GUI thread.
    QObject::connect(&feeder, &Feeder::TileStarting, &view, [handler](int) {
        handler->Stop();
        handler->Start();
    }, Qt::BlockingQueuedConnection);

    // ---- Per-second report. ----
    printf("\n  t(s)  src/s  done/s shown/s paint/s |  behind newest source (ms):  raw-copy  processed"
           "  handled  painted | drops | paint ms | maps: filled/s overlays/s backlog\n");
    int lastEmitted = 0, lastPaints = 0, lastFilled = 0, lastOverlays = 0;
    size_t lastShown = 0, lastPaintCost = 0;
    int second = 0;
    std::atomic<int> processedCount(0);
    QObject::connect(handler, &DataStreamHandler::ProcessedDataReady,
                     [&processedCount](const float*, int, int, qlonglong, bool) { ++processedCount; });
    int lastProcessed = 0;

    auto newestStageLag = [&](std::vector<std::atomic<qint64>>& stage, int emitted) -> qint64 {
        // Age of the newest source frame that has reached this stage, relative to now.
        for (int k = emitted - 1; k >= 0 && k >= emitted - 20000; --k)
            if (stage[k] != 0)
                return (NowNs() - times.emitted[k]) / 1000000;
        return -1;
    };

    QTimer report;
    QObject::connect(&report, &QTimer::timeout, [&]() {
        ++second;
        const int emitted = feeder.m_emitted;
        const int processedNow = processedCount;
        const size_t shown = receiveLatencyMs.size();
        std::vector<double> paintCost(view.m_paintCostMs.begin() + lastPaintCost, view.m_paintCostMs.end());
        const qint64 paintedLag = view.m_painted >= 0 ? (NowNs() - times.emitted[view.m_painted]) / 1000000 : -1;
        const int filled = processedRecorder.m_filled, overlays = processedRecorder.m_overlays;
        printf("  %4d  %5d  %6d  %6d  %6d |  %33lld  %9lld  %7lld  %7lld | %5d | %4.1f/%4.1f |"
               "       %6d     %6d  %6d\n",
               second, emitted - lastEmitted, processedNow - lastProcessed, int(shown - lastShown),
               view.m_paints - lastPaints,
               newestStageLag(times.copied, emitted), newestStageLag(times.processed, emitted),
               newestStageLag(times.handled, emitted), paintedLag, g_overloaded.load(),
               Percentile(paintCost, 0.5), Percentile(paintCost, 1.0),
               filled - lastFilled, overlays - lastOverlays, filled - overlays);
        lastFilled = filled;
        lastOverlays = overlays;
        fflush(stdout);
        lastEmitted = emitted;
        lastProcessed = processedNow;
        lastShown = shown;
        lastPaints = view.m_paints;
        lastPaintCost = view.m_paintCostMs.size();
        if (feeder.isFinished() || !view.isVisible())
            app.quit();
    });
    report.start(1000);
    feeder.start(QThread::TimeCriticalPriority);
    app.exec();

    feeder.m_stop = true;
    feeder.wait();

    std::vector<double> lat(view.m_paintLatencyMs.begin(), view.m_paintLatencyMs.end());
    std::vector<double> processingMs;
    for (int k = 0; k < total; ++k)
        if (times.processed[k] && times.copied[k])
            processingMs.push_back((times.processed[k] - times.copied[k]) / 1e6);
    int processedFrames = 0;
    for (int k = 0; k < total; ++k)
        processedFrames += times.processed[k] != 0;
    printf("\nSummary over %d source frames:\n", feeder.m_emitted.load());
    printf("  processed %d (%.1f%%), dropped as 'overloaded' %d\n", processedFrames,
           100.0 * processedFrames / qMax(1, feeder.m_emitted.load()), g_overloaded.load());
    printf("  raw copy -> processed: median %.0f ms, p95 %.0f ms, max %.0f ms\n",
           Percentile(processingMs, 0.5), Percentile(processingMs, 0.95), Percentile(processingMs, 1.0));
    printf("  source -> painted:     median %.0f ms, p95 %.0f ms, max %.0f ms over %zu painted frames\n",
           Percentile(lat, 0.5), Percentile(lat, 0.95), Percentile(lat, 1.0), lat.size());
    if (record)
    {
        QMutexLocker lock(&processedRecorder.m_overlayMutex);
        const std::vector<double>& o = processedRecorder.m_overlayLatencyMs;
        printf("  source -> overlay:     median %.0f ms, p95 %.0f ms, max %.0f ms over %zu overlays\n",
               Percentile(o, 0.5), Percentile(o, 0.95), Percentile(o, 1.0), o.size());
    }
    printf("  paint cost:            median %.1f ms, max %.1f ms over %d paints\n",
           Percentile(view.m_paintCostMs, 0.5), Percentile(view.m_paintCostMs, 1.0), view.m_paints);
    fflush(stdout);
    // Skip teardown of hundreds of worker threads and the saved-settings write in ~Global.
    _exit(0);
}

#include "live_pipeline_benchmark.moc"

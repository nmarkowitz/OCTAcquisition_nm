/// @file DataRecorder.cpp
/// Implements raw/processed frame persistence and finite-volume completion signaling used by the
/// external TTL tile barrier in `MainWindow`.
// Declare the recorder implemented in this translation unit.
#include "DataRecorder.h"
// Retained temporary-directory support for legacy recording workflows.
#include <QTemporaryDir>
// Provide recorder diagnostics and generated filename output.
#include <QDebug>
// Provide NIfTI format constants such as datatype and file type identifiers.
#include "nifti1.h"
// Provide the C NIfTI I/O declarations used by associated writer classes.
#include "nifti1_io.h"
// Test whether optional focus files already exist.
#include <QFile>
// Read global scan mode and application settings.
#include "Global.h"
// Provide path metadata helpers retained by recording code.
#include <QFileInfo>
// Provide mathematical functions used by related recorder processing.
#include <math.h>
// Hold recorder/map ownership mutexes through exception-safe scopes.
#include <QMutexLocker>
// Provide surface-finding data types used by the mapping pipeline.
#include "surface_finder/SurfaceFind.h"
// Create and configure one asynchronous 3D map processor per scan ID.
#include "MapProcessor.h"
// Provide timestamp support retained by diagnostics and related output naming.
#include <QDateTime>
#include <QDir>
// Fit focus surfaces after a processed volume completes.
#include "DataProcessor.h"
// Retain volume-reading declarations used by associated recorder workflows.
#include "VolumeReader.h"

/// Removes the `temp` staging directory that holds `workingFilename` once nothing is left in it.
/// `rmdir` refuses a non-empty directory, so failed or in-progress files always stay.
void RemoveEmptyStagingDirectory(const QString& workingFilename)
{
    QDir().rmdir(QFileInfo(workingFilename).absolutePath());
}

/// Initializes deterministic recorder settings and starts every map-processing worker thread.
/// @param parent Optional Qt owner; the application normally moves this object to a recorder thread.
DataRecorder::DataRecorder(QObject *parent) : QObject(parent),
    m_nFrameCount(0),
    m_bCropping(false),
    m_bRecording(false),
    m_nSizeX(0),
    m_nSizeZ(0),
    m_nCropX0(0),
    m_nCropX1(0),
    m_nCropY0(0),
    m_nCropY1(0),
    m_nFrameTarget(0),
    m_bRawData(false),
    m_bSave12BitRaw(false),
    m_bCompressNifti(false),
    m_bNiftiFinalized(false),
    m_bOutputPending(false),
    m_bCloseSettlesOutput(false),
    m_bAllowOverwrite(false),
    m_nStartFrame(-1),
    m_nMinimumScanId(0),
    m_bEmitStopSignal(true),
    m_bDualSource(false),
    m_bOutputComplex(false),
    m_bOutputCombinedOnly(false),
    m_bOutput2DMapOnly(false),
    m_nVolumeDataSize(0),
    m_nAScanRepeats(1),
    m_nBScanRepeats(1),
    m_bUseSurfaceFinding(true),
    m_bSurfaceFinding3D(false),
    m_nSurfaceFindingDepth(70),
    m_nSurfaceFindingOffset(15),
    m_nOrientationMethod(0), // Histogram orientation until settings arrive.
    m_dOrientationKappa(0.0), // No depth-drift correction until settings arrive.
    m_bSaveBirefringence(false), // No birefringence map until settings arrive.
    m_dBirefringenceWavelengthUm(1.31), // Linc centre wavelength, um.
    m_bSaveSurfaceFinding(false),
    m_bSaveCropped3DVolume(false),
    m_dataFocus(NULL),
    m_dataFocus2(NULL),
    m_bSecondAngle(false),
    m_bSaveCroppedByFocus(false),
    m_bOutputFocus(false)
{
    // Queue physical writer closure through a signal so it runs with this object's thread affinity.
    connect(this, SIGNAL(StopRequested()), SLOT(DoClose()));
    // Start the fixed map-processing pool once; processors are assigned round-robin later.
    for (int i = 0; i < PROCESSOR_THREAD_NUM; i++)
        m_threadMapProcessor[i].start();
}

/// Stops output, joins every processing thread, and releases processors/focus arrays.
DataRecorder::~DataRecorder()
{
    // Stop accepting frames and request closure of any open file writer.
    Stop();
    // Ask every worker event loop to finish, then block until its thread has exited.
    for (int i = 0; i < PROCESSOR_THREAD_NUM; i++)
    {
        m_threadMapProcessor[i].quit();
        m_threadMapProcessor[i].wait();
    }
    // Schedule deletion of any per-scan processors still tracked at shutdown.
    ClearMapProcessors();
    // Delete the first-angle focus array when it was allocated.
    if (m_dataFocus)
        delete[] m_dataFocus;
    m_dataFocus = NULL;
    // Delete the second-angle focus array independently.
    if (m_dataFocus2)
        delete[] m_dataFocus2;
    m_dataFocus2 = NULL;
}

/// Schedules deletion of all per-scan map processors and empties the ownership map.
void DataRecorder::ClearMapProcessors()
{
    QList<qlonglong> keys = m_mapProcessors.keys(); // Snapshot avoids mutating while iterating keys.
    // Use each processor's owning thread event loop for safe QObject deletion.
    foreach (qlonglong n, keys)
        m_mapProcessors[n]->deleteLater();
    // Remove all scan-ID-to-pointer associations after scheduling deletion.
    m_mapProcessors.clear();
}

/// Loads raw voxel bytes from a NIfTI file after its fixed 352-byte header.
/// @param fn Input filename.
/// @param nBytes Number of payload bytes to copy.
/// @param buffer Caller-owned writable destination.
void LoadRawNifti(const QString& fn, int nBytes, void* buffer)
{
    FILE* fp = fopen(qPrintable(fn), "rb"); // C file handle opened in binary read mode.
    // A null handle means the optional focus file is unavailable; leave destination unchanged.
    if (fp)
    {
        // Skip the 348-byte NIfTI header plus four-byte extension marker used by this file layout.
        fseek(fp, 352, SEEK_SET);
        // Read the requested payload as one block into caller-owned memory.
        fread(buffer, nBytes, 1, fp);
        // Release the operating-system file handle.
        fclose(fp);
    }
}

/// Prepares output state, optionally loads focus data, and begins accepting frames.
/// NIfTI creation is deferred until the first accepted frame so zero-frame sessions leave no file.
void DataRecorder::Start()
{
    m_bRecording = false; // Become active only after every eager preparation step succeeds.
    m_nFrameCount = 0; // First accepted frame becomes output frame zero for this file.
    m_bNiftiFinalized = false; // A new session has not promoted a working file yet.
    m_strNiftiWorkingFilename.clear();

    // Main volume output is unnecessary for map-only processed recording, but raw data still writes.
    if (!m_bOutput2DMapOnly || m_bRawData)
    {
        // Packed 12-bit raw retains its existing eager writer because this fix targets NIfTI files.
        if (m_bRawData && m_bSave12BitRaw)
        {
            const bool opened = m_raw12BitWriter.Open(
                qPrintable(m_strFilename),
                m_nSizeX * m_nSizeZ * (m_bDualSource ? 2 : 1),
                m_nFrameTarget);
            if (!opened)
            {
                m_bRecording = false;
                emit Error(QString("Cannot open recording file for writing: %1")
                           .arg(m_strFilename));
                return;
            }
        }
        else
        {
            // Every NIfTI mode stages in `temp` so no partial output reaches the acquisition
            // root. Uncompressed files are promoted after close; compressed files remain here
            // through gzip creation.
            const QFileInfo finalFileInfo(m_strFilename);
            const QString workingDirectory = finalFileInfo.dir().filePath("temp");
            m_strNiftiWorkingFilename =
                QDir(workingDirectory).filePath(finalFileInfo.fileName());

            // The staging directory is created with the first frame's file and removed once empty.

            // Never overwrite an abandoned or concurrently active working file.
            if (QFile::exists(m_strNiftiWorkingFilename))
            {
                m_bRecording = false;
                emit Error(QString("Cannot start recording because an incomplete NIfTI file "
                                   "already exists: %1")
                           .arg(m_strNiftiWorkingFilename));
                return;
            }
        }
    }
    // Processed focus-relative cropping may reuse a focus map saved by an earlier acquisition.
    if (!m_bRawData && m_bSaveCroppedByFocus)
    {
        QString fn = (m_bSecondAngle?"e://focus2nd.nii":"e://focus.nii"); // Legacy focus path.
        // Allocate/load only when the selected focus file exists.
        if (QFile::exists(fn))
        {
            float* focus = NULL; // Newly allocated focus array to populate, if one is needed.
            // Create first-angle storage only once.
            if (!m_bSecondAngle && !m_dataFocus)
            {
                focus = m_dataFocus = new float[m_nSizeX*m_niftiHeader.dim[3]];
            }
            // Create second-angle storage independently only once.
            else if (m_bSecondAngle && !m_dataFocus2)
            {
                focus = m_dataFocus2 = new float[m_nSizeX*m_niftiHeader.dim[3]];
            }
            // Load exactly one X-by-frame focus plane into the new allocation.
            if (focus)
            {
                LoadRawNifti(fn, sizeof(float)*m_nSizeX*m_niftiHeader.dim[3], focus);
            }
        }
    }
    m_bOutputPending = true; // This session now owes exactly one OutputSettled signal.
    m_bRecording = true; // Permit `WriteFrame()` to send data to the selected writer.
}

/// Stops accepting frames, updates final metadata, and requests asynchronous writer closure.
void DataRecorder::Stop()
{
    // The first Stop() of a session settles its output: now when no writer is open (zero frames,
    // map-only), otherwise in DoClose() once the writer is closed and the file published or queued.
    const bool settlesOutput = m_bOutputPending.exchange(false);
    const bool writerOpen = m_niftiWriter.IsOpen() || m_raw12BitWriter.IsOpen();
    if (settlesOutput && writerOpen)
        m_bCloseSettlesOutput = true;

    // Finalize the recorded frame dimension before closing an open NIfTI file.
    if (m_niftiWriter.IsOpen())
    {
        NiftiHeader h; // Temporary copy of the writer's current header.
        // Read, update, and write back the actual number of frames received.
        m_niftiWriter.GetHeader(&h);
        h.dim[3] = m_nFrameCount;
        m_niftiWriter.UpdateHeader(h);

//        if (m_nAScanRepeats == 1 && m_nBScanRepeats == 1)
//        {
//            NiftiHeader h;
//            m_niftiWriter.GetHeader(&h);
//            h.dim[3] = m_nFrameCount;
//            m_niftiWriter.UpdateHeader(h);
//        }
//        //    m_niftiWriter.Close();
        // Queue `DoClose()` so writer shutdown occurs on this QObject's worker thread.
        emit StopRequested();
    }
    // Packed raw output has no NIfTI header update but still requires queued closure.
    else if (m_raw12BitWriter.IsOpen())
    {
        emit StopRequested();
    }
    // Fit and save the focus surface after a processed recording that requested focus output.
    if (m_bOutputFocus && !m_bRawData && m_nFrameCount > 0)
    {
        float* focus = m_bSecondAngle?m_dataFocus2:m_dataFocus; // Selected angle's focus plane.
        DataProcessor ps; // Local processing helper used only for Y-direction surface fitting.
        // Replace raw focus samples with the fitted focus trajectory in the same allocation.
        ps.FocusFittingOnY(focus, m_nSizeX, m_niftiHeader.dim[3], focus);
        // Update slice data in the main output before it is closed by the queued request.
        m_niftiWriter.UpdateSliceData(focus, 1, 0);
        // save the focus
        NiftiWriter w; // Independent writer for the standalone 2D focus file.
        NiftiHeader h2 = m_niftiHeader; // Header copy reshaped from volume to 2D focus plane.
        // Express the focus output as a two-dimensional X-by-frame image.
        h2.dim[0] = 2;
        h2.dim[1] = m_nSizeX;
        h2.dim[2] = h2.dim[3];
        h2.dim[3] = 1;
        QString fn; // Focus output path, selected below by acquisition angle.
        fn = (m_bSecondAngle?"e://focus2nd.nii":"e://focus.nii");
        // Convert separators to the Windows form expected by the legacy writer path.
        fn.replace("/", "\\");
        // Write the complete focus plane as one float block, then close the independent file.
        w.Open(qPrintable(fn), h2);
        w.WriteDataBlock(focus, h2.dim[1]*h2.dim[2]*sizeof(float), 0);
        w.Close();
        qDebug() << fn;
    }
    m_bRecording = false; // Reject later queued frames for this completed recorder session.

    if (settlesOutput && !writerOpen)
        emit OutputSettled(m_strFilename, m_nFrameCount);
}

/// Closes both writer implementations; calling close on an unused writer is harmless.
void DataRecorder::DoClose()
{
    // Report the closed session as settled on every exit path below, after any compression hand-off.
    struct OutputSettledNotifier
    {
        DataRecorder* recorder;
        bool active;
        QString filename;
        qlonglong frames;
        ~OutputSettledNotifier()
        {
            if (active)
                emit recorder->OutputSettled(filename, frames);
        }
    } settled{this, m_bCloseSettlesOutput.exchange(false), m_strFilename, m_nFrameCount};

    const bool closedNifti = m_niftiWriter.IsOpen(); // True only for a main `.nii` writer.
    const QString closedFileName = m_strFilename; // Stable path before the next tile reconfigures us.
    const bool closedRawData = m_bRawData; // Routes compression completion to the raw/processed handler.
    const long long closedFrameCount = m_nFrameCount; // Determines whether any usable payload exists.
    m_bNiftiFinalized = false;
    // Close the NIfTI writer when it owns the main output path.
    m_niftiWriter.Close();
    // Close the packed raw writer when it owns the main output path.
    m_raw12BitWriter.Close();

    if (!closedNifti)
        return;

    // A writer opens only after a frame arrives, but retain this guard against future regressions.
    if (closedFrameCount <= 0)
    {
        QFile::remove(m_strNiftiWorkingFilename);
        RemoveEmptyStagingDirectory(m_strNiftiWorkingFilename);
        return;
    }

    if (m_bCompressNifti)
    {
        const QString compressedFileName = closedFileName + ".gz";
        // Recheck immediately before queueing compression to protect against a late collision.
        if (QFile::exists(compressedFileName))
        {
            emit Error(QString("Could not compress recording because the destination already "
                               "exists: %1. The completed NIfTI remains in %2")
                       .arg(compressedFileName, m_strNiftiWorkingFilename));
            return;
        }

        m_bNiftiFinalized = true;
        // Neither the source `.nii` nor the `.nii.gz.part` file enters the acquisition directory.
        emit NiftiFileReadyForCompression(
            m_strNiftiWorkingFilename, compressedFileName, closedRawData);
        return;
    }

    // Normal uncompressed recording must never replace a file that appeared after Record check.
    if (QFile::exists(closedFileName))
    {
        if (!m_bAllowOverwrite || !QFile::remove(closedFileName))
        {
            emit Error(QString("Could not finalize recording because the destination already "
                               "exists: %1. The completed data remains in %2")
                       .arg(closedFileName, m_strNiftiWorkingFilename));
            return;
        }
    }

    if (!QFile::rename(m_strNiftiWorkingFilename, closedFileName))
    {
        emit Error(QString("Could not finalize recording file %1. The completed data remains in %2")
                   .arg(closedFileName, m_strNiftiWorkingFilename));
        return;
    }

    m_bNiftiFinalized = true;
    RemoveEmptyStagingDirectory(m_strNiftiWorkingFilename);
}

// The following fully commented legacy implementation previously wrote AIP/MIP and polarization
// maps directly from DataRecorder. It is not compiled; active map output now belongs to MapProcessor.
//void DataRecorder::WriteProcessedMaps()
//{
//    if (m_nAScanRepeats > 1 || m_nBScanRepeats > 1)
//        return;

//    QStringList filenames;
//    QString fn = m_strFilename;
//    fn.replace(".nii", "_aip.nii");
//    NiftiHeader h;
//    m_mapWriter.InitializeHeader(&h, NIFTI_FTYPE_NIFTI1_1);
//    h.datatype = DT_FLOAT;
//    h.dim[0] = 3;
//    h.dim[1] = m_nSizeX;
//    h.dim[2] = m_nFrameCount;
//    h.dim[3] = 1;
//    h.pixdim[0] = 3;
//    h.pixdim[1] = m_niftiHeader.pixdim[1];
//    h.pixdim[2] = m_niftiHeader.pixdim[3];
//    h.pixdim[3] = m_niftiHeader.pixdim[2];
//    if (!m_mapWriter.Open(qPrintable(fn), h))
//    {
//        emit Error("Can not open file to save");
//        qDebug() << "Can not open file to save AIP map";
//    }
//    else
//    {
//        m_mapWriter.WriteDataBlock(m_dataAIP, m_nSizeX*m_nFrameCount*sizeof(float));
//        m_mapWriter.Close();
//        filenames << fn;
//    }
//    fn = m_strFilename;
//    fn.replace(".nii", "_mip.nii");
//    if (!m_mapWriter.Open(qPrintable(fn), h))
//    {
//        emit Error("Can not open file to save");
//        qDebug() << "Can not open file to save MIP map";
//    }
//    else
//    {
//        m_mapWriter.WriteDataBlock(m_dataMIP, m_nSizeX*m_nFrameCount*sizeof(float));
//        m_mapWriter.Close();
//        filenames << fn;
//    }

//    if (m_bDualSource)
//    {
//        fn = m_strFilename;
//        fn.replace(".nii", "_retardance.nii");
//        if (!m_mapWriter.Open(qPrintable(fn), h))
//        {
//            emit Error("Can not open file to save");
//            qDebug() << "Can not open file to save retardance map";
//        }
//        else
//        {
//            m_mapWriter.WriteDataBlock(m_dataRetardance, m_nSizeX*m_nFrameCount*sizeof(float));
//            m_mapWriter.Close();
//            filenames << fn;
//        }

//        fn = m_strFilename;
//        fn.replace(".nii", "_orientation.nii");
//        if (!m_mapWriter.Open(qPrintable(fn), h))
//        {
//            emit Error("Can not open file to save");
//            qDebug() << "Can not open file to save retardance map";
//        }
//        else
//        {
//            m_mapWriter.WriteDataBlock(m_dataOrientation, m_nSizeX*m_nFrameCount*sizeof(float));
//            m_mapWriter.Close();
//            filenames << fn;
//        }
//    }
//    if (!filenames.isEmpty())
//        emit MapsSaved(filenames);
//}

/// Accepts one handler-owned raw frame and writes it when it falls inside the configured window.
/// @param buffer Non-owning signed-16-bit raw sample array.
/// @param nSize Number of raw samples in `buffer`.
/// @param frame_number Absolute source frame sequence.
/// @param scan_id Scan correlation identifier; raw writing does not otherwise use it.
void DataRecorder::OnSourceDataAvailable(const qint16* buffer, int nSize, int frame_number, qlonglong scan_id)
{
//    if (frame_number > 600)
//        qDebug() << "raw " << frame_number;
    // Ignore frames from an earlier scan and frames emitted before Record's starting position.
    if (IsCurrentScan(scan_id) && frame_number >= m_nStartFrame)
    {
        // A non-positive target is open-ended; otherwise accept only the finite target window.
        if (m_nFrameTarget <= 0 || (frame_number-m_nStartFrame) < m_nFrameTarget)
            // Convert sample count to bytes and rebase the absolute frame number to file index zero.
            WriteFrame((const char*)buffer, nSize*sizeof(qint16), frame_number-m_nStartFrame);
    }
}

/// Routes one processed 3D frame into the `MapProcessor` associated with its scan ID.
/// @param data Non-owning processed floating-point frame.
/// @param data_size Number of floats available at `data`.
/// @param frame_number Absolute source-frame sequence represented by this data.
/// @param scan_id Identifier used to find or create the correct per-volume processor.
/// @param second_angle True when this frame belongs to the secondary acquisition angle.
void DataRecorder::FillBuffer(const float *data, int data_size, int frame_number, qlonglong scan_id, bool second_angle)
{
    static qlonglong ncounter = 0; // Persistent round-robin assignment counter for worker threads.
    QMutexLocker locker(&m_mutex); // Protect processor creation, lookup, and frame submission.
    // Create exactly one processor the first time a frame from this scan identifier arrives.
    if (!m_mapProcessors.contains(scan_id))
    {
        MapProcessor* mp = new MapProcessor; // QObject worker owned indirectly by the processor map.
        // Distribute successive scan processors across the fixed 12-thread pool.
        mp->moveToThread(&(m_threadMapProcessor[(ncounter++)%PROCESSOR_THREAD_NUM]));
        // Copy every processing/layout option before allocation because it determines buffer shape.
        mp->m_bOutputCombinedOnly = m_bOutputCombinedOnly;
        mp->m_bUseSurfaceFinding = m_bUseSurfaceFinding;
        mp->m_bSurfaceFinding3D = m_bSurfaceFinding3D;
        mp->m_nSurfaceFindingDepth = m_nSurfaceFindingDepth;
        mp->m_nSurfaceFindingOffset = m_nSurfaceFindingOffset;
        // Orientation map method and its depth-drift correction.
        mp->m_nOrientationMethod = m_nOrientationMethod;
        mp->m_dOrientationKappa = m_dOrientationKappa;
        // Optional birefringence map fitted from the retardance in the en-face window.
        mp->m_bSaveBirefringence = m_bSaveBirefringence;
        mp->m_dBirefringenceWavelengthUm = m_dBirefringenceWavelengthUm;
        mp->m_bSaveSurfaceFinding = m_bSaveSurfaceFinding;
        mp->m_bSaveCropped3DVolume = m_bSaveCropped3DVolume;
        mp->m_bOutputComplex = m_bOutputComplex;
        mp->m_bDualSource = m_bDualSource;
        // Call allocate AFTER above settings
        // Allocate complete-volume/map storage using the now-populated settings.
        mp->Allocate(m_nSizeX, m_nFrameTarget, m_nSizeZ, data_size);
        // Queue completion/error/map/surface results back to this recorder and its consumers.
        connect(mp, SIGNAL(VolumeProcessed(qlonglong)), SLOT(OnVolumeProcessed(qlonglong)), Qt::QueuedConnection);
        connect(mp, SIGNAL(Error(QString)), SIGNAL(Error(QString)));
        connect(mp, SIGNAL(MapsSaved(QStringList,qlonglong)), SIGNAL(MapsSaved(QStringList)));
        connect(mp, SIGNAL(MapsSaved(QStringList,qlonglong)), SLOT(OnMapSaved(QStringList,qlonglong))); //, Qt::QueuedConnection);
        //connect(mp, SIGNAL(SurfaceFindingDataAvailable(const float*,int,int,int)), SIGNAL(SurfaceFindingDataAvailable(const float*,int,int,int)));
        connect(mp, SIGNAL(SurfaceFindingDataAvailable(QVector<float>,int,int,int)),
                SIGNAL(SurfaceFindingDataAvailable(QVector<float>,int,int,int)));
        m_mapProcessors[scan_id] = mp; // Establish ownership/lookup before asynchronous work begins.
        mp->m_scanId = scan_id; // Preserve correlation in completion callbacks.
        mp->m_strFilename = m_strFilename; // Base filename used for derived output maps.
        mp->m_niftiHeader = m_niftiHeader; // Geometry/datatype template for derived files.
        // call this last:
        // Supply full dataset metadata and the selected angle's optional focus array last.
        mp->SetFocusSettings(m_mapDatasetInfo, m_bSecondAngle?m_dataFocus2:m_dataFocus);
        mp->setProperty("SecondAngle", second_angle); // Dynamic Qt property used by map output logic.
        qDebug() << "active map processors:" << m_mapProcessors.count();
    }
    MapProcessor* mp = m_mapProcessors[scan_id]; // Existing or newly created processor for this scan.

    // Rebase the absolute source frame and copy its data into the processor's volume storage.
    mp->FillFrame(frame_number-m_nStartFrame, data);
}

int DataRecorder::PendingMapProcessorCount()
{
    QMutexLocker locker(&m_mutex);
    return m_mapProcessors.size();
}

/// Releases the `MapProcessor` after it announces whole-volume processing completion.
/// @param scan_id Identifier of the processor/volume that completed.
void DataRecorder::OnVolumeProcessed(qlonglong scan_id)
{  
    // put processor to write queue
    QMutexLocker locker(&m_mutex); // Protect map lookup/removal against frame and save callbacks.
    // Ignore duplicate/late completion for a processor already removed.
    if (m_mapProcessors.contains(scan_id))
    {
        // m_processorWriteQueue << m_mapProcessors[scan_id];
        // if (m_processorWriteQueue.size() == 1)
        //     ProcessMapWriteQueue();
        m_mapProcessors[scan_id]->deleteLater();
        m_mapProcessors.remove(scan_id);
    }
}

/// Starts derived-map writing for the first processor in the legacy serialization queue.
void DataRecorder::ProcessMapWriteQueue()
{
    // Do nothing when no processor is awaiting map output.
    if (!m_processorWriteQueue.isEmpty())
    {
        MapProcessor* mp = m_processorWriteQueue.first(); // Non-owning pointer still tracked in map.
        // Ask that processor to synchronously/queued-write its completed derived maps.
        mp->WriteProcessedMaps();
    }
}

/// Removes a processor from map-write ownership after its files have been saved.
/// @param filenames Derived paths already relayed through `MapsSaved`; unused locally.
/// @param scan_id Identifier locating the processor that produced those files.
void DataRecorder::OnMapSaved(const QStringList &filenames, qlonglong scan_id)
{
    Q_UNUSED(filenames); // The signal-to-signal connection publishes names to outside consumers.

    QMutexLocker locker(&m_mutex); // Serialize queue/map cleanup with all processor callbacks.
    // release the processor
    if (m_mapProcessors.contains(scan_id))
    {
        // Remove this processor from the legacy serialization queue and start the next one.
        m_processorWriteQueue.removeOne(m_mapProcessors[scan_id]);
        ProcessMapWriteQueue();

        // Schedule QObject destruction on its worker thread, then remove the ownership entry.
        m_mapProcessors[scan_id]->deleteLater();
        m_mapProcessors.remove(scan_id);
        qDebug() << "************** map saved" << scan_id << "left" << m_processorWriteQueue.size(); // << QDateTime::currentDateTime();
    }
}

/// Accepts one processed frame, optionally feeds 3D mapping, and writes selected output planes.
/// @param buffer Non-owning processed float array copied and retained by `DataStreamHandler`.
/// @param nSize Number of floats in the complete processed layout.
/// @param frame_number Absolute source-frame sequence represented by this result.
/// @param scan_id Scan identifier used by per-volume map processing.
/// @param second_angle True when this result came from the secondary acquisition angle.
void DataRecorder::OnProcessedDataAvailable(const float *buffer, int nSize, int frame_number, qlonglong scan_id, bool second_angle)
{
//    qDebug() << "processed" << frame_number << m_nStartFrame;
    // Ignore processed frames from an earlier scan (still draining from the processors when the
    // next scan starts) and frames before this recording session's selected start frame.
    if (IsCurrentScan(scan_id) && frame_number >= m_nStartFrame)
    {
        int nBlocks = (m_bOutputCombinedOnly?5:7); // Plane count in the selected dual-source layout.
        qlonglong datasize = m_bDualSource?(nSize/nBlocks):nSize; // Default floats written per frame.
    //    qDebug() << datasize;
//        if (m_nBScanRepeats > 1)
//            datasize /= m_nBScanRepeats;
        // Accept open-ended output or frames that remain inside the finite target window.
        if (m_nFrameTarget <= 0 || (frame_number-m_nStartFrame) < m_nFrameTarget)
        {
            // buffer data
            // Feed all processed 3D frames into derived-map/surface processing.
            if (Global::ptr()->GetScanMode() == Global::Mode3D && !m_bRawData)
            {
                FillBuffer(buffer, nSize, frame_number, scan_id, second_angle);
            }

            // Complex output writes the complex planes located after the initial processed blocks.
            if (m_bOutputComplex)
            {
                datasize = m_bDualSource?(4*nSize/nBlocks):(2*nSize/3); // Complex floats to write.
                int offset = m_bDualSource?(3*nSize/nBlocks):(nSize/3); // First complex float index.
                // Rebase source frame to file index and convert float count to bytes.
                WriteFrame((const char*)(buffer + offset), datasize*sizeof(float), frame_number - m_nStartFrame);
            }
            else
            {
                // Non-3D dual-source output uses one third of its processed composite layout.
                if (Global::ptr()->GetScanMode() != Global::Mode3D)
                    datasize = m_bDualSource?(nSize/3):nSize;
                // Write intensity/standard processed data from the start of the buffer.
                WriteFrame((const char*)(buffer), datasize*sizeof(float), frame_number - m_nStartFrame);
            }
            //    qDebug() << frame_number << "saved";
        }
    }
}

bool DataRecorder::OpenNiftiWriterForFirstFrame()
{
    if (m_niftiWriter.IsOpen())
        return true;

    const QString publishedFilename = m_bCompressNifti
        ? m_strFilename + ".gz" : m_strFilename;
    if ((!m_bAllowOverwrite && QFile::exists(publishedFilename)) ||
        QFile::exists(m_strNiftiWorkingFilename))
    {
        m_bRecording = false;
        emit Error(QString("Cannot create recording because an output file already exists: %1")
                   .arg(QFile::exists(m_strNiftiWorkingFilename)
                            ? m_strNiftiWorkingFilename : publishedFilename));
        return false;
    }

    const QString workingDirectory = QFileInfo(m_strNiftiWorkingFilename).absolutePath();
    if (!QDir().mkpath(workingDirectory))
    {
        m_bRecording = false;
        emit Error(QString("Cannot create the incomplete-recording directory: %1")
                   .arg(workingDirectory));
        return false;
    }

    bool opened = m_niftiWriter.Open(qPrintable(m_strNiftiWorkingFilename), m_niftiHeader);
    // Another recorder or the compressor may remove the empty `temp` just after mkpath; retry once.
    if (!opened && !QDir(workingDirectory).exists())
    {
        m_niftiWriter.Close();
        QFile::remove(m_strNiftiWorkingFilename);
        opened = QDir().mkpath(workingDirectory) &&
                 m_niftiWriter.Open(qPrintable(m_strNiftiWorkingFilename), m_niftiHeader);
    }
    if (!opened)
    {
        // The NIfTI library can leave a header-sized file behind when opening fails.
        m_niftiWriter.Close();
        QFile::remove(m_strNiftiWorkingFilename);
        m_bRecording = false;
        emit Error(QString("Cannot open transactional NIfTI file for writing: %1")
                   .arg(m_strNiftiWorkingFilename));
        return false;
    }
    return true;
}

/// Writes one accepted frame and stops/signals when the configured finite target is reached.
/// @param buffer Non-owning byte view of raw or processed frame data.
/// @param nFrameSizeInBytes Number of bytes to write for this frame.
/// @param nframe Zero-based output frame index supplied to random-access writers.
void DataRecorder::WriteFrame(const char* buffer, int nFrameSizeInBytes, int nframe)
{
    // Drop queued frames after `Stop()` has closed this recorder session.
    if (!m_bRecording)
        return;

    const bool writesMainNifti =
        (!m_bOutput2DMapOnly || m_bRawData) &&
        !(m_bRawData && m_bSave12BitRaw);
    // Defer creating even the temporary NIfTI until a real frame is ready to be persisted.
    if (writesMainNifti && !OpenNiftiWriterForFirstFrame())
        return;

    // Cropped direct writing is disabled in this legacy branch; crop products use MapProcessor.
    if (m_bCropping)
    {
        // int length = m_nCropX1-m_nCropX0+1;
        // for (int i = m_nCropY0; i <= m_nCropY1; i++)
        // {
        //   m_niftiWriter.WriteDataBlock(buffer + (i*m_nSizeX+m_nCropX0)*bytesPerPixel, bytesPerPixel*length);
        // }
    }
    else
    {
        // Skip the main processed volume only for map-only mode; raw output always writes.
        if (!m_bOutput2DMapOnly || m_bRawData)
        {
            // Select packed 12-bit raw output when requested; otherwise use NIfTI block writing.
            if (m_bRawData && m_bSave12BitRaw)
                m_raw12BitWriter.WriteFrameData(buffer, nframe);
            else
                m_niftiWriter.WriteDataBlock(buffer, nFrameSizeInBytes, nframe);
        }

        // Copy the first X-row of this frame into the selected angle's focus plane.
        if (m_bOutputFocus)
            memcpy((m_bSecondAngle?m_dataFocus2:m_dataFocus) + nframe*m_nSizeX, buffer, sizeof(float)*m_nSizeX);
    }
    m_nFrameCount++; // Count every accepted frame even when map-only mode suppressed main output.

    // Finalize the recorder immediately after writing the last requested finite-volume frame.
    if (m_nFrameTarget > 0 && m_nFrameCount >= m_nFrameTarget)
    {    
        // if (m_bOutput2DMapOnly)
        //     QThread::msleep(1000);

        // Update metadata, close writers asynchronously, fit focus data, and reject later frames.
        Stop();

        // Notify processed-volume consumers after the last 3D processed frame is accepted.
        if (!m_bRawData && Global::ptr()->GetScanMode() == Global::Mode3D) // && !m_bOutputComplex)
        {
            // With compression enabled, the background worker publishes the final `.nii.gz` path.
            if (m_bOutput2DMapOnly || (m_bNiftiFinalized && !m_bCompressNifti))
                emit Processed3DDataSaved(m_strFilename);
        }
        // AutoStop3D currently gates the generic completion signal used by MainWindow's barrier.
        if (m_bEmitStopSignal)
            emit Stopped();
        // Publish raw file completion independently of the generic Stopped signal.
        if (m_bRawData &&
            ((m_bSave12BitRaw && QFile::exists(m_strFilename)) ||
             (m_bNiftiFinalized && !m_bCompressNifti)))
            emit RawDataSaved(m_strFilename);
    }
}

/// Converts the current recording settings into writer flags, frame targets, and a NIfTI header.
/// @param map Complete acquisition/recording settings snapshot built by MainWindow.
void DataRecorder::SetDataInfo(const QVariantMap &map)
{
    int nScanMode = Global::ptr()->GetScanMode(); // Authoritative scan mode for output layout.
    m_bCropping = map.contains("Cropping"); // Presence of crop map activates the legacy crop branch.
    m_bRawData = map["RawData"].toBool(); // Select raw source versus processed handler input.
    m_bSave12BitRaw = map["Save12BitRaw"].toBool(); // Select packed raw writer.
    m_bCompressNifti = map.value("Compression", false).toBool(); // Optional post-close gzip worker.
    m_bAllowOverwrite = map.value("OverwriteOutput", false).toBool(); // Internal cache-only replacement.
    m_bOutputFocus = (!m_bRawData && map["OutputFocus"].toBool()); // Focus is processed-only.
    m_nSizeX = map["SizeX"].toInt(); // Requested lateral width before repeat reshaping.
    m_nAScanRepeats = map["AScanAveraging"].toInt(); // A-scan repeat dimension.
    // Repeated A-scans are stored as the frame's effective X dimension in this layout.
    if (m_nAScanRepeats > 1)
        m_nSizeX = m_nAScanRepeats;
    // Normalize B-scan repeat count to at least one.
    if (map["BScanAveraging"].toInt() > 1)
        m_nBScanRepeats = map["BScanAveraging"].toInt();
    else
        m_nBScanRepeats = 1;
//    if (m_nBScanRepeats > 1 && m_bRawData)
//        m_nSizeX *= m_nBScanRepeats;
    m_nSizeZ = map["SizeZ"].toInt(); // Raw spectral/depth samples per A-line.
    m_strFilename = map["Filename"].toString(); // Destination path for the upcoming file.
    m_bDualSource = map["DualSource"].toBool(); // Select one- versus two-channel layout.
    m_bOutputCombinedOnly = map["OutputCombinedOnly"].toBool(); // Select five- versus seven-block layout.
    m_bEmitStopSignal = true; // Non-3D modes always announce finite target completion.
    // In 3D, mirror the GUI's "Stop recording after N volumes"/AutoStop3D option.
    if (nScanMode == Global::Mode3D)
        m_bEmitStopSignal = map["AutoStop3D"].toBool();

    m_bOutputComplex = map["SaveComplexData"].toBool(); // Select complex processed planes.
    m_bSaveCropped3DVolume = map["SaveCroppedVolume"].toBool(); // MapProcessor crop request.
    m_bOutput2DMapOnly = false; // Default to writing the main volume as well as maps.
    // Enable map-only output only for 3D mode when explicitly selected.
    if (nScanMode == Global::Mode3D)
        m_bOutput2DMapOnly = map["Save2DMapOnly"].toBool();

    m_bSaveCroppedByFocus = map["SaveCroppedVolumeFocus"].toBool(); // Focus-relative crop request.
    // Any cropped-volume mode routes output through MapProcessor rather than the main volume writer.
    if (m_bSaveCropped3DVolume || m_bSaveCroppedByFocus || map["SaveCroppedVolumeFixed"].toBool())
        m_bOutput2DMapOnly = true;

    m_bSecondAngle = map["SecondAngle"].toBool(); // Select focus storage/output for angle two.

    m_nFrameTarget = map["FrameTarget"].toInt(); // Generic explicit target before 3D override.
    // 3D recording derives its finite frame count from Y size and averaging geometry.
    if (nScanMode == Global::Mode3D)
    {
        m_nFrameTarget = map["SizeY"].toInt()*m_nBScanRepeats;
        // Repeated A-scans use one stored frame for every original X/Y position.
        if (m_nAScanRepeats > 1){
            m_nFrameTarget = map["SizeY"].toInt()*map["SizeX"].toInt();
        }
    }

    m_bUseSurfaceFinding = map["UseSurfaceFinding"].toBool(); // Enable detection in MapProcessor.
    m_bSurfaceFinding3D = map["SurfaceFinding3D"].toBool(); // Whole-tile instead of per-B-scan detection.
    m_nSurfaceFindingDepth = map["SurfaceFindingDepth"].toInt(); // Axial search depth.
    m_nSurfaceFindingOffset = map["SurfaceFindingOffset"].toInt(); // Offset from detected surface.
    m_nOrientationMethod = map.value("OrientationMethod", 0).toInt(); // 0 = histogram, 1 = circular mean.
    m_dOrientationKappa = map.value("OrientationKappa", 0.0).toDouble(); // Depth drift, degrees per pixel.
    m_bSaveBirefringence = map.value("SaveBirefringence", true).toBool(); // Write _biref.nii; on unless turned off.
    m_dBirefringenceWavelengthUm = map.value("BirefringenceWavelengthUm", 1.31).toDouble(); // Fit wavelength, um.
    m_bSaveSurfaceFinding = map["SaveSurfaceFinding"].toBool(); // Persist detected surface results.

    // Begin with a standard single-file NIfTI-1 header supplied by the writer helper.
    m_niftiWriter.InitializeHeader(&m_niftiHeader, NIFTI_FTYPE_NIFTI1_1);
    m_niftiHeader.datatype = m_bRawData?DT_UINT16:DT_FLOAT; // Raw unsigned 16-bit or processed float.
    // Describe the default output as a three-dimensional volume.
    m_niftiHeader.dim[0] = 3;
    m_niftiHeader.dim[1] = m_bRawData?m_nSizeZ:m_nSizeX;
    m_niftiHeader.dim[2] = m_bRawData?m_nSizeX:(m_nSizeZ/2);
    m_niftiHeader.dim[3] = m_nFrameTarget;
    m_niftiHeader.dim[4] = 1;
    m_niftiHeader.dim[5] = 1;
    // Add a fourth dimension when repeated B-scans must remain independently addressable.
    if (m_nBScanRepeats > 1)
    {
        m_niftiHeader.dim[0] = 4;
        m_niftiHeader.dim[3] = m_nBScanRepeats;
        m_niftiHeader.dim[4] = map["SizeY"].toInt();
    }
    // Alternatively represent repeated A-scans as an explicit fourth dimension.
    else if (m_nAScanRepeats > 1)
    {
        m_niftiHeader.dim[0] = 4;
        m_niftiHeader.dim[3] = map["SizeX"].toInt();;
        m_niftiHeader.dim[4] = map["SizeY"].toInt();
    }
    m_niftiHeader.pixdim[0] = 3; // NIfTI qfac/dimension metadata retained by existing format logic.
    // Convert GUI pixel spacing from micrometres to millimetres for NIfTI metadata.
    m_niftiHeader.pixdim[1] = map["PixelSizeX"].toFloat()/1000;
    m_niftiHeader.pixdim[2] = map["PixelSizeZ"].toFloat()/1000;
    m_niftiHeader.pixdim[3] = (nScanMode == Global::Mode3D?map["PixelSizeY"].toFloat()/1000:m_niftiHeader.pixdim[2]);

    // Complex processed output concatenates two planes per source along dimension 1.
    if (!m_bRawData && m_bOutputComplex)
    {
        m_niftiHeader.dim[1] = m_nSizeX*(m_bDualSource?4:2);
    }
    //For dual channel we actually have double the data. Niftread will return all the data rather than half (JG 8/19/26)
    if (m_bDualSource && m_bRawData && !m_bOutputComplex && !m_bOutputCombinedOnly)
    {
        m_niftiHeader.dim[2] *= 2;
    }
    // Replace output X/Y dimensions with the inclusive crop rectangle when present.
    if (m_bCropping)
    {
        qDebug() << "cropping";
        QVariantMap crop = map["Cropping"].toMap(); // Nested crop coordinate map.
        m_nCropX0 = crop["CropX0"].toInt();
        m_nCropX1 = crop["CropX1"].toInt();
        m_nCropY0 = crop["CropY0"].toInt();
        m_nCropY1 = crop["CropY1"].toInt();
        m_niftiHeader.dim[1] = m_nCropX1 - m_nCropX0 + 1;
        m_niftiHeader.dim[2] = m_nCropY1 - m_nCropY0 + 1;
    }

    // Recreate the selected angle's focus plane for the current X-by-frame dimensions.
    if (m_bOutputFocus)
    {
        // Allocate second-angle focus storage without disturbing first-angle data.
        if (m_bSecondAngle)
        {
            if (m_dataFocus2)
                delete[] m_dataFocus2;
            m_dataFocus2 = new float[m_nSizeX*m_niftiHeader.dim[3]];
        }
        else
        {
            // Allocate first-angle focus storage when recording the primary angle.
            if (m_dataFocus)
                delete[] m_dataFocus;
            m_dataFocus = new float[m_nSizeX*m_niftiHeader.dim[3]];
        }
    }

    // Empty legacy placeholder retained for formerly separate 3D setup.
    if (nScanMode == Global::Mode3D)
    {
    }

    // Preserve the complete settings snapshot for any lazily created MapProcessor.
    m_mapDatasetInfo = map;
}


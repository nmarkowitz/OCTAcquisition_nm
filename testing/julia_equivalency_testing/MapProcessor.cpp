/// @file MapProcessor.cpp
/// Converts a complete processed three-dimensional optical coherence tomography (OCT) volume
/// into en-face maps and optional cropped products, then writes those products as float NIfTI-1
/// files. `DataRecorder` creates one `MapProcessor` per scan identifier, moves it to a dedicated
/// worker thread, copies each processed B-scan through `FillFrame()`, and supplies all output
/// settings before the first queued frame is processed. Each frame contributes one row to the
/// volume-wide maps. After the final frame, this object writes the requested files, publishes
/// their paths, and tells `DataRecorder` that the volume has completed.

// julia_equivalency_testing copy of src/MapProcessor.cpp. With m_bJuliaMaps set, ProcessFrame()
// runs the post-FFT processing of PSOCTRec-linc-human-system extract_psoct_metrics (legacy
// method, LincHumanSystem preset; ProcessFrameJulia and JuliaFindSurface at the end of this file)
// and DoWriteProcessedMaps() writes the Julia maps under the Julia names; otherwise unchanged.
#include "MapProcessor.h"
#include "SurfacePlaneGuided.h"

// Provide `fabs()` and `sqrt()` for angle and complex-magnitude calculations.
#include <cmath>
#include <algorithm>
#include <cfloat>
#include <complex>
#include <limits>
#include <vector>
// Provide `memcpy()` and `memset()` for frame copies and histogram reset.
#include <cstring>

// Provide elapsed-time instrumentation retained for optional frame diagnostics.
#include <QElapsedTimer>
// Provide Qt logging for allocation, save, and legacy consistency diagnostics.
#include <QDebug>

// Provide the active coarse-to-refined B-scan surface detector.
#include "SurfaceFind2.h"
// Provide the whole-tile surface detector used when 3D surface finding is selected.
#include "SurfaceFind3.h"
// Provide NIfTI datatype and file-layout constants.
#include "nifti1.h"
// Provide the associated NIfTI C declarations used by the writer wrapper.
#include "nifti1_io.h"
// Retain declarations for the older surface-finding implementation referenced by disabled code.
#include "surface_finder/SurfaceFind.h"

#ifndef PI
// Supply pi when the platform math headers do not define it.
#define PI 3.1415926585
// Preserve the alias expected by the first arctangent approximation.
#define M_PI PI
#endif

// Single-precision constants used by the second, currently unused, arctangent approximation.
#define PI_FLOAT 3.14159265f
#define PIBY2_FLOAT 1.5707963f

/// Approximates `atan2(y, x)` in radians for polarization-map calculations.
/// @param y Imaginary-like Cartesian component whose sign selects the upper or lower half-plane.
/// @param x Real-like Cartesian component whose sign selects the left or right half-plane.
/// @return Approximate signed angle in radians in the same quadrant as `atan2(y, x)`.
/// @note The approximation is faster than a full transcendental call but intentionally trades
/// accuracy for throughput across every depth sample of a polarization volume.
inline float atan2_approximation1(float y, float x)
{
    // These quarter-circle anchors establish the correct quadrant before polynomial correction.
    const float oneQuarterPi = static_cast<float>(M_PI / 4.0);
    const float threeQuarterPi = static_cast<float>(3.0 * M_PI / 4.0);

    // `ratio` is the normalized approximation input; `angle` accumulates the result in radians.
    float ratio;
    float angle;

    // The epsilon prevents a zero denominator when both Cartesian inputs are exactly zero.
    const float absoluteY = fabs(y) + 1e-10f;

    // Choose the quadrant-specific ratio and angular anchor from the sign of the X component.
    if (x < 0.0f)
    {
        ratio = (x + absoluteY) / (absoluteY - x);
        angle = threeQuarterPi;
    }
    else
    {
        ratio = (x - absoluteY) / (x + absoluteY);
        angle = oneQuarterPi;
    }

    // Apply the cubic correction published with this legacy approximation.
    angle += (0.1963f * ratio * ratio - 0.9817f) * ratio;

    // Reflect the angle into the lower half-plane when Y is negative.
    return y < 0.0f ? -angle : angle;
}

/// Provides a second approximate `atan2(y, x)` implementation retained for reference.
/// @param y Cartesian Y component.
/// @param x Cartesian X component.
/// @return Approximate signed angle in radians, with documented absolute error below 0.005.
/// @note Active map processing uses `atan2_approximation1()` instead.
inline float atan2_approximation2(float y, float x)
{
    // Handle the vertical axis directly because the normal calculation divides by X.
    if (x == 0.0f)
    {
        if (y > 0.0f)
            return PIBY2_FLOAT;
        if (y == 0.0f)
            return 0.0f;
        return -PIBY2_FLOAT;
    }

    // `z` is the Cartesian slope; `angle` receives the rational approximation.
    float angle;
    const float z = y / x;

    // Use the numerically favorable form for slopes whose magnitude is below one.
    if (fabs(z) < 1.0f)
    {
        angle = z / (1.0f + 0.28f * z * z);
        // Correct the result by pi when the point lies in either left-hand quadrant.
        if (x < 0.0f)
        {
            return y < 0.0f ? angle - PI_FLOAT : angle + PI_FLOAT;
        }
    }
    else
    {
        // Use the reciprocal-style expression for steep slopes to limit approximation error.
        angle = PIBY2_FLOAT - z / (z * z + 0.28f);
        if (y < 0.0f)
            return angle - PI_FLOAT;
    }
    return angle;
}

/// Creates an empty per-volume processor and wires its queued processing/save stages.
/// @param parent Optional Qt owner; `DataRecorder` normally supplies no parent and arranges
/// deletion with `deleteLater()` on the worker thread.
/// @note Legacy geometry and option members are public and are initialized by DataRecorder before
/// `Allocate()`; this constructor initializes owned pointers but does not establish those settings.
MapProcessor::MapProcessor(QObject* parent)
    : QObject(parent), m_dataAIP(NULL), m_dataMIP(NULL), m_dataOrientation(NULL),
      m_dataRetardance(NULL), m_dataFocus(NULL), m_dataSurfaceFinding(NULL), m_dataCropped3D(NULL),
      m_dataCropped3DFocus(NULL), m_bSurfaceFinding3D(false), m_dataSurface3D(NULL),
      m_nFramesReceived(0)
{
    // Queue frame processing onto this object's worker thread so the recorder thread only copies
    // the input and never performs expensive projection or polarization calculations itself.
    connect(this, SIGNAL(FrameDataReady(int)), SLOT(ProcessFrame(int)), Qt::QueuedConnection);

    // Route save requests through Qt's thread-aware signal delivery. Calls made on the worker
    // thread execute directly; calls arriving from another thread are queued to this object.
    connect(this, SIGNAL(MapSavingRequested()), SLOT(DoWriteProcessedMaps()));
}

/// Releases every frame, map, focus, and cropped-volume allocation owned by this processor.
MapProcessor::~MapProcessor()
{
    Release();
}

/// Allocates all storage whose size is known before frame processing begins.
/// @param nx Number of lateral A-scan columns in each processed B-scan.
/// @param ny Number of processed B-scans/frames expected in the complete volume.
/// @param nz Number of raw spectral samples per A-line; processed depth is `nz / 2`.
/// @param data_size Number of floats in each complete processed input frame, including any
/// additional dual-source or complex planes.
/// @note The caller must set dual-source, complex-output, surface, and crop flags first because
/// those flags determine allocation sizes. This function intentionally reallocates every call.
void MapProcessor::Allocate(int nx, int ny, int nz, int data_size)
{
    // Discard allocations from any preceding volume before adopting the new geometry.
    Release();

    // Cache the image geometry and reset the number of frames that have finished processing.
    m_nX = nx;
    m_nFrames = ny;
    m_nZ = nz;
    m_nCounter = 0;
    m_nFramesReceived = 0;
    m_nDataSize = data_size;

    // Allocate one independently owned frame buffer per expected Y position. `FillFrame()` copies
    // into these buffers, and `ProcessFrame()` deletes each buffer after consuming it.
    for (int frameIndex = 0; frameIndex < m_nFrames; ++frameIndex)
    {
        m_buffers << new float[data_size];
    }

    // Every en-face result contains one float for each X/Y position in the volume.
    const qlonglong enFaceValueCount = nx * ny;
    m_dataAIP = new float[enFaceValueCount];
    m_dataMIP = new float[enFaceValueCount];
    m_dataOrientation = new float[enFaceValueCount];
    m_dataRetardance = new float[enFaceValueCount];
    m_dataFocus = new float[enFaceValueCount];

    // Allocate a saved surface index for every X/Y position only when that optional output is on.
    if (m_bSaveSurfaceFinding || m_bJuliaMaps)
        m_dataSurfaceFinding = new float[enFaceValueCount];

    // julia_equivalency_testing: birefringence map of the Julia legacy metrics.
    m_bJuliaNoTissue = false;
    if (m_bJuliaMaps)
        m_dataBiref = new float[enFaceValueCount];

    // Surface-relative cropping stores one depth slab per X/Y position. Complex output contributes
    // two planes per source, so a dual-source complex crop stores four floats per voxel position.
    if (m_bSaveCropped3DVolume)
    {
        const int valuesPerVoxel = m_bOutputComplex ? (m_bDualSource ? 4 : 2) : 1;
        m_nCropped3DSize = enFaceValueCount * m_nSurfaceFindingDepth * valuesPerVoxel;
        m_dataCropped3D = new float[m_nCropped3DSize];
    }
}

/// Frees every allocation owned by this object and returns pointer containers to an empty state.
/// @note Null deletion is safe, allowing this method to serve allocation reset and destruction.
void MapProcessor::Release()
{
    // Delete unprocessed frame buffers. Already processed entries are null because ProcessFrame()
    // transfers their ownership into a local pointer, deletes them, and clears the list entry.
    foreach (float* frameBuffer, m_buffers)
        delete[] frameBuffer;
    m_buffers.clear();

    // Release the two always-allocated intensity projections independently.
    if (m_dataAIP)
    {
        delete[] m_dataAIP;
        m_dataAIP = NULL;
    }
    if (m_dataMIP)
    {
        delete[] m_dataMIP;
        m_dataMIP = NULL;
    }

    // Release the dual-source polarization maps even when the current run used one source.
    if (m_dataOrientation)
    {
        delete[] m_dataOrientation;
        m_dataOrientation = NULL;
    }
    if (m_dataRetardance)
    {
        delete[] m_dataRetardance;
        m_dataRetardance = NULL;
    }

    // Release the copied focus-depth surface used by multilayer and focus-relative products.
    if (m_dataFocus)
    {
        delete[] m_dataFocus;
        m_dataFocus = NULL;
    }

    // Release optional surface-index and cropped-volume arrays when they were allocated.
    if (m_dataSurfaceFinding)
    {
        delete[] m_dataSurfaceFinding;
        m_dataSurfaceFinding = NULL;
    }
    if (m_dataCropped3D)
    {
        delete[] m_dataCropped3D;
        m_dataCropped3D = NULL;
    }
    if (m_dataCropped3DFocus)
    {
        delete[] m_dataCropped3DFocus;
        m_dataCropped3DFocus = NULL;
    }
    if (m_dataSurface3D)
    {
        delete[] m_dataSurface3D;
        m_dataSurface3D = NULL;
    }
    delete[] m_dataBiref; // julia_equivalency_testing
    m_dataBiref = NULL;

    // Each list element owns one complete en-face layer. Delete layer arrays before clearing lists.
    foreach (float* averageLayer, m_listAIP)
        delete[] averageLayer;
    m_listAIP.clear();

    foreach (float* maximumLayer, m_listMIP)
        delete[] maximumLayer;
    m_listMIP.clear();
}

void MapProcessor::SetSurface(const float* surface)
{
    // ProcessFrame() then skips detection, as it does once SurfaceFind3D has run for the tile.
    delete[] m_dataSurface3D;
    m_dataSurface3D = new float[m_nX * m_nFrames];
    memcpy(m_dataSurface3D, surface, sizeof(float) * m_nX * m_nFrames);
}

/// Copies one processed frame into worker-owned storage and queues its calculation.
/// @param nframe Zero-based Y/frame index in the current volume.
/// @param data Non-owning input containing exactly `m_nDataSize` floats; valid only for this call.
/// @note The legacy interface assumes `nframe` is in range and that each frame arrives once. It
/// performs no bounds or duplicate-delivery check before indexing `m_buffers`.
void MapProcessor::FillFrame(int nframe, const float* data)
{
    // Copy synchronously because the upstream DataRecorder does not transfer input ownership.
    memcpy(m_buffers[nframe], data, sizeof(float) * m_nDataSize);

    // Queue the expensive calculations on this object's worker thread after the copy is complete.
    emit FrameDataReady(nframe);
}

/// Requests writing of all completed map and crop arrays.
/// @note Signal indirection preserves this object's worker-thread affinity when another thread
/// initiates the save.
void MapProcessor::WriteProcessedMaps()
{
    emit MapSavingRequested();
}

/// Writes all mandatory and enabled optional products after the complete volume is processed.
/// @note This slot runs on the MapProcessor worker thread. Each successful NIfTI write appends its
/// path to one completion signal; individual failures emit `Error` but do not prevent later files.
void MapProcessor::DoWriteProcessedMaps()
{
    // julia_equivalency_testing: the Julia maps, under the Julia names.
    if (m_bJuliaMaps)
    {
        DoWriteJuliaMaps();
        return;
    }

    // Collect only successfully written paths for display, transfer, and processor cleanup.
    QStringList filenames;

    // Derive the mandatory average-intensity-projection (AIP) path from the processed base name.
    QString fn = m_strFilename;
    fn.replace(".nii", "_aip.nii");

    // Build a float NIfTI-1 header shared initially by all two-dimensional en-face products.
    NiftiHeader h;
    m_mapWriter.InitializeHeader(&h, NIFTI_FTYPE_NIFTI1_1);
    h.datatype = DT_FLOAT;
    h.dim[0] = 3;         // Store X, recorded-frame Y, and one singleton slice dimension.
    h.dim[1] = m_nX;      // Fast-axis lateral sample count.
    h.dim[2] = m_nFrames; // Slow-axis B-scan/frame count.
    h.dim[3] = 1;         // One en-face plane.
    h.pixdim[0] = 3;      // Preserve the legacy NIfTI qfac/dimension marker.
    h.pixdim[1] = m_niftiHeader.pixdim[1]; // X spacing inherited from the processed volume.
    h.pixdim[2] = m_niftiHeader.pixdim[3]; // Input frame spacing becomes en-face Y spacing.
    h.pixdim[3] = m_niftiHeader.pixdim[2]; // Retain axial spacing for later layer/crop headers.

    // Write the complete AIP as one contiguous X-by-frame float array.
    if (!m_mapWriter.Open(qPrintable(fn), h))
    {
        emit Error("Can not open file to save");
        qDebug() << "Can not open file to save AIP map";
    }
    else
    {
        m_mapWriter.WriteDataBlock(m_dataAIP, m_nX * m_nFrames * sizeof(float));
        m_mapWriter.Close();
        filenames << fn;
    }

    // Reuse the same en-face header for the mandatory maximum-intensity projection (MIP).
    fn = m_strFilename;
    fn.replace(".nii", "_mip.nii");
    if (!m_mapWriter.Open(qPrintable(fn), h))
    {
        emit Error("Can not open file to save");
        qDebug() << "Can not open file to save MIP map";
    }
    else
    {
        m_mapWriter.WriteDataBlock(m_dataMIP, m_nX * m_nFrames * sizeof(float));
        m_mapWriter.Close();
        filenames << fn;
    }

    // Dual-source processing also produces retardance and orientation at every X/Y position.
    if (m_bDualSource)
    {
        // Write the depth-averaged retardance angle map in degrees.
        fn = m_strFilename;
        fn.replace(".nii", "_retardance.nii");
        if (!m_mapWriter.Open(qPrintable(fn), h))
        {
            emit Error("Can not open file to save");
            qDebug() << "Can not open file to save retardance map";
        }
        else
        {
            m_mapWriter.WriteDataBlock(m_dataRetardance, m_nX * m_nFrames * sizeof(float));
            m_mapWriter.Close();
            filenames << fn;
        }

        // Write the histogram-selected dominant orientation angle map in degrees.
        fn = m_strFilename;
        fn.replace(".nii", "_orientation.nii");
        if (!m_mapWriter.Open(qPrintable(fn), h))
        {
            emit Error("Can not open file to save");
            qDebug() << "Can not open file to save retardance map";
        }
        else
        {
            m_mapWriter.WriteDataBlock(m_dataOrientation, m_nX * m_nFrames * sizeof(float));
            m_mapWriter.Close();
            filenames << fn;
        }
    }

    // Persist one detected axial surface index per X/Y location when explicitly requested.
    if (m_bSaveSurfaceFinding)
    {
        fn = m_strFilename;
        fn.replace(".nii", "_surface_finding.nii");
        if (!m_mapWriter.Open(qPrintable(fn), h))
        {
            emit Error("Can not open file to save");
            qDebug() << "Can not open file to save surface finding map";
        }
        else
        {
            m_mapWriter.WriteDataBlock(m_dataSurfaceFinding, m_nX * m_nFrames * sizeof(float));
            m_mapWriter.Close();
            filenames << fn;
        }
    }

    // Stack focus-relative en-face layers along NIfTI dimension 3 when multilayer saving is on.
    if (m_bSaveMultipleLayers)
    {
        h.dim[3] = m_nNumberOfLayers;              // Number of independently projected layers.
        h.pixdim[3] = m_nLayerDepth * h.pixdim[1]; // Legacy layer spacing calculation.

        // Write one AIP plane per layer into a single multi-plane NIfTI file.
        fn = m_strFilename;
        fn.replace(".nii", QString("_aip%1.nii").arg(m_nNumberOfLayers));
        if (!m_mapWriter.Open(qPrintable(fn), h))
        {
            emit Error("Can not open file to save");
            qDebug() << "Can not open file to save AIP map";
        }
        else
        {
            // `layerIndex` selects the separately allocated X-by-Y projection for each depth band.
            for (int layerIndex = 0; layerIndex < m_nNumberOfLayers; ++layerIndex)
            {
                m_mapWriter.WriteDataBlock(m_listAIP[layerIndex], m_nX * m_nFrames * sizeof(float));
            }
            m_mapWriter.Close();
            filenames << fn;
        }

        // A one-sample layer has no meaningful within-layer maximum distinction in this workflow;
        // wider layers receive a matching stack of MIP planes.
        if (m_nLayerDepth > 1)
        {
            fn = m_strFilename;
            fn.replace(".nii", QString("_mip%1.nii").arg(m_nNumberOfLayers));
            if (!m_mapWriter.Open(qPrintable(fn), h))
            {
                emit Error("Can not open file to save");
                qDebug() << "Can not open file to save MIP map";
            }
            else
            {
                // Write layers in the same order used by the AIP stack.
                for (int layerIndex = 0; layerIndex < m_nNumberOfLayers; ++layerIndex)
                {
                    m_mapWriter.WriteDataBlock(m_listMIP[layerIndex],
                                               m_nX * m_nFrames * sizeof(float));
                }
                m_mapWriter.Close();
                filenames << fn;
            }
        }
    }

    // Write the optional surface-relative depth slab. Complex output expands X into two values per
    // source so the stored real/imaginary components remain independently addressable.
    if (m_bSaveCropped3DVolume)
    {
        h.dim[3] = m_nSurfaceFindingDepth; // Requested cropped axial sample count.
        h.dim[1] = m_nX * (m_bOutputComplex ? (m_bDualSource ? 4 : 2) : 1);
        fn = m_strFilename;
        fn.replace(".nii", "_cropped.nii");
        if (!m_mapWriter.Open(qPrintable(fn), h))
        {
            emit Error("Can not open file to save");
            qDebug() << "Can not open file to save cropped volume";
        }
        else
        {
            m_mapWriter.WriteDataBlock(m_dataCropped3D, m_nCropped3DSize * sizeof(float));
            m_mapWriter.Close();
            filenames << fn;
        }
    }

    // Focus-relative and fixed-offset cropping share one allocation and output path selection.
    if (m_bSaveCropped3DFocusVolume || m_bSaveCropped3DFixedVolume)
    {
        h.dim[3] = m_nFocusDepth; // FocusDepth or FixedDepth after SetFocusSettings().
        h.dim[1] = m_nX * (m_bOutputComplex ? (m_bDualSource ? 4 : 2) : 1);
        fn = m_strFilename;

        // Focus-relative output takes naming precedence if both legacy flags are enabled.
        if (m_bSaveCropped3DFocusVolume)
            fn.replace(".nii", "_cropped_focus.nii");
        else
            fn.replace(".nii", "_cropped_fixed.nii");
        if (!m_mapWriter.Open(qPrintable(fn), h))
        {
            emit Error("Can not open file to save");
            qDebug() << "Can not open file to save cropped focus volume";
        }
        else
        {
            m_mapWriter.WriteDataBlock(m_dataCropped3DFocus, m_nCropped3DFocusSize * sizeof(float));
            m_mapWriter.Close();
            filenames << fn;
        }
    }

    // Publish the successful set only after all requested writers have been attempted.
    if (!filenames.isEmpty())
        emit MapsSaved(filenames, m_scanId);
}

/// Converts one processed B-scan into its contribution to every enabled volume product.
/// @param nFrame Zero-based Y/frame index whose copied buffer is stored in `m_buffers`.
/// @note This slot runs serially on the MapProcessor worker thread. It assumes the frame index,
/// buffer layout, configured depth windows, and allocation sizes supplied by DataRecorder are valid.
void MapProcessor::ProcessFrame(int nFrame)
{
    // julia_equivalency_testing: Julia legacy maps replace everything below. Without a given
    // surface, the plane-guided finder needs the whole tile: hold the frames until the last one.
    if (m_bJuliaMaps)
    {
        if (!m_dataSurface3D && !m_bJuliaNoTissue)
        {
            if (++m_nFramesReceived < m_nFrames)
                return;
            JuliaFindSurface();
            for (int frameIndex = 0; frameIndex < m_nFrames; ++frameIndex)
                ProcessFrameJulia(frameIndex);
            return;
        }
        ProcessFrameJulia(nFrame);
        return;
    }

    // Retain a timer for the disabled performance log at the end of the function.
    QElapsedTimer timer;
    timer.start();

    // A dual-source processor publishes either five combined-only blocks or seven full blocks.
    // `sourcePlaneSize` is the float count in one such logical block; single-source input uses the
    // complete frame size for its ordinary intensity plane.
    const qlonglong sourcePlaneSize =
        m_bDualSource ? m_nDataSize / (m_bOutputCombinedOnly ? 5 : 7) : m_nDataSize;

    // Reconstruction retains one half of the original spectral samples as usable axial depth.
    const int processedDepth = m_nZ / 2;

    // System specific offset to avoid autocorrelation artifact at top of imaging window.
    const int autoCorr_offset = 30;
    // The second acquisition angle uses a narrower coarse-to-refined search interval.
    const int refinementRange = property("SecondAngle").toBool() ? 100 : 250;

    // 3D surface finding needs the whole tile: hold each frame until the last one arrives, detect
    // the surface once across all frames, then run the normal per-frame processing with it.
    if (m_bUseSurfaceFinding && m_bSurfaceFinding3D && !m_dataSurface3D)
    {
        if (++m_nFramesReceived < m_nFrames)
        {
            // Live display only: the 3D surface does not exist yet, so show a throttled per-B-scan
            // 2D estimate. It is never used for projections, crops or the saved surface map.
            const qint64 previewIntervalMs = 100;
            if (!m_surfacePreviewTimer.isValid() ||
                m_surfacePreviewTimer.elapsed() >= previewIntervalMs)
            {
                m_surfacePreviewTimer.restart();
                QVector<float> preview(m_nX);
                SurfaceFind2D(m_buffers[nFrame], preview.data(), m_nX, processedDepth,
                              autoCorr_offset, processedDepth - 2, refinementRange);
                emit SurfaceFindingDataAvailable(preview, m_nX, m_nSurfaceFindingOffset,
                                                 m_nSurfaceFindingDepth);
            }
            return;
        }

        m_dataSurface3D = new float[m_nX * m_nFrames];
        const std::vector<const float*> frames(m_buffers.begin(), m_buffers.end());
        SurfaceFind3D(frames, m_dataSurface3D, m_nX, processedDepth, autoCorr_offset,
                      processedDepth - 2, refinementRange);

        // Show the surface actually used for this tile once (its last B-scan), instead of a
        // burst of one overlay per frame. Emit before the loop: the last ProcessFrame() queues
        // VolumeProcessed, after which this processor may be released.
        QVector<float> finalSurface(m_nX);
        memcpy(finalSurface.data(), m_dataSurface3D + (m_nFrames - 1) * m_nX,
               sizeof(float) * m_nX);
        emit SurfaceFindingDataAvailable(finalSurface, m_nX, m_nSurfaceFindingOffset,
                                         m_nSurfaceFindingDepth);

        for (int frameIndex = 0; frameIndex < m_nFrames; ++frameIndex)
            ProcessFrame(frameIndex);
        return;
    }

    // Take local ownership of this frame's copied buffer. It is deleted after all products use it.
    float* frame = m_buffers[nFrame];

    // `surface` remains null for a fixed-window projection; otherwise it owns one detected depth
    // index per lateral X position until this function finishes.
    float* surface = NULL;

    // The legacy no-surface window excludes the final 50 samples and projects the preceding 300.
    int projectionEnd = processedDepth - 50;
    int projectionStart = projectionEnd - 300;

    // A positive GUI surface offset is applied toward smaller retained-depth indices.
    const int surfaceOffset = -m_nSurfaceFindingOffset;
    const int projectionDepth = m_nSurfaceFindingDepth;

    // Sets [projectionStart, projectionEnd) for one column from the detected surface. Falls back to
    // a fixed window of `projectionDepth` samples when the surface is invalid or leaves no samples,
    // which would otherwise divide by zero/negative counts and skip the cropped slab.
    auto setSurfaceWindow = [&](int xIndex)
    {
        const float surfaceDepth = surface[xIndex];
        if (surfaceDepth >= 0 && surfaceDepth < processedDepth)
            projectionEnd = static_cast<int>(surfaceDepth) + surfaceOffset;
        else
            projectionEnd = processedDepth - 50;
        projectionStart = qMax(0, projectionEnd - projectionDepth);
        if (projectionEnd > processedDepth)
            projectionEnd = processedDepth - 1;

        if (projectionEnd <= projectionStart)
        {
            projectionEnd = processedDepth - 50;
            projectionStart = qMax(0, projectionEnd - projectionDepth);
        }
    };

    // One cropped axial slice contains every frame/X position and all stored complex components.
    const qlonglong croppedSliceValueCount =
        m_nX * m_nFrames * (m_bOutputComplex ? (m_bDualSource ? 4 : 2) : 1);

    // Detect the tissue surface independently in this B-scan when surface-relative processing is on.
    if (m_bUseSurfaceFinding)
    {
        surface = new float[m_nX];

        // Use this frame's row of the whole-tile surface when 3D surface finding produced one.
        if (m_dataSurface3D)
        {
            memcpy(surface, m_dataSurface3D + nFrame * m_nX, sizeof(float) * m_nX);
        }
        else
        {
            // Search from coarse indices 10 through min(700, depth-2). Both source layouts currently use the first
            // processed intensity plane as the surface detector input.
            // qDebug() << "Surface Find dDepth:" << qMin(576, processedDepth - 2);
            SurfaceFind2D(frame, surface, m_nX, processedDepth, autoCorr_offset,processedDepth - 2, refinementRange);
        }


        // Publish the detected surface for display. The visible overlay uses zero display offset,
        // while projections below apply `surfaceOffset` internally.
        //emit SurfaceFindingDataAvailable(surface, m_nX, 0, projectionDepth);
        // Emit an owned copy: the receiver runs later on other threads, after `surface` is freed.
        // The whole-tile 3D surface is published once by the 3D branch above, not per frame.
        // Display only: limit the overlay to ~10 updates per second so per-B-scan emits do not
        // queue up on the GUI thread. The tile's last frame is always shown. Projections, crops
        // and the saved surface map use `surface` directly and see every frame.
        const qint64 overlayIntervalMs = 100;
        const bool showSurface = nFrame == m_nFrames - 1 || !m_surfacePreviewTimer.isValid() ||
                                 m_surfacePreviewTimer.elapsed() >= overlayIntervalMs;
        if (!m_dataSurface3D && showSurface)
        {
            m_surfacePreviewTimer.restart();
            QVector<float> surfaceCopy(m_nX);
            memcpy(surfaceCopy.data(), surface, sizeof(float) * m_nX);
            emit SurfaceFindingDataAvailable(surfaceCopy, m_nX, m_nSurfaceFindingOffset, projectionDepth);
        }
    }

    // Calculate the ordinary AIP/MIP and optional surface-relative crop one lateral column at a time.
    for (int xIndex = 0; xIndex < m_nX; ++xIndex)
    {
        // Initialize the maximum below any expected log-intensity and the mean accumulator at zero.
        double maximumIntensity = -1e10;
        double summedIntensity = 0.0;

        // Replace the fixed projection interval with the detected, offset surface interval.
        if (m_bUseSurfaceFinding)
        {
            /*
            // Reject an invalid detector result by falling back to the fixed projection endpoint.
            if (surface[xIndex] >= 0 && surface[xIndex] < processedDepth)
                projectionEnd = static_cast<int>(surface[xIndex]) + surfaceOffset;
            else
                projectionEnd = processedDepth - 50;

            projectionStart = qMax(0, projectionEnd - projectionDepth);
            if (projectionEnd > processedDepth)
                projectionEnd = processedDepth - 1;
            */
            setSurfaceWindow(xIndex);

            // Save the unshifted detected depth, not the offset projection boundary.
            if (m_bSaveSurfaceFinding)
                m_dataSurfaceFinding[nFrame * m_nX + xIndex] = surface[xIndex];
        } else if (m_bSaveSurfaceFinding) {
            m_dataSurfaceFinding[nFrame * m_nX + xIndex] = projectionEnd;
        }
        // if (xIndex%100==0){
        //     qDebug() << "Surface Start + Depth + End: " << projectionStart,projectionDepth, projectionEnd;
        // }
        // Project every depth sample in the half-open interval [start, end).
        for (int depthIndex = projectionStart; depthIndex < projectionEnd; ++depthIndex)
        {
            // Processed intensity is depth-major: each depth row contains all X positions.
            const double intensity = frame[depthIndex * m_nX + xIndex];
            if (maximumIntensity < intensity)
                maximumIntensity = intensity;
            summedIntensity += intensity;

            // Copy this depth into a surface-relative cropped volume when requested.
            if (m_bSaveCropped3DVolume)
            {
                // The destination depth begins at zero independently for each surface-following
                // column, so `depthIndex - projectionStart` flattens the curved surface.
                const qlonglong destinationDepthOffset =
                    croppedSliceValueCount * (depthIndex - projectionStart);

                if (m_bOutputComplex)
                {
                    if (m_bDualSource)
                    {
                        // Full dual-source output places four complex component blocks after one
                        // or three leading processed blocks, depending on combined-only layout.
                        const qlonglong complexInputOffset =
                            (m_bOutputCombinedOnly ? 1 : 3) * sourcePlaneSize;
                        const qlonglong destinationFrameOffset = nFrame * m_nX * 4;
                        const qlonglong inputVoxel = depthIndex * m_nX + xIndex;

                        // Store the four component planes consecutively along expanded NIfTI X.
                        m_dataCropped3D[destinationDepthOffset + destinationFrameOffset + xIndex] =
                            frame[inputVoxel + complexInputOffset];
                        m_dataCropped3D[destinationDepthOffset + destinationFrameOffset + m_nX +
                                        xIndex] =
                            frame[inputVoxel + complexInputOffset + sourcePlaneSize];
                        m_dataCropped3D[destinationDepthOffset + destinationFrameOffset + m_nX * 2 +
                                        xIndex] =
                            frame[inputVoxel + complexInputOffset + sourcePlaneSize * 2];
                        m_dataCropped3D[destinationDepthOffset + destinationFrameOffset + m_nX * 3 +
                                        xIndex] =
                            frame[inputVoxel + complexInputOffset + sourcePlaneSize * 3];
                    }
                    else
                    {
                        // Single-source processed layout contains intensity, real, and imaginary
                        // thirds. Copy the latter two into the expanded-X crop.
                        const qlonglong destinationFrameOffset = nFrame * m_nX * 2;
                        const qlonglong inputVoxel = depthIndex * m_nX + xIndex;
                        m_dataCropped3D[destinationDepthOffset + destinationFrameOffset + xIndex] =
                            frame[inputVoxel + m_nDataSize / 3];
                        m_dataCropped3D[destinationDepthOffset + destinationFrameOffset + m_nX +
                                        xIndex] = frame[inputVoxel + 2 * m_nDataSize / 3];
                    }
                }
                else
                {
                    // Scalar crops retain the same log-intensity value used by AIP and MIP.
                    m_dataCropped3D[destinationDepthOffset + nFrame * m_nX + xIndex] = intensity;
                }
            }
        }

        // Convert the accumulated sum to an arithmetic mean and store both projections in
        // frame-major, then X-major order. The configured interval must contain at least one sample.
        summedIntensity /= projectionEnd - projectionStart;
        m_dataAIP[nFrame * m_nX + xIndex] = summedIntensity;
        m_dataMIP[nFrame * m_nX + xIndex] = maximumIntensity;
    }

    // Derive polarization retardance and orientation only when two source channels are active.
    if (m_bDualSource)
    {
        // Skip leading processed blocks to reach the first source's real component. The second
        // source begins two logical planes later; each imaginary component follows its real plane.
        const qlonglong polarizationInputOffset = (m_bOutputCombinedOnly ? 1 : 3) * sourcePlaneSize;
        float* firstSource = frame + polarizationInputOffset;
        float* secondSource = frame + polarizationInputOffset + 2 * sourcePlaneSize;

        // Calculate one depth-averaged retardance value per lateral column.
        for (int xIndex = 0; xIndex < m_nX; ++xIndex)
        {
            double summedRetardanceDegrees = 0.0;

            // Recreate the same surface-relative interval used for intensity projections.
            /*
            if (m_bUseSurfaceFinding)
            {
                if (surface[xIndex] >= 0 && surface[xIndex] < processedDepth)
                    projectionEnd = static_cast<int>(surface[xIndex]) + surfaceOffset;
                else
                    projectionEnd = processedDepth - 50;
                projectionStart = qMax(0, projectionEnd - projectionDepth);
                if (projectionEnd > processedDepth)
                    projectionEnd = processedDepth - 1;
            }
            */
            if (m_bUseSurfaceFinding)
                setSurfaceWindow(xIndex);

            // Convert each source's complex value to magnitude, then convert their angular ratio
            // from radians to degrees before accumulating through depth.
            for (int depthIndex = projectionStart; depthIndex < projectionEnd; ++depthIndex)
            {
                const qlonglong inputVoxel = depthIndex * m_nX + xIndex;
                const double firstMagnitude =
                    sqrt(firstSource[inputVoxel] * firstSource[inputVoxel] +
                         firstSource[inputVoxel + sourcePlaneSize] *
                             firstSource[inputVoxel + sourcePlaneSize]);
                const double secondMagnitude =
                    sqrt(secondSource[inputVoxel] * secondSource[inputVoxel] +
                         secondSource[inputVoxel + sourcePlaneSize] *
                             secondSource[inputVoxel + sourcePlaneSize]);
                const double retardanceDegrees =
                    atan2_approximation1(firstMagnitude, secondMagnitude) / PI * 180;
                summedRetardanceDegrees += retardanceDegrees;
            }

            summedRetardanceDegrees /= projectionEnd - projectionStart;
            m_dataRetardance[nFrame * m_nX + xIndex] = summedRetardanceDegrees;
        }

        // Reuse one depth line and one histogram across X columns for dominant orientation.
        double* orientationByDepth = new double[processedDepth];
        const int histogramStepDegrees = 5;
        const int histogramBinCount = 180 / histogramStepDegrees;
        int* histogram = new int[histogramBinCount];
        const double minimumOrientationDegrees = -90.0;

        for (int xIndex = 0; xIndex < m_nX; ++xIndex)
        {
            // Recreate the projection interval for this X column when a surface is available.
            /*
            if (m_bUseSurfaceFinding)
            {
                if (surface[xIndex] >= 0 && surface[xIndex] < processedDepth)
                    projectionEnd = static_cast<int>(surface[xIndex]) + surfaceOffset;
                else
                    projectionEnd = processedDepth - 50;
                projectionStart = qMax(0, projectionEnd - projectionDepth);
                if (projectionEnd > processedDepth)
                    projectionEnd = processedDepth - 1;
            }
            */
            if (m_bUseSurfaceFinding)
                setSurfaceWindow(xIndex);

            // Calculate half the phase difference between sources at every selected depth.
            for (int depthIndex = projectionStart; depthIndex < projectionEnd; ++depthIndex)
            {
                const qlonglong inputVoxel = depthIndex * m_nX + xIndex;
                double phaseDifference =
                    atan2_approximation1(firstSource[inputVoxel + sourcePlaneSize],
                                         firstSource[inputVoxel]) -
                    atan2_approximation1(secondSource[inputVoxel + sourcePlaneSize],
                                         secondSource[inputVoxel]);

                // Wrap the source phase difference into [-pi, pi].
                if (phaseDifference > PI)
                    phaseDifference -= 2 * PI;
                else if (phaseDifference < -PI)
                    phaseDifference += 2 * PI;

                // Convert half the wrapped phase difference from radians to degrees.
                orientationByDepth[depthIndex] = phaseDifference / 2 / PI * 180;
            }

            // Clear all 5-degree bins before accumulating this column's depth samples.
            memset(histogram, 0, sizeof(int) * histogramBinCount);
            for (int depthIndex = projectionStart; depthIndex < projectionEnd; ++depthIndex)
            {
                // Map [-90, 90] degrees into the finite histogram and clamp rounding outliers.
                int binIndex =
                    static_cast<int>((orientationByDepth[depthIndex] - minimumOrientationDegrees) /
                                     histogramStepDegrees);
                if (binIndex < 0)
                    binIndex = 0;
                else if (binIndex >= histogramBinCount)
                    binIndex = histogramBinCount - 1;
                ++histogram[binIndex];
            }

            // Find the most populated bin; ties retain the first/lower-angle bin.
            double largestBinCount = histogram[0];
            int dominantBinIndex = 0;
            for (int binIndex = 1; binIndex < histogramBinCount; ++binIndex)
            {
                if (histogram[binIndex] > largestBinCount)
                {
                    largestBinCount = histogram[binIndex];
                    dominantBinIndex = binIndex;
                }
            }

            // Store the center angle of the dominant 5-degree bin.
            m_dataOrientation[nFrame * m_nX + xIndex] =
                minimumOrientationDegrees + (dominantBinIndex + 0.5) * histogramStepDegrees;
        }

        // Release polarization scratch arrays after every X column has been processed.
        delete[] orientationByDepth;
        delete[] histogram;
    }

    // Create focus-relative AIP/MIP stacks when multilayer map saving is enabled.
    if (m_bSaveMultipleLayers)
    {
        // Select the focus-depth row corresponding to this recorded frame.
        float* focusForFrame = m_dataFocus + m_nX * nFrame;

        // Each successive layer moves by `m_nLayerDepth` samples from the configured offset.
        for (int layerIndex = 0; layerIndex < m_nNumberOfLayers; ++layerIndex)
        {
            for (int xIndex = 0; xIndex < m_nX; ++xIndex)
            {
                double maximumIntensity = -1e10;
                double summedIntensity = 0.0;

                // Focus indices use the opposite axial direction from processed depth, hence the
                // subtraction from `processedDepth`. Clamp the interval to the retained volume.
                projectionStart = (processedDepth - static_cast<int>(focusForFrame[xIndex])) +
                                  m_nLayerOffset - layerIndex * m_nLayerDepth - m_nLayerDepth;
                projectionStart = qMax(0, projectionStart);
                projectionEnd = qMin(processedDepth, projectionStart + m_nFocusDepth);

                // Project the configured thickness for this layer and X column.
                for (int depthIndex = projectionStart; depthIndex < projectionEnd; ++depthIndex)
                {
                    const double intensity = frame[depthIndex * m_nX + xIndex];
                    if (maximumIntensity < intensity)
                        maximumIntensity = intensity;
                    summedIntensity += intensity;
                }

                summedIntensity /= projectionEnd - projectionStart;
                m_listAIP[layerIndex][nFrame * m_nX + xIndex] = summedIntensity;
                m_listMIP[layerIndex][nFrame * m_nX + xIndex] = maximumIntensity;
            }
        }
    }

    // Copy either a focus-following or fixed-offset slab into their shared cropped allocation.
    if (m_bSaveCropped3DFocusVolume || m_bSaveCropped3DFixedVolume)
    {
        // Fixed cropping does not dereference these focus values, but both branches share the row.
        float* focusForFrame = m_dataFocus + m_nX * nFrame;

        for (int xIndex = 0; xIndex < m_nX; ++xIndex)
        {
            // Convert focus coordinates into processed-depth coordinates, or use the fixed offset.
            if (m_bSaveCropped3DFocusVolume)
            {
                projectionStart = (processedDepth - static_cast<int>(focusForFrame[xIndex])) +
                                  m_nFocusOffset - m_nFocusDepth;
            }
            else
            {
                projectionStart = m_nFocusOffset;
            }
            projectionStart = qMax(0, projectionStart);
            projectionEnd = qMin(processedDepth, projectionStart + m_nFocusDepth);

            // Copy the selected scalar or complex samples into a flattened, depth-first volume.
            for (int depthIndex = projectionStart; depthIndex < projectionEnd; ++depthIndex)
            {
                const qlonglong destinationDepthOffset =
                    croppedSliceValueCount * (depthIndex - projectionStart);

                if (m_bOutputComplex)
                {
                    if (m_bDualSource)
                    {
                        const qlonglong complexInputOffset =
                            (m_bOutputCombinedOnly ? 1 : 3) * sourcePlaneSize;
                        const qlonglong destinationFrameOffset = nFrame * m_nX * 4;
                        const qlonglong inputVoxel = depthIndex * m_nX + xIndex;

                        m_dataCropped3DFocus[destinationDepthOffset + destinationFrameOffset +
                                             xIndex] = frame[inputVoxel + complexInputOffset];
                        m_dataCropped3DFocus[destinationDepthOffset + destinationFrameOffset +
                                             m_nX + xIndex] =
                            frame[inputVoxel + complexInputOffset + sourcePlaneSize];
                        m_dataCropped3DFocus[destinationDepthOffset + destinationFrameOffset +
                                             m_nX * 2 + xIndex] =
                            frame[inputVoxel + complexInputOffset + sourcePlaneSize * 2];
                        m_dataCropped3DFocus[destinationDepthOffset + destinationFrameOffset +
                                             m_nX * 3 + xIndex] =
                            frame[inputVoxel + complexInputOffset + sourcePlaneSize * 3];
                    }
                    else
                    {
                        const qlonglong destinationFrameOffset = nFrame * m_nX * 2;
                        const qlonglong inputVoxel = depthIndex * m_nX + xIndex;
                        m_dataCropped3DFocus[destinationDepthOffset + destinationFrameOffset +
                                             xIndex] = frame[inputVoxel + m_nDataSize / 3];
                        m_dataCropped3DFocus[destinationDepthOffset + destinationFrameOffset +
                                             m_nX + xIndex] =
                            frame[inputVoxel + 2 * m_nDataSize / 3];
                    }
                }
                else
                {
                    m_dataCropped3DFocus[destinationDepthOffset + nFrame * m_nX + xIndex] =
                        frame[depthIndex * m_nX + xIndex];
                }
            }
        }
    }

    // Release the optional detector result after every consumer has finished with it.
    delete[] surface;

    // Consume this frame exactly once and clear its list entry so Release() will not double-delete.
    delete[] frame;
    m_buffers[nFrame] = NULL;

    // The following diagnostic can be re-enabled to report per-frame processing time in seconds.
    // qDebug() << "Frame" << nFrame << "processed time:" << timer.elapsed() / 1000.0 << "s";

    // When all expected frames have completed, synchronously/queued-write maps and notify the
    // recorder that it may release this per-scan processor.
    ++m_nCounter;
    if (m_nCounter >= m_nFrames)
    {
        qDebug() << "******* to save map" << m_scanId;
        WriteProcessedMaps();
        emit VolumeProcessed(m_scanId);
    }
}

/// Applies focus/layer/crop settings and allocates products that depend on those settings.
/// @param map Complete recording settings snapshot created by MainWindow and retained by
/// DataRecorder. Depths and offsets are expressed as processed axial sample indices.
/// @param focus_data Optional non-owning X-by-frame focus-depth map. Multilayer and focus-relative
/// cropping require valid values; fixed cropping allocates without reading this input.
/// @note DataRecorder calls this after `Allocate()` because these arrays require both volume
/// geometry and the final focus settings.
void MapProcessor::SetFocusSettings(const QVariantMap& map, float* focus_data)
{
    // Do not create multilayer products while the same acquisition is measuring a new focus map.
    m_bSaveMultipleLayers = map["SaveMultiLayerMaps"].toBool() && !map["OutputFocus"].toBool();
    m_nLayerOffset = map["FocusLayerOffset"].toInt();   // Starting layer position from focus.
    m_nNumberOfLayers = map["FocusLayerCount"].toInt(); // Number of AIP/MIP layers.
    m_nLayerDepth = map["FocusLayerDepth"].toInt();     // Axial step/thickness between layers.

    // Read focus-relative crop selection and its axial depth/offset in processed samples.
    m_bSaveCropped3DFocusVolume = map["SaveCroppedVolumeFocus"].toBool();
    m_nFocusDepth = map["FocusDepth"].toInt();
    m_nFocusOffset = map["FocusOffset"].toInt();

    // Fixed cropping shares the focus-crop allocation fields but substitutes its own dimensions.
    m_bSaveCropped3DFixedVolume = map["SaveCroppedVolumeFixed"].toBool();
    if (m_bSaveCropped3DFixedVolume)
    {
        m_nFocusDepth = map["FixedDepth"].toInt();
        m_nFocusOffset = map["FixedOffset"].toInt();
    }

    // Focus-relative products need one focus depth per X/Y position. Copy the upstream map because
    // its owner may reuse or free the source while queued frame processing is still underway.
    if (m_bSaveMultipleLayers || m_bSaveCropped3DFocusVolume)
    {
        const int enFaceValueCount = m_nX * m_nFrames;
        if (focus_data)
            memcpy(m_dataFocus, focus_data, sizeof(float) * enFaceValueCount);

        // Allocate one independent AIP and MIP plane for every requested focus-relative layer.
        if (m_bSaveMultipleLayers)
        {
            // A non-empty list here would indicate SetFocusSettings() was called twice without
            // Release(); retain the legacy warning while still appending the requested arrays.
            if (!m_listAIP.isEmpty() || !m_listMIP.isEmpty())
                qDebug() << "***** should not happen! ******";

            for (int layerIndex = 0; layerIndex < m_nNumberOfLayers; ++layerIndex)
            {
                m_listAIP << new float[enFaceValueCount];
                m_listMIP << new float[enFaceValueCount];
            }
        }

        // Allocate the focus-following cropped slab using one/two/four values per voxel according
        // to scalar, single-source complex, or dual-source complex output layout.
        if (m_bSaveCropped3DFocusVolume)
        {
            const int valuesPerVoxel = m_bOutputComplex ? (m_bDualSource ? 4 : 2) : 1;
            m_nCropped3DFocusSize =
                static_cast<qlonglong>(m_nX) * m_nFrames * m_nFocusDepth * valuesPerVoxel;
            m_dataCropped3DFocus = new float[m_nCropped3DFocusSize];
        }
    }
    else if (m_bSaveCropped3DFixedVolume)
    {
        // Fixed cropping uses the same destination array but does not require focus-map contents.
        const int valuesPerVoxel = m_bOutputComplex ? (m_bDualSource ? 4 : 2) : 1;
        m_nCropped3DFocusSize =
            static_cast<qlonglong>(m_nX) * m_nFrames * m_nFocusDepth * valuesPerVoxel;
        m_dataCropped3DFocus = new float[m_nCropped3DFocusSize];
    }
}

// ================================================================================================
// julia_equivalency_testing: the post-FFT processing of PSOCTRec-linc-human-system,
// src/TissueMetrics.jl extract_psoct_metrics(...; ["legacy"], system_type = "LincHumanSystem")
// on an uncropped complex volume (num_bins = 1, z_flip = false, no Mueller calibration, CPU):
//   per voxel (uncalibrated CPU loop)   dBI3D = 10 log10(max(|J1|^2 + |J2|^2 (+ 2e-30), eps32))
//                                        R3D = atan(|J1|, max(|J2|, eps32)) in degrees
//   surface   find_surface_plane_guided (SurfacePlaneGuided.cpp) or a given surface;
//             surf = clamp(round(Int, surface), 1, nz); stopIdx = min(nz, surf + depth_val)
//   AIP / MIP / ret   over surf..stopIdx, Float32 accumulation in depth order (section 6)
//   legacy biref       fitBirefringenceLegacy(R3D, surf, 5, 30, 6.02f0, 1.3f0)
//   legacy ori         compute_enface_ori_legacy_window(Vol, nx, surf, 5, 30; kappa = 0.341)
// Depth is the 1-based Julia index z of the volume (z = m_nZ/2 - row with
// DataProcessor::SetJuliaDepthBins(true), so z = 1 is FFT bin 0).
// ================================================================================================

namespace
{

const float kEps32 = 1.1920929e-7f;                                      // eps(Float32)
const float kRad2Deg32 = 180.0f / static_cast<float>(3.14159265358979323846); // 180f0 / Float32(π)

/// Per-voxel quantities of the uncalibrated CPU loop (num_bins = 1).
struct JuliaVoxel
{
    float dB;  // dBI3D_vol
    float R;   // R3D_vol, degrees
};

inline JuliaVoxel JuliaVoxelValues(float j1r, float j1i, float j2r, float j2i)
{
    float absJ1sq = 1e-30f;
    float absJ2sq = 1e-30f;
    absJ1sq += j1r * j1r + j1i * j1i;
    absJ2sq += j2r * j2r + j2i * j2i;
    const float intensity = absJ1sq + absJ2sq;
    JuliaVoxel v;
    v.dB = 10.0f * std::log10(std::max(intensity, kEps32));
    v.R = std::atan2(std::sqrt(absJ1sq), std::max(std::sqrt(absJ2sq), kEps32)) * kRad2Deg32;
    return v;
}

/// Julia round(Int, v): nearest, ties to even.
inline int JuliaRoundInt(double value)
{
    return static_cast<int>(std::nearbyint(value));
}

/// Statistics.quantile(v, p), default type 7 (= MATLAB prctile).
float JuliaQuantile(std::vector<float> values, double p)
{
    std::sort(values.begin(), values.end());
    const double h = (values.size() - 1) * p;
    const size_t lower = static_cast<size_t>(std::floor(h));
    const size_t upper = std::min(lower + 1, values.size() - 1);
    const double a = values[lower], b = values[upper];
    return static_cast<float>(a + (h - lower) * (b - a));
}

/// fitBirefringenceLegacy for one A-line, Float32 as in Julia. `R_line` = R3D[z1:z2].
float JuliaLegacyBirefringence(std::vector<float> R_line, float zSizeUm, float wavelengthUm)
{
    // Exclude the first exact zero and everything after it.
    for (size_t k = 0; k < R_line.size(); ++k)
        if (R_line[k] == 0.0f)
        {
            R_line.resize(k);
            break;
        }
    const int num_pts = int(R_line.size());
    if (num_pts < 3)
        return 0.0f;

    std::vector<float> OPD(num_pts), depth_um(num_pts);
    for (int i = 0; i < num_pts; ++i)
    {
        OPD[i] = (R_line[i] / 360.0f) * wavelengthUm;
        depth_um[i] = zSizeUm * float(i);
    }
    int base_len, iter_len;
    if (num_pts > 120)
    {
        base_len = 40;
        iter_len = 80;
    }
    else if (num_pts > 40)
    {
        base_len = 40;
        iter_len = num_pts - 40;
    }
    else
    {
        base_len = num_pts;
        iter_len = 1;
    }
    std::vector<float> slopes;
    for (int tempi = 0; tempi <= iter_len - 1; tempi += 5)
    {
        const int endcut = std::min(base_len + tempi, num_pts);
        float sum_x = 0, sum_y = 0, sum_xy = 0, sum_xx = 0;
        for (int i = 0; i < endcut; ++i)
        {
            sum_x += depth_um[i];
            sum_y += OPD[i];
            sum_xy += depth_um[i] * OPD[i];
            sum_xx += depth_um[i] * depth_um[i];
        }
        const float denominator = float(endcut) * sum_xx - sum_x * sum_x;
        if (denominator != 0.0f)
            slopes.push_back(std::fabs((float(endcut) * sum_xy - sum_x * sum_y) / denominator));
    }
    return slopes.empty() ? 0.0f : JuliaQuantile(slopes, 0.90);
}

} // namespace

void MapProcessor::JuliaFindSurface()
{
    // dBI3D_vol of the whole tile, Julia layout [x + nx * (y + ny * (z - 1))].
    const int nz = m_nZ / 2;
    const qlonglong plane = m_nDataSize / (m_bOutputCombinedOnly ? 5 : 7);
    const qlonglong complexOffset = (m_bOutputCombinedOnly ? 1 : 3) * plane;
    const size_t nxy = size_t(m_nX) * m_nFrames;
    std::vector<float> dB(nxy * nz);
    for (int y = 0; y < m_nFrames; ++y)
    {
        const float* j1r = m_buffers[y] + complexOffset;
        for (int z = 1; z <= nz; ++z)
            for (int x = 0; x < m_nX; ++x)
            {
                const qlonglong v = qlonglong(nz - z) * m_nX + x;
                dB[x + size_t(m_nX) * y + nxy * (z - 1)] =
                    JuliaVoxelValues(j1r[v], j1r[v + plane], j1r[v + 2 * plane], j1r[v + 3 * plane]).dB;
            }
    }
    const PlaneGuidedResult r = FindSurfacePlaneGuided(dB.data(), m_nX, m_nFrames, nz, m_juliaNoiseFloor);
    m_nJuliaTissueAlines = r.tissueAlines;
    m_nJuliaFallbackAlines = r.fallbackAlines;
    std::copy(r.plane, r.plane + 3, m_dJuliaPlane);
    if (!r.ok)
    {
        // Julia throws here and the tile gets no maps (run_linc_human_system_legacy.jl: no_tissue.txt).
        m_bJuliaNoTissue = true;
        m_strJuliaSurfaceMessage = QString::fromStdString(r.message);
        return;
    }
    m_dataSurface3D = new float[m_nX * m_nFrames];
    std::copy(r.surface.begin(), r.surface.end(), m_dataSurface3D);
}

void MapProcessor::ProcessFrameJulia(int nFrame)
{
    float* frame = m_buffers[nFrame];
    if (!m_bJuliaNoTissue)
    {
        const int nz = m_nZ / 2;
        const qlonglong plane = m_bDualSource ? m_nDataSize / (m_bOutputCombinedOnly ? 5 : 7) : m_nDataSize;
        const qlonglong complexOffset = (m_bOutputCombinedOnly ? 1 : 3) * plane;
        const float* j1Re = frame + complexOffset;
        const float* j1Im = j1Re + plane;
        const float* j2Re = j1Re + 2 * plane;
        const float* j2Im = j1Re + 3 * plane;
        auto voxel = [&](int z, int x) { return qlonglong(nz - z) * m_nX + x; };
        const double kr = m_dJuliaOriKappaDegPerPx * 3.14159265358979323846 / 180.0; // deg2rad(Float64(κ))

        std::vector<JuliaVoxel> column(nz + 1);
        std::vector<float> R_line;
        for (int x = 0; x < m_nX; ++x)
        {
            const qlonglong out = qlonglong(nFrame) * m_nX + x;
            // surf = max(1, min(nz, round(Int, surface)))
            const float given = m_dataSurface3D ? m_dataSurface3D[out] : 1.0f;
            const int surf = std::isfinite(given) ? std::max(1, std::min(nz, JuliaRoundInt(given))) : 1;
            const int stopIdx = std::min(nz, surf + m_nJuliaAipDepth);
            m_dataSurfaceFinding[out] = float(surf);
            for (int z = 1; z <= nz; ++z)
            {
                const qlonglong v = voxel(z, x);
                column[z] = JuliaVoxelValues(j1Re[v], j1Im[v], j2Re[v], j2Im[v]);
            }

            // 6. En-face projections: Float32 accumulation over z = surf..stopIdx in depth order.
            float aip = 0.0f, mip = -std::numeric_limits<float>::infinity(), ret = 0.0f;
            int count = 0;
            for (int z = surf; z <= stopIdx; ++z)
            {
                if (column[z].dB > mip)
                    mip = column[z].dB;
                aip += column[z].dB;
                if (!std::isnan(column[z].R))
                {
                    ret += column[z].R;
                    ++count;
                }
            }
            m_dataAIP[out] = aip / float(std::max(1, stopIdx - surf + 1));
            m_dataMIP[out] = mip;
            m_dataRetardance[out] = count > 0 ? ret / float(count) : std::numeric_limits<float>::quiet_NaN();

            // compute_enface_ori_legacy_window: c = J1 conj(J2) in ComplexF64, unit phasors,
            // cis(-2 kr z) with the absolute depth index z.
            {
                const int z1 = std::min(nz, std::max(1, surf + m_nJuliaOriOffset));
                const int z2 = std::min(nz, z1 + m_nJuliaOriDepth);
                std::complex<double> s(0.0, 0.0);
                for (int z = z1; z <= z2; ++z)
                {
                    const qlonglong v = voxel(z, x);
                    const std::complex<double> c = std::complex<double>(j1Re[v], j1Im[v]) *
                                                   std::conj(std::complex<double>(j2Re[v], j2Im[v]));
                    const double m = std::abs(c);
                    if (m < 1e-12)
                        continue;
                    s += kr == 0 ? c / m : c / m * std::polar(1.0, -2 * kr * z);
                }
                m_dataOrientation[out] = static_cast<float>(std::arg(s) * 180.0 / 3.14159265358979323846 / 2);
            }

            // fitBirefringenceLegacy: R3D[z1:z2], z1 = min(nz, max(1, surf + offset)), z2 = min(nz, z1 + depth).
            {
                const int z1 = std::min(nz, std::max(1, surf + m_nJuliaBirefOffset));
                int z2 = std::min(nz, z1 + m_nJuliaBirefDepth);
                if (z2 < z1)
                    z2 = z1;
                R_line.clear();
                for (int z = z1; z <= z2; ++z)
                    R_line.push_back(column[z].R);
                m_dataBiref[out] = JuliaLegacyBirefringence(R_line, float(m_dJuliaZSizeUm), float(m_dJuliaWavelengthUm));
            }
        }
    }

    delete[] frame;
    m_buffers[nFrame] = NULL;
    ++m_nCounter;
    if (m_nCounter >= m_nFrames)
    {
        WriteProcessedMaps();
        emit VolumeProcessed(m_scanId);
    }
}

void MapProcessor::DoWriteJuliaMaps()
{
    QStringList filenames;
    if (m_bJuliaNoTissue)
    {
        emit Error("Julia surface finder: " + m_strJuliaSurfaceMessage + "; no maps");
        emit MapsSaved(filenames, m_scanId);
        return;
    }
    NiftiHeader h;
    m_mapWriter.InitializeHeader(&h, NIFTI_FTYPE_NIFTI1_1);
    h.datatype = DT_FLOAT;
    h.dim[0] = 3;
    h.dim[1] = m_nX;
    h.dim[2] = m_nFrames;
    h.dim[3] = 1;
    h.pixdim[0] = 3;
    h.pixdim[1] = m_niftiHeader.pixdim[1];
    h.pixdim[2] = m_niftiHeader.pixdim[3];
    h.pixdim[3] = m_niftiHeader.pixdim[2];

    // extract_psoct_metrics names: <tile>_<map>_<label>.nii with an empty label.
    QString base = m_strFilename;
    base.replace("_processed.nii", "");
    const struct { const char* suffix; const float* data; } maps[] = {
        {"_surf_.nii", m_dataSurfaceFinding},
        {"_aip_.nii", m_dataAIP},
        {"_mip_.nii", m_dataMIP},
        {"_ret_.nii", m_dataRetardance},
        {"_legacy_biref_181um_off5_.nii", m_dataBiref},
        {"_legacy_ori_181um_off5_.nii", m_dataOrientation},
    };
    for (const auto& m : maps)
    {
        const QString fn = base + m.suffix;
        if (!m_mapWriter.Open(qPrintable(fn), h))
        {
            emit Error("Can not open file to save " + fn);
            continue;
        }
        m_mapWriter.WriteDataBlock(m.data, m_nX * m_nFrames * sizeof(float));
        m_mapWriter.Close();
        filenames << fn;
    }
    emit MapsSaved(filenames, m_scanId);
}

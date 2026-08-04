/// @file DataSource.cpp
/// Implements the common acquisition lifecycle and reusable frame storage used by every source.
// Declare the base class implemented in this translation unit.
#include "DataSource.h"
// Hold the common stop-state mutex for the duration of `Stop()`.
#include <QMutexLocker>
// Read the authoritative application scan-mode enumeration.
#include "Global.h"
// Provide Qt debug output retained by acquisition diagnostics.
#include <QDebug>
// Generate a millisecond scan identifier shared by acquisition and recording threads.
#include <QDateTime>

/// Initializes common dimensions, flags, and null buffer owners for a concrete source.
/// @param name Human-readable source name displayed by the GUI.
/// @param parent Optional Qt owner of this QObject.
DataSource::DataSource(const QString& name, QObject *parent) : QObject(parent),
    m_sName(name),
    m_bToStop(false),
    m_nScanMode(0),
    m_nDataSize(0),
    m_nXSize(512),
    m_nYSize(1),
    m_nZSize(1024),
    m_dZFov(1.1),
    m_nProcessMode(0),
    m_bFullSpeedMode(false),
    m_bScanY(false),
    m_nAScanRepeats(1),
    m_nBScanRepeats(1),
    m_nALineFrequency(1),
    m_nALineExtra(20),
    m_nBLineExtra(20),
    m_bufferList(NULL),
    m_bufferUnsigned(NULL),
    m_nTargetFrame(0),
    m_bExternalTrigger(false),
    m_bExternalTriggerEnabled(true),
    m_bOutputCombinedOnly(false),
    m_bRecording(false),
    m_bErrorOccurred(false),
    m_bIgnoreOverwrite(false),
    m_nScanId(0)
{
    m_bActiveSource[0] = true; // Default to channel/source 0 enabled.
    m_bActiveSource[1] = false; // Leave optional channel/source 1 disabled.
    // Calculate the default single-channel frame sample count after X and Z are initialized.
    m_nDataSize = m_nXSize*m_nZSize;
    // A queued `Started()` signal enters `Run()` using this object's current thread affinity.
    connect(this, SIGNAL(Started()), SLOT(Run()));
}

/// Requests termination and releases all base-owned frame storage.
DataSource::~DataSource()
{
    Stop();
    ReleaseDataBuffers();
}

/// Deletes every signed ring buffer and the unsigned staging buffer owned by this base.
void DataSource::ReleaseDataBuffers()
{
    // The outer pointer is null until `ReallocateBuffers()` has created the signed ring.
    if (m_bufferList)
    {
        // Delete each individually allocated frame array before deleting the pointer table.
        for (int i = 0; i < NUM_SECONDARY_BUFFERS; i++)
        {
            delete[] m_bufferList[i];
        }
        delete[] m_bufferList; // Delete the array that stored the 512 frame pointers.
        // Make repeated cleanup safe and advertise that no signed buffers are available.
        m_bufferList = NULL;
    }
    // Delete the one unsigned staging frame when it was allocated.
    if (m_bufferUnsigned)
    {
        delete[] m_bufferUnsigned;
        m_bufferUnsigned = NULL;
    }
}

/// Configures hardware for one scan and schedules the source run loop.
/// @param nScanMode Application scan-mode value supplied by the caller.
/// @return Millisecond epoch identifier stored in every frame emitted by this run.
qlonglong DataSource::Scan(int nScanMode)
{
    m_nScanId = QDateTime::currentMSecsSinceEpoch(); // Cross-thread correlation identifier.
    m_nScanMode = nScanMode; // Retain the requested mode for subclass setup/run decisions.
    // Let the concrete source allocate buffers and create/arm hardware resources.
    DoStartUp();
    // Invoke `Run()` through Qt after startup on the source object's worker thread.
    emit Started();
    return m_nScanId;
}

/// Sets the cooperative stop flag observed by concrete source run/polling loops.
void DataSource::Stop()
{
    QMutexLocker locker(&m_mutex); // Serialize with subclass completion/cancellation changes.
    m_bToStop = true; // Request exit; hardware shutdown occurs when `Run()` calls `DoStop()`.
}

/// Executes the concrete source lifecycle on this object's worker thread.
void DataSource::Run()
{
    m_bToStop = false; // Clear any stop request left from the preceding scan.
    m_bErrorOccurred = false; // Begin without a stale error/rearm prohibition.
    // Block inside the concrete acquisition implementation until it finishes or is stopped.
    DoRun();
    // Stop and release per-run hardware after every normal return from `DoRun()`.
    DoStop();
    // Notify MainWindow only after acquisition and hardware cleanup have both returned.
    emit Stopped();
}

/// Copies hardware-independent scan settings from a GUI-generated variant map.
/// @param info Named scan, averaging, speed, trigger, and recording settings.
/// @return Always `true`; derived sources perform device-specific validation.
bool DataSource::SetScanInfo(const QVariantMap &info)
{
    // Preserve the previous/default processing mode when this optional key is absent.
    if (info.contains("ProcessMode"))
        SetProcessMode(info["ProcessMode"].toInt());

    m_nXSize = info["SizeX"].toInt(); // Image-producing A-lines in each output frame.
    m_nYSize = info["SizeY"].toInt(); // B-lines/frames expected across a 3D volume.
//    m_nZSize = info["SizeZ"].toInt();
    m_nScanMode = Global::ptr()->GetScanMode(); // Authoritative mode selected by the app.
    m_bFullSpeedMode = info["FullSpeed"].toBool(); // Whether processing may be bypassed.

    m_nALineExtra = info["ALineExtra"].toInt(); // Fast-axis flyback samples per line.
    m_nBLineExtra = info["BLineExtra"].toInt(); // Slow-axis flyback lines per volume.
    m_nAScanRepeats = info["AScanAveraging"].toInt(); // Repeats at each lateral sample.
    m_nBScanRepeats = info["BScanAveraging"].toInt(); // Repeats of a complete B-scan.
    // Convert GUI speed from kHz to waveform samples per second.
    m_nALineFrequency = (int)(info["Speed"].toDouble()*1000);
    // Recorded 3D scans use a finite source frame target derived from volume geometry.
    if (m_nScanMode == Global::Mode3D && info["Recording"].toBool())
    {
        // Ordinarily one emitted frame is required for each Y position and B-scan repeat.
        m_nTargetFrame = m_nYSize*m_nBScanRepeats;
        // A-scan repetition changes legacy target accounting to one frame per X/Y position.
        if (m_nAScanRepeats > 1)
            m_nTargetFrame = m_nYSize*m_nXSize;
    }
    else
        // Zero means open-ended preview or recorder-driven completion.
        m_nTargetFrame = 0;

    // A one-dimensional A-line capture cannot contain lateral repeats.
    if (m_nScanMode == Global::Mode1D)
        m_nAScanRepeats = 1;

//    if (m_nAScanRepeats > 1)
//        m_nXSize *= m_nAScanRepeats;

//    if (m_nBScanRepeats > 1)
//        m_nXSize *= m_nBScanRepeats;

    // m_nDataSize is not used for real source
    // Calculate the useful single-channel sample count expected from each mode.
    switch (m_nScanMode)
    {
    case Global::Mode1D:
        // One-dimensional output contains exactly one depth profile.
        m_nDataSize = m_nZSize;
        break;
    case Global::Mode2D:
        // Preserve the existing value; real sources determine their own 2D layout.
        break;
    case Global::Mode3D:
    case Global::Calibration:
        // A B-scan/calibration frame contains `SizeX` complete depth profiles.
        m_nDataSize = m_nZSize*m_nXSize;
        break;
    case Global::PhaseCorrection:
        // Phase-correction output uses the same rectangular sample count as a B-scan.
        m_nDataSize = m_nZSize*m_nXSize;
        break;
    }

    return true;
}

/// Recreates the signed output ring and unsigned staging frame for current geometry/channels.
void DataSource::ReallocateBuffers()
{
    // Remove every allocation from the previous geometry before creating replacements.
    ReleaseDataBuffers();

    // Allocate the pointer table that owns one separately allocated frame per ring position.
    m_bufferList = new short*[NUM_SECONDARY_BUFFERS];
    // Allocate every signed destination large enough for one or two active source planes.
    for (int i = 0; i < NUM_SECONDARY_BUFFERS; i++)
    {
        m_bufferList[i] = new short[m_nZSize*m_nXSize*(IsDualSourceOn()?2:1)];
    }
    // Allocate the unsigned ATS staging frame with the same one/two-plane geometry.
    m_bufferUnsigned = new unsigned short[m_nZSize*m_nXSize*(IsDualSourceOn()?2:1)];
}

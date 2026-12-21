/// @file SweptSourceDigitizer.cpp
/// Implements the live swept-source optical coherence tomography (OCT) acquisition path.
/// The file converts GUI scan settings into galvo waveforms, configures National Instruments
/// data-acquisition (NI-DAQ) tasks, streams samples from an AlazarTech ATS digitizer through
/// direct-memory-access (DMA) buffers, and performs the active-LOW movement tile handshake.
// Declare the class whose methods and members are implemented below.
#include "SweptSourceDigitizer.h"
// Provide the optional `PrintVar(expression)` Qt debugging helper.
#include "PrintVar.h"
// Provide `cos()` and `round()` for smooth galvo flyback and legacy timing calculations.
#include "math.h"
// Provide Qt diagnostic streams such as `qDebug()`, `qInfo()`, and `qCritical()`.
#include <QDebug>
// Provide modal UI error reporting retained by the legacy SLD path.
#include <QMessageBox>
// Provide NI-DAQ constants, task functions, sample types, and error helpers.
#include "NIDAQmx.h"
// Provide legacy NI-IMAQ integer types and compatibility declarations.
#include "niimaq.h"
// Provide global scan modes, objective calibration data, and application settings.
#include "Global.h"
// Provide the worker-thread sleep used while polling the movement request line.
#include <QThread>
// Provide the AlazarTech ATS digitizer configuration and asynchronous DMA API.
#include "AlazarApi.h"
// Provide the legacy interleaved-buffer helper used to separate digitizer channels.
#include "IoBuffer.h"
// Measure setup duration and the minimum response-HIGH handshake duration.
#include <QElapsedTimer>
// Locate the application directory used as the base for TTL log paths.
#include <QCoreApplication>
// Provide a calendar date for timestamp log filenames.
#include <QDate>
// Provide scan start times for unique timestamp log filenames.
#include <QDateTime>
// Create and normalize the timestamp-log directory.
#include <QDir>
// Own each timestamp CSV file.
#include <QFile>
// Extract the parent directory from a timestamp CSV path.
#include <QFileInfo>
// Hold `m_ttlMutex` through a scope and release it automatically.
#include <QMutexLocker>
// Format timestamp rows as UTF-8 text.
#include <QTextStream>
// Store batches of 32-bit counter values read by NI-DAQ callbacks.
#include <vector>

/*
 * Swept-source acquisition pipeline
 * ---------------------------------
 * SetScanInfo() translates UI dimensions/FOV into sample counts and galvo
 * voltage limits. DoStartUp() then creates the X/Y analog waveform and B-line
 * trigger waveform, configures synchronized NI-DAQ tasks, and prepares a ring
 * of Alazar DMA buffers. DoRun() continuously waits for filled DMA buffers,
 * normalizes the selected channel(s), emits DataAvailable, and reposts each
 * buffer. DoStop() and DisposeCameraBuffer() unwind those hardware resources.
 *
 * The file-scope handles and buffers are shared vendor-API state. Only one
 * SweptSourceDigitizer instance may safely own the hardware at a time.
 */

// Define TELESTO2 only in builds that wire the optional swept-laser diode control output.
// #define TELESTO2

// Evaluate a legacy NI/IMAQ call, store its status in local `error`, and jump to `Error` on failure.
#define errChk(fCall) if (error = (fCall), error < 0) {goto Error;} else

// Number of reusable application output buffers allocated by the `DataSource` base class.
#define NUM_RING_BUFFERS 1024

// Compile the active National Instruments DAQ implementation instead of its inactive fallback.
#define DAQ_INSTALLED     1
// Compile external TTL timestamping and movement-handshake support.
#define EXTERNAL_TRIGGER  1

#ifndef PI
// Supply pi for cosine flyback generation when the platform math header did not define it.
#define PI	3.1415926535
#endif

// Evaluate an NI-DAQ call, retain its status in local `error`, and use the common cleanup label.
#define DAQmxErrChk(functionCall) if( DAQmxFailed(error=(functionCall)) ) goto Error; else

// Number of ATS DMA buffers rotated between the board and the processing loop.
#define BUFFER_COUNT 16
// File-level array of board-allocated unsigned 16-bit DMA buffers; only one source may own it.
U16 *BufferArray[BUFFER_COUNT] = { NULL };


// Requested samples in the fast (A-line) and slow (B-line) scan directions.
static int A_line = 512; // Image-producing samples along the fast galvo axis.
static int B_line = 512; // Image-producing lines along the slow galvo axis.

// Total samples include flyback/settling samples that are not emitted as image data.
static int A_line_total; // Fast-axis samples per waveform line, including flyback.
static int B_line_total; // Slow-axis lines per waveform volume, including flyback.

// Analog output endpoints for the X and Y galvo ramps, in volts.
static double Max_VX = 5;  // Highest requested X-galvo voltage.
static double Min_VX = -5; // Lowest requested X-galvo voltage.
static double Max_VY = 5;  // Highest requested Y-galvo voltage.
static double Min_VY = -5; // Lowest requested Y-galvo voltage.

//uInt8 data_sldon[8]={1,1,1,1,1,1,1,1};  // added by BL
//uInt8 data_sldoff[8]={0,0,0,0,0,0,0,0}; // added by BL

// Legacy survey-scan limits retained for compatibility with older scan logic.
static double Max_V_survey = 3;  // Legacy upper survey-galvo voltage, currently unused.
static double Min_V_survey = -3; // Legacy lower survey-galvo voltage, currently unused.
static int Line_survey = 200;    // Legacy survey line count, currently unused.

// NI-DAQ handle for the two-channel analog-output (AO) task that drives the X/Y galvos.
static TaskHandle gMasterAOtaskHandle = 0;
// NI-DAQ handle for the sample-synchronous digital-output (DO) B-line trigger task.
static TaskHandle gSlaveChtaskHandle = 0;
// Optional NI-DAQ handle that drives the TELESTO2 swept-laser diode (SLD) enable lines.
static TaskHandle DOHandle4SLD = 0;
// Counter-input tasks that timestamp rising edges arriving on TTL channels 1 and 2.
static TaskHandle gTimeStampCh1 = 0;
static TaskHandle gTimeStampCh2 = 0;
// Digital-output task that emits the shared arm pulse for both timestamp counters.
static TaskHandle gArmTTL = 0;
// Digital-input task that reads the movement program's active-LOW image request.
static TaskHandle stageReady = 0;
// Digital-output task that tells movement when acquisition is active or complete.
static TaskHandle RunStrip = 0;
// Acquisition geometry and legacy buffer counters shared with the run loop.
static Int32 AcqWinWidth;  // Digitizer samples in one A-line record.
static Int32 AcqWinHeight; // A-line records in one ATS DMA buffer, including flyback records.
static uInt32 BufNum0;     // Legacy channel-A buffer counter reset at each run.
static uInt32 BufNum1;     // Legacy channel-B buffer counter reset at each run.
static unsigned int plotFlag; // Legacy display flag; not read in this implementation.
static unsigned int scan2D_Y = 1; // Legacy scan-direction flag; not read here.
static float64* aoBuffer = NULL; // Owned interleaved voltages: X0,Y0,X1,Y1,...
static uInt8* bLineTrigBuffer = NULL; // Owned 0/1 B-line trigger sample for every galvo sample.

// Alazar board selection and DMA transfer state.
static U32 systemId = 1;       // One-based Alazar chassis/system identifier.
static U32 boardId = 1;        // One-based board identifier within the selected system.
static HANDLE boardHandle = NULL; // Non-owning ATS SDK handle returned for `systemId`/`boardId`.
static U32 bytesPerBuffer = 0; // Total bytes transferred by one posted interleaved DMA buffer.
// Size of the buffers currently held in BufferArray (0 when none are held). The ring is kept for
// the whole recording session and reused by every tile re-arm while the size is unchanged.
static U32 allocatedBytesPerBuffer = 0;

/// Returns every ATS DMA allocation in BufferArray to the board allocator and empties the ring.
static void FreeDmaBuffers()
{
    for (U32 bufferIndex = 0; bufferIndex < BUFFER_COUNT; bufferIndex++)
    {
        if (BufferArray[bufferIndex] != NULL)
        {
            AlazarFreeBufferU16(boardHandle, BufferArray[bufferIndex]);
            BufferArray[bufferIndex] = NULL;
        }
    }
    allocatedBytesPerBuffer = 0;
}

static const double TTL_TIMEBASE_HZ = 100e6; // NI counter source frequency: 100 million ticks/second.
static const double TTL_INV_TIMEBASE = 1.0 / TTL_TIMEBASE_HZ; // Seconds represented by one tick.
static const int MOVEMENT_RESET_TIMEOUT_MS = 30000; // Maximum 30-second wait for request reset HIGH.
static const int MOVEMENT_RESPONSE_MIN_HIGH_MS = 100; // Minimum response HIGH visible to 20-ms polling.

/// Owns one timestamp CSV used by the NI-DAQ callback path.
/// @note Callers serialize access with `SweptSourceDigitizer::m_ttlMutex`.
struct TimeStampWriter
{
    QFile file;       // Owns the operating-system file handle for this CSV.
    QTextStream out;  // Converts numeric fields into comma-separated UTF-8 text.
    quint64 index;    // One-based pulse number written in the first CSV column.

    /// Creates a closed writer whose first emitted pulse will be numbered one.
    TimeStampWriter() : index(1)
    {
    }

    /// Opens or creates a CSV in append mode and writes the column header.
    /// @param filePath Absolute or relative destination filename.
    /// @return `true` when the directory and file are ready for timestamp rows.
    bool open(const QString& filePath)
    {
        // Ensure the parent directory exists before asking QFile to open the destination.
        QDir().mkpath(QFileInfo(filePath).absolutePath());
        // Associate the reusable QFile object with this run's unique path.
        file.setFileName(filePath);
        // Preserve earlier logs by appending; return failure without configuring the stream.
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append))
            return false;

        // Route QTextStream output into the now-open QFile.
        out.setDevice(&file);
        // Make the CSV encoding deterministic across Windows installations.
        out.setCodec("UTF-8");
        // Record elapsed seconds in scientific notation to retain small time differences.
        out.setRealNumberNotation(QTextStream::ScientificNotation);
        // Retain nine digits after the decimal in each elapsed-seconds value.
        out.setRealNumberPrecision(9);
        // Restart pulse numbering for this newly opened run.
        index = 1;
        // Name the three columns before any asynchronous counter callback writes samples.
        out << "index (pulse #), clock (tick #), time since strip start (sec)\n";
        // Commit the header immediately so a partially completed run remains inspectable.
        out.flush();
        return true;
    }

    /// Appends one timestamp sample to the CSV.
    /// @param tick Raw unsigned 32-bit value captured from the 100 MHz counter.
    /// @param seconds Elapsed seconds relative to the shared channel-1 origin.
    void writeRow(quint32 tick, double seconds)
    {
        // Write pulse number, raw counter value, and relative time as one CSV record.
        out << index << ',' << tick << ',' << seconds << '\n';
        // Advance the displayed pulse number for the next callback sample.
        ++index;
    }

    /// Flushes pending text, detaches the stream, and closes the underlying file.
    void close()
    {
        // Flush only while QTextStream still points at a device.
        if (out.device())
            out.flush();
        // Detach before QFile closes so later accidental writes cannot target a closed file.
        out.setDevice(NULL);
        // Commit QFile's buffers and release its operating-system handle when it is open.
        if (file.isOpen())
        {
            file.flush();
            file.close();
        }
    }
};

// Legacy stimulus timing values; currently not consumed by the active setup path.
static float64 initialDelay = 1; // Legacy pre-stimulus delay in seconds; unused by active setup.
static float64 highTime = 0.0002; // Legacy stimulus HIGH duration in seconds; currently unused.
static float64 lowTime = 0.33 - highTime; // Legacy LOW duration completing a 0.33-second cycle.
static int Stim_FREQ = 10000; // Legacy stimulus timing scale/rate; currently unused.
static float64 Stim_Duration = 3; // Legacy total stimulus duration in seconds.
static int N_Stim = round(Stim_Duration / Stim_FREQ); // Legacy derived stimulus count.
static int N_high = round(highTime * Stim_FREQ); // Legacy discrete HIGH samples per cycle.
static int N_low = round(lowTime * Stim_FREQ); // Legacy discrete LOW samples per cycle.
static int N_cycle = N_high + N_low; // Legacy total discrete samples per stimulus cycle.


// static int32 GetTerminalNameWithDevPrefix(TaskHandle taskHandle, const char terminalName[], char triggerName[]);

/// Initializes software state for one swept-source hardware owner.
/// @param parent Optional QObject owner; no hardware resource is parented through this pointer.
SweptSourceDigitizer::SweptSourceDigitizer(QObject *parent) :
    DataSource("Swept Source Digitizer", parent),
    m_nErrorCode(0),
    m_buffer(NULL),
    m_bufAddrSize(0),
    m_bPhaseCorrection(false),
    m_invHz(TTL_INV_TIMEBASE),
    m_tick0(0),
    m_haveT0(false),
    m_ttlConfigured(false),
    m_externalVolumeCompleted(false),
    m_cancelExternalResetWait(false)
{
    // Start with both digitizer channels disabled; the UI enables channel A,
    // channel B, or both before startup.
    m_bActiveSource[1] = false;
    m_bActiveSource[0] = false;

    m_nZSize = 1152; // Default digitizer samples retained for each optical depth profile.
    m_dZFov = 6.94; //2.2  // Default displayed axial field of view, in millimetres.
    m_nALineExtra = 50; // Default fast-axis flyback samples added after each image line.
    m_nBLineExtra = 50; // Default slow-axis flyback lines added after each volume.

    // Mark every cached geometry field invalid so the first startup must allocate buffers.
    m_prevOpt.aline_total = 0;
    m_prevOpt.bline_total = 0;
    m_prevOpt.x_size = 0;
    m_prevOpt.z_size = 0;
    m_prevOpt.active_source0 = false;
    m_prevOpt.active_source1 = false;

    // Build a normalized runtime-relative directory for per-run timestamp CSV files.
    m_ttlLogPath = QDir::cleanPath(
        QCoreApplication::applicationDirPath() + "/../../../resource/logs_TTLpulses");
    // Expose the resolved path in the Qt log so an operator can locate timestamp output.
    qInfo().noquote() << "TTL log path:" << m_ttlLogPath;

    InitBoardHandle(); // Resolve the configured ATS board once for later API calls.
}
/// Leaves hardware shutdown to the explicit `DataSource::Stop()` lifecycle.
SweptSourceDigitizer::~SweptSourceDigitizer()
{
    // Hardware shutdown is handled by DoStop(); these commented calls belong to
    // the older NI-IMAQ camera implementation and are intentionally inactive.
    // if (Iid0 != 0)
    //     imgClose (Iid0, TRUE);
    // if (Iid1 != 0)
    //     imgClose (Iid1, TRUE);
}

/// Resolves the configured ATS system and board into the SDK handle used by all later calls.
void SweptSourceDigitizer::InitBoardHandle()
{
    // systemId/boardId are 1-based identifiers assigned by the Alazar driver.
    // Ask the ATS SDK for the physical board identified by the one-based global IDs.
    boardHandle = AlazarGetBoardBySystemID(systemId, boardId);
    // A null handle means later ATS calls cannot communicate with the digitizer.
    if (boardHandle == NULL)
    {
        printf("Error: Unable to open board system Id %u board Id %u\n", systemId, boardId);
        fflush(0);
    }
}

/// Releases application output storage and the two heap-allocated NI-DAQ waveforms.
void SweptSourceDigitizer::ReleaseDataBuffers()
{
    // Release DataSource image buffers first, then the waveforms owned here.
    DataSource::ReleaseDataBuffers();

    // Delete the interleaved X/Y analog waveform only when it was previously allocated.
    if (aoBuffer)
        delete[] aoBuffer;
    // Clear the file-level pointer so repeated cleanup cannot delete the same allocation.
    aoBuffer =  NULL;

    // Delete the sample-synchronous B-line trigger waveform when present.
    if (bLineTrigBuffer)
        delete[] bLineTrigBuffer;
    // Clear the pointer for the same repeated-cleanup safety reason.
    bLineTrigBuffer = NULL;
}

/// Converts a retained legacy NI-IMAQ error code into display text.
/// @return Empty text for success and, currently, also for negative codes because lookup is disabled.
QString SweptSourceDigitizer::GetErrorMessage()
{
    // m_nErrorCode belongs to the former NI-IMAQ path. Error text lookup is
    // disabled, so negative codes currently produce an empty 256-byte string.
    if (m_nErrorCode < 0)
    {
        Int8 ErrorMessage[256]; // Fixed-size legacy NI-IMAQ destination for a C error string.
        // Initialize the complete C string buffer so the disabled lookup still returns valid text.
        memset(ErrorMessage, 0x00, sizeof(ErrorMessage));

    //    imgShowError(m_nErrorCode, ErrorMessage);
        // Convert the zero-terminated legacy byte buffer into a Qt string for the UI.
        return QString((char*)ErrorMessage);
    }
    else
        // Non-negative status means there is no legacy error to display.
        return "";
}

/// Converts UI scan settings into image dimensions and safe X/Y galvo voltage endpoints.
/// @param info Key/value snapshot supplied by `MainWindow` for the requested scan.
/// @return `true` when computed voltages fit the permitted hardware range.
bool SweptSourceDigitizer::SetScanInfo(const QVariantMap &info)
{
    // Let DataSource load common fields such as X/Y sizes, repeats, and scan ID.
    DataSource::SetScanInfo(info);

    // Extra samples give the galvos time to fly back without entering image data.
    int A_line_extra = m_nALineExtra; // Fast-axis samples reserved for mirror return/settling.
    int B_line_extra = m_nBLineExtra; // Slow-axis lines reserved for mirror return/settling.
    // Begin from a one-line acquisition; the scan-mode switch expands this for 3D mode.
    A_line_total = m_nXSize + A_line_extra;
    A_line = m_nXSize;
    B_line = 1;
    B_line_total = 1;

    // qDebug() << info;
    // Objective calibration converts requested millimetres into half-range volts.
    m_bPhaseCorrection = info["PhaseCorrection"].toBool(); // Preliminary UI phase flag.
    int nObjective = info["Objective"].toInt(); // Index of the selected objective calibration.
    QVariantMap map = Global::mObjectives[nObjective].toMap(); // Selected objective's calibration map.
    double fov_x = info["FovX"].toDouble(); // Requested X field of view, in millimetres.
    double fov_y = info["FovY"].toDouble(); // Requested Y field of view, in millimetres.
    double scale_x = map["volt_x"].toDouble(); // Objective-specific X micrometres per voltage span.
    double scale_y = map["volt_y"].toDouble(); // Objective-specific Y micrometres per voltage span.
    double volt_x = fov_x*1000/scale_x/2; // X half-range in volts after mm-to-um conversion.
    double volt_y =  fov_y*1000/scale_y/2; // Y half-range in volts after mm-to-um conversion.
    //double volt_x = 1.25 ;
    //double volt_y = 1.25 ;
    double offset_x = info["OffsetX"].toDouble()*1000/scale_x/2; // X center offset in volts.
    double offset_y = info["OffsetY"].toDouble()*1000/scale_y/2; // Y center offset in volts.

    int nScanMode = Global::ptr()->GetScanMode(); // Authoritative application mode.

    // Use the authoritative global mode rather than the preliminary map flag.
    m_bPhaseCorrection = (nScanMode == Global::PhaseCorrection);

    // Reject an oversized field before adding center offsets to either axis.
    if (volt_x > 9.99 || volt_y > 9.99)
    {
        emit Error("Voltage will be over 9.99 because FOV was set too large.");
        return false;
    }

    // Select active axes and output dimensions for each acquisition mode.
    switch (nScanMode)
    {
    case Global::Mode1D:
        // Hold both mirrors stationary and acquire one image-producing A-line.
        Max_VX = Min_VX = 0;
        Max_VY = Min_VY = 0;
        A_line = 1;
        A_line_total = A_line + m_nALineExtra;
        break;
    case Global::Mode2D:
    case Global::Calibration:
        // Sweep one selected axis while holding the other at its requested center offset.
        if (!m_bScanY){
            // Default 2D orientation scans X and holds Y fixed.
            Max_VX = offset_x+volt_x;
            Min_VX = offset_x-volt_x;
            Max_VY = Min_VY = offset_y;
        }
        else{
            // Alternate 2D orientation scans Y and holds X fixed.
            Max_VY = offset_y+volt_y;
            Min_VY = offset_y-volt_y;
            Max_VX = Min_VX = offset_x;
        }
        break;
    case Global::Mode3D:
        // Sweep X for each B-line and step Y across the requested number of lines.
        Max_VX = offset_x+volt_x;
        Min_VX = offset_x-volt_x;
        Max_VY = offset_y+volt_y;
        Min_VY = offset_y-volt_y;
        B_line = m_nYSize;
        B_line_total = B_line + B_line_extra;
        //        if (m_nBScanRepeats > 1)
        //        {
        //            A_line_total = A_line + A_line_extra*m_nBScanRepeats;
        //        }
        break;
    case Global::PhaseCorrection:
        // Capture two fast-axis directions in one line for phase-correction calibration.
        Max_VX = offset_x+volt_x;
        Min_VX = offset_x-volt_x;
        Max_VY = offset_y+volt_y;
        Min_VY = offset_y-volt_y;
        A_line_total = A_line + A_line_extra*2;
        B_line_total = 1;
        m_nBLineExtra = 0;
        break;
    }

    // Protect the galvo/DAQ interface from commands outside the configured range.
    if (Max_VX > 9.9 || Max_VY > 9.9 || Min_VX < -9.9 || Min_VY < -9.9)
    {
        emit Error("Voltage will be over 9.99 because offset was set too large.");
        return false;
    }
    // Log the final voltage endpoints and fast-axis geometry for operator debugging.
    qDebug() << Max_VX << Min_VX << Max_VY << Min_VY << A_line << A_line_total;
    return true;
}

/// Allocates output buffers and scan waveforms for the current geometry.
void SweptSourceDigitizer::ReallocateBuffers()
{
    // DataSource owns processed-frame buffers; this class owns only the two
    // synchronized hardware waveforms. There are two AO values per sample.
    DataSource::ReallocateBuffers();

    // Allocate two analog values (X then Y) for every waveform sample.
    aoBuffer = new float64[A_line_total*B_line_total*2];
    // Allocate one digital B-line trigger value for every waveform sample.
    bLineTrigBuffer = new uInt8[A_line_total*B_line_total];

}

/// Prepares one scan's waveforms, NI-DAQ tasks, and ATS asynchronous DMA ring.
/// @note This setup method runs on the data-source worker thread and leaves tasks armed but stopped.
void SweptSourceDigitizer::DoStartUp()
{
    // This method prepares hardware but does not start acquisition; DoRun()
    // starts the slave trigger task, master AO task, and Alazar capture.
    QElapsedTimer et; // Monotonic timer used only to report buffer/setup duration in milliseconds.
    // Start timing before any allocation or hardware configuration work begins.
    et.start();
    // Avoid reallocating large buffers when the effective scan geometry is unchanged.
    if (m_prevOpt.x_size != m_nXSize || m_prevOpt.z_size != m_nZSize ||
        m_prevOpt.aline_total != A_line_total || m_prevOpt.bline_total != B_line_total ||
        m_prevOpt.active_source0 != m_bActiveSource[0] || m_prevOpt.active_source1 != m_bActiveSource[1])
    {
        // Release and recreate application buffers plus AO/DO waveform storage for new geometry.
        ReallocateBuffers();
        // Cache every allocation-dependent dimension for comparison during the next startup.
        m_prevOpt.x_size = m_nXSize;
        m_prevOpt.z_size = m_nZSize;
        m_prevOpt.aline_total = A_line_total;
        m_prevOpt.bline_total = B_line_total;
    }
    // Report cumulative startup time at the end of the allocation phase.
    qDebug() << "Time taken to reallocate data buffer" << et.elapsed();

    //    ReallocateBuffers();    // safer to call it here

    int error = 0; // DAQmx status consumed by DAQmxErrChk and Error.
    unsigned int bytesPerPixel; // Bytes occupied by one signed 16-bit digitizer sample.
    char errBuff[2048] = { '\0' }; // Reserved for extended DAQ error text.
    int32 numMasterWritten; // AO samples accepted per channel.
    int32 doWritten = 0; // Digital trigger samples accepted.
    int nAO = 2; // X and Y are interleaved in aoBuffer.
    int j = 0; // Linear waveform sample index.
    // `A_line_actual` is the non-repeated fast-axis width; `nx` and `ny` are the
    // current fast/slow coordinates; `nxa` maps a repeated sample back to its X position.
    int A_line_actual, nx, ny, nxa;
    int A_line_extra = m_nALineExtra; // Fast-axis flyback sample count for this waveform.
    int B_line_extra = m_nBLineExtra; // Slow-axis flyback line count for this waveform.
    // External TTL work is active only when both the UI selection and internal gate are true.
    const bool external = m_bExternalTriggerEnabled && m_bExternalTrigger;


    // Reset per-run stop and external-handshake state.
    m_bToStop = false; // Allow the upcoming run loop and handshake polling to proceed.
    m_ttlConfigured = false;
    m_externalVolumeCompleted = false;
    m_cancelExternalResetWait = false;
    m_responseHighTimer.invalidate();

    // Select exactly one waveform-generation strategy: phase cross-scan, repeated B-scan,
    // repeated A-scan, or the ordinary raster handled by the final `else` branch.
    if (m_bPhaseCorrection)
    {
        /********** survey mirror scan sequence **********/
        // asuming x&y GMs are at the bottom of the cross-lines before starting this sequence

        // scan y from bottom to top; x is fixed at 0
        // Half the image samples sweep Y; the other half sweep X.
        A_line_actual = A_line/2;
        // Fill the first half with X fixed at zero and Y increasing from minimum to maximum.
        for (j=0; j<A_line_actual; j++)
        {
            // Even interleaved elements drive X; keep X centered during the vertical line.
            aoBuffer[nAO*j] = 0;
            // Odd elements drive Y; linearly interpolate across the requested voltage range.
            aoBuffer[nAO*j+1] = Min_VY + (double)j/((double)A_line_actual-1.0)*(Max_VY - Min_VY);
        }

        // move x&y GMs from top to left
        // Fill the first flyback segment, moving X toward its minimum while moving Y away from max.
        for (j=0; j<A_line_extra; j++)
        {
            // Offset by `A_line` entries to write after the first image-producing sweep.
            aoBuffer[A_line + nAO*j] = (double)j/((double)A_line_extra-1.0)*Min_VX;
            // Move Y from the top of its range toward the lower side during the same interval.
            aoBuffer[A_line + nAO*j+1] = Max_VY + (double)j/((double)A_line_extra-1.0)*Min_VY;
        }

        // scan x from left to right; y is fixed at 0
        // Fill the second image-producing half with Y fixed at zero and X sweeping left to right.
        for (j=0; j<A_line_actual; j++)
        {
            // `A_line_total` skips the complete first sweep/flyback region in the interleaved array.
            aoBuffer[A_line_total + nAO*j] = Min_VX + (double)j/((double)A_line_actual-1.0)*(Max_VX - Min_VX);
            aoBuffer[A_line_total + nAO*j+1] = 0;
        }

        // return x&y GMs from right to bottom
        // Fill the final flyback segment so both mirrors return to the sequence's bottom position.
        for (j=0; j<A_line_extra; j++)
        {
            aoBuffer[A_line_total + A_line + nAO*j] = Max_VX + (double)j/((double)A_line_extra-1.0)*Min_VX;
            aoBuffer[A_line_total + A_line + nAO*j+1] = (double)j/((double)A_line_extra-1.0)*Min_VY;;
        }
        /******* survey mirror scan sequence complete *******/
    }
    else if (m_nBScanRepeats > 1)
    {
        // Repeat each full B-scan while retaining smooth X/Y flyback segments.
        int A_line_total_actual; // One unrepeated line width including its flyback samples.
        int A_line_extra_actual; // One unrepeated line's fast-axis flyback sample count.
        A_line_actual = A_line;
        A_line_total_actual = A_line_total;
        A_line_extra_actual = A_line_extra;
        // Generate every sample in every repeated B-scan as one linear waveform sequence.
        for (; j<A_line_total*B_line_total*m_nBScanRepeats; j++)
        {
            // Fold the linear index into the repeated fast-axis group for the current Y line.
            nx=j%(A_line_total*m_nBScanRepeats);
            // Advance Y only after all requested repeats of the current B-scan line group.
            ny=j/(A_line_total*m_nBScanRepeats);
            // Fold the repeated X coordinate back into one original line plus flyback.
            nxa=nx%A_line_total_actual;
            // A zero X range means the X mirror remains stationary for every waveform sample.
            if (Min_VX == Max_VX)
                aoBuffer[nAO*j] = Max_VX;
            else{
                // Generate the forward X ramp for image-producing samples.
                if (nxa < A_line_actual){
                    aoBuffer[nAO*j] = Min_VX+(double)nxa/((double)A_line_actual-1.0)*(Max_VX-Min_VX);
                }
                else{
                    // Use a cosine curve for a smoother X return during non-image flyback samples.
                    aoBuffer[nAO*j] = (Max_VX+Min_VX)/2+cos(((double)nxa-(double)A_line_actual)/((double)A_line_extra_actual-1.0)*PI)*((Max_VX-Min_VX)/2);
                }
            }

            // Hold Y when the requested range is zero; otherwise ramp image lines then fly back.
            if (Min_VY == Max_VY)
                aoBuffer[nAO*j+1] = Max_VY;
            else{
                // Image-producing B-lines advance Y linearly through its requested range.
                if (ny < B_line)
                    aoBuffer[nAO*j+1] = Min_VY+(double)ny/((double)B_line-1.0)*(Max_VY-Min_VY);
                else
                    // Extra B-lines return Y smoothly toward the start of the next volume.
                    aoBuffer[nAO*j+1] = (Max_VY+Min_VY)/2+cos(((double)ny-(double)B_line)/((double)B_line_extra-1.0)*PI)*((Max_VY-Min_VY)/2);
            }
        }
    }
    else if (m_nAScanRepeats > 1)
    {
        // For multiple A-scan repeats.
        int flow_avg = m_nAScanRepeats; // Number of consecutive samples acquired at each X position.
        // Convert the repeated output width back into the number of unique X positions.
        A_line_actual = A_line/flow_avg;
        // Generate one X/Y pair for every sample in the complete volume waveform.
        for (; j<A_line_total*B_line_total; j++)
        {
            // Recover the sample's X coordinate within its waveform line.
            nx=j%A_line_total;
            // Recover the sample's Y line within the volume.
            ny=j/A_line_total;
            // Map consecutive repeated samples to the same unique X position.
            nxa=nx/flow_avg;
            // Hold X when there is no requested X range.
            if (Min_VX == Max_VX)
                aoBuffer[nAO*j] = Max_VX;
            else{
                // During image capture, ramp according to the unique repeated-sample position.
                if (nx < A_line){
                    aoBuffer[nAO*j] = Min_VX+(double)nxa/((double)A_line_actual-1.0)*(Max_VX-Min_VX);
                }
                else{
                    // During extra samples, return X with a cosine flyback profile.
                    aoBuffer[nAO*j] = (Max_VX+Min_VX)/2+cos(((double)nx-(double)A_line)/((double)A_line_extra-1.0)*PI)*((Max_VX-Min_VX)/2);
                }
            }

            // Hold Y for a zero range or advance/return it according to the current line number.
            if (Min_VY == Max_VY)
                aoBuffer[nAO*j+1] = Max_VY;
            else{
                if (ny < B_line)
                    // Map image-producing B-lines linearly across the Y range.
                    aoBuffer[nAO*j+1] = Min_VY+(double)ny/((double)B_line-1.0)*(Max_VY-Min_VY);
                else
                    // Map extra B-lines onto a smooth Y flyback curve.
                    aoBuffer[nAO*j+1] = (Max_VY+Min_VY)/2+cos(((double)ny-(double)B_line)/((double)B_line_extra-1.0)*PI)*((Max_VY-Min_VY)/2);
            }
        }
        //printf("data[0]: %f, data[2]: %f, data[4]: %f, data[6]: %f, data[2048]: %f, data[2050]: %f,\n", data[0], data[2], data[4], data[6], data[2048], data[2050]);
    }
    else
    {
        // Standard raster: X advances within each line; Y advances between lines.
        // Generate one interleaved X/Y pair for each ordinary raster sample.
        for (; j<A_line_total*B_line_total; j++)
        {
            // Convert the linear waveform index into fast-axis sample and slow-axis line indices.
            nx=j%A_line_total;
            ny=j/A_line_total;
            // Write the X voltage into the even element of the current interleaved pair.
            if (Min_VX == Max_VX)
                //--- Static ---
                aoBuffer[nAO*j] = Max_VX;
            else{
                if (nx < A_line){
                     //--- Forward sawtooth ---
                    aoBuffer[nAO*j] = Min_VX+(double)nx/((double)A_line-1.0)*(Max_VX-Min_VX);

                }
                else{
                    //--- Reverse flyback ---
                    aoBuffer[nAO*j] = (Max_VX+Min_VX)/2+cos(((double)nx-(double)A_line)/((double)A_line_extra-1.0)*PI)*((Max_VX-Min_VX)/2);

                }
            }
            // Write the Y voltage into the odd element of the current interleaved pair.
            if (Min_VY == Max_VY)
                //--- Static ---
                aoBuffer[nAO*j+1] = Max_VY;
            else{
                if (m_bScanY && Global::ptr()->GetScanMode() == Global::Mode2D)
                //--- 2D Mode: Old code for B Scan with Y galvo (fast sawtooth) ---
                {
                    // In Y-oriented 2D mode, Y follows the fast-axis coordinate just like X normally does.
                    if (nx < A_line)
                        //--- Forward sawtooth ---
                        aoBuffer[nAO*j+1] = Min_VY+(double)nx/((double)A_line-1.0)*(Max_VY-Min_VY);
                    else
                        //--- Reverse flyback ---
                        aoBuffer[nAO*j+1] = (Max_VY+Min_VY)/2+cos(((double)nx-(double)A_line)/((double)A_line_extra-1.0)*PI)*((Max_VY-Min_VY)/2);
                }
                else
                {
                    // In 3D or X-oriented mode, Y follows the slow-axis line coordinate.
                    if (ny < B_line)
                        //--- Forward sawtooth ---
                        aoBuffer[nAO*j+1] = Min_VY+(double)ny/((double)B_line-1.0)*(Max_VY-Min_VY);
                    else
                        //--- Reverse flyback ---
                        aoBuffer[nAO*j+1] = (Max_VY+Min_VY)/2+cos(((double)ny-(double)B_line)/((double)B_line_extra-1.0)*PI)*((Max_VY-Min_VY)/2);
                }
            }
        }
    }
    // Generate a short, sample-synchronous digital pulse at every B-line start.
    int totalSamples = A_line_total * B_line_total; // Digital samples in one complete DO waveform.
    int triggerWidth = 5; // Number of initial samples held HIGH at each B-line boundary.
    int triggerOffset = 1;
    // Visit every digital sample and mark whether it belongs to a line-start pulse.
    for (int j = 0; j < totalSamples; j++)
    {
        int nx = j % A_line_total; // Fast-axis coordinate used to recognize the start of a line.

        // Emit HIGH for the first five samples of a line and LOW for the remainder.
        if (nx < triggerOffset & nx < triggerOffset+triggerWidth)
            bLineTrigBuffer[j] = 1;
        else
            bLineTrigBuffer[j] = 0;
    }
    // Confirm that both waveform arrays now contain one complete scan period.
    qDebug() << "Buffers configured";
    int32 samplesPerChan = (int32)(A_line_total * B_line_total); // Samples queued per AO/DO channel.
    qDebug() << "Samples Per Channel:" << samplesPerChan;
    /*********************************************/
    /* Create Tasks                              */
    /*********************************************/

    // Create an empty task that will own both galvo analog-output channels.
    DAQmxErrChk(DAQmxCreateTask("Master AO task", &gMasterAOtaskHandle));
    // Create an empty task that will own the digital B-line trigger channel.
    DAQmxErrChk(DAQmxCreateTask("Slave DO task", &gSlaveChtaskHandle));

    /*********************************************/
    /* Master AO task: galvos                    */
    /*********************************************/

    // Add physical AO0 as X, restricting all generated samples to the safe +/-9.9 V range.
    DAQmxErrChk(DAQmxCreateAOVoltageChan(
        gMasterAOtaskHandle,
        "Dev2/ao0",
        "",
        -9.9,
        9.9,
        DAQmx_Val_Volts,
        NULL));

    // Add physical AO1 as Y with the same voltage range and units.
    DAQmxErrChk(DAQmxCreateAOVoltageChan(
        gMasterAOtaskHandle,
        "Dev2/ao1",
        "",
        -9.9,
        9.9,
        DAQmx_Val_Volts,
        NULL));

    qDebug() << "AO channels created";

    /*********************************************/
    /* Slave DO task: B-line trigger             */
    /*********************************************/

    // IMPORTANT:
    // Use the digital port/line name

    // Reserve port0/line0 as one independent digital line carrying B-line start pulses.
    DAQmxErrChk(DAQmxCreateDOChan(
        gSlaveChtaskHandle,
        "Dev2/port0/line0",
        "",
        DAQmx_Val_ChanPerLine));

    qDebug() << "DO channel created";

    /*********************************************/
    /* Configure AO timing                       */
    /*********************************************/

    // Continuously replay the AO waveform at the configured A-line sample frequency.
    DAQmxErrChk(DAQmxCfgSampClkTiming(
        gMasterAOtaskHandle,
        "",                       // AO uses onboard clock
        m_nALineFrequency,
        DAQmx_Val_Rising,
        DAQmx_Val_ContSamps,
        samplesPerChan));

    // Reserve device-side AO storage for exactly one waveform period per channel.
    DAQmxErrChk(DAQmxCfgOutputBuffer(
        gMasterAOtaskHandle,
        samplesPerChan));

    qDebug() << "AO timing configured";

    /*********************************************/
    /* Configure DO timing synced to AO clock    */
    /*********************************************/

    // The DO task is clocked by the AO sample clock.
    // This is the key part that makes AO and DO sample-synchronous.
    // Use the AO hardware sample clock so each digital trigger bit aligns with one X/Y pair.
    DAQmxErrChk(DAQmxCfgSampClkTiming(
        gSlaveChtaskHandle,
        "/Dev2/ao/SampleClock",
        m_nALineFrequency,
        DAQmx_Val_Rising,
        DAQmx_Val_ContSamps,
        samplesPerChan));

    // Reserve device-side DO storage for one complete B-line trigger waveform.
    DAQmxErrChk(DAQmxCfgOutputBuffer(
        gSlaveChtaskHandle,
        samplesPerChan));

    qDebug() << "DO timing configured from AO sample clock";

    /*********************************************/
    /* Configure DO start trigger from AO start  */
    /*********************************************/

    // Do not export to PFI1 and then listen on PFI2.
    // Use the internal AO start trigger directly.
    // Arm DO until AO starts; the shared internal trigger prevents a one-sample phase offset.
    DAQmxErrChk(DAQmxCfgDigEdgeStartTrig(
        gSlaveChtaskHandle,
        "/Dev2/ao/StartTrigger",
        DAQmx_Val_Rising));

    qDebug() << "DO task configured to start from AO StartTrigger";

    /*********************************************/
    /* Write AO buffer                           */
    /*********************************************/

    // For DAQmxWriteAnalogF64, numSampsPerChan is samples per AO channel.
    // You have 2 AO channels, so aoBuffer must contain:
    // [X0, Y0, X1, Y1, X2, Y2, ...]
    // Length = samplesPerChan * 2.
    // Copy the complete interleaved X/Y waveform into the AO task without starting it yet.
    DAQmxErrChk(DAQmxWriteAnalogF64(
        gMasterAOtaskHandle,
        samplesPerChan,
        0,                         // AutoStart = false
        10.0,
        DAQmx_Val_GroupByScanNumber,
        aoBuffer,
        &numMasterWritten,
        NULL));

    qDebug() << "AO samples written per channel:" << numMasterWritten;

    /*********************************************/
    /* Write DO buffer                           */
    /*********************************************/

    // bLineTrigBuffer must be uInt8*, length = samplesPerChan.
    // Values should be 0 or 1.
    // Copy the complete 0/1 trigger waveform into DO without starting it yet.
    DAQmxErrChk(DAQmxWriteDigitalLines(
        gSlaveChtaskHandle,
        samplesPerChan,
        0,                         // AutoStart = false
        10.0,
        DAQmx_Val_GroupByChannel,
        bLineTrigBuffer,
        &doWritten,
        NULL));

    qDebug() << "DO samples written per channel:" << doWritten;

    qDebug() << "DAQ tasks configured";

    // Create timestamp and movement-handshake tasks only for an enabled external-trigger run.
    if (external)
    {
        const char* counterCh1 = "Dev2/ctr1"; // Counter that timestamps rising edges on channel 1.
        const char* counterCh2 = "Dev2/ctr2"; // Counter that timestamps rising edges on channel 2.
        const char* counterArmInput = "/Dev2/PFI10"; // Common rising-edge arm input for both counters.
        const char* counterArmOutput = "Dev2/port2/line2"; // Software-driven line wired to PFI10.
        const char* timebase = "/Dev2/100MHzTimebase"; // Internal tick source counted between pulses.
        const char* timestampInputCh1 = "/Dev2/PFI1"; // Physical channel-1 pulse input/sample clock.
        const char* timestampInputCh2 = "/Dev2/PFI4"; // Physical channel-2 pulse input/sample clock.
        const char* stageReadyLine = "Dev2/port0/line6"; // Active-LOW movement request input.
        const char* runStripLine = "Dev2/port0/line7";   // Acquisition response output.
        const uInt64 bufferSamples = 100000; // NI-DAQ host buffer capacity per timestamp channel.
        const uInt32 writeEveryN = 1000; // Ask NI-DAQ to invoke the CSV callback every 1,000 pulses.
        uInt8 low = 0; // Idle response/arm output level written before the handshake begins.

        // Create two independent counter tasks so each TTL input retains its own pulse sequence.
        DAQmxErrChk(DAQmxCreateTask("TTL timestamps Ch1", &gTimeStampCh1));
        DAQmxErrChk(DAQmxCreateTask("TTL timestamps Ch2", &gTimeStampCh2));
        // Configure each counter to count upward from zero on every rising timebase edge.
        DAQmxErrChk(DAQmxCreateCICountEdgesChan(
            gTimeStampCh1, counterCh1, "", DAQmx_Val_Rising, 0, DAQmx_Val_CountUp));
        DAQmxErrChk(DAQmxCreateCICountEdgesChan(
            gTimeStampCh2, counterCh2, "", DAQmx_Val_Rising, 0, DAQmx_Val_CountUp));
        // Explicitly reset both raw counters to zero before arming this run.
        DAQmxErrChk(DAQmxSetCICountEdgesInitialCnt(gTimeStampCh1, counterCh1, 0));
        DAQmxErrChk(DAQmxSetCICountEdgesInitialCnt(gTimeStampCh2, counterCh2, 0));

        // Create the software-controlled output that generates one shared counter arm edge.
        DAQmxErrChk(DAQmxCreateTask("Arm TTL timestamp counters", &gArmTTL));
        // Treat all bits in the named physical line as one logical output channel.
        DAQmxErrChk(DAQmxCreateDOChan(
            gArmTTL, counterArmOutput, "", DAQmx_Val_ChanForAllLines));
        // Drive the arm output LOW immediately; a later LOW-to-HIGH transition arms both counters.
        DAQmxErrChk(DAQmxWriteDigitalLines(
            gArmTTL, 1, 1, 10.0, DAQmx_Val_GroupByChannel, &low, NULL, NULL));

        // Make both counters wait for a digital rising edge arriving from the shared arm input.
        DAQmxErrChk(DAQmxSetArmStartTrigType(gTimeStampCh1, DAQmx_Val_DigEdge));
        DAQmxErrChk(DAQmxSetDigEdgeArmStartTrigSrc(gTimeStampCh1, counterArmInput));
        DAQmxErrChk(DAQmxSetDigEdgeArmStartTrigEdge(gTimeStampCh1, DAQmx_Val_Rising));
        DAQmxErrChk(DAQmxSetArmStartTrigType(gTimeStampCh2, DAQmx_Val_DigEdge));
        DAQmxErrChk(DAQmxSetDigEdgeArmStartTrigSrc(gTimeStampCh2, counterArmInput));
        DAQmxErrChk(DAQmxSetDigEdgeArmStartTrigEdge(gTimeStampCh2, DAQmx_Val_Rising));

        // Count the device's 100 MHz timebase instead of counting the external pulses themselves.
        DAQmxErrChk(DAQmxSetCICountEdgesTerm(gTimeStampCh1, counterCh1, timebase));
        DAQmxErrChk(DAQmxSetCICountEdgesTerm(gTimeStampCh2, counterCh2, timebase));
        // Latch the current channel-1 counter value on every rising edge received at PFI1.
        DAQmxErrChk(DAQmxCfgSampClkTiming(
            gTimeStampCh1, timestampInputCh1, 1.0, DAQmx_Val_Rising,
            DAQmx_Val_ContSamps, bufferSamples));
        // Latch the current channel-2 counter value on every rising edge received at PFI4.
        DAQmxErrChk(DAQmxCfgSampClkTiming(
            gTimeStampCh2, timestampInputCh2, 1.0, DAQmx_Val_Rising,
            DAQmx_Val_ContSamps, bufferSamples));

        // Route each batch of 1,000 channel-1 samples to the static callback and this instance.
        DAQmxErrChk(DAQmxRegisterEveryNSamplesEvent(
            gTimeStampCh1, DAQmx_Val_Acquired_Into_Buffer, writeEveryN, 0,
            &SweptSourceDigitizer::OnTTLBatchCh1, this));
        // Route each batch of 1,000 channel-2 samples to its matching callback.
        DAQmxErrChk(DAQmxRegisterEveryNSamplesEvent(
            gTimeStampCh2, DAQmx_Val_Acquired_Into_Buffer, writeEveryN, 0,
            &SweptSourceDigitizer::OnTTLBatchCh2, this));

        // Create a digital-input task for the movement program's request/reset level.
        DAQmxErrChk(DAQmxCreateTask("Read movement request", &stageReady));
        // Reserve port0/line6 as one combined line: HIGH is idle/reset and LOW requests an image.
        DAQmxErrChk(DAQmxCreateDIChan(
            stageReady, stageReadyLine, "", DAQmx_Val_ChanForAllLines));
        // Create a digital-output task for the acquisition program's active/completed response.
        DAQmxErrChk(DAQmxCreateTask("Drive acquisition response", &RunStrip));
        // Reserve port0/line7 as one combined line: LOW is idle/done and HIGH means acquiring.
        DAQmxErrChk(DAQmxCreateDOChan(
            RunStrip, runStripLine, "", DAQmx_Val_ChanForAllLines));
        // Establish the required idle LOW response before movement may issue a request.
        DAQmxErrChk(DAQmxWriteDigitalLines(
            RunStrip, 1, 1, 10.0, DAQmx_Val_GroupByChannel, &low, NULL, NULL));

        // Mark the handshake usable only after all counter, input, and output calls succeeded.
        m_ttlConfigured = true;
        qDebug() << "TTL timestamp and movement-handshake tasks configured";
    }

    /*********************************************/
    // Initialization of Alazar Digitizer Board
    /*********************************************/

    // Each Alazar DMA record contains one complete A-line including flyback samples.
    AcqWinWidth = this->m_nZSize; // One triggered A-line contains this many depth samples.
    AcqWinHeight = A_line_total; // One DMA buffer contains this many triggered A-line records.

    bytesPerPixel = sizeof(Int16); // The downstream path represents each raw sample as 16 bits.
    // Size the single-channel destination used after de-interleaving one DMA buffer.
    m_bufAddrSize = AcqWinWidth * AcqWinHeight * bytesPerPixel;

    RETURN_CODE retCode; // Status returned by ATS SDK calls.
    // TODO: Select clock parameters as required to generate this sample rate.
    //
    // For example:
    // - For internal clocking, if sample rate is 100.e6 (100 MS/s), then: select clock source
    // INTERNAL_CLOCK and sample rate SAMPLE_RATE_100MSPS
    //
    // - For external clocking, where the sampling speed is the same as external clock frequency
    // [K-clock] select clock source FAST_EXTERNAL_CLOCK, sample rate SAMPLE_RATE_USER_DEF, and
    // connect the external clock signal to the EXT CLK BNC connector.
    //
    // - For locking the digitizer clock to an external 10 MHz reference clock, select clock source
    // EXTERNAL_CLOCK_10MHZ_REF, pass the value of the sample clock to generate in Hertz (for
    // example 100000000 for 100 MS/s), and connect the 10 MHz external clock signal to the EXT CLK
    // BNC connector.

    // retCode = AlazarSetCaptureClock(boardHandle,
    //                                INTERNAL_CLOCK,
    //                                 SAMPLE_RATE_200MSPS,
    //                                 CLOCK_EDGE_RISING,
    //                                 0);
    // Clock the ATS acquisition from the swept source's external AC-coupled K-clock input.
    // `SAMPLE_RATE_300MSPS` selects the board's expected external-clock operating range.
    retCode = AlazarSetCaptureClock(boardHandle,
                                  EXTERNAL_CLOCK_AC,
                                    SAMPLE_RATE_300MSPS,
                                    CLOCK_EDGE_RISING,
                                    0);
    // Report a clock-configuration failure; this legacy path currently continues setup afterward.
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarSetCaptureClock failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
    }


    // TODO: Select channel A input parameters as required

    // Configure channel A for DC coupling, +/-400 mV range, and 50-ohm termination.
    retCode = AlazarInputControlEx(boardHandle,
                                   CHANNEL_A,
                                   DC_COUPLING,
                                   INPUT_RANGE_PM_400_MV,
                                   IMPEDANCE_50_OHM);
    // Report channel-A configuration failure without changing the DAQ error variable.
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarInputControlEx failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
    }

    // TODO: Select channel B input parameters as required

    // Apply the same electrical input configuration to channel B.
    retCode = AlazarInputControlEx(boardHandle,
                                   CHANNEL_B,
                                   DC_COUPLING,
                                   INPUT_RANGE_PM_400_MV,
                                   IMPEDANCE_50_OHM);
    // Report channel-B configuration failure without changing the DAQ error variable.
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarInputControlEx failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
    }

    // TODO: Select trigger inputs and levels as required.
    //
    // NOTE: CS (Continuous Streaming) mode does not wait for a trigger event before acquiring
    // a record, therefore trigger-related parameters have no effect.

    // Use trigger engine J with the positive-going external A-line trigger; disable engine K.
    // The numeric levels are ATS trigger thresholds encoded in the board's 8-bit trigger scale.
    retCode = AlazarSetTriggerOperation(boardHandle,
                                        TRIG_ENGINE_OP_J,
                                        TRIG_ENGINE_J,
                                        TRIG_EXTERNAL,
                                        TRIGGER_SLOPE_POSITIVE,
                                        192,
                                        TRIG_ENGINE_K,
                                        TRIG_DISABLE,
                                        TRIGGER_SLOPE_POSITIVE,
                                        128);
    // Report trigger-engine configuration failure and continue through the legacy setup path.
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarSetTriggerOperation failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
    }

    // TODO: Select external trigger parameters as required. AlazarSetExternalTrigger has no effect
    // unless AlazarSetTriggerOperation is configured with TRIG_EXTERNAL as Source.
    // JG-Changing Ex Trigger to 50Ohm input and 2.5V range to match A-line trigger output of Axsun Source
    // Match the Axsun A-line trigger electrically with DC coupling and a 2.5 V/50-ohm input.
    retCode = AlazarSetExternalTrigger(boardHandle,
                                       DC_COUPLING,
                                       ETR_2V5_50OHM);

    // TODO: Set trigger delay as required. Set the time, in sample clocks, to wait after receiving
    // a trigger event before capturing a record for the trigger.

    // NOTE:
    //
    // The trigger delay has a board-specific alignment requirement. Please review the
    // Board-Specific information section of the ATS-SDK guide
    // (https://docs.alazartech.com/ats-sdk-user-guide/latest/board-specific-info.html).

    U32 triggerDelay_samples = 0; // Capture each record immediately after its accepted trigger.
    // Program the delay in digitizer sample clocks.
    retCode = AlazarSetTriggerDelay(boardHandle, triggerDelay_samples);
    // Report delay configuration failure without changing the legacy continue-on-error behavior.
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarSetTriggerDelay failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
    }

    // TODO: Set trigger timeout as required.

    // NOTE:
    //
    // The board will wait for this amount of time for a trigger event. If a trigger event does not
    // arrive, then the board will generate a software trigger. Set the trigger timeout value to 0
    // to force the board to wait forever for a trigger event.
    //
    // IMPORTANT:
    //
    // The trigger timeout value should be set to zero after appropriate trigger parameters have
    // been determined, otherwise the board may trigger if the timeout interval expires before a
    // hardware trigger event arrives.

    // A timeout of zero makes the digitizer wait indefinitely rather than self-trigger in software.
    retCode = AlazarSetTriggerTimeOut(boardHandle, 0);
    // Report timeout configuration failure without changing the legacy continue-on-error behavior.
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarSetTriggerTimeOut failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
    }

    // TODO: Configure AUX I/O connector as required. This sample program configures the AUX I/O to
    // be a trigger output. AUX I/O can also be configured as a frame trigger
    // (AUX_IN_TRIGGER_ENABLE) for imaging applications. Refer to ATS-SDK manual
    // (https://docs.alazartech.com/ats-sdk-user-guide/latest/reference/AlazarConfigureAuxIO.html)
    //retCode = AlazarConfigureAuxIO(boardHandle, AUX_OUT_TRIGGER, 0);
    // Configure the ATS auxiliary connector as a positive-edge frame-trigger input.
    retCode = AlazarConfigureAuxIO(boardHandle, AUX_IN_TRIGGER_ENABLE,TRIGGER_SLOPE_POSITIVE );
    // Report an auxiliary-I/O setup failure while preserving the legacy continue-on-error behavior.
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarConfigureAuxIO failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
    }

    //U32 samplesPerBuffer = AcqWinWidth * AcqWinHeight;
    //qDebug() << "samples per buffer:" << samplesPerBuffer;
    // Log the digitizer record width so buffer-size problems can be correlated with scan settings.
    qDebug() << "AcqWinWidth per buffer:" << AcqWinWidth;

    // TODO: Select which channels to capture (A, B, or both). Channels to capture should be
    // combined using a bitwise OR.
    U32 channelMask = CHANNEL_A; // ATS bit mask passed to the asynchronous acquisition API.
    int channelCount = 1; // Number of enabled channels interleaved in each DMA buffer.
    // Capture both channels when both camera/source checkboxes are active.
    if (m_bActiveSource[0] && m_bActiveSource[1])
    {
        channelMask = (CHANNEL_A | CHANNEL_B);
        channelCount = 2;
    }
    // If only source 1 is active, replace the channel-A default with channel B.
    else if (m_bActiveSource[1])
        channelMask = CHANNEL_B;

    // Get the sample size in bits, and the on-board memory size in samples per channel
    U8 bitsPerSample; // Analog-to-digital converter (ADC) storage width reported by ATS.
    U32 maxSamplesPerChannel; // Board capacity returned for diagnostics/future checks.
    // Query sample width and onboard capacity before calculating host DMA allocation sizes.
    retCode = AlazarGetChannelInfo(boardHandle, &maxSamplesPerChannel, &bitsPerSample);
    // This legacy branch logs failure but continues, so `bitsPerSample` may be invalid on failure.
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarGetChannelInfo failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
    }

    // Calculate the size of each DMA buffer in bytes
    // Round the reported bit width up to a whole number of bytes per stored sample.
    float bytesPerSample = (float)((bitsPerSample + 7) / 8);
    // Include record width, records per buffer, and interleaved channel count, rounding to U32.
    bytesPerBuffer = (U32)(bytesPerSample * AcqWinWidth *AcqWinHeight * channelCount + 0.5);

    U32 bufferIndex; // Zero-based slot used while allocating and posting the 16-buffer DMA ring.
    BOOL success = TRUE; // Tracks ATS setup independently of DAQmx's error value.

    // During a recording session every tile re-arm runs DoStartUp again. Reuse the ring the
    // previous tile allocated when its size still matches; otherwise free it before allocating,
    // so each re-arm can never leak a full set of DMA buffers.
    bool reuseBuffers = (allocatedBytesPerBuffer == bytesPerBuffer);
    for (bufferIndex = 0; bufferIndex < BUFFER_COUNT && reuseBuffers; bufferIndex++)
        reuseBuffers = (BufferArray[bufferIndex] != NULL);
    if (!reuseBuffers)
        FreeDmaBuffers();

    // Allocate each DMA buffer through the ATS SDK so it meets the board's transfer requirements.
    for (bufferIndex = 0; (bufferIndex < BUFFER_COUNT) && success && !reuseBuffers; bufferIndex++)
    {
        // Store the SDK-owned allocation in the corresponding reusable ring slot.
        BufferArray[bufferIndex] = (U16 *)AlazarAllocBufferU16(boardHandle, bytesPerBuffer);
        // Stop allocating after the first null pointer; earlier buffers remain for cleanup.
        if (BufferArray[bufferIndex] == NULL)
        {
            printf("Error: Alloc %u bytes failed\n", bytesPerBuffer); fflush(0);
            success = FALSE;
        }
    }
    if (!reuseBuffers && success)
        allocatedBytesPerBuffer = bytesPerBuffer;
    qDebug() << (reuseBuffers ? "Reusing" : "Allocated") << BUFFER_COUNT << "DMA buffers of"
             << bytesPerBuffer << "bytes";

    // Configure asynchronous capture only when every required host DMA buffer exists.
    if (success)
    {
        // Require explicit capture start, use no-pre-trigger records (NPT), and stream through FIFO.
        U32 admaFlags = ADMA_EXTERNAL_STARTCAPTURE | ADMA_NPT | ADMA_FIFO_ONLY_STREAMING;
        //if (channelCount > 1)

        // Describe the infinite record stream and its channel/record geometry to the ATS driver.
        retCode = AlazarBeforeAsyncRead(boardHandle, channelMask,
                                        0, //No preTriggerSamples
                                        AcqWinWidth,
                                        AcqWinHeight,
                                        0x7FFFFFFF, // Ignored. Behave as if infinite acquisition
                                        admaFlags);
        // Prevent buffer posting if the driver rejects the asynchronous read configuration.
        if (retCode != ApiSuccess)
        {
            printf("Error: AlazarBeforeAsyncRead failed -- %s\n", AlazarErrorToText(retCode)); fflush(0);
            success = FALSE;
        }
    }

    // Add the buffers to a list of buffers available to be filled by the board

    // Hand every allocated buffer to the board so DMA has destinations before capture starts.
    for (bufferIndex = 0; (bufferIndex < BUFFER_COUNT) && (success == TRUE); bufferIndex++)
    {
        U16 *pBuffer = BufferArray[bufferIndex]; // Current board-compatible ring allocation.
        // Queue this byte range for one future asynchronous board-to-host transfer.
        retCode = AlazarPostAsyncBuffer(boardHandle, pBuffer, bytesPerBuffer);
        // Stop posting after the first failure; `DoStop()`/cleanup must unwind the partial ring.
        if (retCode != ApiSuccess)
        {
            printf("Error: AlazarPostAsyncBuffer %u failed -- %s\n", bufferIndex,
                   AlazarErrorToText(retCode));
            success = FALSE;
        }
    }


    // Record enabled-channel state so future startups can detect configuration changes.
    // Remember that channel A participated so a later enable-state change triggers reallocation.
    if (m_bActiveSource[0])
    {
        // This empty legacy block formerly held channel-A-specific setup on a false-to-true change.
        if (!m_prevOpt.active_source0)
        {
        }
        m_prevOpt.active_source0 = true;
    }


    /*********************************************/
    // Initialization of camera-2
    /*********************************************/
    // Remember the same enable state for channel B.
    if (m_bActiveSource[1])
    {
        // This empty legacy block formerly held channel-B-specific setup on a false-to-true change.
        if (!m_prevOpt.active_source1)
        {
        }
        m_prevOpt.active_source1 = true;
    }

    // Report total elapsed setup time from allocation through DMA buffer posting.
    qDebug() << "Time taken to start up" << et.elapsed();

//}

Error:
    // DAQmxErrChk jumps here. ATS failures use success/console diagnostics and
    // currently do not assign error, so they do not enter this cleanup branch.
    // Only NI-DAQ errors stored by `DAQmxErrChk` enter this common shutdown/reporting path.
    if (error)
    {
        // Convert the most recent NI-DAQ failure into a detailed human-readable diagnostic.
        DAQmxGetExtendedErrorInfo(errBuff, sizeof(errBuff));
        QString msg = "Error occurred while starting up. "; // Prefix identifying lifecycle phase.
        // Append the device/driver explanation supplied by NI-DAQmx.
        msg += errBuff;

        // Prevent `DoRun()` from entering or continuing its acquisition loop.
        m_bToStop = true;
        // Clear any partially created hardware tasks and restore safe digital outputs.
        DoStop();
        // Write the same diagnostic to developer output and the UI-facing Error signal.
        qDebug() << msg;
        emit Error(msg);
    }
}

/// Polls movement Digital Out until it reaches the requested handshake level.
/// @param expectedLevel `0` for an active image request or `1` for idle/reset.
/// @param timeoutMs Maximum wait in milliseconds; negative means no timeout.
/// @param description Plain-language state named in timeout/read-error messages.
/// @param errorMessage Output string populated only when polling fails.
/// @return `true` after one successful read of `expectedLevel`; otherwise `false`.
bool SweptSourceDigitizer::WaitForMovementRequestLevel(
    uInt8 expectedLevel,
    int timeoutMs,
    const QString& description,
    QString& errorMessage)
{
    // Poll the static digital level so Stop remains responsive during either handshake wait.
    QElapsedTimer timer; // Monotonic elapsed-time source for the optional timeout.
    // Start the timeout window immediately before the first physical line read.
    timer.start();
    // Continue polling until the requested level appears or another thread requests Stop.
    while (!m_bToStop)
    {
        int32 samplesRead = 0; // Number of digital samples NI-DAQ actually returned.
        // Initialize to the opposite level so a zero-sample read cannot be mistaken for success.
        uInt8 pinValue = expectedLevel == 0 ? 1 : 0;
        // Read one sample from movement Digital Out with a short timeout to keep Stop responsive.
        const int32 readError = DAQmxReadDigitalLines(
            stageReady,
            1,
            0.1,
            DAQmx_Val_GroupByChannel,
            &pinValue,
            1,
            &samplesRead,
            NULL,
            NULL);
        // Convert any hardware/driver read failure into a message for the calling run loop.
        if (DAQmxFailed(readError))
        {
            char errorBuffer[2048] = { '\0' }; // Fixed C buffer receiving NI-DAQ diagnostic text.
            // Ask NI-DAQmx to describe its most recent failure.
            DAQmxGetExtendedErrorInfo(errorBuffer, sizeof(errorBuffer));
            // Include the handshake phase so the operator knows which level was expected.
            errorMessage = QString("Unable to read movement request while waiting for %1: %2")
                .arg(description, QString::fromLocal8Bit(errorBuffer));
            return false;
        }
        // Accept a request/reset only when one real sample exactly matches the desired level.
        if (samplesRead == 1 && pinValue == expectedLevel)
            return true;
        // Convert an expired finite wait into a phase-specific timeout message.
        if (timeoutMs >= 0 && timer.elapsed() >= timeoutMs)
        {
            errorMessage = QString("Timed out waiting for %1.").arg(description);
            return false;
        }
        // Yield the worker briefly instead of busy-spinning while movement remains unchanged.
        QThread::msleep(5);
    }
    // A Stop/cancel request exits without fabricating a hardware error message.
    return false;
}

/// Executes one configured acquisition until Stop, an external tile target, or an error.
/// The method opens TTL logs, accepts the movement request, arms timestamp counters and ATS DMA,
/// starts synchronized galvo/trigger output, converts completed DMA buffers, and emits frames.
/// @note This method blocks the data-source worker thread; NI-DAQ timestamp callbacks run separately.
void SweptSourceDigitizer::DoRun()
{
    // Select the next reusable DataSource output buffer across successive runs.
    static qlonglong buffer_index = 0; // Process-wide sequence selecting reusable Qt output buffers.

    // Honor a Stop request that arrived between startup completion and entry into this method.
    if (m_bToStop)
        return;

    int error = 0; // DAQmx status for the shared Error label.
    U16* bufAddr0 = NULL; // Start of channel A samples in the completed DMA buffer.
    U16* bufAddr1 = NULL; // Start of channel B samples (or same buffer if B-only).
    char errBuff[2048] = { '\0' }; // Receives detailed NI-DAQ error text during failure handling.
    int counter = 0; // Frame number emitted with DataAvailable.
    const bool external = m_bExternalTriggerEnabled && m_bExternalTrigger; // Effective TTL mode.
    // Use one frame when no explicit tile target is set; recorder completion can still stop later.
    const int tileFrameTarget = m_nTargetFrame > 0 ? m_nTargetFrame : 1;
    uInt8 low = 0;  // Physical LOW value used for request acceptance and output reset.
    uInt8 high = 1; // Physical HIGH value used to arm counters and announce acquisition start.
    QString runError; // Human-readable ATS, filesystem, or handshake failure for the Error label.
    // Set the Buffer index to zero
    BufNum0 = 0; // Reset legacy channel-A completed-buffer count for this run.
    BufNum1 = 0; // Reset legacy channel-B completed-buffer count for this run.
    //    printf("A_line_total: %d:\n", A_line_total);
    //    printf("A_LINE_FREQ: %d:\n", m_nALineFrequency);

    BOOL success = TRUE; // ATS transfer state; FALSE causes acquisition-loop termination.
    RETURN_CODE retCode; // Status returned by each AlazarTech SDK operation.
    int nDataSizeInBytes = m_nZSize*A_line*sizeof(Int16); // Useful image bytes/channel.
    int nDataExtraInBytes = m_nZSize*m_nALineExtra*sizeof(Int16); // Flyback bytes to skip.
    int nDataSize = m_nZSize*A_line; // Useful samples/channel.

    // Prepare fresh timestamp state and two uniquely named CSV files for an external tile.
    if (external)
    {
        // Refuse to start if startup did not create every task required by the TTL protocol.
        if (!m_ttlConfigured || !gTimeStampCh1 || !gTimeStampCh2 ||
            !gArmTTL || !stageReady || !RunStrip)
        {
            runError = "External TTL tasks were not configured during startup.";
            goto Error;
        }

        m_invHz = TTL_INV_TIMEBASE; // Restore the 100 MHz tick-to-seconds conversion.
        m_tick0 = 0; // Clear the old channel-1 zero-time tick.
        m_haveT0 = false; // Require channel 1 to establish a new origin for this tile.
        // Discard channel-2 ticks retained from any earlier run.
        m_pendingTicksCh2.clear();

        QDir logDirectory(m_ttlLogPath); // Mutable directory cursor for the root and date folder.
        // Create the configured root log directory when it does not already exist.
        if (!logDirectory.exists() && !logDirectory.mkpath("."))
        {
            runError = QString("Unable to create TTL log directory: %1").arg(m_ttlLogPath);
            goto Error;
        }

        const QString day = QDate::currentDate().toString("yyyy_MM_dd"); // Daily folder name.
        // Create and enter the daily subdirectory so each date groups its own tile logs.
        if (!logDirectory.mkpath(day) || !logDirectory.cd(day))
        {
            runError = QString("Unable to create TTL date directory below: %1").arg(m_ttlLogPath);
            goto Error;
        }

        // Millisecond-resolution wall-clock text differentiates files from successive tiles.
        const QString timestamp = QDateTime::currentDateTime().toString("yyyy_MM_dd__HH_mm_ss_zzz");
        // Build absolute, channel-specific filenames sharing the same tile timestamp.
        const QString filePathCh1 = logDirectory.absoluteFilePath(
            QString("TTL_strip_%1_Ch1.csv").arg(timestamp));
        // Use a matching timestamp with a channel-2 suffix for the second counter stream.
        const QString filePathCh2 = logDirectory.absoluteFilePath(
            QString("TTL_strip_%1_Ch2.csv").arg(timestamp));

        {
            // Prevent NI-DAQ callbacks from accessing writer pointers while they are replaced/opened.
            QMutexLocker locker(&m_ttlMutex);
            // Replace any previous writer objects with fresh closed writers for this tile.
            m_ttlWriterCh1.reset(new TimeStampWriter());
            m_ttlWriterCh2.reset(new TimeStampWriter());
            // Open channel 1 first because it defines the shared relative-time origin.
            if (!m_ttlWriterCh1->open(filePathCh1))
            {
                runError = QString("Unable to open TTL log: %1").arg(filePathCh1);
            }
            // Open channel 2 only after channel 1 succeeded; retain the first failure message.
            else if (!m_ttlWriterCh2->open(filePathCh2))
            {
                runError = QString("Unable to open TTL log: %1").arg(filePathCh2);
            }
        }
        // Use common task cleanup when either log could not be created.
        if (!runError.isEmpty())
            goto Error;

        // Print both final native paths so the operator can locate this tile's logs.
        qInfo().noquote() << "[TTL] Logging channel 1 to" << QDir::toNativeSeparators(filePathCh1);
        qInfo().noquote() << "[TTL] Logging channel 2 to" << QDir::toNativeSeparators(filePathCh2);

    }
    else
    {
        // A non-external run must not leave writers accessible to callbacks from an earlier run.
        QMutexLocker locker(&m_ttlMutex);
        // Flush, close, and destroy channel 1's writer when it exists.
        if (m_ttlWriterCh1)
        {
            m_ttlWriterCh1->close();
            m_ttlWriterCh1.reset();
        }
        // Flush, close, and destroy channel 2's writer independently.
        if (m_ttlWriterCh2)
        {
            m_ttlWriterCh2->close();
            m_ttlWriterCh2.reset();
        }
        // Drop timestamp samples that cannot belong to this non-external acquisition.
        m_pendingTicksCh2.clear();
    }

    // Enter hardware operation only while the ATS setup state remains successful.
    if (success)
    {
        U32 buffersCompleted = 0; // Drives the circular DMA slot selection.
        U32 bufferIndex; // Current zero-based slot in the 16-entry ATS DMA ring.

        // In external mode, wait for movement before the digitizer or galvos are started.
        if (external)
        {
            // Start sampling movement Digital Out on the configured request input line.
            DAQmxErrChk(DAQmxStartTask(stageReady));

            // LOW is a latched request, so accept it even if it arrived while
            // MainWindow was closing the previous file and rebuilding tasks.
            qDebug() << "Waiting for active-low movement request";
            // A LOW sample is sufficient; this implementation does not require observing a prior HIGH.
            if (!WaitForMovementRequestLevel(
                    low,
                    -1,
                    "active-low movement request",
                    runError))
            {
                // A user Stop is a normal cancellation, so return without emitting a hardware error.
                if (m_bToStop)
                    return;
                // A timeout/read failure follows the shared cleanup/error-reporting path.
                goto Error;
            }

            qDebug() << "Movement request received; arming swept-source acquisition";

            // Arm timestamp capture only after accepting this tile request so
            // pre-request pulses cannot enter the tile's CSV files.
            // Start both buffered counter tasks; they remain armed until the shared edge arrives.
            DAQmxErrChk(DAQmxStartTask(gTimeStampCh1));
            DAQmxErrChk(DAQmxStartTask(gTimeStampCh2));
            // Drive the arm line HIGH to create the rising edge seen on PFI10 by both counters.
            DAQmxErrChk(DAQmxWriteDigitalLines(
                gArmTTL, 1, 1, 10.0, DAQmx_Val_GroupByChannel, &high, NULL, NULL));
            // Hold HIGH for 1 ms so the physical wiring and both counter inputs can observe the edge.
            QThread::msleep(1);
            // Return the arm output LOW; the counters remain armed and wait for timestamp pulses.
            DAQmxErrChk(DAQmxWriteDigitalLines(
                gArmTTL, 1, 1, 10.0, DAQmx_Val_GroupByChannel, &low, NULL, NULL));
            qDebug() << "[TTL] Timestamp counters armed";
        }

        // Arm the digitizer only after the external stage handshake completes,
        // so its DMA ring cannot fill while the software is still waiting.
        // Tell the ATS driver to begin filling the DMA buffers posted during `DoStartUp()`.
        retCode = AlazarStartCapture(boardHandle);
        // Convert an ATS start failure into the common QString-based error path.
        if (retCode != ApiSuccess)
        {
            runError = QString("AlazarStartCapture failed: %1")
                .arg(AlazarErrorToText(retCode));
            goto Error;
        }

        // Arm the slave first so it is ready when starting AO emits its start trigger.
        // Start DO first; it waits internally for the AO StartTrigger configured at startup.
        DAQmxErrChk(DAQmxStartTask(gSlaveChtaskHandle));
        // Starting AO begins galvo samples and simultaneously releases the synchronized DO task.
        DAQmxErrChk(DAQmxStartTask(gMasterAOtaskHandle));

        // Tell movement that the request was accepted only after ATS and scan outputs are running.
        if (external)
        {
            // Drive acquisition Digital Out LOW-to-HIGH and keep it HIGH through image collection.
            DAQmxErrChk(DAQmxWriteDigitalLines(
                RunStrip, 1, 1, 10.0, DAQmx_Val_GroupByChannel, &high, NULL, NULL));
            m_responseHighTimer.start(); // Begin enforcing the minimum externally visible HIGH time.
            qDebug() << "Digitizer and scan outputs started; acquisition response HIGH";
        }

        // Reuse completed DMA buffers until Stop, failure, or the current tile target is reached.
        while (!m_bToStop)
        {
            // Five seconds exceeds the expected fill time for one posted DMA buffer.
            const U32 timeout_ms = 5000;

            // Wait for the buffer at the head of the list of available buffers
            // to be filled by the board.
            bufferIndex = buffersCompleted % BUFFER_COUNT; // Wrap completion count into ring index.
            U16 *pBuffer = BufferArray[bufferIndex]; // DMA allocation expected to complete next.

            // Block until the ATS driver fills this buffer or the five-second timeout expires.
            retCode = AlazarWaitAsyncBufferComplete(boardHandle, pBuffer, timeout_ms);
            // Mark transfer failure; the legacy loop continues to the copy section before breaking.
            if (retCode != ApiSuccess)
            {
                printf("Error: AlazarWaitAsyncBufferComplete failed -- %s\n",
                       AlazarErrorToText(retCode));
                success = FALSE;
            }

            // Only a successfully completed DMA buffer contains new sample data to address.
            if (success)
            {
                // The buffer is full and has been removed from the list
                // of buffers available for the board

                buffersCompleted++; // Advance the ring head for the next loop iteration.

                // TODO: Process sample data in this buffer.

                // NOTE:
                //
                // While you are processing this buffer, the board is already filling the next
                // available buffer(s).
                //
                // You MUST finish processing this buffer and post it back to the board before
                // the board fills all of its available DMA buffers and on-board memory.
                //
                // Samples are arranged in the buffer as follows: S0A, S0B, ..., S1A, S1B, ...
                // with SXY the sample number X of channel Y.
                //
                // A 12-bit sample code is stored in the most significant bits of in each 16-bit
                // sample value.
                // Sample codes are unsigned by default. As a result:
                // - a sample code of 0x0000 represents a negative full scale input signal.
                // - a sample code of 0x8000 represents a ~0V signal.
                // - a sample code of 0xFFFF represents a positive full scale input signal.

                //bufAddr0 = (Int16*)pBuffer;
                //bufAddr1 = (Int16*)pBuffer + bytesPerBuffer/sizeof(Int16)/2;
                // Channel A begins at the first sample of the returned DMA allocation.
                bufAddr0 = pBuffer;
                // Legacy two-plane calculation points channel B at the second half of the byte range.
                bufAddr1 = pBuffer + bytesPerBuffer/sizeof(U16)/2;
                // A B-only acquisition stores its selected channel starting at the first sample.
                if (!m_bActiveSource[0] && m_bActiveSource[1])
                    bufAddr1 = pBuffer;
            }

            // Copy only useful samples into an application buffer; the DMA buffer
            // must be reposted quickly so the board does not exhaust its ring.
            // Select the next reusable signed destination and advance the persistent sequence number.
            m_buffer = (short int*)m_bufferList[(buffer_index++)%NUM_SECONDARY_BUFFERS];
            // Copy channel A into the unsigned staging area when source 0 is enabled.
            if (m_bActiveSource[0])
            {
                // Phase correction concatenates two half-lines separated by flyback data.
                if (m_bPhaseCorrection)
                {
                    // Copy the first useful half-line from the beginning of the DMA channel plane.
                    memcpy(m_bufferUnsigned, bufAddr0, nDataSizeInBytes/2);
                    // Skip flyback bytes, then append the second useful half-line.
                    memcpy(((unsigned char*)m_bufferUnsigned)+nDataSizeInBytes/2, ((unsigned char*)bufAddr0)+nDataSizeInBytes/2+nDataExtraInBytes, nDataSizeInBytes/2);
                }
                else
                    // Ordinary acquisition copies the complete useful A-channel image plane.
                    memcpy(m_bufferUnsigned, bufAddr0, nDataSizeInBytes);
            }
            // In B-only mode reverse each spectral line to match the orientation
            // expected by downstream processing.
            if (!m_bActiveSource[0] && m_bActiveSource[1])
            {
                // Apply the same split-half extraction to a B-only phase-correction frame.
                if (m_bPhaseCorrection)
                {
                    memcpy(m_bufferUnsigned, bufAddr1, nDataSizeInBytes/2);
                    memcpy(((unsigned char*)m_bufferUnsigned)+nDataSizeInBytes/2, ((unsigned char*)bufAddr1)+nDataSizeInBytes/2+nDataExtraInBytes, nDataSizeInBytes/2);
                }
                else
                {
                    // Ordinary B-only data is copied line by line with its spectral order reversed.
                    //    memcpy(m_buffer, bufAddr1, nDataSizeInBytes);
                    // Visit each A-line and reverse its depth-sample order into the destination.
                    for (int j = 0; j < A_line; j++)
                    {
                        U16* p = ((U16*)m_bufferUnsigned)+j*m_nZSize; // Destination line start.
                        U16* p2 = ((U16*)bufAddr1)+j*m_nZSize; // Source line start in ATS memory.
                        // Copy each source depth sample into the mirrored destination position.
                        for (int i = 0; i < m_nZSize; i++)
                            p[m_nZSize-1-i] = p2[i];
                    }
                }
            }
            // Dual-channel samples arrive interleaved; split even and odd samples
            // into two contiguous channel planes in m_bufferUnsigned.
            if (m_bActiveSource[0] && m_bActiveSource[1])
            {
                // In dual-channel phase mode, append B's two useful halves after channel A.
                if (m_bPhaseCorrection)
                {
                    memcpy(((unsigned char*)m_bufferUnsigned)+nDataSizeInBytes, bufAddr1, nDataSizeInBytes/2);
                    memcpy(((unsigned char*)m_bufferUnsigned)+nDataSizeInBytes+nDataSizeInBytes/2, ((unsigned char*)bufAddr1)+nDataSizeInBytes/2+nDataExtraInBytes, nDataSizeInBytes/2);
                }
                else
                {
                    // Ordinary dual-channel data is interleaved sample-by-sample in one DMA plane.
                    //                memcpy(((char*)m_buffer)+nDataSizeInBytes, bufAddr1, nDataSizeInBytes);
                    // De-interleave both ATS channels for every image-producing A-line.
                    for (int j = 0; j < A_line; j++)
                    {
                        //JG 5/4/26 De-interleave CH1 & CH2 , leaving flipping for now, will undo later
                        //JG 6/18/26 Removing the flip
                        U16* p_ch1 = ((U16*)m_bufferUnsigned)+j*m_nZSize; // Channel-A destination line.
                        U16* p_ch2 = ((U16*)m_bufferUnsigned)+nDataSize+j*m_nZSize; // Channel-B line.
                        U16* p2 = ((U16*)bufAddr0)+j*m_nZSize*2; // Interleaved DMA line start.
                        // Even DMA samples belong to A and odd samples belong to B.
                        for (int i = 0; i < m_nZSize; i++){
                            p_ch1[i] = p2[2*i];
                            //p_ch2[m_nZSize-1-i] = p2[2*i+1];
                            p_ch2[i] = p2[2*i+1];
                        }
                    }


                    // int nSizePerLine = m_nZSize*sizeof(Int16);
                    // for (int i = 0; i < A_line; i++)
                    // {
                    //    memcpy(((char*)m_buffer)+nDataSizeInBytes+nSizePerLine*(A_line-1-i), ((char*)bufAddr1)+nSizePerLine*i, nSizePerLine);
                    // }
                }
            }

            //        if (m_nTargetFrame <= 0 || counter < m_nTargetFrame)
            // Convert the ADC's unsigned midpoint representation to signed samples.
            int nSize = nDataSize*(IsDualSourceOn()?2:1); // Total staged samples across active planes.
            // Shift unsigned ATS codes around zero so downstream processors receive signed spectra.
            for (int i = 0; i < nSize; i++)
            {
                m_buffer[i] = (int)(m_bufferUnsigned[i]) - 32768;
            }
            // Queue this reusable buffer, sample count, frame number, and scan ID to consumers.
            emit DataAvailable(m_buffer, nDataSize*(IsDualSourceOn()?2:1), counter, m_nScanId);

            // Add the buffer to the end of the list of available buffers.
            // Return the processed DMA allocation to the ATS driver for a future transfer.
            if (success)
            {
                // Repost the exact byte range originally allocated for this ring slot.
                retCode = AlazarPostAsyncBuffer(boardHandle, pBuffer, bytesPerBuffer);
                // Stop acquisition after the first repost failure to prevent DMA-ring starvation.
                if (retCode != ApiSuccess)
                {
                    printf("Error: AlazarPostAsyncBuffer failed -- %s\n",
                           AlazarErrorToText(retCode));
                    success = FALSE;
                }
            }
            // If the acquisition failed, exit the acquisition loop
            if (!success)
                break;

            counter++; // Number the next emitted frame and update tile-completion accounting.
            // Now get next buffer
            BufNum0 ++; // Preserve the legacy per-channel counters for compatibility/debugging.
            BufNum1 ++;

            // End an externally triggered tile after its requested number of emitted frames.
            // When recording is active with no source target, recorder completion stops the tile.
            if (external &&
                (m_nTargetFrame > 0 || !m_bRecording) &&
                counter >= tileFrameTarget)
            {
                {
                    // Serialize completion/stop state with UI-thread cancellation and recorder slots.
                    QMutexLocker locker(&m_mutex);
                    // Mark this as normal completion so DoStop may perform response/reset handshake.
                    m_externalVolumeCompleted = true;
                    // Exit the DMA loop after the current complete frame has been emitted.
                    m_bToStop = true;
                }
                qDebug() << "Tile frame target reached after"
                         << counter << "image(s)";
                break;
            }

            //     QThread::msleep(m_bFullSpeedMode?1:1);
        //  JG 5/4/26 Disabling this sleep, slows down 100 kHz swept source not sure if needed for other interfaces
            // Simply remove the sleep() call.
        }
    }
Error:
    // Stop all tasks and prevent automatic tile restart after a DAQ or ATS failure.
    // Supply a generic ATS failure message when no earlier branch produced a specific one.
    if (!success && runError.isEmpty())
        runError = "Alazar acquisition failed.";
    // Enter error cleanup for either an NI-DAQ status or a textual ATS/filesystem failure.
    if (error || !runError.isEmpty())
    {
        {
            // Prevent the completion handshake/rearm path from treating this failure as a valid tile.
            QMutexLocker locker(&m_mutex);
            m_externalVolumeCompleted = false;
            m_cancelExternalResetWait = true;
        }
        m_bErrorOccurred = true; // Tell MainWindow that automatic external rearming is unsafe.
        QString msg = runError; // Begin with any specific failure recorded above.
        // Add generic collection context unless Stop was already requested.
        if (!m_bToStop)
        {
            // Separate an existing specific message from the generic acquisition context.
            if (!msg.isEmpty())
                msg += " ";
            msg += "Error occurred while collecting data. ";
        }

        // Append the NI driver explanation when an NI-DAQ call caused the jump.
        if (DAQmxFailed(error))
        {
            DAQmxGetExtendedErrorInfo(errBuff, sizeof(errBuff));
            msg += errBuff;
        }

        // Abort/clear hardware immediately because `DataSource::Run()` may not reach normal cleanup.
        DoStop();
        // Publish the complete message to developer output and the UI error handler.
        qDebug() << msg;
        emit Error(msg);
    }
}

/// Accepts recorder completion as authoritative completion of the current external tile.
/// @note May be called through a Qt slot from the UI thread while `DoRun()` owns the worker thread.
void SweptSourceDigitizer::CompleteExternalVolume()
{
    // Recorder completion is authoritative when recording began during an
    // already-running preview and m_nTargetFrame was therefore left at zero.
    // Serialize the three shared completion flags with Stop, error handling, and `DoStop()`.
    QMutexLocker locker(&m_mutex);
    // Ignore late recorder notifications when TTL mode is disabled or acquisition already failed.
    if (!m_bExternalTriggerEnabled || !m_bExternalTrigger || m_bErrorOccurred)
        return;

    m_externalVolumeCompleted = true; // Permit normal response-LOW and request-reset handling.
    m_cancelExternalResetWait = false; // Allow `DoStop()` to wait for movement reset HIGH.
    m_bToStop = true; // Ask the DMA loop to end after its current iteration.
}

/// Cancels the current tile without allowing completion handshake or automatic rearm.
void SweptSourceDigitizer::CancelExternalVolume()
{
    // Manual Stop and error handling must interrupt the reset wait and must
    // never be interpreted as a completed tile eligible for automatic rearm.
    QMutexLocker locker(&m_mutex); // Serialize cancellation state with worker-thread cleanup.
    m_externalVolumeCompleted = false; // Distinguish manual/error cancellation from a valid tile.
    m_cancelExternalResetWait = true; // Interrupt any current or upcoming reset-HIGH polling loop.
    m_bToStop = true; // Ask `DoRun()` to leave its DMA loop promptly.
}

/// Drains all currently buffered channel-1 timestamp values on an NI-DAQ callback thread.
/// @param task Channel-1 counter task that owns the readable samples.
/// @param type Registered NI-DAQ event type; unused because this callback has one purpose.
/// @param nSamples Registration threshold; the callback drains the actual available count instead.
/// @param callbackData Non-owning pointer to the active `SweptSourceDigitizer`.
/// @return Zero, keeping NI-DAQ callback processing active.
int32 CVICALLBACK SweptSourceDigitizer::OnTTLBatchCh1(
    TaskHandle task, int32 type, uInt32 nSamples, void* callbackData)
{
    Q_UNUSED(type); // Suppress a compiler warning for the required callback argument.
    Q_UNUSED(nSamples); // Actual availability is queried to include partial final batches.

    // Recover the C++ instance supplied when the static C callback was registered.
    SweptSourceDigitizer* self = static_cast<SweptSourceDigitizer*>(callbackData);
    // A missing instance leaves no safe owner for CSV state, so consume nothing.
    if (!self)
        return 0;

    uInt32 available = 0; // Counter samples currently buffered by NI-DAQ for this channel.
    // Return when the availability query fails or when this drain finds no pending sample.
    if (DAQmxGetReadAvailSampPerChan(task, &available) < 0 || available == 0)
        return 0;

    std::vector<uInt32> ticks(available); // Temporary destination sized for the entire available batch.
    int32 samplesRead = 0; // Actual count transferred into `ticks` by NI-DAQ.
    // Perform a non-blocking unsigned 32-bit counter read into contiguous vector storage.
    if (DAQmxReadCounterU32(
            task, static_cast<int32>(ticks.size()), 0.0, &ticks[0],
            static_cast<uInt32>(ticks.size()), &samplesRead, NULL) < 0 || samplesRead <= 0)
    {
        return 0;
    }

    // Trim unused vector elements if NI-DAQ returned fewer values than initially reported.
    ticks.resize(samplesRead);
    // Convert and write this batch using channel 1, which may establish the shared time origin.
    self->RecordTimestampSamples(ticks, true);
    return 0;
}

/// Drains all currently buffered channel-2 timestamp values on an NI-DAQ callback thread.
/// Parameters and return semantics match `OnTTLBatchCh1()`; channel 2 never defines time zero.
int32 CVICALLBACK SweptSourceDigitizer::OnTTLBatchCh2(
    TaskHandle task, int32 type, uInt32 nSamples, void* callbackData)
{
    Q_UNUSED(type); // Required callback argument; this implementation has one registered event.
    Q_UNUSED(nSamples); // Query actual availability so final partial batches are not lost.

    SweptSourceDigitizer* self = static_cast<SweptSourceDigitizer*>(callbackData); // Callback owner.
    // Without a valid owner there is no synchronized writer or pending-sample storage.
    if (!self)
        return 0;

    uInt32 available = 0; // Channel-2 counter values waiting in the NI-DAQ buffer.
    // Treat a failed availability query or an empty buffer as a no-op callback.
    if (DAQmxGetReadAvailSampPerChan(task, &available) < 0 || available == 0)
        return 0;

    std::vector<uInt32> ticks(available); // Temporary contiguous storage for raw counter ticks.
    int32 samplesRead = 0; // Actual number copied by the non-blocking NI-DAQ read.
    // Drain the currently available counter values without waiting for more pulses.
    if (DAQmxReadCounterU32(
            task, static_cast<int32>(ticks.size()), 0.0, &ticks[0],
            static_cast<uInt32>(ticks.size()), &samplesRead, NULL) < 0 || samplesRead <= 0)
    {
        return 0;
    }

    // Remove unused tail elements when the device returned a smaller batch.
    ticks.resize(samplesRead);
    // Write as channel 2 or retain the batch until channel 1 supplies the shared origin.
    self->RecordTimestampSamples(ticks, false);
    return 0;
}

/// Converts raw counter ticks to shared relative seconds and appends them to the proper CSV.
/// @param ticks Ordered counter values captured on one timestamp input.
/// @param channelOne `true` for the origin-defining channel 1; `false` for channel 2.
void SweptSourceDigitizer::RecordTimestampSamples(
    const std::vector<uInt32>& ticks, bool channelOne)
{
    // Avoid locking or touching writer state when the callback supplied no usable sample.
    if (ticks.empty())
        return;

    // Serialize both callback threads with run startup and stop/close operations.
    QMutexLocker locker(&m_ttlMutex);

    // The first channel-1 pulse defines zero seconds for both timestamp files.
    if (channelOne && !m_haveT0)
    {
        m_tick0 = ticks[0]; // Capture the first raw counter value as the common origin.
        m_haveT0 = true; // Permit both channels to calculate unsigned elapsed tick counts.
    }

    // Before channel 1 arrives, only channel 2 can reach this branch.
    if (!m_haveT0)
    {
        // Channel 2 may reach its callback before channel 1 establishes the
        // shared strip origin. Retain those samples instead of timestamping
        // them against an uninitialized origin.
        // Append the entire ordered batch so it can be replayed once a valid origin exists.
        m_pendingTicksCh2.insert(m_pendingTicksCh2.end(), ticks.begin(), ticks.end());
        return;
    }

    // Select a non-owning pointer to the CSV matching the callback's physical input channel.
    TimeStampWriter* writer = channelOne ? m_ttlWriterCh1.get() : m_ttlWriterCh2.get();
    // A missing writer can occur during shutdown; safely discard the batch in that case.
    if (writer)
    {
        // Preserve pulse order while converting every 100 MHz tick count into elapsed seconds.
        for (size_t i = 0; i < ticks.size(); ++i)
        {
            // Unsigned subtraction naturally handles one 32-bit counter wrap around the origin.
            const uInt32 elapsedTicks = ticks[i] - m_tick0;
            // Store the raw tick and its converted relative time in the selected CSV.
            writer->writeRow(ticks[i], static_cast<double>(elapsedTicks) * m_invHz);
        }
    }

    // Immediately replay early channel-2 samples after channel 1 establishes time zero.
    if (channelOne && m_ttlWriterCh2 && !m_pendingTicksCh2.empty())
    {
        // Convert each retained channel-2 tick using the same channel-1 origin.
        for (size_t i = 0; i < m_pendingTicksCh2.size(); ++i)
        {
            const uInt32 tick = m_pendingTicksCh2[i]; // Raw retained channel-2 counter value.
            const uInt32 elapsedTicks = tick - m_tick0; // Relative 100 MHz tick count.
            // Append the reconstructed row to channel 2's CSV.
            m_ttlWriterCh2->writeRow(tick, static_cast<double>(elapsedTicks) * m_invHz);
        }
        // Release retained samples so they cannot be written a second time.
        m_pendingTicksCh2.clear();
    }
}


/// Drives the optional TELESTO2 swept-laser diode output when that build flag is enabled.
/// @param bOn `true` creates/starts the task and writes the ON mask; `false` writes the OFF mask.
void SweptSourceDigitizer::TurnOnSLD(bool bOn)
{
    // This hardware path is compiled only for TELESTO2 builds. It creates the
    // digital-output task on first enable and writes the configured on/off mask.
#ifdef TELESTO2
    int error; // NI-DAQ status required by the `DAQmxErrChk` macro and local Error label.
    // Lazily create and start the eight-line output only on the first enable request.
    if (bOn)
    {
        // Create the optional output task and reserve all eight lines of Dev2 port0 as one channel.
        DAQmxErrChk (DAQmxCreateTask("",&DOHandle4SLD));
        DAQmxErrChk (DAQmxCreateDOChan(DOHandle4SLD,"Dev2/port0/line0:7","",DAQmx_Val_ChanForAllLines));

        // Start the on-demand output task before writing its first mask.
        DAQmxErrChk (DAQmxStartTask(DOHandle4SLD));
    }

    // Write one complete eight-bit ON/OFF mask; auto-start keeps the legacy path operational.
    DAQmxErrChk (DAQmxWriteDigitalLines(DOHandle4SLD,1,1,10.0,DAQmx_Val_GroupByChannel,bOn?data_sldon:data_sldoff,NULL,NULL));
Error:
    // The optional path silently returns on either success or NI-DAQ failure, matching legacy behavior.
    return;
#else
    // Non-TELESTO2 builds intentionally provide a no-op slot with the same public interface.
    Q_UNUSED(bOn);
#endif
}

/// Stops scan generation and DMA, finalizes timestamps, completes the TTL handshake, and clears tasks.
/// Normal tile completion drives acquisition Digital Out LOW and waits for movement Digital Out HIGH;
/// manual/error cancellation skips that reset wait so shutdown cannot cause an automatic rearm.
void SweptSourceDigitizer::DoStop()
{
    uInt8 low = 0; // Physical LOW written to acquisition Digital Out to announce image completion.
    QString resetError; // First failure encountered while completing the movement reset handshake.
    bool normalExternalCompletion = false; // Snapshot deciding whether reset/rearm is permitted.
    {
        // Read the two UI-shared handshake flags while holding their common mutex.
        QMutexLocker locker(&m_mutex);
        // Only a successful recorder/frame completion that was not cancelled may wait for reset.
        normalExternalCompletion =
            m_externalVolumeCompleted && !m_cancelExternalResetWait;
    }

    // Provide a reusable synchronized cancellation check for both polling loops below.
    const auto resetWaitCancelled = [this]() -> bool
    {
        QMutexLocker locker(&m_mutex); // Serialize this read with `CancelExternalVolume()`.
        return m_cancelExternalResetWait;
    };

    // Stop scan generation before reporting completion to movement. The master
    // AO task owns the clock used by the B-line DO task.
    // Stop AO first; this also removes the sample clock feeding the synchronized DO task.
    if (gMasterAOtaskHandle)
    {
        DAQmxStopTask(gMasterAOtaskHandle);
    }
    // Stop the B-line DO task if startup created it.
    if (gSlaveChtaskHandle)
        DAQmxStopTask(gSlaveChtaskHandle);

    // Abort DMA before lowering the acquisition response so movement cannot
    // begin the next move while the digitizer is still collecting this tile.
    // Cancel pending asynchronous transfer and return all posted buffers to host ownership.
    RETURN_CODE retCode = AlazarAbortAsyncRead(boardHandle);
    // Log every abort failure; additionally block normal rearm by recording a reset error.
    if (retCode != ApiSuccess)
    {
        printf("Error: AlazarAbortAsyncRead failed -- %s\n", AlazarErrorToText(retCode));
        fflush(0);
        // A normal tile must not tell movement it is done while digitizer shutdown is uncertain.
        if (normalExternalCompletion)
        {
            resetError = QString("AlazarAbortAsyncRead failed before response LOW: %1")
                .arg(AlazarErrorToText(retCode));
        }
    }
    // Stop callbacks, drain sub-batch timestamp samples, then release counters.
    // Unregister channel-1 callback before manually draining and destroying its task.
    if (gTimeStampCh1)
    {
        DAQmxRegisterEveryNSamplesEvent(
            gTimeStampCh1, DAQmx_Val_Acquired_Into_Buffer, 0, 0, NULL, NULL);
    }
    // Unregister channel-2 callback for the same callback-lifetime guarantee.
    if (gTimeStampCh2)
    {
        DAQmxRegisterEveryNSamplesEvent(
            gTimeStampCh2, DAQmx_Val_Acquired_Into_Buffer, 0, 0, NULL, NULL);
    }

    // Manually invoke each callback once to capture samples below the 1,000-sample threshold.
    if (gTimeStampCh1)
        OnTTLBatchCh1(gTimeStampCh1, 0, 0, this);
    // Drain channel 2 independently because either task may exist after a partial startup.
    if (gTimeStampCh2)
        OnTTLBatchCh2(gTimeStampCh2, 0, 0, this);

    // Stop and clear channel 1, then zero its global handle to make cleanup idempotent.
    if (gTimeStampCh1)
    {
        DAQmxStopTask(gTimeStampCh1);
        DAQmxClearTask(gTimeStampCh1);
        gTimeStampCh1 = 0;
    }
    // Stop and clear channel 2 independently so partial startup can still be unwound.
    if (gTimeStampCh2)
    {
        DAQmxStopTask(gTimeStampCh2);
        DAQmxClearTask(gTimeStampCh2);
        gTimeStampCh2 = 0;
    }

    {
        // Exclude callbacks while resolving pending data, closing files, and destroying writers.
        QMutexLocker locker(&m_ttlMutex);

        // If channel 1 produced no pulse, keep channel 2 data usable by falling
        // back to its first observed tick as the relative origin.
        // If channel 1 never pulsed, use channel 2's first tick so its log still has relative times.
        if (!m_haveT0 && !m_pendingTicksCh2.empty())
        {
            m_tick0 = m_pendingTicksCh2[0]; // Fallback zero-time origin.
            m_haveT0 = true; // Allow pending channel-2 conversion below.
        }
        // Write every pending channel-2 tick when an origin and open writer are available.
        if (m_haveT0 && m_ttlWriterCh2)
        {
            // Preserve callback arrival order in the final CSV rows.
            for (size_t i = 0; i < m_pendingTicksCh2.size(); ++i)
            {
                const uInt32 tick = m_pendingTicksCh2[i]; // Retained raw counter value.
                const uInt32 elapsedTicks = tick - m_tick0; // Relative tick count from origin.
                // Convert 100 MHz ticks to seconds and append the final row.
                m_ttlWriterCh2->writeRow(
                    tick, static_cast<double>(elapsedTicks) * m_invHz);
            }
        }
        // Release retained memory and prevent duplicate writes on repeated cleanup.
        m_pendingTicksCh2.clear();

        // Flush, close, and destroy channel 1's writer.
        if (m_ttlWriterCh1)
        {
            m_ttlWriterCh1->close();
            m_ttlWriterCh1.reset();
        }
        // Flush, close, and destroy channel 2's writer.
        if (m_ttlWriterCh2)
        {
            m_ttlWriterCh2->close();
            m_ttlWriterCh2.reset();
        }
    }

    // Clear AO after it is stopped, releasing Dev2/ao0 and Dev2/ao1 reservations.
    if (gMasterAOtaskHandle)
    {
        DAQmxClearTask(gMasterAOtaskHandle);
        gMasterAOtaskHandle = 0;
    }
    // Clear DO after AO so its shared sample-clock relationship has already ended.
    if (gSlaveChtaskHandle)
    {
        DAQmxClearTask(gSlaveChtaskHandle);
        gSlaveChtaskHandle = 0;
    }
    // Stop and clear the counter-arm output task, returning port2/line2 to NI-DAQ.
    if (gArmTTL)
    {
        DAQmxStopTask(gArmTTL);
        DAQmxClearTask(gArmTTL);
        gArmTTL = 0;
    }

    // Keep a very short tile observable to movement software that polls its
    // Digital In rather than registering an edge callback.
    // Delay completion LOW when needed so movement's 20-ms polling can observe response HIGH.
    while (normalExternalCompletion &&
           m_responseHighTimer.isValid() &&
           m_responseHighTimer.elapsed() < MOVEMENT_RESPONSE_MIN_HIGH_MS &&
           !resetWaitCancelled())
    {
        QThread::msleep(5); // Recheck duration/cancellation without busy-waiting.
    }

    // LOW means the tile is complete. stageReady and RunStrip stay allocated
    // until the movement request has returned HIGH.
    // Drive acquisition Digital Out HIGH-to-LOW to tell movement that this image has completed.
    if (RunStrip)
    {
        // Write one on-demand LOW sample while retaining the task through reset observation.
        const int32 writeError = DAQmxWriteDigitalLines(
            RunStrip, 1, 1, 10.0,
            DAQmx_Val_GroupByChannel, &low, NULL, NULL);
        // Convert a write failure into an error only when a valid tile depended on this edge.
        if (DAQmxFailed(writeError) && normalExternalCompletion)
        {
            char errorBuffer[2048] = { '\0' }; // NI-DAQ error-message destination.
            // Retrieve the driver failure before another DAQ operation replaces it.
            DAQmxGetExtendedErrorInfo(errorBuffer, sizeof(errorBuffer));
            resetError = QString("Unable to lower acquisition response: %1")
                .arg(QString::fromLocal8Bit(errorBuffer));
        }
    }
    // A missing response task also prevents a completed tile from safely rearming.
    else if (normalExternalCompletion)
    {
        resetError = "Acquisition response task was unavailable at tile completion.";
    }

    // After response LOW, require movement Digital Out to return HIGH before releasing the session.
    if (normalExternalCompletion && resetError.isEmpty() && stageReady)
    {
        QElapsedTimer resetTimer; // Monotonic timer enforcing the 30-second reset deadline.
        // Begin the deadline immediately after response LOW has been written.
        resetTimer.start();
        bool resetObserved = false; // Becomes true after one valid HIGH input sample.
        qDebug() << "Tile complete; waiting for movement request reset HIGH";

        // Poll until HIGH, timeout, read failure, or UI cancellation.
        while (resetTimer.elapsed() < MOVEMENT_RESET_TIMEOUT_MS &&
               !resetWaitCancelled())
        {
            int32 samplesRead = 0; // Actual digital samples returned by this read.
            uInt8 pinValue = 0; // Latest movement output level; initialized to non-reset LOW.
            // Read one request-line sample with a short timeout so cancellation remains responsive.
            const int32 readError = DAQmxReadDigitalLines(
                stageReady,
                1,
                0.1,
                DAQmx_Val_GroupByChannel,
                &pinValue,
                1,
                &samplesRead,
                NULL,
                NULL);
            // A read failure makes reset unknowable and therefore prevents automatic rearm.
            if (DAQmxFailed(readError))
            {
                char errorBuffer[2048] = { '\0' }; // Detailed NI-DAQ reset-read diagnostic.
                DAQmxGetExtendedErrorInfo(errorBuffer, sizeof(errorBuffer));
                resetError = QString("Unable to read movement request reset: %1")
                    .arg(QString::fromLocal8Bit(errorBuffer));
                break;
            }
            // HIGH acknowledges that movement saw completion and reset its request.
            if (samplesRead == 1 && pinValue == 1)
            {
                resetObserved = true;
                qDebug() << "Movement request reset HIGH observed";
                break;
            }
            // Avoid a tight polling loop while preserving responsive cancellation.
            QThread::msleep(5);
        }

        // Distinguish a real timeout from cancellation or a previously reported read failure.
        if (!resetObserved && resetError.isEmpty() && !resetWaitCancelled())
            resetError = "Timed out waiting for movement request reset HIGH.";
    }
    // A valid completion without the input task cannot prove movement reset HIGH.
    else if (normalExternalCompletion && resetError.isEmpty() && !stageReady)
    {
        resetError = "Movement request task was unavailable at tile completion.";
    }

    // Release the movement request input only after reset polling has ended.
    if (stageReady)
    {
        DAQmxStopTask(stageReady);
        DAQmxClearTask(stageReady);
        stageReady = 0;
    }
    // Release acquisition Digital Out after it has been driven LOW.
    if (RunStrip)
    {
        DAQmxStopTask(RunStrip);
        DAQmxClearTask(RunStrip);
        RunStrip = 0;
    }

    m_ttlConfigured = false; // Require complete TTL task recreation before another run.
    m_responseHighTimer.invalidate(); // Prevent stale elapsed time affecting the next tile.
    {
        // Clear the one-shot completion marker under the mutex shared with recorder/UI slots.
        QMutexLocker locker(&m_mutex);
        m_externalVolumeCompleted = false;
    }

    // Surface genuine handshake/abort failures but suppress errors after intentional cancellation.
    if (!resetError.isEmpty() && !resetWaitCancelled())
    {
        m_bErrorOccurred = true; // MainWindow must not rearm after a reset failure.
        qWarning().noquote() << resetError;
        emit Error(resetError);
    }

    // While recording, keep the DMA ring for the next tile's re-arm, which reuses it; it is freed
    // by PostRecordingCleanUp() when the recording session ends. Consumers never see DMA memory:
    // DoRun copies every frame into the DataSource ring before emitting it.
    if (!m_bRecording)
        DisposeCameraBuffer();
}

/// Frees every ATS DMA allocation after acquisition and recording no longer use them.
void SweptSourceDigitizer::DisposeCameraBuffer()
{
    // Release every ATS-allocated DMA block and reset cached channel state.
    QElapsedTimer et; // Monotonic diagnostic timer for the complete 16-buffer release.
    // Start timing immediately before visiting the ring.
    et.start();
    // Free every live slot; allocation may have failed partway through startup.
    FreeDmaBuffers();
    m_prevOpt.active_source0 = false; // Force later channel-A startup to rebuild allocation state.
    m_prevOpt.active_source1 = false; // Force the same re-evaluation for channel B.
    m_bRecording = false; // Record that no recorder should still own these DMA-backed data.

    // Report the release duration for shutdown performance diagnostics.
    qDebug() << "dispose buffer" << et.elapsed();
}

# SweptSourceDigitizer TTL and DAQ Signal Map

This document traces the live protocol implemented by `src/SweptSourceDigitizer.cpp`. It covers the **External trigger** checkbox, the movement handshake, timestamp pulse inputs, synchronized galvo/B-line outputs, and the variables that connect those pieces.

Line numbers refer to the current working tree. If the source changes, search for the symbol name rather than relying only on the line number.

## Signal summary

| Acquisition-side endpoint | Direction | Task/variable | Meaning |
| --- | --- | --- | --- |
| `Dev2/port0/line6` | Digital input | `stageReady` / `stageReadyLine` | Active-low movement request. This connects to the movement software's **Digital Out**. |
| `Dev2/port0/line7` | Digital output | `RunStrip` / `runStripLine` | Acquisition response. This connects to the movement software's **Digital In**. LOW is idle/complete; HIGH means acquisition has armed and started the tile. |
| `/Dev2/PFI1` | Counter sample-clock input | `gTimeStampCh1` / `timestampInputCh1` | Each rising pulse latches the channel-1 100 MHz counter value. |
| `/Dev2/PFI4` | Counter sample-clock input | `gTimeStampCh2` / `timestampInputCh2` | Each rising pulse latches the channel-2 100 MHz counter value. |
| `Dev2/port2/line2` | Digital output | `gArmTTL` / `counterArmOutput` | Generates the common LOW-HIGH-LOW counter-arm pulse. |
| `/Dev2/PFI10` | Counter arm-trigger input | `counterArmInput` | Both timestamp counters wait for a rising edge here before counting. The source contains no `DAQmxConnectTerms` call, so the port-2 output must reach PFI10 through the actual wiring/routing. |
| `/Dev2/100MHzTimebase` | Internal counter source | `timebase` | Clock counted by both timestamp counter tasks. |
| `Dev2/port0/line0` | Hardware-timed digital output | `gSlaveChtaskHandle` / `bLineTrigBuffer` | Five-sample-wide pulse at the beginning of every B-line. |
| `Dev2/ao0`, `Dev2/ao1` | Analog outputs | `gMasterAOtaskHandle` / `aoBuffer` | X/Y galvo waveforms. The AO sample clock and start trigger synchronize the B-line digital output. |
| Alazar external trigger connector | Digitizer input | `boardHandle` passed to `AlazarSetTriggerOperation()` and `AlazarSetExternalTrigger()` | Positive-slope external acquisition trigger, described in the source as the Axsun A-line trigger. This is separate from the NI-DAQ movement handshake. |

## Movement handshake

The movement-side names and the corresponding acquisition variables are:

```text
Movement Digital Out  --->  acquisition stageReady / Dev2 port0 line6
Movement Digital In   <---  acquisition RunStrip  / Dev2 port0 line7
```

The current four-level exchange is:

| Step | Movement Digital Out (`stageReady`) | Movement Digital In (`RunStrip`) | Acquisition action |
| --- | --- | --- | --- |
| 1. Idle | HIGH | LOW | `RunStrip` is initialized LOW in `DoStartUp()`. |
| 2. Request | LOW and held LOW | LOW | `DoRun()` polls `stageReady` until it reads LOW. The initial wait has no timeout. |
| 3. Accepted/running | LOW | HIGH | The Alazar digitizer is armed, then `RunStrip` is written HIGH. The B-line DO and galvo AO tasks start. |
| 4. Tile complete | LOW | LOW | After `tileFrameTarget` frames enter the application data stream, `RunStrip` is written LOW. It is kept HIGH for at least 100 ms first so a polling peer can observe it. |
| 5. Reset | HIGH | LOW | Acquisition waits up to 30 seconds for `stageReady` to return HIGH, then exits this source run. |

Relevant calls:

- `SweptSourceDigitizer::WaitForMovementRequestLevel()` reads `stageReady` with `DAQmxReadDigitalLines()` at `src/SweptSourceDigitizer.cpp:1022-1063`.
- The initial active-low request wait is at `src/SweptSourceDigitizer.cpp:1186-1201`.
- `RunStrip` goes HIGH at `src/SweptSourceDigitizer.cpp:1213-1219`.
- Completion takes `RunStrip` LOW and waits for request reset HIGH at `src/SweptSourceDigitizer.cpp:1396-1430`.
- `DoStop()` defensively writes `RunStrip` LOW again before clearing tasks at `src/SweptSourceDigitizer.cpp:1587-1596`.

## External-trigger checkbox trace

```text
PanelDataSource.ui::checkBoxExternalTrigger
    -> QCheckBox::toggled(bool)
    -> PanelDataSource::ExternalTriggerChanged(bool)
    -> DataSource::SetExternalTrigger(bool)
    -> DataSource::m_bExternalTrigger
    -> local `external` in SweptSourceDigitizer::DoStartUp() and DoRun()
    -> configure/run the timestamp and movement-handshake tasks
```

| Symbol | Defined or initialized | Called/read | Role |
| --- | --- | --- | --- |
| `checkBoxExternalTrigger` | `src/PanelDataSource.ui:101-105` | Connected at `src/PanelDataSource.cpp:25`; refreshed from the source at `src/PanelDataSource.cpp:56-58` | The visible **External trigger** checkbox. Its checked state is not separately saved by `PanelDataSource`; it mirrors the current `DataSource` object. |
| `ExternalTriggerChanged(bool)` | `src/PanelDataSource.h:28` | Emitted by forwarding the checkbox's `toggled(bool)` signal at `src/PanelDataSource.cpp:25`; connected in `src/MainWindow.cpp:317` | Carries the checkbox value to the active source. |
| `SetExternalTrigger(bool)` | Inline slot at `src/DataSource.h:120-123` | Called through the Qt connection at `src/MainWindow.cpp:317` | Writes the checkbox value into `m_bExternalTrigger`. |
| `m_bExternalTrigger` | Member at `src/DataSource.h:183`; initialized `false` at `src/DataSource.cpp:25` | Returned by `GetExternalTrigger()` at `src/DataSource.h:73-76`; read in the two `external` expressions at `src/SweptSourceDigitizer.cpp:385` and `1082` | User-requested external mode. |
| `m_bExternalTriggerEnabled` | Member at `src/DataSource.h:184`; initialized `true` at `src/DataSource.cpp:26` | Written by `SetExternalTriggerEnabled()` at `src/DataSource.h:125-128`; changed by `MainWindow::OnDataSourceStopped()` at `src/MainWindow.cpp:1055-1062`; read in both `external` expressions | Internal enable/override. External mode is active only when this and `m_bExternalTrigger` are both true. This override is not shown as a separate checkbox. |
| `external` | Local `const bool` at `src/SweptSourceDigitizer.cpp:385` and `1082` | Guards TTL setup at `695`, TTL run setup at `1100`, the movement wait at `1186`, response HIGH at `1213`, and completion at `1396` | Final gate: `m_bExternalTriggerEnabled && m_bExternalTrigger`. It is recomputed for startup and run. |

Selecting **Swept Source Digitizer** constructs this source in `MainWindow::OnDataSourceChanged()` at `src/MainWindow.cpp:265-281`. The signal connections are rebuilt for the selected source at `src/MainWindow.cpp:290-320`.

Important distinction: the checkbox gates the custom NI-DAQ timestamp and movement-handshake code. The Alazar external-trigger configuration at `src/SweptSourceDigitizer.cpp:830-855` is performed during startup regardless of this checkbox. The source also notes that these Alazar trigger settings have no effect in Continuous Streaming mode.

## NI-DAQ task handles and physical-channel variables

The task handles are file-scope static variables at `src/SweptSourceDigitizer.cpp:80-83`. They are shared vendor-API state, so the implementation assumes one `SweptSourceDigitizer` owns the hardware.

| Symbol | Defined | Configured/started | Stopped/cleared | What it controls |
| --- | --- | --- | --- | --- |
| `gMasterAOtaskHandle` | `src/SweptSourceDigitizer.cpp:81` | Created at `562`; AO0/AO1 added at `569-585`; timing at `608-618`; `aoBuffer` written at `663-671`; started at `1223` | `1669-1673` | Master X/Y galvo analog-output task. Its start trigger and sample clock synchronize the B-line output. |
| `gSlaveChtaskHandle` | `src/SweptSourceDigitizer.cpp:81` | Created at `563`; line 0 added at `596-600`; timed from `/Dev2/ao/SampleClock` at `628-634`; triggered by `/Dev2/ao/StartTrigger` at `648-651`; `bLineTrigBuffer` written at `681-689`; started before AO at `1222` | `1674-1678` | Hardware-timed B-line TTL output. |
| `gTimeStampCh1` | `src/SweptSourceDigitizer.cpp:82` | Created at `710`; uses `counterCh1` at `712-713`; configured at `716`, `725-727`, `732`, `734-736`; callback registered at `741-743`; started at `1154` | Callback unregistered/drained and task cleared at `1605-1627` | Latches 100 MHz ticks on each rising pulse arriving at PFI1. |
| `gTimeStampCh2` | `src/SweptSourceDigitizer.cpp:82` | Created at `711`; uses `counterCh2` at `714-715`; configured at `717`, `728-730`, `733`, `737-739`; callback registered at `744-746`; started at `1155` | Callback unregistered/drained and task cleared at `1605-1633` | Latches 100 MHz ticks on each rising pulse arriving at PFI4. |
| `gArmTTL` | `src/SweptSourceDigitizer.cpp:82` | Created at `719`; `counterArmOutput` added at `720-721`; initialized LOW at `722-723`; written HIGH then LOW at `1156-1160` | `1679-1684` | Produces the common rising edge used to arm both timestamp counters through PFI10. |
| `stageReady` | `src/SweptSourceDigitizer.cpp:83` | Created as DI at `748-750`; started at `1188`; read by `WaitForMovementRequestLevel()` at `1035-1044` | `1685-1690` | Movement request/reset input task. Despite the legacy name, it reads the movement software's Digital Out. |
| `RunStrip` | `src/SweptSourceDigitizer.cpp:83` | Created as DO at `751-753`; initialized LOW at `754-755`; written HIGH at `1215-1216`; written LOW at `1411-1412` and `1594-1595` | `1691-1696` | Movement response output task. Despite its capitalized variable name, it is a DAQ task handle, not the line value. |

The endpoint strings are local variables centralized in the external branch of `DoStartUp()` at `src/SweptSourceDigitizer.cpp:695-707`:

| Local variable | Current value | Used by |
| --- | --- | --- |
| `counterCh1` | `Dev2/ctr1` | `DAQmxCreateCICountEdgesChan()`, initial-count setup, and timebase-terminal setup for channel 1. |
| `counterCh2` | `Dev2/ctr2` | Same operations for channel 2. |
| `counterArmInput` | `/Dev2/PFI10` | `DAQmxSetDigEdgeArmStartTrigSrc()` for both counters. |
| `counterArmOutput` | `Dev2/port2/line2` | `DAQmxCreateDOChan()` for `gArmTTL`. |
| `timebase` | `/Dev2/100MHzTimebase` | `DAQmxSetCICountEdgesTerm()` for both counters. |
| `timestampInputCh1` | `/Dev2/PFI1` | Sample-clock source for `gTimeStampCh1`. |
| `timestampInputCh2` | `/Dev2/PFI4` | Sample-clock source for `gTimeStampCh2`. |
| `stageReadyLine` | `Dev2/port0/line6` | Digital-input channel for `stageReady`. |
| `runStripLine` | `Dev2/port0/line7` | Digital-output channel for `RunStrip`. |
| `bufferSamples` | `100000` | Requested continuous counter-input buffer size for each timestamp channel. |
| `writeEveryN` | `1000` | DAQmx invokes each timestamp callback after every 1000 acquired pulse samples. Remaining samples are explicitly drained during `DoStop()`. |

## Timestamp variables and callback trace

```text
Rising pulse on PFI1/PFI4
    -> DAQ counter latches its current 100 MHz count
    -> OnTTLBatchCh1() / OnTTLBatchCh2()
    -> DAQmxReadCounterU32()
    -> RecordTimestampSamples(ticks, channelOne)
    -> TimeStampWriter::writeRow()
    -> per-channel CSV file
```

| Symbol | Defined/initialized | Read/written | Purpose |
| --- | --- | --- | --- |
| `TTL_TIMEBASE_HZ` | `src/SweptSourceDigitizer.cpp:99` = `100e6` | Used to initialize `TTL_INV_TIMEBASE` | Counter frequency in ticks per second. |
| `TTL_INV_TIMEBASE` | `src/SweptSourceDigitizer.cpp:100` | Initializes `m_invHz` at `170` and is assigned again at `1109` | Seconds per tick (`1 / 100 MHz`). |
| `m_invHz` | Member at `src/SweptSourceDigitizer.h:60` | Used at `src/SweptSourceDigitizer.cpp:1550`, `1560`, and `1652` | Converts elapsed counter ticks to seconds. |
| `m_tick0` | Member at `src/SweptSourceDigitizer.h:61`; reset at `1110` | Set from the first channel-1 tick at `1531`, or from the first pending channel-2 tick during shutdown at `1642`; subtracted at `1549`, `1559`, and `1650` | Shared relative-time origin for both CSV files. |
| `m_haveT0` | Member at `src/SweptSourceDigitizer.h:62`; reset `false` at `1111` | Checked/set at `1529-1541` and `1638-1645` | Says whether the shared origin is valid. |
| `m_pendingTicksCh2` | Member at `src/SweptSourceDigitizer.h:65`; cleared at run setup | Filled at `1540` if channel 2 arrives before channel 1; flushed at `1554-1562` or `1638-1655` | Prevents early channel-2 pulses from being timestamped against an uninitialized origin. |
| `m_ttlMutex` | Member at `src/SweptSourceDigitizer.h:64` | Locked when writers/state are created, updated by callbacks, and closed | Serializes the two DAQ callback threads with run/stop cleanup. |
| `m_ttlWriterCh1`, `m_ttlWriterCh2` | Members at `src/SweptSourceDigitizer.h:66-67`; created at `src/SweptSourceDigitizer.cpp:1134-1145` | Selected by `channelOne` at `1544`; closed/reset during non-external runs and `DoStop()` | Own the channel CSV files. |
| `m_ttlLogPath` | Member at `src/SweptSourceDigitizer.h:68`; assigned at `src/SweptSourceDigitizer.cpp:192-194` | Used at `1114-1132` | Base folder: application directory plus `../../../resource/logs_TTLpulses`, followed by a date subfolder. |
| `channelOne` | Parameter of `RecordTimestampSamples()` at `src/SweptSourceDigitizer.cpp:1521-1522` | Passed as `true` by `OnTTLBatchCh1()` at `1489`, `false` by `OnTTLBatchCh2()` at `1517` | Selects the writer and identifies which input is allowed to establish the normal shared origin. |
| `TimeStampWriter::index` | `src/SweptSourceDigitizer.cpp:109-111` | Reset at `126`; written/incremented at `132-136` | One-based pulse number in each CSV. |

Each CSV row contains `index (pulse #), clock (tick #), time since strip start (sec)` as defined at `src/SweptSourceDigitizer.cpp:115-148`.

## B-line pulse and galvo timing variables

| Symbol | Defined/filled | Called | Purpose |
| --- | --- | --- | --- |
| `aoBuffer` | File-scope pointer at `src/SweptSourceDigitizer.cpp:90`; allocated at `349`; filled according to scan mode at `392-540` | Passed to `DAQmxWriteAnalogF64()` at `663-671` | Interleaved X/Y galvo voltage waveform (`X0,Y0,X1,Y1,...`). |
| `bLineTrigBuffer` | File-scope pointer at `src/SweptSourceDigitizer.cpp:91`; allocated at `350`; filled at `542-554` | Passed to `DAQmxWriteDigitalLines()` at `681-689` | Digital line-0 waveform. The first `triggerWidth` samples of every B-line are HIGH. |
| `triggerWidth` | Local at `src/SweptSourceDigitizer.cpp:544`, currently `5` samples | Compared with `nx` at `550` | Sets B-line pulse width. Pulse time is `5 / m_nALineFrequency` seconds. |
| `A_line_total`, `B_line_total` | File-scope at `src/SweptSourceDigitizer.cpp:64`; calculated in `SetScanInfo()` at `249-331` | Used to allocate/fill buffers and derive `samplesPerChan` | Include image samples plus flyback/settling samples. |
| `m_nALineFrequency` | Inherited member at `src/DataSource.h:176`; assigned from scan speed at `src/DataSource.cpp:100` | Used for AO and DO sample-clock rates at `src/SweptSourceDigitizer.cpp:611` and `631` | Master waveform sample rate. |
| `samplesPerChan` | Local at `src/SweptSourceDigitizer.cpp:556` | Used for AO/DO buffer sizes, timing, and writes at `608-689` | Total samples in one repeating scan waveform. |

Start ordering matters: `gSlaveChtaskHandle` starts first and waits for the internal AO start trigger; `gMasterAOtaskHandle` starts second at `src/SweptSourceDigitizer.cpp:1221-1223`.

## Tile-completion and control variables

| Symbol | Defined/initialized | Called/read | Purpose |
| --- | --- | --- | --- |
| `m_nTargetFrame` | Inherited member at `src/DataSource.h:181`; initialized `0` at `src/DataSource.cpp:24`; calculated for a recording 3-D scan at `src/DataSource.cpp:101-108` | Read to create `tileFrameTarget` at `src/SweptSourceDigitizer.cpp:1083` | Requested images in the current tile/volume. |
| `tileFrameTarget` | Local at `src/SweptSourceDigitizer.cpp:1083` | Compared with `counter` at `1396` | Uses `m_nTargetFrame` when positive, otherwise defaults the external transaction to one image. |
| `counter` | Local at `src/SweptSourceDigitizer.cpp:1081` | Sent as the `DataAvailable` frame number at `1374`; incremented at `1391`; compared at `1396` | Counts images delivered into the application data stream during this run. |
| `MOVEMENT_RESPONSE_MIN_HIGH_MS` | `src/SweptSourceDigitizer.cpp:102`, currently `100` | Enforced at `1401-1405` with `responseHighTimer` | Minimum time `RunStrip` remains HIGH so polling movement software can observe it. |
| `MOVEMENT_RESET_TIMEOUT_MS` | `src/SweptSourceDigitizer.cpp:101`, currently `30000` | Passed to the reset wait at `1417-1421` | Maximum wait for movement Digital Out to reset HIGH after completion. |
| `m_bToStop` | Inherited member at `src/DataSource.h:159`; set by `DataSource::Stop()` at `src/DataSource.cpp:70-74` | Checked by both handshake waits and the acquisition loop | Makes manual stop/cancel break polling and acquisition loops. |
| `m_ttlConfigured` | Member at `src/SweptSourceDigitizer.h:63`; reset at startup, set at `src/SweptSourceDigitizer.cpp:757`, checked at `1102`, cleared at `1698` | Guards entry into the external run path | Confirms all custom external tasks were successfully created during startup. |
| `m_bErrorOccurred` | Inherited member at `src/DataSource.h:188`; reset by `DataSource::Run()` at `src/DataSource.cpp:79`; set at `src/SweptSourceDigitizer.cpp:1444` | Read by `MainWindow::OnDataSourceStopped()` at `src/MainWindow.cpp:1065` | Prevents a DAQ/Alazar failure from being treated as an ordinary completed tile and enables retry handling for a connected client. |

## End-to-end call order

1. `PanelDataSource.ui` creates `checkBoxExternalTrigger`.
2. Selecting the source creates `SweptSourceDigitizer`, then connects `ExternalTriggerChanged(bool)` to `DataSource::SetExternalTrigger(bool)`.
3. `MainWindow::OnScan()` calls `DoScan()` at `src/MainWindow.cpp:569-573`. `OnRecord()` starts the recorder and calls `OnScan(false)` when scanning is not already active at `src/MainWindow.cpp:652-816`.
4. `MainWindow::UpdateScanInfo()` calls `m_dataSource->SetScanInfo(info)` at `src/MainWindow.cpp:924-965`. The base `DataSource::SetScanInfo()` calculates `m_nTargetFrame`; the swept-source override calculates the scan waveform geometry.
5. `MainWindow::DoScan()` calls `DataSource::Scan()` at `src/MainWindow.cpp:648`.
6. `DataSource::Scan()` calls virtual `DoStartUp()`, then emits `Started()` at `src/DataSource.cpp:61-67`. The constructor connection at `src/DataSource.cpp:34` routes `Started()` to `DataSource::Run()`.
7. `SweptSourceDigitizer::DoStartUp()` always builds the galvo AO and B-line DO tasks. If `external` is true, it also builds timestamp, arm, request-input, and response-output tasks.
8. `DataSource::Run()` resets stop/error state, calls virtual `DoRun()`, calls virtual `DoStop()`, then emits `Stopped()` at `src/DataSource.cpp:76-83`.
9. `SweptSourceDigitizer::DoRun()` opens logs, starts and arms timestamp counters, performs the movement handshake, starts Alazar capture, and starts synchronized NI-DAQ outputs.
10. After `tileFrameTarget` images, `DoRun()` lowers the response, waits for movement reset, and returns. `DoStop()` drains timestamp samples and clears the hardware tasks.

## Names that look active but are not in the current path

- `DAQ_INSTALLED` and `EXTERNAL_TRIGGER` are defined at `src/SweptSourceDigitizer.cpp:46-47` but are not referenced elsewhere. They do not control the checkbox or the external branch.
- `initialDelay`, `highTime`, `lowTime`, `Stim_FREQ`, `Stim_Duration`, `N_Stim`, `N_high`, `N_low`, and `N_cycle` at `src/SweptSourceDigitizer.cpp:151-160` are legacy stimulus values and are not consumed by the active setup/run code.
- `DOHandle4SLD` is declared beside the active task handles, but `TurnOnSLD()` is compiled only when `TELESTO2` is defined. That define is commented out at `src/SweptSourceDigitizer.cpp:37`, and the `data_sldon`/`data_sldoff` masks are also commented out at `72-73`.
- If the SLD path is re-enabled, it requests all of `Dev2/port0/line0:7` at `src/SweptSourceDigitizer.cpp:1575-1581`. That overlaps the active B-line output on line 0 and the movement handshake on lines 6 and 7.

## Hardware checks before use

- Confirm the deployed DAQ really uses the current source assignments, especially movement request on `Dev2/port0/line6` and response on `Dev2/port0/line7`.
- Confirm how `Dev2/port2/line2` reaches `/Dev2/PFI10`; the code does not create an internal route between them.
- Confirm the board/driver permits independent tasks on `Dev2/port0/line0`, `line6`, and `line7`. Port-based reservation rules vary by device.
- Confirm PFI1 and PFI4 receive the intended rising-edge pulse sources and that the electrical levels match the DAQ input specification.
- Confirm the Alazar trigger connector receives the Axsun A-line trigger with the coupling/range configured at `src/SweptSourceDigitizer.cpp:835-855`.
- A successful build verifies symbols and API usage, not physical polarity, wiring, task coexistence, or timing.

## Implementation guide: repeat the handshake for every tile

### Required behavior

The acquisition program must implement this exact movement/acquisition exchange for every tile:

```text
Movement software                         Acquisition software
-----------------                         --------------------
Dev1/P0.0 = HIGH  ----------------------> reads Dev2/P0.6 = HIGH
reads Dev1/P1.0 = LOW <------------------ drives Dev2/P0.7 = LOW

finish movement and settling

Dev1/P0.0: HIGH -> LOW ------------------> detect request LOW and hold acceptance
                                           arm digitizer and start imaging
reads Dev1/P1.0: LOW -> HIGH <----------- Dev2/P0.7: LOW -> HIGH

hold Dev1/P0.0 LOW                         acquire all frames for one tile

reads Dev1/P1.0: HIGH -> LOW <----------- Dev2/P0.7: HIGH -> LOW
Dev1/P0.0: LOW -> HIGH ------------------> detect reset HIGH
                                           re-arm and wait for the next tile
```

Acquisition-side invariants:

- `stageReadyLine`/`stageReady` is the request input on `Dev2/port0/line6`.
- `RunStrip`/`runStripLine` is the response output on `Dev2/port0/line7`.
- Request LOW must be held by movement until acquisition reports completion by taking the response LOW.
- Response HIGH must mean the digitizer is armed and tile imaging has begun or is immediately starting.
- Response LOW must not be issued until the final required frame has entered the acquisition data path and the tile's imaging hardware has been stopped.
- A new request must not be accepted until acquisition has observed the previous request reset HIGH.
- Manual Stop, DAQ error, Alazar error, or reset timeout must leave the response LOW and must not automatically start another tile.

Implement the HIGH-to-LOW and LOW-to-HIGH transitions as a **level-qualified state machine**, not as a short pulse detector. Movement promises to hold each requested level, and acquisition rebuilds its DAQ tasks between tiles. After acquisition has observed reset HIGH, the next observed LOW is the next request. On the first run, log whether the input begins HIGH or is already LOW; accepting an already-held LOW preserves a request that arrived while acquisition was starting. Requiring the DAQ task itself to witness the falling edge could lose that request.

### Implemented behavior

The continuous per-tile handshake is now implemented in the live source and `MainWindow` lifecycle:

- `DoStartUp()` creates the request and response tasks and initializes `RunStrip` LOW.
- `DoRun()` accepts an already-held request LOW, then starts the timestamp tasks, arms Alazar, starts the B-line/galvo tasks, and finally writes `RunStrip` HIGH.
- `counter` and `tileFrameTarget` determine when one requested tile is complete. If recording began during an existing preview and the source has no target, recorder completion calls `CompleteExternalVolume()` instead.
- `DoStop()` stops scan generation and aborts Alazar before it writes `RunStrip` LOW. It then waits for the movement request to reset HIGH before clearing the handshake tasks.
- `MainWindow` waits for both independent completion paths: the source must emit `Stopped()` and every enabled recorder must close. The second event calls `TryRearmExternalTtlRecording()`, which starts a fresh `OnRecord(false)` run for the next request.
- `OnDataSourceMaxFrameReached()` does not issue the generic 3D stop during an external-TTL session; the source's averaging-aware `tileFrameTarget` remains authoritative.
- Manual Stop and errors call `CancelExternalVolume()`, cancel any pending rearm, and leave the response LOW.
- Rearm also waits until the previous tile's files are closed: every recorder session has reported `OutputSettled` (file published, handed to compression, or empty). Gzip compression and en-face maps (`MapProcessor`, including 3D surface finding) keep running in the background while the stage moves and the next tile scans, up to 3 tiles behind (`TileSavesPending()`: at most 3 map processors and 6 compression jobs). A larger backlog holds the rearm until it drains. Until then the response stays LOW and the next request is not serviced. If the backlog does not drain within 120 s, the session ends with an error instead of scanning the next tile. Close the application only after the last tile's maps are written. A tile that received no frames shows a warning, because its number and tile position are skipped.
- If **Stop recording after N volumes** is unchecked, `m_nVolumesToSave == -1` means unlimited tiles. If it is checked, the counter is decremented after each saved tile and the session ends at zero.

### Implemented architecture: one source run and one file per tile

Keep the existing ownership boundary:

```text
one MainWindow::OnRecord(false)
    -> one DataSource::Scan()
    -> one SweptSourceDigitizer::DoStartUp()
    -> one request LOW / response HIGH / response LOW / reset HIGH exchange
    -> one DataSource::Stopped()
    -> one completed recorder file
    -> automatically start the next OnRecord(false)
```

This is safer than putting an outer tile loop directly inside `DoRun()` because a fresh run already:

- assigns a new `m_nScanId` in `DataSource::Scan()`;
- resets `counter` to zero;
- recalculates `tileFrameTarget`;
- creates a new recorder filename in `MainWindow::OnRecord()`;
- resets `DataStreamHandler` and recorder frame counts;
- calls `AlazarBeforeAsyncRead()` and posts a fresh DMA ring;
- creates, starts, stops, and clears the NI-DAQ tasks through their existing lifecycle.

With this design, “re-arm” means that `MainWindow` starts the next source/recorder run automatically after the previous tile has cleanly completed, the movement request has reset HIGH, the source has stopped, and all enabled recorders have closed.

Current implementation map:

| Symbol | Location | Role in continuous acquisition |
| --- | --- | --- |
| `m_externalVolumeCompleted` | `SweptSourceDigitizer` member | Marks a normal tile completion. Only this path may wait for reset and become eligible for rearm. |
| `m_cancelExternalResetWait` | `SweptSourceDigitizer` member | Interrupts a request/reset wait during manual Stop or error handling. |
| `m_responseHighTimer` | `SweptSourceDigitizer` member | Ensures response HIGH remains visible for a minimum interval before completion LOW. |
| `CompleteExternalVolume()` | `SweptSourceDigitizer` slot | Lets recorder completion stop the source when the run began as preview and `m_nTargetFrame` was zero. |
| `CancelExternalVolume()` | `SweptSourceDigitizer` slot | Prevents a manual/error stop from being treated as a successful tile. |
| `m_bExternalTtlSessionActive` | `MainWindow` member | Authorizes automatic rearm after the initial manual Record. |
| `m_bExternalTtlSourceStopped` | `MainWindow` member | Source half of the two-event rearm barrier. |
| `m_bExternalTtlCompletionRequested` | `MainWindow` member | Recorder half of the barrier and duplicate-recorder callback guard. |
| `m_bExternalTtlRearmPending` | `MainWindow` member | Prevents more than one queued `OnRecord(false)` call. |
| `IsExternalTtlRecording()` | `MainWindow` helper | Requires 3D mode, `SweptSourceDigitizer`, and the External trigger checkbox. |
| `TryRearmExternalTtlRecording()` | `MainWindow` helper | Rearms only after source stop, recorder completion, successful reset, no error, the previous tile's files closed and a background saving backlog of at most 3 tiles (`TileSavesPending()`). |
| `m_nVolumesToSave` | Existing `MainWindow` member | Positive values are the remaining finite tile count; `-1` is unlimited. |

The sections below preserve alternative design ideas considered before the implementation. They are useful for understanding failure modes, but their suggested symbol names are **not** the current code. Use the implementation map above when setting breakpoints.

### Earlier design option 1: expose the effective handshake mode

The checkbox alone is not the effective mode because the code also applies `m_bExternalTriggerEnabled`. Add a read-only method so `MainWindow` can make decisions using the same expression as `DoStartUp()` and `DoRun()`.

Suggested addition to the public section of `src/SweptSourceDigitizer.h`:

```cpp
bool IsExternalHandshakeActive() const
{
    return m_bExternalTriggerEnabled && m_bExternalTrigger;
}
```

Continue using the existing local expression:

```cpp
const bool external = m_bExternalTriggerEnabled && m_bExternalTrigger;
```

Do not introduce a second independently writable “external active” flag; two sources of truth will eventually disagree with the checkbox.

For debugging, log all three values at the beginning of `DoStartUp()` and `DoRun()`:

```cpp
qInfo() << "[Handshake] requested=" << m_bExternalTrigger
        << "enabled=" << m_bExternalTriggerEnabled
        << "effective=" << external;
```

### Earlier design option 2: report only a clean, fully reset tile

Add a signal to `SweptSourceDigitizer` that means all four handshake transitions completed successfully. Define it in the `signals:` section of `src/SweptSourceDigitizer.h`, near line 26:

```cpp
void ExternalTileResetComplete(quint64 tileSequence);
```

Add a monotonically increasing diagnostic counter to the private members near the existing TTL state:

```cpp
quint64 m_externalTileSequence;
```

Initialize it to zero in the constructor initializer list near `m_ttlConfigured(false)` at `src/SweptSourceDigitizer.cpp:165-174`.

Emit the signal only after all of these are true:

1. request LOW was observed;
2. Alazar and scan outputs started;
3. `RunStrip` was successfully written HIGH;
4. `tileFrameTarget` frames were emitted;
5. tile imaging was stopped;
6. `RunStrip` was successfully written LOW;
7. request reset HIGH was observed before timeout;
8. neither `m_bToStop` nor `m_bErrorOccurred` is set.

The insertion point is immediately after the successful reset message at `src/SweptSourceDigitizer.cpp:1427`, before the current `break`:

```cpp
if (!m_bToStop && !m_bErrorOccurred)
{
    ++m_externalTileSequence;
    emit ExternalTileResetComplete(m_externalTileSequence);
}
break;
```

Do not emit this signal from `DoStop()`. `DoStop()` also runs after manual cancellation and error cleanup, so using it as a completion notification would accidentally rearm failed or cancelled tiles.

### Earlier design option 3: stop imaging before reporting completion LOW

First, align the request-to-start ordering with the required protocol. The current code starts and arms `gTimeStampCh1`/`gTimeStampCh2` at `src/SweptSourceDigitizer.cpp:1153-1161`, before it waits for movement request LOW. It also writes `RunStrip` HIGH at `src/SweptSourceDigitizer.cpp:1213-1219`, before starting the B-line and galvo tasks at `1221-1223`.

Move the counter start/arm block to immediately after request LOW is detected. Write response HIGH only after Alazar capture and both scan-output tasks have started successfully. The desired start order is:

```text
RunStrip already LOW
    -> wait for stageReady LOW
    -> start both timestamp counter tasks
    -> pulse gArmTTL LOW-HIGH-LOW
    -> AlazarStartCapture
    -> start gSlaveChtaskHandle (waiting for AO start trigger)
    -> start gMasterAOtaskHandle (begins the synchronized scan)
    -> write RunStrip HIGH
    -> start responseHighTimer
```

This ensures movement never sees response HIGH for a scan-output task that failed to start, and timestamp CSVs cannot collect unrelated pulses while acquisition is still waiting for the movement request.

The required ordering is:

```text
last tile frame delivered
    -> stop the AO waveform clock and B-line output
    -> abort/finish Alazar capture for this tile
    -> stop and drain this tile's timestamp counters
    -> drive RunStrip LOW
    -> wait for movement request reset HIGH
```

Refactor the tile-specific stop operations into a helper rather than calling the full `DoStop()` during the handshake. `DoStop()` also clears `stageReady` and `RunStrip`, but those two tasks must remain available while waiting for reset HIGH.

Suggested private helper declaration in `src/SweptSourceDigitizer.h`:

```cpp
bool StopTileImaging(QString& errorMessage);
```

The helper should handle only tile-producing/capturing tasks:

- stop `gMasterAOtaskHandle` so the AO sample clock stops;
- stop `gSlaveChtaskHandle` after the master clock has stopped;
- call `AlazarAbortAsyncRead(boardHandle)` so no more DMA buffers are filled;
- unregister the callbacks for `gTimeStampCh1` and `gTimeStampCh2`;
- call `OnTTLBatchCh1()` and `OnTTLBatchCh2()` once to drain sub-1000-sample remainders;
- stop the two timestamp tasks;
- close or finalize the two timestamp writers for this tile;
- leave `stageReady`, `RunStrip`, and their DAQ tasks allocated and running until reset HIGH is observed.

Use explicit return-code checks in this helper. The current `DAQmxErrChk` macro assumes a local `error` variable and a function-local `Error:` label, so copying it into a helper without those pieces will produce incorrect control flow.

Call `StopTileImaging(runError)` inside the completion block at `src/SweptSourceDigitizer.cpp:1396-1430`, after the final frame has been reposted and before the LOW write to `RunStrip`:

```cpp
if (!StopTileImaging(runError))
    goto Error;

DAQmxErrChk(DAQmxWriteDigitalLines(
    RunStrip, 1, 1, 10.0,
    DAQmx_Val_GroupByChannel, &low, NULL, NULL));
```

Make the helper idempotent or add per-task booleans so the later `DoStop()` can safely clear tasks that were already stopped. DAQ task handles must remain nonzero until `DAQmxClearTask()` has been called; “stopped” and “cleared” are different states.

Useful state variables are:

```cpp
bool timestampTasksRunning;
bool scanOutputTasksRunning;
bool alazarCaptureRunning;
bool responseIsHigh;
bool tileCompletedCleanly;
```

They can initially be local variables in `DoRun()` if all stop logic stays inside that call. If `StopTileImaging()` needs them, make them private members with an `m_` prefix and reset them at the start of every run.

Always preserve the fail-safe LOW write at the beginning of `DoStop()`. If stopping tile hardware fails, the error path must still attempt to lower `RunStrip` before clearing its task.

### Earlier design option 4: prevent `MaxFrameReached` from interrupting the reset handshake

The swept-source loop already stops itself when `counter >= tileFrameTarget`. The generic `MaxFrameReached` stop is redundant in external mode and can interrupt the reset wait.

Modify `MainWindow::OnDataSourceMaxFrameReached()` at `src/MainWindow.cpp:1082-1092` so it does not call `StopDataSource(false)` for an active swept-source handshake:

```cpp
SweptSourceDigitizer* swept =
    qobject_cast<SweptSourceDigitizer*>(m_dataSource);

if (swept && swept->IsExternalHandshakeActive())
{
    qDebug() << "[Handshake] source owns external tile completion";
    return;
}
```

Keep the existing stop behavior for simulator, Telesto, dual-camera, non-external swept-source scans, and other acquisition modes.

Also verify the off-by-one relationship:

- `counter` is emitted as the frame number before it is incremented at `src/SweptSourceDigitizer.cpp:1374-1391`;
- the first emitted frame is number `0`;
- completion is tested after increment;
- therefore `tileFrameTarget == N` completes after emitted frame numbers `0` through `N-1`.

### Earlier design option 5: do not disable the next external handshake

The branch at `src/MainWindow.cpp:1055-1062` currently disables external triggering when more volumes remain. That conflicts with a TTL handshake on every tile.

For `SweptSourceDigitizer` in effective external mode:

- keep `m_bExternalTriggerEnabled` true;
- do not use `SetExternalTriggerEnabled(false)` as a shortcut for subsequent volumes;
- only set it false if the operator explicitly selects a workflow that must run without TTL coordination.

A narrow branch is safer than globally deleting the existing behavior. Preserve the final-volume cleanup in the current `else` branch:

```cpp
SweptSourceDigitizer* swept =
    qobject_cast<SweptSourceDigitizer*>(m_dataSource);
const bool ttlTiles = swept && swept->IsExternalHandshakeActive();

if (m_nVolumesToSave - 1 > 0)
{
    // Every swept-source tile still requires the TTL handshake.
    m_dataSource->SetExternalTriggerEnabled(ttlTiles);
}
else
{
    m_dataSource->SetExternalTriggerEnabled(true);
    m_dataSource->SetRecording(false);
    m_dataSource->PostRecordingCleanUp();
}
```

Log the value immediately before every automatic next-tile start. If the second tile skips the LOW wait, this enable flag is one of the first variables to inspect.

### Earlier design option 6: add a MainWindow rearm barrier

There are three asynchronous completions:

1. the TTL reset HIGH is observed in the data-source thread;
2. `DataSource::Stopped()` arrives in the UI thread;
3. the processed and/or raw recorder closes and emits `Stopped()`.

Do not start the next tile from whichever callback happens first. Add a barrier in `MainWindow` and start the next run only after all enabled parts are complete.

Suggested private members in `src/MainWindow.h` near the other scan state at lines 141-156:

```cpp
bool m_externalTileLoopEnabled;
bool m_externalTileResetComplete;
bool m_externalTileSourceStopped;
bool m_externalTileRearmScheduled;
quint64 m_externalTileSequence;
```

Initialize all booleans false and the sequence to zero in `MainWindow`'s constructor initializer list near `src/MainWindow.cpp:47-54`.

Suggested slots in `src/MainWindow.h`:

```cpp
void OnExternalTileResetComplete(quint64 tileSequence);
void TryRearmExternalTile();
```

When the selected source is created or selected in `MainWindow::OnDataSourceChanged()` at `src/MainWindow.cpp:265-320`, connect the source signal with a queued connection:

```cpp
if (SweptSourceDigitizer* swept =
        qobject_cast<SweptSourceDigitizer*>(m_dataSource))
{
    connect(swept, SIGNAL(ExternalTileResetComplete(quint64)),
            this, SLOT(OnExternalTileResetComplete(quint64)),
            Qt::UniqueConnection);
}
```

At the first manual `OnRecord(true)` with effective external mode:

- set `m_externalTileLoopEnabled = true`;
- clear the three per-tile completion/scheduling flags;
- preserve this enabled flag across `OnRecord(false)` automatic starts.

At the start of each tile run:

- set `m_externalTileResetComplete = false`;
- set `m_externalTileSourceStopped = false`;
- set `m_externalTileRearmScheduled = false`.

`OnExternalTileResetComplete()` should record the sequence, set the reset flag, and call `TryRearmExternalTile()`.

`OnDataSourceStopped()` should set `m_externalTileSourceStopped = true` for this workflow and call `TryRearmExternalTile()` after its existing cleanup/state work.

`OnRecorderStopped()` should call `TryRearmExternalTile()` only after this existing condition is true:

```cpp
!m_dataRecorder->IsRecording() && !m_rawdataRecorder->IsRecording()
```

The core barrier should look like this:

```cpp
void MainWindow::TryRearmExternalTile()
{
    if (!m_externalTileLoopEnabled ||
        !m_externalTileResetComplete ||
        !m_externalTileSourceStopped ||
        m_externalTileRearmScheduled)
    {
        return;
    }

    if (m_dataRecorder->IsRecording() ||
        m_rawdataRecorder->IsRecording())
    {
        return;
    }

    if (m_dataSource->GetErrorOccurred())
    {
        m_externalTileLoopEnabled = false;
        return;
    }

    m_externalTileRearmScheduled = true;
    QTimer::singleShot(0, this, [this]()
    {
        if (!m_externalTileLoopEnabled)
            return;

        m_externalTileRearmScheduled = false;
        OnRecord(false);
    });
}
```

Before using this literally, merge it with the existing `m_nVolumesToSave` and `m_bScanRequestedFromClient` behavior in `MainWindow::OnRecorderStopped()` at `src/MainWindow.cpp:1016-1048`. There must be exactly one owner that schedules `OnAutoRecord()`/`OnRecord(false)`; otherwise two queued timers can create duplicate files or overlapping source starts.

Recommended ownership rule:

- external swept-source tile loop: `TryRearmExternalTile()` is the only automatic restart owner;
- all other acquisition modes: preserve the existing `OnRecorderStopped()` scheduling behavior.

If `NumberOfVolumes` is the desired tile count, decrement it only after a clean tile and stop rearming at zero. If the movement system determines when the mosaic is finished, keep the next acquisition run waiting for request LOW and end the loop with an explicit operator Stop or an existing client “finished” command.

### Earlier design option 7: make Stop and Error cancel rearming

At the beginning of a manual `MainWindow::OnStop(true)`:

```cpp
m_externalTileLoopEnabled = false;
m_externalTileResetComplete = false;
m_externalTileRearmScheduled = false;
```

Apply the same cancellation in `MainWindow::OnError()` before displaying or processing the error. A delayed `QTimer` must re-check `m_externalTileLoopEnabled`, as shown above, so a Stop pressed after scheduling but before timer execution cannot restart hardware.

On every exit path in `SweptSourceDigitizer::DoRun()`:

- if `RunStrip` may be HIGH, attempt to write it LOW;
- stop the AO/DO and Alazar acquisition before allowing movement;
- do not emit `ExternalTileResetComplete` on timeout, stop, or error;
- set a descriptive `runError` and `m_bErrorOccurred` for failures;
- let `DoStop()` clear all remaining handles.

### Suggested source-side state trace

Use an explicit enum for logs and assertions even if the first implementation keeps the existing linear control flow:

```cpp
enum ExternalTileState
{
    TileIdle,
    WaitingForRequestLow,
    StartingAcquisition,
    AcquiringTile,
    StoppingTileHardware,
    WaitingForRequestResetHigh,
    TileResetComplete,
    TileCancelled,
    TileError
};
```

Suggested variables and ownership:

| Variable | Owner/location | Reset point | Purpose |
| --- | --- | --- | --- |
| `external` | Local in `DoStartUp()`/`DoRun()` | Recomputed each run | Effective checkbox plus internal enable gate. |
| `tileFrameTarget` | Local in `DoRun()` | Beginning of each tile run | Frames required before completion LOW. |
| `counter` | Local in `DoRun()` | Zero at beginning of each tile run | Frames delivered to `DataAvailable`. |
| `m_externalTileSequence` | `SweptSourceDigitizer` member | Zero at object construction | Monotonic tile identifier for logs and cross-thread completion signals. |
| `tileState` | Local or member in `SweptSourceDigitizer` | `TileIdle` at run start | Makes unexpected transitions visible during debugging. |
| `responseIsHigh` | Local/member in `SweptSourceDigitizer` | False at run start | Records whether fail-safe cleanup must lower `RunStrip`. Do not assume a requested DAQ write succeeded. |
| `tileCompletedCleanly` | Local in `DoRun()` | False at run start | Gates the rearm signal. Set true only after reset HIGH. |
| `m_externalTileLoopEnabled` | `MainWindow` member | Set on initial external Record; cleared by Stop/Error/end count | Authorizes automatic next-tile starts. |
| `m_externalTileResetComplete` | `MainWindow` member | False before each run | Confirms movement returned its output HIGH. |
| `m_externalTileSourceStopped` | `MainWindow` member | False before each run | Confirms `DoRun()` returned and `DoStop()` completed. |
| `m_externalTileRearmScheduled` | `MainWindow` member | False before each run | Prevents duplicate timers from recorder/source callbacks. |

### Do not implement repetition by changing only `break` to `continue`

Replacing the completion `break` at `src/SweptSourceDigitizer.cpp:1430` with `continue` is unsafe because:

- the inner loop would continue waiting for DMA data, not return to the request-LOW wait;
- `counter` would not reset for the next tile;
- the recorder would already have reached its frame target and closed;
- `DataStreamHandler` frame/maximum state would still belong to the previous tile;
- `m_nScanId` and output filename would not change;
- AO/DO tasks would still be running continuously;
- Alazar DMA would not be cleanly aborted and re-prepared;
- timestamp writers and origins would mix multiple tiles.

If a future design truly requires one persistent `DoRun()` for the entire mosaic, first refactor separate helpers for:

```text
PrepareTileRecorders (UI/recorder thread)
PrepareAndPostAlazarBuffers
WaitForRequestLow
StartTileHardware
AcquireExactlyOneTile
StopTileHardware
DriveCompletionLow
WaitForResetHigh
FinalizeTileRecorders
ResetPerTileCountersAndTimestampOrigin
```

That design also needs a thread-safe request/acknowledgement between the data-source thread and `MainWindow`; the source thread must not directly open the next UI-owned recorder file. It is a larger architectural change than restarting the existing source run.

## Debugging the repeating handshake

### Log only transitions, not every poll

Add one structured log line at each state transition. Include:

- `m_externalTileSequence`;
- state name;
- elapsed milliseconds since the tile request wait began;
- last `stageReady` level read;
- intended `RunStrip` level;
- `counter` and `tileFrameTarget`;
- `m_bToStop` and `m_bErrorOccurred`;
- DAQ/Alazar return code on failure.

Example format:

```cpp
qInfo().noquote()
    << QString("[Handshake tile=%1 state=%2 t=%3ms request=%4 response=%5 frame=%6/%7]")
       .arg(m_externalTileSequence + 1)
       .arg(stateName)
       .arg(tileTimer.elapsed())
       .arg(requestLevel)
       .arg(responseLevel)
       .arg(counter)
       .arg(tileFrameTarget);
```

Avoid logging inside every 5 ms polling iteration. Log the first wait, the detected transition, a slow-wait warning at a chosen interval, timeout, and errors. Continuous polling logs can change timing and hide the real problem.

### Add DAQ read/write wrappers

Small wrappers make the protocol easier to debug and later simulate:

```cpp
bool ReadMovementRequest(uInt8& level, QString& errorMessage);
bool WriteAcquisitionResponse(uInt8 level, QString& errorMessage);
```

`ReadMovementRequest()` should:

- call `DAQmxReadDigitalLines(stageReady, ...)`;
- require `samplesRead == 1`;
- return the physical level through `level`;
- call `DAQmxGetExtendedErrorInfo()` on failure;
- log only changes from the previous level.

`WriteAcquisitionResponse()` should:

- accept only `0` or `1`;
- call `DAQmxWriteDigitalLines(RunStrip, ...)`;
- update `responseIsHigh` only after DAQmx reports success;
- include the requested level and extended error text in failures.

For a simulation-first test, put these two operations behind a small interface or fake object. Feed it the sequence `HIGH, LOW, LOW, HIGH` and record output writes. This lets the state logic be exercised without opening NI hardware tasks.

### Symptom-to-variable checklist

| Symptom | Inspect first | Likely cause |
| --- | --- | --- |
| Acquisition never waits for movement | `m_bExternalTrigger`, `m_bExternalTriggerEnabled`, local `external` | Checkbox signal did not reach the active source, or `OnDataSourceStopped()` disabled the internal gate. |
| Acquisition waits forever at idle | `stageReady`, `stageReadyLine`, `samplesRead`, physical Dev2/P0.6 voltage | Wrong device/line, missing ground reference, movement never drove LOW, or DI task failed. |
| First request is accepted immediately | First `pinValue` read on Dev2/P0.6 | Movement output was already LOW. The current design intentionally accepts a latched LOW request so a request is not lost while tasks are rebuilt. |
| Movement never sees acquisition start | `RunStrip`, `runStripLine`, `responseIsHigh`, `MOVEMENT_RESPONSE_MIN_HIGH_MS` | Wrong line/wiring, DAQ write failure, port reservation conflict, or HIGH duration too short for movement polling. |
| `RunStrip` remains HIGH | `counter`, `tileFrameTarget`, `DataAvailable`, Alazar return codes | Frame target never reached, DMA wait failed, or error cleanup did not execute the fail-safe LOW write. |
| `RunStrip` goes LOW but mirrors/laser continue | `gMasterAOtaskHandle`, `gSlaveChtaskHandle`, Alazar capture state | Completion LOW was written before tile imaging tasks were stopped. |
| Acquisition never observes reset HIGH | `stageReady` reads during `WaitingForRequestResetHigh`, `m_bToStop`, reset timeout | Movement did not restore Dev1/P0.0 HIGH, generic MaxFrame stop interrupted the wait, or input wiring is wrong. |
| First tile works; second tile ignores TTL | `m_bExternalTriggerEnabled` immediately before second `DoStartUp()` | `MainWindow::OnDataSourceStopped()` set the internal enable false. |
| Two files/runs start for one reset | `m_externalTileRearmScheduled`, queued `OnAutoRecord()` calls | Both existing recorder logic and the new barrier scheduled a restart. |
| Next tile starts before file close | Both recorder `IsRecording()` values | Rearm was started from source completion without waiting for recorder completion. |
| Timestamp CSV is empty | `gArmTTL`, port2/line2-to-PFI10 route, PFI1/PFI4 pulses | Counters never received their arm edge or sample-clock pulses. |
| Timestamp CSV includes movement-time pulses | timestamp task stop time versus `RunStrip` LOW | Timestamp tasks were left active until after movement reset. |
| DAQ reports resource reserved | line 0, line 6, line 7 tasks; `DOHandle4SLD` | Device does not allow the requested independent port tasks, or the inactive whole-port SLD path was re-enabled. |

### Bench validation sequence

Start with galvo/laser output disabled or disconnected and observe only the digital handshake. Use NI MAX, a logic analyzer, or an oscilloscope to verify physical levels; application logs alone prove requested API operations, not voltages on the cable.

For each test tile:

1. Start external acquisition with movement Dev1/P0.0 HIGH.
2. Verify acquisition Dev2/P0.6 reads HIGH and Dev2/P0.7 measures LOW.
3. Finish simulated movement/settling, then drive movement Dev1/P0.0 LOW and hold it.
4. Verify acquisition logs exactly one request transition and Dev2/P0.7 changes HIGH.
5. Supply the required Alazar/A-line inputs and verify exactly `tileFrameTarget` frames enter `DataAvailable`.
6. Verify scan outputs and Alazar acquisition stop before Dev2/P0.7 changes LOW.
7. Keep movement output LOW briefly and confirm acquisition does not rearm yet.
8. Change movement Dev1/P0.0 HIGH and verify acquisition reports reset complete.
9. Verify the current recorder file closes, a new numbered file is prepared, and acquisition returns to waiting for LOW with Dev2/P0.7 still LOW.
10. Repeat at least three tiles; confirm tile sequence, filenames, frame counts, and timestamp CSVs remain separate.

Also test Stop/Error at every phase:

- while waiting for request LOW;
- after request LOW but before response HIGH;
- while response is HIGH and frames are arriving;
- after response LOW while waiting for reset HIGH;
- after rearm has been scheduled but before its timer runs.

Every case must finish with acquisition Dev2/P0.7 LOW, no automatic restart, no active AO/DO waveform, and no uncleared DAQ task. Only after the digital-only sequence passes should the full optical and motion hardware be enabled.

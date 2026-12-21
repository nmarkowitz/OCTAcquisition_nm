# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

See `AGENTS.md` for code style, commit and PR conventions. `README.md` covers the TTL movement handshake and the recorded file naming, and `TTL_DAQ_SIGNAL_MAP.md` maps every NI-DAQ line used by `SweptSourceDigitizer.cpp`.

## Overview

OCTAcquisition is the Qt 5.15.2 / C++ (MSVC 64-bit, Windows-only) desktop app (`OCT.exe`) that drives the PS-OCT instrument. It acquires spectra from an AlazarTech digitizer, or from a camera or simulator source, and reconstructs them live into intensity, retardance and orientation. It displays them with VTK 5.10 and records NIfTI volumes plus en-face maps. A separate stage-motion program and the opticstream pipeline consume its output. `newer_code/` is reference only and is not built.

## Build

Use a Qt 5.15.2 MSVC 64-bit kit. Qt is at `C:\Qt\5.15.2\msvc2015_64`, and the VS2022 toolchain is loaded with `vcvarsall.bat x64`. Build from a shadow directory:

```bat
qmake E:\src\OCTAcquisition_nm\src\OCT.pro -spec win32-msvc "CONFIG+=release"
C:\Qt\Tools\QtCreator\bin\jom\jom.exe        (or: nmake release)
windeployqt release\OCT.exe                  (vendor DLLs from sw\ must also be on PATH or copied)
```

- Vendor SDKs (NI-DAQmx, AlazarTech, Sapera, VTK, FFTW, NIfTI, zlib) live in `sw/` and are resolved relative to `OCT.pro`. Don't edit them.
- **The generated `src/ui_*.h` files are tracked in git and can be stale.** After editing a `.ui` form, regenerate its header, for example `C:\Qt\5.15.2\msvc2015_64\bin\uic.exe DialogSettings.ui -o ui_DialogSettings.h`. A stale header shows up as `C2039: '<widget>' is not a member of 'Ui::...'`.
- `src/Makefile*`, `src/debug` and `src/release` are leftovers from in-source builds. Prefer a shadow build directory.

## Tests

There is no unit-test target. Offline harnesses under `testing/` compile selected `src/` files directly and run on recorded data:

- `testing/surface_finding_test/build_and_run.bat [--tiles 1,5-8] [--surface-3d] [--artifact --calibration <recording_session_*.json>] [--input-dir DIR] [--output-dir DIR]`. It feeds `*_processed.nii` tiles frame by frame through the real `MapProcessor` and writes surface, MIP and AIP maps to `testing/output/<dataset>`. `--artifact` first rebuilds the intensities from `*_spectral.nii` (`ArtifactReconstruction.cpp`). Run `--help` for all options.
- `testing/image_viewer_testing/build_and_run.bat` exercises the live-view rendering path.
- `testing/write_benchmark/build_and_run.bat --output-dir DIR [--tiles 50] [--mode raw|processed|both] [--frame-rate FPS]` pushes synthetic frames through the real `DataRecorder` pair and reports per-tile time, throughput, private memory and ring overruns against the targets (each tile <= 3.7 s, flat memory, zero overruns). It also builds on Linux with `libnifti-dev` and `libfftw3-dev`. There, glibc keeps freed map buffers, so run it with `MALLOC_MMAP_THRESHOLD_=1048576` to see memory return.

Hardware (NI-DAQ, digitizer, stages) must never be driven by an automated test. Exercise changes with the simulator sources or with recorded files.

## Architecture

**Threads and data flow.** `MainWindow` builds the pipeline and moves each stage onto its own `QThread`, connected by queued signals:

```
DataSource subclass (SweptSourceDigitizer / DualCamera / DataSourceSimulator[Dual])   [source thread]
  -> DataStreamHandler   copies hardware-owned frames into owned raw/processed rings
  -> DataProcessors -> N x DataProcessor   reference subtraction, k-resampling (SpectralCalibration),
                                           dispersion, FFT, 10*log10 power, PS maps   [HighPriority]
  -> RenderView / MapView / WidgetOneDView  live display (VTK via QVTKWidget)
  -> DataRecorder (processed) + DataRecorder (raw)   NIfTI / 12-bit raw writers
       -> MapProcessor pool (PROCESSOR_THREAD_NUM)   per-tile surface finding + MIP/AIP/retardance maps
```

- Frame pointers handed across threads are owned by the `DataStreamHandler` rings. Changing their lifetime or the ring reset logic can cause use-after-free crashes in queued receivers.
- **Settings**: `Global` (`Global::ptr()`) holds QSettings-backed defaults. Widgets are bound to setting names through the `PropertyName` property. `DialogSettings` and the `Panel*` widgets edit them.
- **Acquisition loop**: `SweptSourceDigitizer::DoRun` implements the stage handshake. Movement holds `stageReady` LOW, acquisition raises `RunStrip`, and after `tileFrameTarget` frames it drops `RunStrip` and re-arms for the next tile until Stop.
- **Recording session**: from Record until the tile limit (`PostRecordingCleanUp`), Stop or an error. `MainWindow::OnRecordingSessionEnded` then loads the last tile into the slice controls (the volume is never read back during a session) and frees the DataStreamHandler rings. Digitizer DMA buffers are allocated once per session and reused across re-arms. Each tile appends a row to `tile_stats.csv` (`MainWindow::WriteTileStats`).
- **Recording and naming**: `MainWindow` plus `RecordingFileNamer` always write `spectral_####.nii` (processed output as `spectral_####_processed.nii`), never reusing a number. They append rows `rawname,descname,number,slice,acq,tile,datetime,json,flags` to `filenames.csv` in the dataset folder; `flags` (`ring_overrun`, `processing_dropped_frames`, `map_frames_missing`) marks files that lost frames, via `MainWindow::FlagRecordingFile`. `ScanMetadataWriter::Write` (called from `MainWindow`) writes `recording_session_*.json`, which holds the calibration (`nonuniform_phase`, `uniform_phase`, `dispersion_coefficients`) and the en-face settings that opticstream reads.

**Volume layout and depth orientation.** Processed volumes are float `[x, depth, frame]`. The depth index increases toward the **top** of the image: the app keeps FFT bin `N-1-i`, so processed index `j` corresponds to bin `nDepth-1-j`. Surface finding (`SurfaceFinder.cpp`: `FindSurfacePerBScan` and `FindSurfaceWholeTile`, called from `MapProcessor::ProcessFrame`) works in this flipped space. All its parameters (search start 30, search end `depth-2`, refine range 250 or 100 for `SecondAngle`, filter widths) come from `SurfaceParams::ForAcquisition`, which `ScanMetadataWriter` also uses, so change them only there. Spectral files are int16 `[sample, column, B-scan]`. In dual-source data each B-scan holds the co A-lines followed by the cross A-lines, and the NIfTI header wrongly declares the samples unsigned.

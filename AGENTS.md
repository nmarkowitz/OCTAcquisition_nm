# Repository Guidelines

## Project Structure & Module Organization

`src/` contains the Qt/C++ application. Core acquisition, processing, recording, and UI classes live together as paired `.h`/`.cpp` files; Qt Designer forms are `.ui` files. `src/surface_finder/` holds surface-detection algorithms, while `src/QVTKWidget/` and `src/qtsingleapplication/` contain embedded support code. Runtime assets and instrument settings are under `src/resource/` and are registered through `src/OCT.qrc`. `sw/` contains bundled vendor SDKs and binary dependencies; avoid editing or duplicating these files casually. `newer_code/` is experimental/reference code, not part of `src/OCT.pro` unless explicitly added.

## Build, Test, and Development Commands

Use a Qt 5.15.2 MSVC 64-bit developer shell or the matching Qt Creator kit.

```powershell
cd src
qmake OCT.pro
nmake release
```

This generates and builds the `OCT` desktop application. For an isolated output directory, run qmake from a sibling build folder and point it at `..\src\OCT.pro`. To package the executable, run `windeployqt .\OCT.exe` from its output directory. `OCT.pro` currently includes workstation-specific paths for NI, Sapera, AlazarTech, VTK, FFTW, and NIfTI; verify them locally rather than committing personal paths.

## Coding Style & Naming Conventions

Follow the existing C++/Qt style: four-space indentation, braces on the next line, `PascalCase` classes, and paired filenames such as `DataRecorder.h`/`DataRecorder.cpp`. Existing slots use `OnAction` names, signals use descriptive past/requested forms, and members commonly use `m_` prefixes. Prefer Qt ownership and signal/slot patterns, keep hardware I/O outside paint/UI callbacks, and make narrow changes. No formatter is configured, so match nearby code.

## Testing Guidelines

There is currently no automated test target. Build both Debug and Release configurations, then exercise changed workflows with simulated/file data before connecting acquisition hardware. For UI or hardware changes, record the kit, device mode, steps, and observed result in the pull request. Confirm startup, scan/stop, recording, and clean shutdown where relevant.

## Commit & Pull Request Guidelines

History favors short imperative summaries such as `Fix crash when saving cropped data`. Keep each commit focused and explain non-obvious hardware or data-format effects in the body. Pull requests should include a concise problem/solution description, testing evidence, linked issue when available, and screenshots for visible UI changes. Call out required SDK, configuration, wiring, or deployment changes explicitly; do not commit generated builds, Qt Creator user files, shortcuts, or large vendor archives.

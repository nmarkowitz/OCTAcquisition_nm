@echo off
rem Builds the surface-finding test harness (if needed) and runs it with the given arguments.
rem   build_and_run.bat --tiles 1
rem   build_and_run.bat --tiles 1-5,10 --offset 20 --depth 100
rem   build_and_run.bat --tiles 190 --surface-3d --artifact --calibration <recording_session_*.json>
rem   build_and_run.bat --tiles 190 --surface-3d --artifact --jitter live   (app's per-B-scan jitter fix)
rem   build_and_run.bat --tiles 1 --surface-depth 300   (fixed surface instead of surface finding)
rem   build_and_run.bat --help
rem Override QT_DIR or VCVARS when Qt or Visual Studio is installed elsewhere.
setlocal

if not defined QT_DIR set "QT_DIR=C:\Qt\5.15.2\msvc2015_64"
if not defined VCVARS set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"

set "HERE=%~dp0"
set "BUILD_DIR=%HERE%build"
set "SW_DIR=%HERE%..\..\sw"

where cl >nul 2>nul || call "%VCVARS%" >nul || goto :error

if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
pushd "%BUILD_DIR%"
"%QT_DIR%\bin\qmake.exe" "%HERE%surface_finding_test.pro" -spec win32-msvc "CONFIG+=release" || (popd & goto :error)
nmake /nologo release || (popd & goto :error)
popd

set "PATH=%QT_DIR%\bin;%SW_DIR%\fftw3_x64;%SW_DIR%\zlib_x64\bin;%SW_DIR%\nifti2.0.0_x64\bin;%PATH%"
"%BUILD_DIR%\release\surface_finding_test.exe" %*
exit /b %ERRORLEVEL%

:error
echo Build failed.
exit /b 1

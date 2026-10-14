@echo off
rem Builds the image viewer test harness (if needed) and runs it with the given arguments.
rem   build_and_run.bat F:\Data\run\sub-x_tile-0001_acq-y_spectral.nii
rem   build_and_run.bat F:\Data\run\sub-x_tile-0001_acq-y_spectral.nii --frames 0-99 --fps 15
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
"%QT_DIR%\bin\qmake.exe" "%HERE%image_viewer_testing.pro" -spec win32-msvc "CONFIG+=release" || (popd & goto :error)
nmake /nologo release || (popd & goto :error)
popd

set "PATH=%QT_DIR%\bin;%SW_DIR%\vtk5.10.1_x64\bin;%SW_DIR%\fftw3_x64;%SW_DIR%\zlib_x64\bin;%SW_DIR%\nifti2.0.0_x64\bin;%PATH%"
"%BUILD_DIR%\release\image_viewer_testing.exe" %*
exit /b %ERRORLEVEL%

:error
echo Build failed.
exit /b 1

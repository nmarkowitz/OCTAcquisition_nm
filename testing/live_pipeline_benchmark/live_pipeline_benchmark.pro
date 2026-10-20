# Benchmark that feeds a recorded *_spectral.nii at the acquisition B-scan rate through the
# application's DataStreamHandler, DataProcessors and RenderView threads and reports where the live
# display falls behind. No hardware is opened. Build with build_and_run.bat or from a Qt 5.15.2 MSVC
# 64-bit developer shell:
#   qmake live_pipeline_benchmark.pro && nmake release

QT       += core gui widgets opengl

CONFIG   += console c++11
CONFIG   -= app_bundle

TARGET = live_pipeline_benchmark
TEMPLATE = app

SRC_DIR = $$clean_path($$PWD/../../src)
SW_DIR = $$clean_path($$PWD/../../sw)
VTK_DIR = $$SW_DIR/vtk5.10.1_x64
NIFTI_DIR = $$SW_DIR/nifti2.0.0_x64
ZLIB_DIR = $$SW_DIR/zlib_x64
FFTW_DIR = $$SW_DIR/fftw3_x64

# Compile the application sources directly so the benchmark exercises the code in src/.
SOURCES += live_pipeline_benchmark.cpp \
    $$SRC_DIR/DataStreamHandler.cpp \
    $$SRC_DIR/DataProcessors.cpp \
    $$SRC_DIR/DataProcessor.cpp \
    $$SRC_DIR/DataSource.cpp \
    $$SRC_DIR/SpectralCalibration.cpp \
    $$SRC_DIR/RenderView.cpp \
    $$SRC_DIR/Global.cpp \
    $$SRC_DIR/vtkRGBAColorTransferFunction.cxx \
    $$SRC_DIR/QVTKWidget/QVTKPaintEngine.cxx \
    $$SRC_DIR/QVTKWidget/QVTKWidget.cxx     $$SRC_DIR/MapProcessor.cpp     $$SRC_DIR/SurfaceFind2.cpp     $$SRC_DIR/SurfaceFind3.cpp     $$SRC_DIR/NiftiWriter.cpp

HEADERS += $$SRC_DIR/DataStreamHandler.h \
    $$SRC_DIR/DataProcessors.h \
    $$SRC_DIR/DataProcessor.h \
    $$SRC_DIR/DataSource.h \
    $$SRC_DIR/SpectralCalibration.h \
    $$SRC_DIR/RenderView.h \
    $$SRC_DIR/Global.h \
    $$SRC_DIR/vtkRGBAColorTransferFunction.h \
    $$SRC_DIR/QVTKWidget/QVTKPaintEngine.h \
    $$SRC_DIR/QVTKWidget/QVTKWidget.h     $$SRC_DIR/MapProcessor.h     $$SRC_DIR/SurfaceFind2.h     $$SRC_DIR/SurfaceFind3.h     $$SRC_DIR/NiftiWriter.h

INCLUDEPATH += $$SRC_DIR \
    $$SRC_DIR/QVTKWidget \
    "$$VTK_DIR/include/vtk-5.10" \
    "$$FFTW_DIR" \
    "$$NIFTI_DIR/include/nifti" \
    "$$ZLIB_DIR/include"

LIBS += -L"$$VTK_DIR/lib/vtk-5.10" -L"$$NIFTI_DIR/lib" -L"$$ZLIB_DIR/lib" -L"$$FFTW_DIR" \
    -lvtkRendering -lvtkImaging -lvtkFiltering -lvtkCommon -lvtkGraphics -lvtkIO -lvtksys \
    -lvtkHybrid -lvtkWidgets \
    -llibfftw3f-3 -lniftiio -lznz -lzlib

# Console benchmark that pushes synthetic frames through the application's DataRecorder
# (src/DataRecorder.cpp, NiftiWriter.cpp, MapProcessor.cpp) and reports per-tile write time,
# throughput, private memory and ring overruns. No hardware is used.
# Build with build_and_run.bat or from a Qt 5.15.2 MSVC 64-bit developer shell:
#   qmake write_benchmark.pro && nmake release

QT       += core widgets  # Global.cpp includes <QApplication>

CONFIG   += console c++11
CONFIG   -= app_bundle

TARGET = write_benchmark
TEMPLATE = app

SRC_DIR = $$clean_path($$PWD/../../src)
SW_DIR = $$clean_path($$PWD/../../sw)
NIFTI_DIR = $$SW_DIR/nifti2.0.0_x64
ZLIB_DIR = $$SW_DIR/zlib_x64
FFTW_DIR = $$SW_DIR/fftw3_x64

# Default output location: testing/output/write_benchmark.
DEFINES += TESTING_DIR=\\\"$$clean_path($$PWD/..)\\\"

# Compile the application sources directly so the benchmark exercises the code in src/.
SOURCES += write_benchmark.cpp \
    $$SRC_DIR/DataRecorder.cpp \
    $$SRC_DIR/MapProcessor.cpp \
    $$SRC_DIR/SurfaceFinder.cpp \
    $$SRC_DIR/surface_finder/SurfaceFind.cpp \
    $$SRC_DIR/NiftiWriter.cpp \
    $$SRC_DIR/NiftiWriter2.cpp \
    $$SRC_DIR/Raw12BitWriter.cpp \
    $$SRC_DIR/VolumeReader.cpp \
    $$SRC_DIR/DataProcessor.cpp \
    $$SRC_DIR/SpectralCalibration.cpp \
    $$SRC_DIR/Global.cpp \
    $$SRC_DIR/ProcessMemory.cpp

HEADERS += $$SRC_DIR/DataRecorder.h \
    $$SRC_DIR/MapProcessor.h \
    $$SRC_DIR/SurfaceFinder.h \
    $$SRC_DIR/surface_finder/SurfaceFind.h \
    $$SRC_DIR/NiftiWriter.h \
    $$SRC_DIR/NiftiWriter2.h \
    $$SRC_DIR/Raw12BitWriter.h \
    $$SRC_DIR/VolumeReader.h \
    $$SRC_DIR/DataProcessor.h \
    $$SRC_DIR/SpectralCalibration.h \
    $$SRC_DIR/Global.h \
    $$SRC_DIR/ProcessMemory.h

INCLUDEPATH += $$SRC_DIR

win32 {
    INCLUDEPATH += "$$NIFTI_DIR/include/nifti" "$$ZLIB_DIR/include" "$$FFTW_DIR"
    LIBS += -L"$$NIFTI_DIR/lib" -L"$$ZLIB_DIR/lib" -L"$$FFTW_DIR" \
        -lniftiio -lznz -lzlib -llibfftw3-3 -llibfftw3f-3
    # DataProcessor.cpp uses OpenMP.
    QMAKE_CXXFLAGS += -openmp
} else {
    # Linux check build: distribution packages libnifti-dev and libfftw3-dev.
    INCLUDEPATH += /usr/include/nifti
    LIBS += -lniftiio -lznz -lz -lfftw3 -lfftw3f
    DEFINES += _fseeki64=fseeko _ftelli64=ftello
    QMAKE_CXXFLAGS += -fopenmp
    LIBS += -fopenmp
}

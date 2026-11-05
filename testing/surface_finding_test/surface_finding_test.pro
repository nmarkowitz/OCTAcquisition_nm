# Console harness that runs the application's surface finding (src/SurfaceFind2.cpp) and map
# generation (src/MapProcessor.cpp) on recorded *_processed.nii volumes, or with --artifact on
# volumes rebuilt from *_spectral.nii (ArtifactReconstruction.cpp, with --jitter live using the
# application's src/AlineJitterCorrection.cpp).
# Build with build_and_run.bat or from a Qt 5.15.2 MSVC 64-bit developer shell:
#   qmake surface_finding_test.pro && nmake release

QT       += core
QT       -= gui

CONFIG   += console c++11
CONFIG   -= app_bundle

TARGET = surface_finding_test
TEMPLATE = app

SRC_DIR = $$clean_path($$PWD/../../src)
SW_DIR = $$clean_path($$PWD/../../sw)
NIFTI_DIR = $$SW_DIR/nifti2.0.0_x64
ZLIB_DIR = $$SW_DIR/zlib_x64
FFTW_DIR = $$SW_DIR/fftw3_x64

# Default output location: testing/output/<dataset>.
DEFINES += TESTING_DIR=\\\"$$clean_path($$PWD/..)\\\"

# Compile the application sources directly so the test exercises the code in src/.
SOURCES += surface_finding_test.cpp \
    ArtifactReconstruction.cpp \
    $$SRC_DIR/AlineJitterCorrection.cpp \
    $$SRC_DIR/MapProcessor.cpp \
    $$SRC_DIR/SurfaceFind2.cpp \
    $$SRC_DIR/SurfaceFind3.cpp \
    $$SRC_DIR/NiftiWriter.cpp

HEADERS += ArtifactReconstruction.h \
    $$SRC_DIR/AlineJitterCorrection.h \
    $$SRC_DIR/MapProcessor.h \
    $$SRC_DIR/SurfaceFind2.h \
    $$SRC_DIR/SurfaceFind3.h \
    $$SRC_DIR/NiftiWriter.h

INCLUDEPATH += $$SRC_DIR \
    "$$NIFTI_DIR/include/nifti" \
    "$$ZLIB_DIR/include" \
    "$$FFTW_DIR"

LIBS += -L"$$NIFTI_DIR/lib" -L"$$ZLIB_DIR/lib" -L"$$FFTW_DIR" -lniftiio -lznz -lzlib -llibfftw3-3

# The --artifact spectral reconstruction runs its B-scans in parallel.
QMAKE_CXXFLAGS += -openmp

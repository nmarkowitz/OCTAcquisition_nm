# Console harness comparing the application's en-face maps with the Julia pipeline
# (PSOCTRec-linc-human-system). DataProcessor and MapProcessor are compiled from the modified
# copies in this folder, plus SurfacePlaneGuided.cpp (port of find_surface_plane_guided); every
# other source comes unchanged from src/.
# Build with build_and_run.bat or from a Qt 5.15.2 MSVC 64-bit developer shell:
#   qmake julia_equivalency_test.pro && nmake release

QT       += core
QT       -= gui

CONFIG   += console c++11
CONFIG   -= app_bundle
# Explicit per-file compile rules: with nmake's batch inference rules, src/DataProcessor.cpp and
# src/MapProcessor.cpp (same names as the copies here) would be compiled instead of the copies.
CONFIG   += no_batch

TARGET = julia_equivalency_test
TEMPLATE = app

SRC_DIR = $$clean_path($$PWD/../../src)
SW_DIR = $$clean_path($$PWD/../../sw)
NIFTI_DIR = $$SW_DIR/nifti2.0.0_x64
ZLIB_DIR = $$SW_DIR/zlib_x64
FFTW_DIR = $$SW_DIR/fftw3_x64

SOURCES += $$PWD/julia_equivalency_test.cpp \
    $$PWD/DataProcessor.cpp \
    $$PWD/MapProcessor.cpp \
    $$PWD/SurfacePlaneGuided.cpp \
    $$SRC_DIR/SpectralCalibration.cpp \
    $$SRC_DIR/AlineJitterCorrection.cpp \
    $$SRC_DIR/SurfaceFind2.cpp \
    $$SRC_DIR/SurfaceFind3.cpp \
    $$SRC_DIR/NiftiWriter.cpp

HEADERS += $$PWD/DataProcessor.h \
    $$PWD/MapProcessor.h \
    $$PWD/SurfacePlaneGuided.h \
    $$SRC_DIR/SpectralCalibration.h \
    $$SRC_DIR/AlineJitterCorrection.h \
    $$SRC_DIR/SurfaceFind2.h \
    $$SRC_DIR/SurfaceFind3.h \
    $$SRC_DIR/NiftiWriter.h

# This folder first, so the modified DataProcessor.h / MapProcessor.h win over src/.
INCLUDEPATH += $$PWD \
    $$SRC_DIR \
    "$$NIFTI_DIR/include/nifti" \
    "$$ZLIB_DIR/include" \
    "$$FFTW_DIR"

LIBS += -L"$$NIFTI_DIR/lib" -L"$$ZLIB_DIR/lib" -L"$$FFTW_DIR" -lniftiio -lznz -lzlib -llibfftw3f-3

# Unit tests for the surface finder (src/SurfaceFinder.cpp) and the surface-finding values in the
# recording session manifest (src/ScanMetadataWriter.cpp). Needs no recorded data or hardware.
# Build and run with build_and_run.bat, or from a Qt 5.15.2 MSVC 64-bit developer shell:
#   qmake surface_finder_unit.pro && nmake release && release\surface_finder_unit.exe

QT       += core testlib
QT       -= gui

CONFIG   += console c++11 testcase
CONFIG   -= app_bundle

TARGET = surface_finder_unit
TEMPLATE = app

SRC_DIR = $$clean_path($$PWD/../../src)

SOURCES += surface_finder_unit.cpp \
    LegacySurfaceFind.cpp \
    $$SRC_DIR/SurfaceFinder.cpp \
    $$SRC_DIR/ScanMetadataWriter.cpp

HEADERS += LegacySurfaceFind.h \
    $$SRC_DIR/SurfaceFinder.h \
    $$SRC_DIR/ScanMetadataWriter.h

INCLUDEPATH += $$SRC_DIR

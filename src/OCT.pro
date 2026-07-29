x#-------------------------------------------------
#
# Project created by QtCreator 2014-07-16T12:06:49
#
#-------------------------------------------------

QT       += core gui opengl websockets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets printsupport

TARGET = OCT
TEMPLATE = app

include( qtsingleapplication/qtsingleapplication.pri )

SOURCES += main.cpp\
    ImageProcessor.cpp \
    IoBuffer.cpp \
        MainWindow.cpp \
    Raw12BitWriter.cpp \
    SweptSourceDigitizer.cpp \
    WidgetToolBox.cpp \
    PanelScanPattern.cpp \
    PanelAveraging.cpp \
    PanelRecording.cpp \
    PanelProcessing.cpp \
    DialogSettings.cpp \
    Global.cpp \
    MainApp.cpp \
    DataStructures.cpp \
    ImaqConnector.cpp \
    DataSourceSimulator.cpp \
    RenderView.cpp \
    QVTKWidget/QVTKPaintEngine.cxx \
    QVTKWidget/QVTKWidget.cxx \
    DataProcessor.cpp \
    DataRecorder.cpp \
    NiftiWriter.cpp \
    Interactor.cpp \
    InteractorCrop.cpp \
    Object2D.cpp \
    Object2DRectangle.cpp \
    DataSource.cpp \
    DataStreamHandler.cpp \
    DataProcessors.cpp \
    qcustomplot.cpp \
    WidgetOneDView.cpp \
    PanelObjectives.cpp \
    VolumeReader.cpp \
    PanelDataSource.cpp \
    DataSourceSimulatorDual.cpp \
    DualCamera.cpp \
    DualCameraMonkey.cpp \
    PanelFocusDepth.cpp \
    vtkRGBAColorTransferFunction.cxx \
    WidgetPhaseView.cpp \
    MapView.cpp \
    WindowMapView.cpp \
    ImaqConnector2.cpp \
    MapProcessor.cpp \
    surface_finder/SurfaceFind.cpp \
    Telesto2.cpp \
    OCTClient.cpp \
    DialogConnectServer.cpp \
    NiftiWriter2.cpp \
    DataTransferClient.cpp \
    SurfaceFind2.cpp

HEADERS  += MainWindow.h \
    ImageProcessor.h \
    IoBuffer.h \
    Raw12BitWriter.h \
    SweptSourceDigitizer.h \
    WidgetToolBox.h \
    PanelScanPattern.h \
    PanelAveraging.h \
    PanelRecording.h \
    PanelProcessing.h \
    DialogSettings.h \
    Global.h \
    MainApp.h \
    DataStructures.h \
    ImaqConnector.h \
    DataSourceSimulator.h \
    RenderView.h \
    QVTKWidget/QVTKPaintEngine.h \
    QVTKWidget/QVTKWidget.h \
    Spline3_float.h \
    DataProcessor.h \
    DataRecorder.h \
    NiftiWriter.h \
    Interactor.h \
    InteractorCrop.h \
    Object2D.h \
    Object2DRectangle.h \
    DataSource.h \
    DataStreamHandler.h \
    DataProcessors.h \
    qcustomplot.h \
    WidgetOneDView.h \
    PanelObjectives.h \
    VolumeReader.h \
    PanelDataSource.h \
    DataSourceSimulatorDual.h \
    DualCamera.h \
    DualCameraMonkey.h \
    PanelFocusDepth.h \
    vtkRGBAColorTransferFunction.h \
    WidgetPhaseView.h \
    MapView.h \
    WindowMapView.h \
    ImaqConnector2.h \
    MapProcessor.h \
    surface_finder/GibbsSampler.h \
    surface_finder/Graph.h \
    surface_finder/Node.h \
    surface_finder/SurfaceFind.h \
    Telesto2.h \
    OCTClient.h \
    DialogConnectServer.h \
    NiftiWriter2.h \
    DataTransferClient.h \
    SurfaceFind2.h

FORMS    += MainWindow.ui \
    PanelScanPattern.ui \
    PanelAveraging.ui \
    PanelRecording.ui \
    PanelProcessing.ui \
    DialogSettings.ui \
    WidgetOneDView.ui \
    PanelObjectives.ui \
    PanelDataSource.ui \
    PanelFocusDepth.ui \
    WidgetPhaseView.ui \
    WindowMapView.ui \
    DialogConnectServer.ui

RESOURCES += \
    OCT.qrc


LIBS += -L"C:\Program Files\Teledyne DALSA\Sapera\Lib\Win64" \
        -L"E:/src/OCTAcquisition_nm/sw/NI/C/lib64/msvc" \
        -L"e:\src\OCTAcquisition_nm\sw\vtk5.10.1_x64\lib\vtk-5.10" -L"e:\src\OCTAcquisition_nm\sw\nifti2.0.0_x64\lib" \
        -L"e:\src\OCTAcquisition_nm\sw\zlib_x64\lib"  -L"e:\src\OCTAcquisition_nm\sw\fftw3_x64" \
        -L"E:\src\OCTAcquisition_nm\sw\Sapera\Lib\Win64" -L"C:\AlazarTech\ATS-SDK\25.1.0\Samples_C\Library\x64"
INCLUDEPATH += "QVTKWidget" "e:\src\OCTAcquisition_nm\sw\vtk5.10.1_x64\include\vtk-5.10" \
                "e:\src\OCTAcquisition_nm\sw\fftw3_x64" "e:\src\OCTAcquisition_nm\sw\nifti2.0.0_x64\include\nifti" \
                "E:\src\OCTAcquisition_nm\sw\Sapera\Classes\Basic" "E:\src\OCTAcquisition_nm\sw\Sapera\Include" \
                "C:\AlazarTech\ATS-SDK\25.1.0\Samples_C\Include"

#INCLUDEPATH += "C:/Program Files (x86)/National Instruments/Shared/ExternalCompilerSupport/C/include"
INCLUDEPATH += "E:\src\OCTAcquisition_nm\sw\NI\C\Include"
INCLUDEPATH += "E:\src\OCTAcquisition_nm\sw\vtk5.10.1_x64\bin"
INCLUDEPATH += "C:\Program Files\Teledyne DALSA\Sapera\Classes\Basic"
INCLUDEPATH += "C:\Program Files\Teledyne DALSA\Sapera\Include"


#INCLUDEPATH += "C:/Program Files (x86)/National Instruments/NI-DAQ/DAQmx ANSI C Dev/include/"
#DEPENDPATH += "C:/Program Files (x86)/National Instruments/NI-DAQ/DAQmx ANSI C Dev/include/"

#INCLUDEPATH += "C:/Program Files (x86)/National Instruments/NI-IMAQ/Include/"
#DEPENDPATH += "C:/Program Files (x86)/National Instruments/NI-IMAQ/Include/"

LIBS += -lNIDAQmx -limaq -lvtkverdict -lvtkGraphics -lvtkmetaio -lvtkpng -lvtkzlib \
    -lvtksqlite -lvtkImaging -lvtkFiltering -lvtkCommon -lvtksys \
    -lvtkGenericFiltering -lvtkexoIIc -lvtkNetCDF -lvtkVolumeRendering \
    -lvtkRendering -lvtkftgl -lvtkWidgets -lvtkHybrid -lvtkIO -lvtkDICOMParser \
    -llibfftw3f-3 -lniftiio -lznz -lzlib -lSapClassBasic -lATSApi #/NODEFAULTLIB:LIBCMT

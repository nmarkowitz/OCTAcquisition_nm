#ifndef RENDERVIEW_H
#define RENDERVIEW_H

#include "QVTKWidget.h"
#include <vtkSmartPointer.h>
#include <QVariantMap>

class vtkRenderer;
class vtkImageActor;
class vtkImageData;
class vtkImageReslice;
class vtkImageMapToColors;
class vtkLookupTable;
class Interactor;

class RenderView : public QVTKWidget
{
    Q_OBJECT
public:
    explicit RenderView(QWidget *parent = 0);
    ~RenderView();

    void mouseMoveEvent(QMouseEvent* e);
    void mousePressEvent(QMouseEvent* e);
    void mouseReleaseEvent(QMouseEvent* e);

    void paintEvent(QPaintEvent* e);

    int GetViewPlane()
    {
        return m_nPlane;
    }

    enum ViewPlane { VP_YZ = 0, VP_XY, VP_XZ };

signals:
    void WindowRangeChanged(double dMin, double dMax);

public slots:
    void OnDataReady(const float* buffer, int nsize, int nframe_number, bool bFromSlice = false);
    void OnSliceDataReady(const char* buffer);
    void SetDataInfo(const QVariantMap& info);
    void Reset();
    void SetViewPlane(int nPlane);
    void OnSurfaceFocusDataAvailable(float* data, int nsize, int nStart = -1, int nEnd = -1);
    void SetImageWindowRange(double dMin, double dMax, bool bSendSignal = true);
    void SetImageWindowRangeMin(double val);
    void SetImageWindowRangeMax(double val);
    // void OnSurfaceFindingDataAvailable(const float* data, int nsize, int offset, int depth);
    void OnSurfaceFindingDataAvailable(const QVector<float>& data, int nsize, int offset, int depth);

protected Q_SLOTS:

private:
    vtkSmartPointer<vtkRenderer>    m_renderer;
    vtkSmartPointer<vtkImageActor>  m_imageActor2D;
    vtkSmartPointer<vtkImageData>   m_imageData2D;
    vtkSmartPointer<vtkImageMapToColors>  m_colormap;

    vtkSmartPointer<vtkImageActor>  m_imageActor2DOverlay;
    vtkSmartPointer<vtkImageData>   m_imageData2DOverlay;
    vtkSmartPointer<vtkImageMapToColors>  m_colormapOverlay;
    vtkSmartPointer<vtkLookupTable>   m_lut; // Gray window/level table for the B-scan.
    int     m_nXSize;
    int     m_nYSize;
    int     m_nZSize;
    int     m_nFrameNumber;
    int     m_nPlane;
    int     m_nBScanRepeats;
    bool    m_bDualSource;
    bool    m_bOutputComplex;
    bool    m_bOutputCombinedOnly;
    float*  m_fFocusData;

    QPoint  m_posMouse;
    bool    m_bWindowLeveling;
    double  m_dWindowRange[2];
    double  m_dWindowRangeOriginal[2];
    QVariantMap m_dataInfo;
};

#endif // RENDERWIDGET_H

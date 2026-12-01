#include "RenderView.h"
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkImageData.h>
#include <vtkImageActor.h>
#include <vtkSphereSource.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>
#include <QPainter>
#include <vtkInteractorStyleImage.h>
#include <vtkBorderWidget.h>
#include <vtkInteractorStyleRubberBand2D.h>
#include <vtkImageReslice.h>
#include <vtkImageMapToColors.h>
#include <vtkColorTransferFunction.h>
#include "Global.h"
#include <QDebug>
#include <QElapsedTimer>
#include <vtkBorderRepresentation.h>
#include <vtkProperty2D.h>
#include <vtkPropPicker.h>
#include <vtkAssemblyPath.h>
#include <vtkLookupTable.h>
#include <vtkCamera.h>
#include <vtkImageProperty.h>
#include <vtkPointData.h>
#include "vtkRGBAColorTransferFunction.h"
#include <QMouseEvent>
#include "vtkExtractVOI.h"

RenderView::RenderView(QWidget *parent) :
    QVTKWidget(parent),
    m_nXSize(512),
    m_nPlane(VP_XZ),
    m_fFocusData(NULL),
    m_bWindowLeveling(false),
    m_bOutputComplex(false),
    m_nBScanRepeats(1)
{
    m_renderer = vtkSmartPointer<vtkRenderer>::New();
    GetRenderWindow()->AddRenderer(m_renderer);

    m_imageActor2D = vtkSmartPointer<vtkImageActor>::New();
    m_imageData2D = vtkSmartPointer<vtkImageData>::New();
    m_colormap = vtkSmartPointer<vtkImageMapToColors>::New();
    // A 256-entry gray lookup table maps each float pixel with one index calculation, much faster
    // than a vtkColorTransferFunction. Values outside the window range clamp to black or white.
    // The surface/focus overlay below keeps its own RGBA colormap.
    vtkSmartPointer<vtkLookupTable> colormap = vtkSmartPointer<vtkLookupTable>::New();
    colormap->SetNumberOfTableValues(256);
    colormap->SetHueRange(0, 0);
    colormap->SetSaturationRange(0, 0);
    colormap->SetValueRange(0, 1);
    colormap->SetRampToLinear(); // The default S-curve ramp would change the image contrast.
    colormap->SetTableRange(0, 1);
    colormap->Build();
    m_colormap->SetLookupTable( colormap );
    m_colormap->SetInput(m_imageData2D );
    // One gray byte per pixel instead of RGBA: a quarter of the data to write and upload.
    m_colormap->SetOutputFormatToLuminance();
    m_imageActor2D->SetInput(m_colormap->GetOutput());
    m_imageActor2D->VisibilityOff();
    m_imageActor2D->InterpolateOff();
    m_lut = colormap;

    m_imageActor2DOverlay = vtkSmartPointer<vtkImageActor>::New();
    m_imageData2DOverlay = vtkSmartPointer<vtkImageData>::New();
    m_colormapOverlay = vtkSmartPointer<vtkImageMapToColors>::New();
    vtkSmartPointer<vtkRGBAColorTransferFunction> colormap2 = vtkSmartPointer<vtkRGBAColorTransferFunction>::New();
    colormap2->AddRGBAPoint(0, 0, 0, 0, 0);
    colormap2->AddRGBAPoint(1, 0, 1, 0, 1);
    colormap2->AddRGBAPoint(2, 1, 1, 0, 1);
    colormap2->AddRGBAPoint(3, 1, 0, 0, 1);
    colormap2->Build();
    m_colormapOverlay->SetLookupTable( colormap2 );
    m_colormapOverlay->SetInput(m_imageData2DOverlay );
    m_colormapOverlay->SetOutputFormatToRGBA();
    m_colormapOverlay->PassAlphaToOutputOn();
    m_imageActor2DOverlay->SetInput(m_colormapOverlay->GetOutput());
    m_imageActor2DOverlay->VisibilityOff();
    m_imageActor2DOverlay->InterpolateOff();
    m_imageActor2DOverlay->VisibilityOff();
    m_renderer->AddActor(m_imageActor2DOverlay);
    m_renderer->AddActor(m_imageActor2D);
    m_imageActor2DOverlay->SetPosition(0, 0, 1);

    setAutoFillBackground(false);

//    GetInteractor()->SetInteractorStyle(vtkSmartPointer<vtkInteractorStyleImage>::New());
    /*
    vtkSmartPointer<vtkBorderWidget> borderWidget = vtkSmartPointer<vtkBorderWidget>::New();
    borderWidget->SetInteractor(GetInteractor());
    static_cast<vtkBorderRepresentation*>(borderWidget->GetRepresentation())->
         GetBorderProperty()->SetColor(1,0,0);
    borderWidget->SelectableOff();

    vtkSmartPointer<vtkBorderCallback> borderCallback =
       vtkSmartPointer<vtkBorderCallback>::New();
    borderCallback->SetRenderer(m_renderer);
    borderCallback->SetImageActor(m_imageActor2D);

    borderWidget->AddObserver(vtkCommand::InteractionEvent,borderCallback);

    borderWidget->On();
    */
}

RenderView::~RenderView()
{
    if (m_fFocusData)
        free(m_fFocusData);
}

void RenderView::SetDataInfo(const QVariantMap& info)
{
    m_dataInfo = info;
    m_nXSize = info["SizeX"].toInt();
    m_nZSize = info["SizeZ"].toInt()/2;
    m_nYSize = info["SizeY"].toInt();
    if (info["AScanAveraging"].toInt() > 1)
    {
        m_nYSize = m_nXSize;
        m_nXSize = info["AScanAveraging"].toInt();
    }
    m_bDualSource = info["DualSource"].toBool();
    m_bOutputComplex = info["SaveComplexData"].toBool();
    m_bOutputCombinedOnly = info["OutputCombinedOnly"].toBool();
    if (info["BScanAveraging"].toInt() >= 1)
        m_nBScanRepeats = info["BScanAveraging"].toInt();
    else
        m_nBScanRepeats = 1;

    if (m_nBScanRepeats > 1)
    {
        m_nYSize = m_nBScanRepeats;
    }

    double pixelSize[3];
    switch (Global::ptr()->GetScanMode())
    {
    case Global::Mode1D:
        m_imageData2D->SetDimensions(m_nZSize, 1, 1);
        break;
    case Global::Mode2D:
    case Global::Mode3D:
    case Global::PhaseCorrection:
        m_imageData2D->SetDimensions(m_nXSize, m_nZSize, 1);
        m_nPlane = VP_XZ;
        break;
    }

    pixelSize[0] = info["PixelSizeX"].toDouble();
    pixelSize[1] = Global::mSettingsGeneral["DrawPixelAspectRatio"].toBool()? info["PixelSizeZ"].toDouble() : pixelSize[0];
    pixelSize[2] = pixelSize[0];
    m_imageData2D->SetSpacing(pixelSize);
    m_imageData2D->SetScalarTypeToFloat();
    m_imageData2D->SetNumberOfScalarComponents(1);
    m_imageData2D->AllocateScalars();
    m_imageActor2D->VisibilityOff();
    m_imageData2DOverlay->SetDimensions(m_imageData2D->GetDimensions());
    m_imageData2DOverlay->SetSpacing(pixelSize);
    m_imageData2DOverlay->SetScalarTypeToUnsignedChar();
    m_imageData2DOverlay->SetNumberOfScalarComponents(1);
    m_imageData2DOverlay->AllocateScalars();
    m_fFocusData = (float*)realloc(m_fFocusData, m_nXSize*sizeof(float));
    m_imageActor2DOverlay->VisibilityOff();
}

void RenderView::SetViewPlane(int nPlane)
{
    m_nPlane = nPlane;
    if (Global::ptr()->GetScanMode() == Global::Mode3D)
    {
        int x = m_nXSize, y = m_nZSize;
        double pixelSize[3];
        bool keepAR = Global::mSettingsGeneral["DrawPixelAspectRatio"].toBool();
        pixelSize[0] = pixelSize[1] = pixelSize[2] = m_dataInfo["PixelSizeX"].toDouble();;
        switch (nPlane)
        {
        case VP_YZ:
            x = m_nYSize;
            y = m_nZSize;
            if (keepAR)
            {
                pixelSize[0] = m_dataInfo["PixelSizeY"].toDouble();
                pixelSize[1] = m_dataInfo["PixelSizeZ"].toDouble();
            }
            break;
        case VP_XY:
            x = m_nXSize;
            y = m_nYSize;
            if (keepAR)
            {
                pixelSize[1] = m_dataInfo["PixelSizeY"].toDouble();
            }
            break;
        default:
            if (keepAR)
                pixelSize[1] = m_dataInfo["PixelSizeZ"].toDouble();
            break;
        }
        m_imageData2D->SetSpacing(pixelSize);
        m_imageData2D->SetDimensions(x, y, 1);
        m_imageData2D->AllocateScalars();
    }
}

#include "WindowMapView.h"

void RenderView::OnDataReady(const float* buffer, int nsize, int nframe_number, bool bFromSlice)
{
//    if (!qobject_cast<WindowMapView*>(parentWidget()) && bFromSlice)
//        return;

    if (Global::ptr()->GetScanMode() == Global::Mode1D)
        return;

    int dim[3];
    m_imageData2D->GetDimensions(dim);
    if (true) // Global::ptr()->GetScanMode() == Global::Mode2D)
    {
        void* ptr = m_imageData2D->GetScalarPointer();
        if (ptr)
        {
            int datasize = sizeof(float)*nsize;
            if (!bFromSlice)
            {
                int nOffset = (m_bOutputCombinedOnly?0:2);
                if (m_bOutputComplex)
                    datasize = sizeof(float)*nsize/(m_bDualSource?5+nOffset:3);
                else
                    datasize = sizeof(float)*nsize/(m_bDualSource?1+nOffset:1);
            }
            memcpy(ptr, buffer, datasize);
            m_imageData2D->Modified();
        }
    }
    if (!m_imageActor2D->GetVisibility())
    {
        vtkSmartPointer<vtkExtractVOI> extractor = vtkSmartPointer<vtkExtractVOI>::New();
        extractor->SetInput(m_imageData2D);
        int voi[6] = {0};
        int* dim = m_imageData2D->GetDimensions();
        voi[0] = 1;
        voi[1] = dim[0]-2;
        voi[2] = 1;
        voi[3] = dim[1]-2;
        voi[4] = 0;
        voi[5] = dim[2]-1;
        extractor->SetVOI(voi);
        extractor->Update();
        extractor->GetOutput()->GetPointData()->GetScalars()->GetRange(m_dWindowRange);
        SetImageWindowRange(m_dWindowRange[0], m_dWindowRange[1]);
        m_imageActor2D->VisibilityOn();
        m_renderer->ResetCamera();
    }
    m_nFrameNumber = nframe_number;
    this->update();
}

void RenderView::OnSurfaceFocusDataAvailable(float *data, int nsize, int nStart, int nEnd)
{
    int dim[3];
    m_imageData2DOverlay->GetDimensions(dim);
    char* ptr = (char*)m_imageData2DOverlay->GetScalarPointer();
    memset(ptr, 0, dim[0]*dim[1]);
    if (nStart < 0)   // focus data
    {
        memcpy(m_fFocusData, data, nsize*sizeof(float));
    }

    int val = 0;
    for (int i = 0; i < nsize; i++)
    {
        // draw focus pixel
        int n = (int)m_fFocusData[i];
        if (n >= 0 && n < dim[1])
            ptr[(dim[1]-1-n)*dim[0]+i] = 1;

        if (nStart >= 0)    // is surface data
        {
            if (i >= nStart && i <= nEnd)
                val = 2;
            else
                val = 3;
            int n = (int)data[i];
            if (n >= 0 && n < dim[1])
                ptr[(dim[1]-1-n)*dim[0]+i] = val;
        }
    }
    if (Global::mSettingsGeneral["SaveCroppedVolumeFixed"].toBool() && !property("IsRecording").toBool())
    {
        int nOffset =  Global::mSettingsGeneral["FixedOffset"].toInt();
        int nDepth = Global::mSettingsGeneral["FixedDepth"].toInt();
        for (int j = 0; j < dim[1]; j++)
        {
            if (j == nOffset-1 || j == nOffset+nDepth-1)
            {
                for (int i = 0; i < dim[0]; i++)
                   ptr[(dim[1]-1-j)*dim[0]+i] = 1;
            }
        }
    }

    m_imageData2DOverlay->Modified();
    m_imageActor2DOverlay->VisibilityOn();
    update();
}

// void RenderView::OnSurfaceFindingDataAvailable(const float *data, int nsize, int offset, int depth)
// {
//     if (data == NULL)
//         return;

//     int dim[3];
//     m_imageData2DOverlay->GetDimensions(dim);
//     char* ptr = (char*)m_imageData2DOverlay->GetScalarPointer();
//     memset(ptr, 0, dim[0]*dim[1]);
//      for (int i = 0; i < nsize; i++)

void RenderView::OnSurfaceFindingDataAvailable(const QVector<float>& data, int nsize, int offset, int depth)
{
    if (data.isEmpty())
        return;

    int dim[3];
    m_imageData2DOverlay->GetDimensions(dim);
    char* ptr = (char*)m_imageData2DOverlay->GetScalarPointer();
    memset(ptr, 0, dim[0]*dim[1]);

    // A queued result can arrive after the overlay was resized for a narrower scan; never write
    // past the overlay row width.
    const int count = qMin(qMin(nsize, data.size()), dim[0]);
    for (int i = 0; i < count; i++)
    {
//        qDebug() << data[i] << dim[1];
        int n = (int)data[i];
        if (n >= 0 && n < dim[1])
        {
            ptr[n*dim[0]+i] = 2;

            n -= offset;
            if (n >= 0 && n < dim[1])
                ptr[n*dim[0]+i] = 2;
            n -= depth;
            if (n >= 0 && n < dim[1])
                ptr[n*dim[0]+i] = 2;
        }

        //    qDebug() << data[i];
    }

    if (Global::mSettingsGeneral["SaveCroppedVolumeFixed"].toBool() && !property("IsRecording").toBool())
    {
        int nOffset =  Global::mSettingsGeneral["FixedOffset"].toInt();
        int nDepth = Global::mSettingsGeneral["FixedDepth"].toInt();
        for (int j = 0; j < dim[1]; j++)
        {
            if (j == nOffset-1 || j == nOffset+nDepth-1)
            {
                for (int i = 0; i < dim[0]; i++)
                   ptr[(dim[1]-1-j)*dim[0]+i] = 1;
            }
        }
    }

    m_imageData2DOverlay->Modified();
    m_imageActor2DOverlay->VisibilityOn();
    update();
}

void RenderView::OnSliceDataReady(const char *buffer)
{
    int* dim = m_imageData2D->GetDimensions();
    OnDataReady((const float*)buffer, dim[0]*dim[1]*dim[2], 0, true);
}

void RenderView::Reset()
{
    m_renderer->GetActiveCamera()->SetViewUp(0,1,0);
    m_renderer->ResetCamera();
    vtkImageProperty* p = m_imageActor2D->GetProperty();
    p->SetColorLevel(127.5);
    p->SetColorWindow(255);
    update();
}

void RenderView::paintEvent(QPaintEvent *e)
{
    // Stall diagnostics: the colormap, texture upload and render all happen here.
    QElapsedTimer timer;
    timer.start();
    QVTKWidget::paintEvent(e);
    const qint64 paintMs = timer.elapsed();
    if (paintMs > 20)
        qDebug() << "render paint took" << paintMs << "ms, frame" << m_nFrameNumber;
//    qDebug() << "painted frame: " << m_nFrameNumber;
}

void RenderView::SetImageWindowRange(double dMin, double dMax, bool bSendSignal)
{
    // Only the range changes; the gray table itself stays built. vtkLookupTable rejects an empty
    // or reversed range, so keep max just above min (the old transfer function inverted instead).
    m_lut->SetTableRange(dMin, dMax > dMin ? dMax : dMin + 1e-6);
    update();
    m_dWindowRange[0] = dMin;
    m_dWindowRange[1] = dMax;
    if (bSendSignal)
        emit WindowRangeChanged(dMin, dMax);
}

void RenderView::SetImageWindowRangeMin(double val)
{
    SetImageWindowRange(val, m_dWindowRange[1], false);
}

void RenderView::SetImageWindowRangeMax(double val)
{
    SetImageWindowRange(m_dWindowRange[0], val, false);
}

void RenderView::mouseMoveEvent(QMouseEvent *e)
{
    if (m_bWindowLeveling)
    {
        double scaleX = 0.002;
        double scaleY = 0.002;
        double w = ( e->pos().x() - m_posMouse.x() ) * scaleX;
        double l = ( e->pos().y() - m_posMouse.y() ) * scaleY;
        double range[2];
        m_imageData2D->GetPointData()->GetScalars()->GetRange(range);
        w *= (range[1]-range[0]);
        l *= (range[1]-range[0]);
        w += (m_dWindowRangeOriginal[1] - m_dWindowRangeOriginal[0]);
        if (w < 0)
            w = 0;
        l += (m_dWindowRangeOriginal[1] + m_dWindowRangeOriginal[0]) / 2.0;
        SetImageWindowRange(l-w/2, l+w/2);
    }
    else
        QVTKWidget::mouseMoveEvent(e);
}

void RenderView::mousePressEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton && e->modifiers() == Qt::NoModifier)
    {
        m_bWindowLeveling = true;
        m_posMouse = e->pos();
        m_dWindowRangeOriginal[0] = m_dWindowRange[0];
        m_dWindowRangeOriginal[1] = m_dWindowRange[1];
    }
    else
        QVTKWidget::mousePressEvent(e);
}

void RenderView::mouseReleaseEvent(QMouseEvent *e)
{
    if (m_bWindowLeveling)
    {
        m_bWindowLeveling = false;
        e->ignore();
    }
    else
        QVTKWidget::mouseReleaseEvent(e);
}

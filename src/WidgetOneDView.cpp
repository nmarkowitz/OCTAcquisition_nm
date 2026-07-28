#include "WidgetOneDView.h"
#include "ui_WidgetOneDView.h"
#include <QDateTime>
#include <QFileDialog>
#include <QSettings>
#include <QStandardPaths>
#include <QFileInfo>
#include <QMessageBox>

WidgetOneDView::WidgetOneDView(QWidget *parent) :
    QFrame(parent),
    ui(new Ui::WidgetOneDView),
    m_bToResetScale(true)
{
    ui->setupUi(this);
    ui->widgetPlot->setPlottingHints(QCP::phFastPolylines);
    ui->widgetPlot->legend->setVisible(true);
    ui->widgetPlot->addGraph();
    ui->widgetPlot->graph(0)->setPen(QPen(Qt::blue));
    ui->widgetPlot->graph(0)->setName("Spectral");
    ui->widgetPlot->addGraph(ui->widgetPlot->xAxis2, ui->widgetPlot->yAxis2);
    ui->widgetPlot->graph(1)->setPen(QPen(Qt::red));
    ui->widgetPlot->graph(1)->setName("Processed");

    ui->widgetPlot->addGraph();
    ui->widgetPlot->graph(2)->setPen(QPen(Qt::darkGreen));
    ui->widgetPlot->graph(2)->setName("Spectral 2");
    ui->widgetPlot->graph(2)->setVisible(false);
    ui->widgetPlot->addGraph(ui->widgetPlot->xAxis2, ui->widgetPlot->yAxis2);
    ui->widgetPlot->graph(3)->setVisible(false);
    ui->widgetPlot->graph(3)->setPen(QPen(Qt::magenta));
    ui->widgetPlot->graph(3)->setName("Processed 2");

    ui->widgetPlot->setInteraction(QCP::iRangeDrag, true);
    ui->widgetPlot->setInteraction(QCP::iRangeZoom, true);
    ui->widgetPlot->axisRect()->setRangeDrag(Qt::Horizontal | Qt::Vertical);
    ui->widgetPlot->axisRect()->setRangeDragAxes(ui->widgetPlot->xAxis2, ui->widgetPlot->yAxis2);
    ui->widgetPlot->axisRect()->setRangeZoomAxes(ui->widgetPlot->xAxis2, ui->widgetPlot->yAxis2);

    ui->widgetPlot->xAxis2->setVisible(true);
    ui->widgetPlot->yAxis2->setVisible(true);
    ui->widgetPlot->xAxis->setLabel("Spectral Data Point");
    ui->widgetPlot->xAxis2->setLabel("Processed Data Point");
    ui->widgetPlot->yAxis->setLabel("Spectral Signal Intensity");
    ui->widgetPlot->yAxis2->setLabel("Processed Signal Intensity");
    QSettings s;
    m_sDirScreenshot = s.value("ScreenShot/Dir", QStandardPaths::locate(QStandardPaths::DesktopLocation,"",QStandardPaths::LocateDirectory)).toString();
}

WidgetOneDView::~WidgetOneDView()
{
    QSettings s;
    s.setValue("ScreenShot/Dir", m_sDirScreenshot);
    delete ui;
}

void WidgetOneDView::Reset()
{
    m_bToResetScale = true;
}

void WidgetOneDView::SetData(const qint16 *raw, const float *processed, int nsize_in, int frame_number)
{
    static qlonglong lastTimeStamp = 0;
    qlonglong current_ts = QDateTime::currentMSecsSinceEpoch();
    if (current_ts - lastTimeStamp < 50)
        return;
    else
        lastTimeStamp = current_ts;

    int nsize = nsize_in;
    if (m_bDualSource)
        nsize /= 3;
    QVector<double> x0(nsize*2), y0(nsize*2), x1(nsize), y1(nsize);
    for (int i = 0; i < nsize*2; i++)
    {
        x0[i] = i;
        y0[i] = raw[i];
    }
    int noffset = m_bDualSource?nsize:0;
    double dmin = processed[noffset];
    double dmax = dmin;
    int n = -1;
    for (int i = 0; i < nsize; i++)
    {
        y1[i] = (processed[nsize-i-1+noffset]);
        x1[i] = i;
        if (dmin > y1[i])
            dmin = y1[i];
        if (dmax < y1[i])
        {
            n = i;
            dmax = y1[i];
        }
    }
    QVector<double> y2(nsize*2), y3(nsize);
    bool max_in_graph2 = false;
    if (m_bDualSource)
    {
        for (int i = 0; i < nsize*2; i++)
        {
            //y2[i] = raw[nsize*2-i-1+nsize*2];
            y2[i] = raw[i+nsize*2];
        }
        for (int i = 0; i < nsize; i++)
        {
            y3[i] = (processed[nsize*3-i-1]);
            if (dmin > y3[i])
                dmin = y3[i];
            if (dmax < y3[i])
            {
                dmax = y3[i];
                max_in_graph2 = true;
            }
        }
    }
//    qDebug() << dmin << dmax << n;
    ui->widgetPlot->graph(0)->setData(x0, y0);
    ui->widgetPlot->graph(1)->setData(x1, y1);
    if (m_bDualSource)
    {
        ui->widgetPlot->graph(2)->setData(x0, y2);
        ui->widgetPlot->graph(3)->setData(x1, y3);
    }
    if (m_bToResetScale)
    {
        if (max_in_graph2)
            ui->widgetPlot->graph(2)->rescaleAxes();
        else
            ui->widgetPlot->graph(0)->rescaleAxes();
        ui->widgetPlot->graph(1)->rescaleAxes();
        ui->widgetPlot->xAxis->setRange(0, nsize*2);
        ui->widgetPlot->xAxis2->setRange(0, nsize);     // change nsize to zoom x axis

        if (ui->lineEditSpectralRange->text().trimmed().isEmpty())
            ui->widgetPlot->yAxis->setRange(0, 4096);
        else
            OnEditSpectralReturnPressed();
        if (ui->lineEditProcessedRange->text().trimmed().isEmpty())
            ui->widgetPlot->yAxis2->setRange(dmin-(dmax-dmin), dmax*2-dmin);
        else
            OnEditProcessedReturnPressed();
        QCPRange r = ui->widgetPlot->yAxis->range();
        ui->lineEditSpectralRange->setText(QString("%1, %2").arg(r.lower).arg(r.upper));
        r = ui->widgetPlot->yAxis2->range();
        ui->lineEditProcessedRange->setText(QString("%1, %2").arg(r.lower).arg(r.upper));

        m_bToResetScale = false;
    }

    ui->widgetPlot->replot();
//    qDebug() << frame_number;
}

void WidgetOneDView::OnCheckBoxProfile(bool show)
{
    ui->widgetPlot->graph(1)->setVisible(show);
    ui->widgetPlot->graph(3)->setVisible(show && m_bDualSource);
    ui->widgetPlot->replot();
}

void WidgetOneDView::OnCheckBoxSpectrum(bool show)
{
    ui->widgetPlot->graph(0)->setVisible(show);
    ui->widgetPlot->graph(2)->setVisible(show && m_bDualSource);
    ui->widgetPlot->replot();
}

void WidgetOneDView::OnButtonSaveScreenshot()
{
    QString fn = QFileDialog::getSaveFileName(this, "Save Screenshot", m_sDirScreenshot, "Image Files (*.jpg *.png *.tiff *.bmp)");
    if (!fn.isEmpty())
    {
        if (QFileInfo(fn).suffix().isEmpty())
            fn = fn + ".png";
        ui->widgetPlot->toPixmap().save(fn);
        m_sDirScreenshot = QFileInfo(fn).absolutePath();
    }
}

void WidgetOneDView::SetDataInfo(const QVariantMap &info)
{
    m_bDualSource = info["DualSource"].toBool();
    m_bToResetScale = true;
    ui->widgetPlot->graph(2)->setVisible(m_bDualSource);
    ui->widgetPlot->graph(3)->setVisible(m_bDualSource);
}

void WidgetOneDView::OnEditProcessedReturnPressed()
{
    QStringList list = ui->lineEditProcessedRange->text().split(",");
    if (list.size() > 1)
    {
        ui->widgetPlot->yAxis2->setRange(list[0].toDouble(), list[1].toDouble());
    }
}

void WidgetOneDView::OnEditSpectralReturnPressed()
{
    QStringList list = ui->lineEditSpectralRange->text().split(",");
    if (list.size() > 1)
    {
        ui->widgetPlot->yAxis->setRange(list[0].toDouble(), list[1].toDouble());
    }
}

#include "WidgetPhaseView.h"
#include "ui_WidgetPhaseView.h"
#include <QDateTime>
#include <QDebug>
#define PI  3.1415926535

WidgetPhaseView::WidgetPhaseView(QWidget *parent) :
    QFrame(parent),
    ui(new Ui::WidgetPhaseView)
{
    ui->setupUi(this);
    ui->widgetPlotX->setPlottingHints(QCP::phFastPolylines);
    ui->widgetPlotX->legend->setVisible(false);
    ui->widgetPlotX->addGraph();
    ui->widgetPlotX->graph(0)->setPen(QPen(Qt::red));
    ui->widgetPlotX->graph(0)->setName("Phase");
    ui->widgetPlotX->xAxis->setLabel("Data Point");
    ui->widgetPlotX->yAxis->setLabel("Phase");

    ui->widgetPlotY->addGraph();
    ui->widgetPlotY->graph(0)->setPen(QPen(Qt::red));
    ui->widgetPlotY->graph(0)->setName("Phase");;
    ui->widgetPlotY->xAxis->setLabel("Data Point");
    ui->widgetPlotY->yAxis->setLabel("Phase");

//    ui->widgetPlotX->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssDisc, 2));
//    ui->widgetPlotY->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssDisc, 2))
}

WidgetPhaseView::~WidgetPhaseView()
{
    delete ui;
}

void WidgetPhaseView::SetPhaseData(float *processed, int nsize_in, int frame_number)
{
    static qlonglong lastTimeStamp = 0;
    qlonglong current_ts = QDateTime::currentMSecsSinceEpoch();
    if (current_ts - lastTimeStamp < 50)
        return;
    else
        lastTimeStamp = current_ts;

    int nsize = nsize_in/2-1;

    QVector<double> x0(nsize), y0(nsize), y1(nsize);
    for (int i = 0; i < nsize; i++)
    {
        x0[i] = i;
        y0[i] = processed[i];
        y1[i] = processed[i+nsize_in/2];
    }

    ui->widgetPlotX->graph(0)->setData(x0, y0);
    ui->widgetPlotX->xAxis->setRange(0, nsize);
    ui->widgetPlotX->yAxis->setRange(-PI*2, PI*2);
    ui->widgetPlotY->graph(0)->setData(x0, y1);
    ui->widgetPlotY->xAxis->setRange(0, nsize);
    ui->widgetPlotY->yAxis->setRange(-PI*2, PI*2);

    ui->widgetPlotX->replot();
    ui->widgetPlotY->replot();
}

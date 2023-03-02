#include "WindowMapView.h"
#include "ui_WindowMapView.h"

WindowMapView::WindowMapView(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::WindowMapView)
{
    ui->setupUi(this);
    setWindowFlags(Qt::Dialog);
}

WindowMapView::~WindowMapView()
{
    delete ui;
}

void WindowMapView::LoadMaps(const QString &fn_aip, const QString &fn_mip)
{
    ui->widgetAip->LoadFile(fn_aip);
    ui->widgetMip->LoadFile(fn_mip);
}

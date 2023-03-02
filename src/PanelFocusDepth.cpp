#include "PanelFocusDepth.h"
#include "ui_PanelFocusDepth.h"
#include <QDebug>
#include "Global.h"

PanelFocusDepth::PanelFocusDepth(QWidget *parent) :
    QFrame(parent),
    ui(new Ui::PanelFocusDepth)
{
    ui->setupUi(this);
    Global::SetPropertyName(ui->lineEditIntendedDepth, "IntendedDepth");
    Global::SetPropertyName(ui->lineEditErrorDepth, "ErrorDepth");
    Global::SetPropertyName(ui->lineEditZPixelSize, "ZPixelSize");
    Global::SetPropertyName(ui->lineEditSurfaceDiff, "ThresholdSurfaceDiff");
    Global::SetPropertyName(ui->lineEditDepthStep, "ThresholdDepthStep");
    connect(ui->lineEditIntendedDepth, SIGNAL(textChanged(QString)), SLOT(OnControlValueChanged()));
    connect(ui->lineEditErrorDepth, SIGNAL(textChanged(QString)), SLOT(OnControlValueChanged()));
    connect(ui->lineEditZPixelSize, SIGNAL(textChanged(QString)), SLOT(OnControlValueChanged()));
    connect(ui->lineEditSurfaceDiff, SIGNAL(textChanged(QString)), SLOT(OnControlValueChanged()));
    connect(ui->lineEditDepthStep, SIGNAL(textChanged(QString)), SLOT(OnControlValueChanged()));
}

PanelFocusDepth::~PanelFocusDepth()
{
    delete ui;
}

void PanelFocusDepth::OnDepthInfoAvailable(double z_movement, double depth)
{
    ui->lineEditActualDepth->setText(QString::number(depth));
    ui->lineEditZMovement->setText(QString::number(z_movement));
//    qDebug() << z_movement;
}


void PanelFocusDepth::SetSettings(const QVariantMap &map)
{
    QList<QWidget*> list = findChildren<QWidget*>();
    foreach (QWidget* w, list)
        w->blockSignals(true);
    ui->lineEditIntendedDepth->setText(map["IntendedDepth"].toString());
    ui->lineEditErrorDepth->setText(map["ErrorDepth"].toString());
    ui->lineEditZPixelSize->setText(map["ZPixelSize"].toString());
    ui->lineEditSurfaceDiff->setText(map["ThresholdSurfaceDiff"].toString());
    ui->lineEditDepthStep->setText(map["ThresholdDepthStep"].toString());

    foreach (QWidget* w, list)
        w->blockSignals(false);
}

QVariantMap PanelFocusDepth::GetSettings()
{
    QVariantMap map;
    map[Global::GetPropertyName(ui->lineEditIntendedDepth)]
            = ui->lineEditIntendedDepth->text().toDouble();
    map[Global::GetPropertyName(ui->lineEditErrorDepth)]
            = ui->lineEditErrorDepth->text().toDouble();
    map[Global::GetPropertyName(ui->lineEditZPixelSize)]
            = ui->lineEditZPixelSize->text().toDouble();
    map[Global::GetPropertyName(ui->lineEditSurfaceDiff)]
            = ui->lineEditSurfaceDiff->text().toDouble();
    map[Global::GetPropertyName(ui->lineEditDepthStep)]
            = ui->lineEditDepthStep->text().toDouble();
    return map;
}

void PanelFocusDepth::OnControlValueChanged()
{
    if (sender())
        emit SettingChanged(Global::GetPropertyName(sender()));
}

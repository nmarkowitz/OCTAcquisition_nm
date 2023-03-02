#include "PanelScanPattern.h"
#include "ui_PanelScanPattern.h"
#include "Global.h"
#include <QTimer>

PanelScanPattern::PanelScanPattern(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::PanelScanPattern)
{
    ui->setupUi(this);
    connect(Global::ptr(), SIGNAL(ScanModeChanged(int)), this, SLOT(UpdateUI()));
    connect(ui->checkBoxScanY, SIGNAL(toggled(bool)), this, SLOT(UpdateUI()));
    ui->checkBoxAngiogram->hide();

    Global::SetPropertyName(ui->spinBoxSizeX, "SizeX");
    Global::SetPropertyName(ui->spinBoxSizeY, "SizeY");
    Global::SetPropertyName(ui->spinBoxSizeZ, "SizeZ");
    Global::SetPropertyName(ui->doubleSpinBoxFovX, "FovX");
    Global::SetPropertyName(ui->doubleSpinBoxFovY, "FovY");
    Global::SetPropertyName(ui->doubleSpinBoxFovZ, "FovZ");
    Global::SetPropertyName(ui->doubleSpinBoxPixelSizeX, "PixelSizeX");
    Global::SetPropertyName(ui->doubleSpinBoxPixelSizeY, "PixelSizeY");
    Global::SetPropertyName(ui->doubleSpinBoxPixelSizeZ, "PixelSizeZ");
    Global::SetPropertyName(ui->checkBoxFixedPixelSize, "FixedPixelSize");
    Global::SetPropertyName(ui->checkBoxAutoStop3D, "AutoStop3D");
    Global::SetPropertyName(ui->checkBoxScanY, "ScanY");
    Global::SetPropertyName(ui->doubleSpinBoxOffsetX, "OffsetX");
    Global::SetPropertyName(ui->doubleSpinBoxOffsetY, "OffsetY");
    Global::SetPropertyName(ui->checkBoxAngiogram, "Angiogram");
    Global::SetPropertyName(ui->spinBoxExtraLinesA, "ALineExtra");
    Global::SetPropertyName(ui->spinBoxExtraLinesB, "BLineExtra");
    connect(ui->spinBoxSizeX, SIGNAL(valueChanged(int)), SLOT(OnControlValueChanged()));
    connect(ui->spinBoxSizeY, SIGNAL(valueChanged(int)), SLOT(OnControlValueChanged()));
    connect(ui->spinBoxSizeZ, SIGNAL(valueChanged(int)), SLOT(OnControlValueChanged()));
    connect(ui->doubleSpinBoxFovX, SIGNAL(valueChanged(double)), SLOT(OnControlValueChanged()));
    connect(ui->doubleSpinBoxFovY, SIGNAL(valueChanged(double)), SLOT(OnControlValueChanged()));
    connect(ui->doubleSpinBoxFovZ, SIGNAL(valueChanged(double)), SLOT(OnControlValueChanged()));
    connect(ui->doubleSpinBoxPixelSizeX, SIGNAL(valueChanged(double)), SLOT(OnControlValueChanged()));
    connect(ui->doubleSpinBoxPixelSizeY, SIGNAL(valueChanged(double)), SLOT(OnControlValueChanged()));
    connect(ui->doubleSpinBoxPixelSizeZ, SIGNAL(valueChanged(double)), SLOT(OnControlValueChanged()));
    connect(ui->checkBoxFixedPixelSize, SIGNAL(toggled(bool)), SLOT(OnControlValueChanged()));
    connect(ui->checkBoxAutoStop3D, SIGNAL(toggled(bool)), SLOT(OnControlValueChanged()));
    connect(ui->checkBoxScanY, SIGNAL(toggled(bool)), SLOT(OnControlValueChanged()));
    connect(ui->doubleSpinBoxOffsetX, SIGNAL(valueChanged(double)), SLOT(OnControlValueChanged()));
    connect(ui->doubleSpinBoxOffsetY, SIGNAL(valueChanged(double)), SLOT(OnControlValueChanged()));
    connect(ui->checkBoxAngiogram, SIGNAL(toggled(bool)), SLOT(OnControlValueChanged()));
    connect(ui->spinBoxExtraLinesA, SIGNAL(valueChanged(int)), SLOT(OnControlValueChanged()));
    connect(ui->spinBoxExtraLinesB, SIGNAL(valueChanged(int)), SLOT(OnControlValueChanged()));
}

PanelScanPattern::~PanelScanPattern()
{
    delete ui;
}

void PanelScanPattern::OnControlValueChanged()
{
    if (sender())
        emit SettingChanged(Global::GetPropertyName(sender()));
}


void PanelScanPattern::SetSettings(const QVariantMap &map)
{
    QList<QWidget*> list = findChildren<QWidget*>();
    foreach (QWidget* w, list)
        w->blockSignals(true);
    ui->spinBoxSizeX->setValue(map["SizeX"].toInt());
    ui->spinBoxSizeY->setValue(map["SizeY"].toInt());
    ui->spinBoxSizeZ->setValue(map["SizeZ"].toInt());
    ui->doubleSpinBoxFovX->setValue(map["FovX"].toDouble());
    ui->doubleSpinBoxFovY->setValue(map["FovY"].toDouble());
    ui->doubleSpinBoxFovZ->setValue(map["FovZ"].toDouble());
    ui->doubleSpinBoxPixelSizeX->setValue(map["PixelSizeX"].toDouble());
    ui->doubleSpinBoxPixelSizeY->setValue(map["PixelSizeY"].toDouble());
    ui->doubleSpinBoxPixelSizeZ->setValue(map["PixelSizeZ"].toDouble());
    ui->checkBoxAutoStop3D->setChecked(map["AutoStop3D"].toBool());
    ui->checkBoxScanY->setChecked(map["ScanY"].toBool());
    ui->doubleSpinBoxOffsetX->setValue(map["OffsetX"].toDouble());
    ui->doubleSpinBoxOffsetY->setValue(map["OffsetY"].toDouble());
    ui->checkBoxAngiogram->setChecked(map["Angiogram"].toBool());
    ui->spinBoxExtraLinesA->setValue(map["ALineExtra"].toInt());
    ui->spinBoxExtraLinesB->setValue(map["BLineExtra"].toInt());

    foreach (QWidget* w, list)
        w->blockSignals(false);
    ui->checkBoxFixedPixelSize->setChecked(map["FixedPixelSize"].toBool());
}

QVariantMap PanelScanPattern::GetSettings()
{
    QVariantMap map;
    map["SizeX"] = ui->spinBoxSizeX->value();
    map["SizeY"] = ui->spinBoxSizeY->value();
    map["SizeZ"] = ui->spinBoxSizeZ->value();
    map["FovX"] = ui->doubleSpinBoxFovX->value();
    map["FovY"] = ui->doubleSpinBoxFovY->value();
    map["FovZ"] = ui->doubleSpinBoxFovZ->value();
    map["PixelSizeX"] = ui->doubleSpinBoxPixelSizeX->value();
    map["PixelSizeY"] = ui->doubleSpinBoxPixelSizeY->value();
    map["PixelSizeZ"] = ui->doubleSpinBoxPixelSizeZ->value();
    map["FixedPixelSize"] = ui->checkBoxFixedPixelSize->isChecked();
    map["AutoStop3D"] = ui->checkBoxAutoStop3D->isChecked();
    map["ScanY"] = ui->checkBoxScanY->isChecked();
    map["OffsetX"] = ui->doubleSpinBoxOffsetX->value();
    map["OffsetY"] = ui->doubleSpinBoxOffsetY->value();
    map["ALineExtra"] = ui->spinBoxExtraLinesA->value();
    map["BLineExtra"] = ui->spinBoxExtraLinesB->value();

    return map;
}

void PanelScanPattern::UpdateUI()
{
    int nScanMode = Global::ptr()->GetScanMode();
    bool bShow3D = (nScanMode == Global::Mode3D);
    bool bScanY = ui->checkBoxScanY->isChecked();
    ui->labelY->setVisible(bShow3D || bScanY);
    ui->doubleSpinBoxFovY->setVisible(bShow3D || bScanY);
    ui->doubleSpinBoxPixelSizeY->setVisible(bShow3D || bScanY);
    ui->spinBoxSizeY->setVisible(bShow3D || bScanY);
    ui->checkBoxAutoStop3D->setVisible(bShow3D);
    ui->checkBoxScanY->setVisible(!bShow3D);
    ui->labelX->setVisible(bShow3D || !bScanY);
    ui->doubleSpinBoxFovX->setVisible(bShow3D || !bScanY);
    ui->doubleSpinBoxPixelSizeX->setVisible(bShow3D || !bScanY);
    ui->spinBoxSizeX->setVisible(bShow3D || !bScanY);

    ui->gridLayout->removeWidget(ui->labelX);
    ui->gridLayout->removeWidget(ui->doubleSpinBoxFovX);
    ui->gridLayout->removeWidget(ui->doubleSpinBoxPixelSizeX);
    ui->gridLayout->removeWidget(ui->spinBoxSizeX);
    ui->gridLayout->removeWidget(ui->labelY);
    ui->gridLayout->removeWidget(ui->doubleSpinBoxFovY);
    ui->gridLayout->removeWidget(ui->doubleSpinBoxPixelSizeY);
    ui->gridLayout->removeWidget(ui->spinBoxSizeY);
    bool swap = (!bShow3D && bScanY);
    ui->gridLayout->addWidget(ui->labelY, 0, swap?1:2);
    ui->gridLayout->addWidget(ui->spinBoxSizeY, 1, swap?1:2);
    ui->gridLayout->addWidget(ui->doubleSpinBoxFovY, 2, swap?1:2);
    ui->gridLayout->addWidget(ui->doubleSpinBoxPixelSizeY, 3, swap?1:2);
    ui->gridLayout->addWidget(ui->labelX, 0, swap?2:1);
    ui->gridLayout->addWidget(ui->spinBoxSizeX, 1, swap?2:1);
    ui->gridLayout->addWidget(ui->doubleSpinBoxFovX, 2, swap?2:1);
    ui->gridLayout->addWidget(ui->doubleSpinBoxPixelSizeX, 3, swap?2:1);

//    ui->checkBoxAngiogram->setVisible(bShow3D);
//    if (nScanMode != Global::Mode3D)
//        ui->checkBoxAngiogram->setChecked(false);
//    ui->checkBoxAngiogram->setVisible(nScanMode == Global::Mode3D);
}

void PanelScanPattern::showEvent(QShowEvent *)
{
    QTimer::singleShot(100, this, SLOT(UpdateUI()));
}

void PanelScanPattern::OnSpinBoxSize(int val)
{
    if (ui->checkBoxFixedPixelSize->isChecked())
    {
        ui->doubleSpinBoxFovX->blockSignals(true);
        ui->doubleSpinBoxFovY->blockSignals(true);
        if (sender() == ui->spinBoxSizeX)
            ui->doubleSpinBoxFovX->setValue(val*ui->doubleSpinBoxPixelSizeX->value()/1000);
        else if (sender() == ui->spinBoxSizeY)
            ui->doubleSpinBoxFovY->setValue(val*ui->doubleSpinBoxPixelSizeY->value()/1000);
        ui->doubleSpinBoxFovX->blockSignals(false);
        ui->doubleSpinBoxFovY->blockSignals(false);
    }
    else
    {
        ui->doubleSpinBoxPixelSizeX->blockSignals(true);
        ui->doubleSpinBoxPixelSizeY->blockSignals(true);
        if (sender() == ui->spinBoxSizeX)
            ui->doubleSpinBoxPixelSizeX->setValue(ui->doubleSpinBoxFovX->value()/val*1000);
        else if (sender() == ui->spinBoxSizeY)
            ui->doubleSpinBoxPixelSizeY->setValue(ui->doubleSpinBoxFovY->value()/val*1000);
        ui->doubleSpinBoxPixelSizeX->blockSignals(false);
        ui->doubleSpinBoxPixelSizeY->blockSignals(false);
    }

    if (sender() == ui->spinBoxSizeZ)
    {
        ui->doubleSpinBoxFovZ->blockSignals(true);
        ui->doubleSpinBoxFovZ->setValue(val*ui->doubleSpinBoxPixelSizeZ->value()/1000);
        ui->doubleSpinBoxFovZ->blockSignals(false);
    }
}

void PanelScanPattern::OnSpinBoxFOV(double val)
{
    if (!ui->checkBoxFixedPixelSize->isChecked())
    {
        ui->doubleSpinBoxPixelSizeX->blockSignals(true);
        ui->doubleSpinBoxPixelSizeY->blockSignals(true);
        if (sender() == ui->doubleSpinBoxFovX)
            ui->doubleSpinBoxPixelSizeX->setValue(val*1000/ui->spinBoxSizeX->value());
        else if (sender() == ui->doubleSpinBoxFovY)
            ui->doubleSpinBoxPixelSizeY->setValue(val*1000/ui->spinBoxSizeY->value());
        ui->doubleSpinBoxPixelSizeX->blockSignals(false);
        ui->doubleSpinBoxPixelSizeY->blockSignals(false);
    }

    if (sender() == ui->doubleSpinBoxFovZ)
    {
        ui->spinBoxSizeZ->blockSignals(true);
        ui->spinBoxSizeZ->setValue((int)(val*1000/ui->doubleSpinBoxPixelSizeZ->value()+0.5));
        ui->spinBoxSizeZ->blockSignals(false);
    }
}

void PanelScanPattern::OnSpinBoxPixelSize(double val)
{
    if (ui->checkBoxFixedPixelSize->isChecked())
    {
        ui->doubleSpinBoxFovX->blockSignals(true);
        ui->doubleSpinBoxFovY->blockSignals(true);
        if (sender() == ui->doubleSpinBoxPixelSizeX)
            ui->doubleSpinBoxFovX->setValue(ui->spinBoxSizeX->value()*val/1000);
        else if (sender() == ui->doubleSpinBoxPixelSizeY)
            ui->doubleSpinBoxFovY->setValue(ui->spinBoxSizeY->value()*val/1000);
        ui->doubleSpinBoxFovX->blockSignals(false);
        ui->doubleSpinBoxFovY->blockSignals(false);
    }
}

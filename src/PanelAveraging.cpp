#include "PanelAveraging.h"
#include "ui_PanelAveraging.h"
#include "Global.h"
#include <QDebug>

PanelAveraging::PanelAveraging(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::PanelAveraging)
{
    ui->setupUi(this);
    connect(Global::ptr(), SIGNAL(ScanModeChanged(int)), this, SLOT(UpdateUI()), Qt::QueuedConnection);
    ui->labelSpectrum->setVisible(false);
    ui->spinBoxSpectrumAveraging->setVisible(false);
    ui->spinBoxSpectrumAveraging->setVisible(false);

    UpdateUI();
    ui->comboBoxSpeed->clear();
    ui->comboBoxSpeed->addItem("Medium sensitivity (48 kHz)", 48);
    ui->comboBoxSpeed->addItem("High speed (76 kHz)", 76);
    ui->comboBoxSpeed->addItem("Swept speed (100 kHz)", 100);
    ui->comboBoxSpeed->addItem("Video rate (28 kHz)", 28);
    ui->comboBoxSpeed->addItem("High sensitivity (5.5 kHz)", 5.5);
    ui->comboBoxSpeed->addItem("Customize...");
    ui->comboBoxSpeed->setCurrentIndex(0);

    Global::SetPropertyName(ui->spinBoxAScanAveraging, "AScanAveraging");
    Global::SetPropertyName(ui->spinBoxBScanAveraging, "BScanAveraging");
    Global::SetPropertyName(ui->spinBoxSpectrumAveraging, "SpectrumAveraging");
    Global::SetPropertyName(ui->comboBoxSpeed, "Speed");
    Global::SetPropertyName(ui->doubleSpinBoxSpeed, "CustomizedSpeed");
    connect(ui->spinBoxAScanAveraging, SIGNAL(valueChanged(int)), SLOT(OnControlValueChanged()));
    connect(ui->spinBoxBScanAveraging, SIGNAL(valueChanged(int)), SLOT(OnControlValueChanged()));
    connect(ui->spinBoxSpectrumAveraging, SIGNAL(valueChanged(int)), SLOT(OnControlValueChanged()));
    connect(ui->comboBoxSpeed, SIGNAL(currentIndexChanged(int)), SLOT(OnControlValueChanged()));
    connect(ui->doubleSpinBoxSpeed, SIGNAL(valueChanged(double)), SLOT(OnControlValueChanged()));
}

PanelAveraging::~PanelAveraging()
{
    delete ui;
}

void PanelAveraging::SetSettings(const QVariantMap &map)
{
    QList<QWidget*> list = findChildren<QWidget*>();
    foreach (QWidget* w, list)
        w->blockSignals(true);
    ui->spinBoxAScanAveraging->setValue(map["AScanAveraging"].toInt());
    ui->spinBoxBScanAveraging->setValue(map["BScanAveraging"].toInt());
    ui->spinBoxSpectrumAveraging->setValue(map["SpectrumAveraging"].toInt());
    ui->doubleSpinBoxSpeed->setValue(map["CustomizedSpeed"].toDouble());
    double speed = map["Speed"].toDouble();
    bool bFound = false;
    for (int i = 0; i < ui->comboBoxSpeed->count(); i++)
    {
        if (ui->comboBoxSpeed->itemData(i).toDouble() == speed)
        {
            ui->comboBoxSpeed->setCurrentIndex(i);
            bFound = true;
            break;
        }
    }
    ui->doubleSpinBoxSpeed->setVisible(!bFound);
    if (!bFound)
    {
        ui->comboBoxSpeed->setCurrentIndex(ui->comboBoxSpeed->count()-1);
        ui->doubleSpinBoxSpeed->setValue(speed);
    }

    foreach (QWidget* w, list)
        w->blockSignals(false);
}

QVariantMap PanelAveraging::GetSettings()
{
    QVariantMap map;
    map[Global::GetPropertyName(ui->spinBoxAScanAveraging)]
            = ui->spinBoxAScanAveraging->value();
    map[Global::GetPropertyName(ui->spinBoxBScanAveraging)]
            = ui->spinBoxBScanAveraging->value();
    map[Global::GetPropertyName(ui->spinBoxSpectrumAveraging)]
            = ui->spinBoxSpectrumAveraging->value();
    if (ui->comboBoxSpeed->currentIndex() < ui->comboBoxSpeed->count()-1)
        map[Global::GetPropertyName(ui->comboBoxSpeed)]
            = ui->comboBoxSpeed->currentData().toDouble();
    else
        map[Global::GetPropertyName(ui->comboBoxSpeed)]
            = ui->doubleSpinBoxSpeed->value();
    map[Global::GetPropertyName(ui->doubleSpinBoxSpeed)]
            = ui->doubleSpinBoxSpeed->value();
    return map;
}

void PanelAveraging::OnControlValueChanged()
{
    if (sender())
    {
        emit SettingChanged(Global::GetPropertyName(sender()));
        if (sender() == ui->comboBoxSpeed)
        {
            ui->doubleSpinBoxSpeed->setVisible(ui->comboBoxSpeed->currentIndex() == ui->comboBoxSpeed->count()-1);
        }
    }
}

void PanelAveraging::UpdateUI()
{
    int nScanMode = Global::ptr()->GetScanMode();
    bool b1D = (nScanMode == Global::Mode1D);
    bool b3D = (nScanMode == Global::Mode3D);
    ui->labelBScan->setVisible(b3D);
    ui->spinBoxBScanAveraging->setVisible(b3D);
    if (!b3D)
        ui->spinBoxBScanAveraging->setValue(1);
}

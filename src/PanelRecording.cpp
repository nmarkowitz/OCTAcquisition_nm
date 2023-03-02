#include "PanelRecording.h"
#include "ui_PanelRecording.h"
#include "Global.h"

PanelRecording::PanelRecording(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::PanelRecording)
{
    ui->setupUi(this);
    connect(Global::ptr(), SIGNAL(ScanModeChanged(int)), this, SLOT(UpdateUI()), Qt::QueuedConnection);
    UpdateUI();

    Global::SetPropertyName(ui->checkBoxStopByFrame, "StopRecordingByFrame");
    Global::SetPropertyName(ui->spinBoxNumberOfFrames, "NumberOfFrames");
    Global::SetPropertyName(ui->checkBoxStopByVolume, "StopRecordingByVolume");
    Global::SetPropertyName(ui->spinBoxNumberOfVolumes, "NumberOfVolumes");
    connect(ui->checkBoxStopByFrame, SIGNAL(toggled(bool)), SLOT(OnControlValueChanged()));
    connect(ui->checkBoxStopByVolume, SIGNAL(toggled(bool)), SLOT(OnControlValueChanged()));
    connect(ui->spinBoxNumberOfFrames, SIGNAL(valueChanged(int)), SLOT(OnControlValueChanged()));
    connect(ui->spinBoxNumberOfVolumes, SIGNAL(valueChanged(int)), SLOT(OnControlValueChanged()));
}

PanelRecording::~PanelRecording()
{
    delete ui;
}

void PanelRecording::OnControlValueChanged()
{
    if (sender())
        emit SettingChanged(Global::GetPropertyName(sender()));
}

QVariantMap PanelRecording::GetSettings()
{
    QVariantMap map;
    map["StopRecordingByFrame"] = ui->checkBoxStopByFrame->isChecked();
    map["NumberOfFrames"] = ui->spinBoxNumberOfFrames->value();
    map["StopRecordingByVolume"] = ui->checkBoxStopByVolume->isChecked();
    map["NumberOfVolumes"] = ui->spinBoxNumberOfVolumes->value();

    return map;
}

void PanelRecording::SetSettings(const QVariantMap &map)
{
    ui->checkBoxStopByFrame->setChecked(map["StopRecordingByFrame"].toBool());
    ui->spinBoxNumberOfFrames->setValue(map["NumberOfFrames"].toInt());
    ui->spinBoxNumberOfVolumes->setValue(map["NumberOfVolumes"].toInt());
    ui->checkBoxStopByVolume->setChecked(map["StopRecordingByVolume"].toBool());
}

void PanelRecording::UpdateUI()
{
    int nScanMode = Global::ptr()->GetScanMode();
    bool b3D = (nScanMode == Global::Mode3D);
    ui->checkBoxStopByFrame->setVisible(!b3D);
    ui->spinBoxNumberOfFrames->setVisible(!b3D);
    ui->labelFrames->setVisible(!b3D);
    ui->checkBoxStopByVolume->setVisible(b3D);
    ui->spinBoxNumberOfVolumes->setVisible(b3D);
    ui->labelVolumes->setVisible(b3D);
}

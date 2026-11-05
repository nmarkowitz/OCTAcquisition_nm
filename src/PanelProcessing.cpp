#include "PanelProcessing.h"
#include "ui_PanelProcessing.h"
#include "Global.h"

PanelProcessing::PanelProcessing(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::PanelProcessing)
{
    ui->setupUi(this);
    ui->checkBoxAutocorrelationCompensation->hide();
    ui->checkBoxImageFieldCorrection->hide();
    ui->checkBoxUndersamplingFilter->hide();
    ui->groupBoxDispersion->hide();
    connect(Global::ptr(), SIGNAL(ScanModeChanged(int)), this, SLOT(UpdateUI()), Qt::QueuedConnection);
    UpdateUI();

    Global::SetPropertyName(ui->checkBoxImageFieldCorrection, "ImageFieldCorrection");
    Global::SetPropertyName(ui->checkBoxUndersamplingFilter, "UndersamplingFilter");
    Global::SetPropertyName(ui->checkBoxAutocorrelationCompensation, "AutocorrelationCompensation");
    Global::SetPropertyName(ui->radioButtonDispersionLinear, "DispersionCompensation");
    Global::SetPropertyName(ui->radioButtonDispersionCubic, "DispersionCompensation");
    Global::SetPropertyName(ui->lineEditDispersionFactor, "DispersionFactor");
    Global::SetPropertyName(ui->comboBoxApodizationWindow, "ApodizationWindow");
    Global::SetPropertyName(ui->checkBoxSpectralShaping, "SpectralShaping");
    Global::SetPropertyName(ui->checkBoxAlineJitterCorrection, "AlineJitterCorrection");
    connect(ui->checkBoxImageFieldCorrection, SIGNAL(toggled(bool)), SLOT(OnControlValueChanged()));
    connect(ui->checkBoxUndersamplingFilter, SIGNAL(toggled(bool)), SLOT(OnControlValueChanged()));
    connect(ui->checkBoxAutocorrelationCompensation, SIGNAL(toggled(bool)), SLOT(OnControlValueChanged()));
    connect(ui->radioButtonDispersionLinear, SIGNAL(toggled(bool)), SLOT(OnControlValueChanged()));
    connect(ui->radioButtonDispersionLinear, SIGNAL(toggled(bool)), SLOT(OnControlValueChanged()));
    connect(ui->comboBoxApodizationWindow, SIGNAL(currentIndexChanged(int)), SLOT(OnControlValueChanged()));
    connect(ui->checkBoxSpectralShaping, SIGNAL(toggled(bool)), SLOT(OnControlValueChanged()));
    connect(ui->checkBoxAlineJitterCorrection, SIGNAL(toggled(bool)), SLOT(OnControlValueChanged()));
}

PanelProcessing::~PanelProcessing()
{
    delete ui;
}

void PanelProcessing::OnControlValueChanged()
{
    if (sender())
        emit SettingChanged(Global::GetPropertyName(sender()));
}

void PanelProcessing::SetSettings(const QVariantMap &map)
{
    ui->checkBoxImageFieldCorrection->setChecked(map["ImageFieldCorrection"].toBool());
    ui->checkBoxUndersamplingFilter->setChecked(map["UndersamplingFilter"].toBool());
    ui->checkBoxAutocorrelationCompensation->setChecked(map["AutocorrelationCompensation"].toBool());
    ui->checkBoxSpectralShaping->setChecked(map["SpectralShaping"].toBool());
    ui->checkBoxAlineJitterCorrection->setChecked(map["AlineJitterCorrection"].toBool());
    if (map["DispersionCompensation"].toInt() == SettingsProcessing::Linear)
        ui->radioButtonDispersionLinear->setChecked(true);
    else
        ui->radioButtonDispersionCubic->setChecked(true);
    ui->lineEditDispersionFactor->setText(map["DispersionFactor"].toString());
    ui->comboBoxApodizationWindow->setCurrentIndex(map["ApodizationWindow"].toInt());
}

QVariantMap PanelProcessing::GetSettings()
{
    QVariantMap map;
    map["ImageFieldCorrection"] = ui->checkBoxImageFieldCorrection->isChecked();
    map["UndersamplingFilter"] = ui->checkBoxUndersamplingFilter->isChecked();
    map["AutocorrelationCompensation"] = ui->checkBoxAutocorrelationCompensation->isChecked();
    map["DispersionCompensation"] = (ui->radioButtonDispersionCubic->isChecked()? 1 : 0);
    double val = ui->lineEditDispersionFactor->text().toDouble();
    if (val == 0)
        val = 0.000001;
    map["DispersionFactor"] = val;
    map["ApodizationWindow"] = ui->comboBoxApodizationWindow->currentIndex();
    map["SpectralShaping"] = ui->checkBoxSpectralShaping->isChecked();
    map["AlineJitterCorrection"] = ui->checkBoxAlineJitterCorrection->isChecked();
    return map;
}

void PanelProcessing::UpdateUI()
{
//    ui->checkBoxImageFieldCorrection->setVisible(Global::ptr()->GetScanMode() != Global::Mode1D);
    ui->comboBoxApodizationWindow->setEnabled(ui->checkBoxSpectralShaping->isChecked());
    ui->labelApodizationWindow->setEnabled(ui->checkBoxSpectralShaping->isChecked());
}

void PanelProcessing::OnSliderDispersionFactor(int val)
{
    ui->lineEditDispersionFactor->setText(QString::number(val/10000.0));
}

void PanelProcessing::OnLineEditDispersionFactor(const QString &text)
{
    bool ok;
    double val = text.toDouble(&ok);
    if (ok && val != 0)
    {
        ui->horizontalSliderDispersionFactor->blockSignals(true);
        ui->horizontalSliderDispersionFactor->setValue((int)(val*10000));
        ui->horizontalSliderDispersionFactor->blockSignals(false);
        emit SettingChanged(Global::GetPropertyName(sender()));
    }
}

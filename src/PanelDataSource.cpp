#include "PanelDataSource.h"
#include "ui_PanelDataSource.h"
#include <QSettings>
#include <QJsonDocument>
#include <QFile>
#include <QDebug>
#include "Global.h"
#include "DataSource.h"

PanelDataSource::PanelDataSource(QWidget *parent) :
    QFrame(parent),
    ui(new Ui::PanelDataSource)
{
    ui->setupUi(this);
    // initialize objectives

    QSettings s;
    int n = s.value("Settings/DataSource", 0).toInt();
    if (n >= ui->comboBoxDataSource->count())
        n = 0;
    ui->comboBoxDataSource->setCurrentIndex(n);
    connect(ui->comboBoxDataSource, SIGNAL(currentTextChanged(QString)), SIGNAL(SourceChanged(QString)));
    connect(ui->checkBoxCamera0, SIGNAL(toggled(bool)), SIGNAL(Source0Activated(bool)));
    connect(ui->checkBoxCamera1, SIGNAL(toggled(bool)), SIGNAL(Source1Activated(bool)));
    connect(ui->checkBoxExternalTrigger, SIGNAL(toggled(bool)), SIGNAL(ExternalTriggerChanged(bool)));
    connect(ui->checkBoxCombinedOutputOnly, SIGNAL(toggled(bool)), SIGNAL(OutputCombinedChanged(bool)));
}

PanelDataSource::~PanelDataSource()
{
    QSettings s;
    s.setValue("Settings/DataSource", ui->comboBoxDataSource->currentIndex());
    delete ui;
}

QString PanelDataSource::GetCurrentSource()
{
    return ui->comboBoxDataSource->currentText();
}

void PanelDataSource::UpdateCameraSettings(DataSource *source)
{
//    ui->widgetCameraSettings->setVisible(source->HasDualSource());
    if (source->HasDualSource())
    {
        ui->checkBoxCamera0->blockSignals(true);
        ui->checkBoxCamera1->blockSignals(true);
        ui->checkBoxCamera0->setChecked(source->IsSourceOn(0));
        ui->checkBoxCamera1->setChecked(source->IsSourceOn(1));
        ui->checkBoxCamera0->blockSignals(false);
        ui->checkBoxCamera1->blockSignals(false);
    }
    ui->checkBoxCamera0->setVisible(source->HasDualSource());
    ui->checkBoxCamera1->setVisible(source->HasDualSource());
    ui->checkBoxCombinedOutputOnly->setVisible(source->HasDualSource());
    ui->checkBoxExternalTrigger->blockSignals(true);
    ui->checkBoxExternalTrigger->setChecked(source->GetExternalTrigger());
    ui->checkBoxExternalTrigger->blockSignals(false);
    ui->checkBoxCombinedOutputOnly->blockSignals(true);
    ui->checkBoxCombinedOutputOnly->setChecked(source->GetOutputCombinedOnly());
    ui->checkBoxCombinedOutputOnly->blockSignals(false);
}

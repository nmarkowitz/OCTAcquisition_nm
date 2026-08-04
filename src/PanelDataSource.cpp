/// @file PanelDataSource.cpp
/// Implements the GUI bridge from source/channel/trigger checkboxes to the active acquisition object.
// Declare the panel implemented in this translation unit.
#include "PanelDataSource.h"
// Provide the Qt Designer-generated `Ui::PanelDataSource` widget members.
#include "ui_PanelDataSource.h"
// Persist the last selected source across application launches.
#include <QSettings>
// Retained JSON support for legacy settings behavior.
#include <QJsonDocument>
// Retained file support for legacy settings behavior.
#include <QFile>
// Retained Qt diagnostics for panel development.
#include <QDebug>
// Provide global application state used by related panel settings.
#include "Global.h"
// Read channel, external-trigger, and combined-output state from the active source.
#include "DataSource.h"

/// Creates widgets, restores selection, and forwards every user-editable control as a signal.
/// @param parent Optional owner widget.
PanelDataSource::PanelDataSource(QWidget *parent) :
    QFrame(parent),
    ui(new Ui::PanelDataSource)
{
    // Instantiate and lay out every widget defined in the `.ui` form.
    ui->setupUi(this);
    // initialize objectives

    QSettings s; // Platform-backed application settings store.
    int n = s.value("Settings/DataSource", 0).toInt(); // Saved combo-box index, defaulting to zero.
    // Fall back to the first source if configuration references an index no longer present.
    if (n >= ui->comboBoxDataSource->count())
        n = 0;
    // Select the restored source before wiring change signals to avoid a startup notification.
    ui->comboBoxDataSource->setCurrentIndex(n);
    // Relay source-name changes without adding a panel-specific slot.
    connect(ui->comboBoxDataSource, SIGNAL(currentTextChanged(QString)), SIGNAL(SourceChanged(QString)));
    // Relay both channel checkbox states to the active `DataSource` setters in MainWindow.
    connect(ui->checkBoxCamera0, SIGNAL(toggled(bool)), SIGNAL(Source0Activated(bool)));
    connect(ui->checkBoxCamera1, SIGNAL(toggled(bool)), SIGNAL(Source1Activated(bool)));
    // Relay External Trigger; cross-thread delivery may occur after the visible checkbox changes.
    connect(ui->checkBoxExternalTrigger, SIGNAL(toggled(bool)), SIGNAL(ExternalTriggerChanged(bool)));
    // Relay the processed-output layout option independently of channel selection.
    connect(ui->checkBoxCombinedOutputOnly, SIGNAL(toggled(bool)), SIGNAL(OutputCombinedChanged(bool)));
}

/// Saves the selected source and destroys all Designer-created child widgets.
PanelDataSource::~PanelDataSource()
{
    QSettings s; // Platform-backed settings store used by the constructor on next launch.
    // Persist the current combo-box index under the panel's stable settings key.
    s.setValue("Settings/DataSource", ui->comboBoxDataSource->currentIndex());
    // Delete the generated UI wrapper; Qt parent ownership deletes its child widgets.
    delete ui;
}

/// Returns the exact combo-box text used by `MainWindow::OnDataSourceChanged()`.
QString PanelDataSource::GetCurrentSource()
{
    return ui->comboBoxDataSource->currentText();
}

/// Synchronizes visible controls from a source without feeding those assignments back as user edits.
/// @param source Non-null active acquisition object whose state should be displayed.
void PanelDataSource::UpdateCameraSettings(DataSource *source)
{
//    ui->widgetCameraSettings->setVisible(source->HasDualSource());
    // Populate both camera checkboxes only for hardware that actually supports two sources.
    if (source->HasDualSource())
    {
        // Block relay signals so programmatic state refresh does not change the worker object again.
        ui->checkBoxCamera0->blockSignals(true);
        ui->checkBoxCamera1->blockSignals(true);
        // Copy the source object's two channel enable flags into the visible checkboxes.
        ui->checkBoxCamera0->setChecked(source->IsSourceOn(0));
        ui->checkBoxCamera1->setChecked(source->IsSourceOn(1));
        // Restore user-edit signal delivery after both checkbox values are consistent.
        ui->checkBoxCamera0->blockSignals(false);
        ui->checkBoxCamera1->blockSignals(false);
    }
    // Hide all dual-source-only controls for a single-channel acquisition implementation.
    ui->checkBoxCamera0->setVisible(source->HasDualSource());
    ui->checkBoxCamera1->setVisible(source->HasDualSource());
    ui->checkBoxCombinedOutputOnly->setVisible(source->HasDualSource());
    // Refresh External Trigger atomically from the source's stored selection.
    ui->checkBoxExternalTrigger->blockSignals(true);
    ui->checkBoxExternalTrigger->setChecked(source->GetExternalTrigger());
    ui->checkBoxExternalTrigger->blockSignals(false);
    // Refresh combined-only output in the same no-feedback manner.
    ui->checkBoxCombinedOutputOnly->blockSignals(true);
    ui->checkBoxCombinedOutputOnly->setChecked(source->GetOutputCombinedOnly());
    ui->checkBoxCombinedOutputOnly->blockSignals(false);
}

#include "DialogSettings.h"
#include "ui_DialogSettings.h"
#include <QFileDialog>
#include <QMessageBox>
#include "Global.h"
#include "RecordingFileNamer.h"

DialogSettings::DialogSettings(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogSettings)
{
    ui->setupUi(this);
    ui->groupBoxDeviceConfiguration->hide();
    ui->groupBoxModeSwitch->hide();
    ui->groupBoxProbe->hide();

    ui->lineEditExportFolder->hide();
    ui->pushButtonChangeExportFolder->hide();
    ui->labelExportFolder->hide();
    ui->checkBoxOpenImageViewer->hide();
    ui->labelExportDataFormat->hide();
    ui->comboBoxExportDataFormat->hide();
    ui->labelExportSliceDirection->hide();
    ui->comboBoxExportSliceDirection->hide();
    ui->widgetMultipleLayers->hide();
    ui->widgetSaveCroppedVolumeFixed->hide();
}

DialogSettings::~DialogSettings()
{
    delete ui;
}

void DialogSettings::OnButtonChangeDatasetFolder()
{
    QString fn = QFileDialog::getExistingDirectory(this, "Select Folder",
                                                   ui->lineEditDatasetFolder->text());
    if (!fn.isEmpty())
    {
        ui->lineEditDatasetFolder->setText(fn);
        ui->lineEditDatasetFolder->setCursorPosition(fn.size());
    }
}

void DialogSettings::OnButtonChangeExportFolder()
{
    QString fn = QFileDialog::getExistingDirectory(this, "Select Folder",
                                                   ui->lineEditExportFolder->text());
    if (!fn.isEmpty())
    {
        ui->lineEditExportFolder->setText(fn);
        ui->lineEditExportFolder->setCursorPosition(fn.size());
    }
}

void DialogSettings::OnOK()
{
    if (ui->lineEditDatasetFolder->text().trimmed().isEmpty())
    {
        QMessageBox::warning(this, "Error", "Please select dataset folder");
        return;
    }
    // Validate placeholder spelling and acquisition grouping before persisting naming policy.
    const QString namingError = RecordingFileNamer::Validate(
        ui->lineEditFileNameTemplate->text(),
        ui->comboBoxStorageFormat->currentIndex(),
        ui->spinBoxTilesInTiling1->value(),
        ui->spinBoxTilesInTiling2->value(),
        ui->lineEditAcquisitionLabels->text());
    if (!namingError.isEmpty())
    {
        QMessageBox::warning(this, "Invalid File Name Template", namingError);
        return;
    }
    QDialog::accept();
}

void DialogSettings::SetSettings(const QVariantMap &map)
{
    ui->lineEditDatasetFolder->setText(map["DatasetFolder"].toString());
    ui->lineEditDatasetFolder->setCursorPosition(ui->lineEditDatasetFolder->text().size());
    // Restore optional custom naming; absent keys from older settings retain legacy behavior.
    ui->lineEditFileNameTemplate->setText(map.value("FileNameTemplate").toString());
    ui->checkBoxContinueFromCsv->setChecked(map.value("ContinueFromCsv", true).toBool());
    ui->spinBoxStartAtSlice->setValue(qMax(1, map.value("StartAtSlice", 1).toInt()));
    ui->spinBoxStartChunk->setValue(qMax(1, map.value("StartChunk", 1).toInt()));
    ui->spinBoxTilesInTiling1->setValue(map.value("TilesInTiling1", 0).toInt());
    ui->spinBoxTilesInTiling2->setValue(map.value("TilesInTiling2", 0).toInt());
    ui->lineEditAcquisitionLabels->setText(map.value("AcquisitionLabels").toString());
    ui->checkBoxCompression->setChecked(map.value("Compression", false).toBool());
    // Existing installations keep producing metadata unless the operator explicitly opts out.
    ui->checkBoxWriteRecordingJson->setChecked(
        map.value("WriteRecordingJson", true).toBool());
    ui->lineEditExportFolder->setText(map["ExportFolder"].toString());
    ui->lineEditExportFolder->setCursorPosition(ui->lineEditExportFolder->text().size());
    ui->comboBoxExportDataFormat->setCurrentIndex(map["ExportDataFormat"].toInt());
    ui->comboBoxExportSliceDirection->setCurrentIndex(map["ExportSliceDirection"].toInt());
    ui->comboBoxStorageFormat->setCurrentIndex(map["StorageFormat"].toInt());

    ui->checkBoxTransferGeometrySettings->setChecked(map["TransferGeometrySettings"].toBool());
    ui->checkBoxActivateDataset->setChecked(map["ActivateDataset"].toBool());
    ui->checkBoxShowMenuBar->setChecked(map["ShowMenuBar"].toBool());
    ui->comboBoxProbeConfigurations->setCurrentText(map["ProbeConfiguration"].toString());
    ui->checkBoxSaveComplexData->setChecked(map["SaveComplexData"].toBool());
    ui->checkBoxSave12BitData->setChecked(map["Save12BitRaw"].toBool());
    ui->checkBoxSave2DMapOnly->setChecked(map["Save2DMapOnly"].toBool());
    ui->checkBoxUseSurfaceFinding->setChecked(map["UseSurfaceFinding"].toBool());
    if (map["StorageFormat"].toInt() == 1)
    {
        ui->checkBoxSaveComplexData->setChecked(false);
        ui->checkBoxSaveComplexData->setVisible(false);
        ui->checkBoxSave2DMapOnly->setChecked(false);
        ui->checkBoxSave2DMapOnly->setEnabled(false);
        ui->checkBoxSave12BitData->setVisible(true);
    }
    else if (map["StorageFormat"].toInt() == 0)
    {
        ui->checkBoxSave12BitData->setVisible(false);
        ui->checkBoxSaveComplexData->setVisible(true);
    }
    ui->checkBoxDrawPixelAspectRatio->setChecked(map["DrawPixelAspectRatio"].toBool());
    ui->widgetSurfaceFinding->setVisible(map["UseSurfaceFinding"].toBool());
    ui->lineEditSurfaceDepth->setText(QString::number(map["SurfaceFindingDepth"].toInt()));
    ui->lineEditSurfaceOffset->setText(QString::number(map["SurfaceFindingOffset"].toInt()));
    // Orientation method (0 = histogram, 1 = circular mean) and depth drift; missing keys use the defaults.
    ui->comboBoxOrientationMethod->setCurrentIndex(map.value("OrientationMethod", 1).toInt() == 1 ? 1 : 0);
    ui->lineEditOrientationKappa->setText(QString::number(map.value("OrientationKappa", 0.341).toDouble()));
    ui->lineEditFocusOffset->setText(QString::number(map["FocusLayerOffset"].toInt()));
    ui->lineEditNumberOfLayers->setText(QString::number(map["FocusLayerCount"].toInt()));
    ui->lineEditLayerDepth->setText(QString::number(map["FocusLayerDepth"].toInt()));
    ui->checkBoxSaveMultipleLayers->setChecked(map["SaveMultiLayerMaps"].toBool());
    ui->checkBoxSaveCroppedVolume->setChecked(map["SaveCroppedVolume"].toBool());
    ui->checkBoxSaveSurfaceFinding->setChecked(map["SaveSurfaceFinding"].toBool());
    ui->checkBoxSurfaceFinding3D->setChecked(map["SurfaceFinding3D"].toBool());
    ui->checkBoxSaveCroppedVolumeFocus->setChecked(map["SaveCroppedVolumeFocus"].toBool());
    ui->widgetSaveCroppedVolumeFocus->setVisible(map["SaveCroppedVolumeFocus"].toBool());
    ui->lineEditFocusDepth->setText(map["FocusDepth"].toString());
    ui->lineEditFocusOffsetForVolume->setText(map["FocusOffset"].toString());
    ui->checkBoxSaveCroppedVolumeFixed->setChecked(map["SaveCroppedVolumeFixed"].toBool());
    ui->widgetSaveCroppedVolumeFixed->setVisible(map["SaveCroppedVolumeFixed"].toBool());
    ui->lineEditCropDepthFixed->setText(map["FixedDepth"].toString());
    ui->lineEditCropOffsetFixed->setText(map["FixedOffset"].toString());
}

QVariantMap DialogSettings::GetSettings()
{
    QVariantMap map;
    map["DatasetFolder"] = ui->lineEditDatasetFolder->text().trimmed();
    map["FileNameTemplate"] = ui->lineEditFileNameTemplate->text().trimmed();
    map["ContinueFromCsv"] = ui->checkBoxContinueFromCsv->isChecked();
    map["StartAtSlice"] = qMax(1, ui->spinBoxStartAtSlice->value());
    map["StartChunk"] = qMax(1, ui->spinBoxStartChunk->value());
    map["TilesInTiling1"] = ui->spinBoxTilesInTiling1->value();
    map["TilesInTiling2"] = ui->spinBoxTilesInTiling2->value();
    map["AcquisitionLabels"] = ui->lineEditAcquisitionLabels->text().trimmed();
    map["Compression"] = ui->checkBoxCompression->isChecked();
    map["WriteRecordingJson"] = ui->checkBoxWriteRecordingJson->isChecked();
    map["ExportFolder"] = ui->lineEditExportFolder->text().trimmed();
    map["ExportDataFormat"] = ui->comboBoxExportDataFormat->currentIndex();
    map["ExportSliceDirection"] = ui->comboBoxExportSliceDirection->currentIndex();
    map["StorageFormat"] = ui->comboBoxStorageFormat->currentIndex();

    map["TransferGeometrySettings"] = ui->checkBoxTransferGeometrySettings->isChecked();
    map["ActivateDataset"] = ui->checkBoxActivateDataset->isChecked();
    map["ShowMenuBar"] = ui->checkBoxShowMenuBar->isChecked();

    map["ProbeConfiguration"] = ui->comboBoxProbeConfigurations->itemData(
                ui->comboBoxProbeConfigurations->currentIndex());
    map["SaveComplexData"] = ui->checkBoxSaveComplexData->isChecked();
    map["Save12BitRaw"] = ui->checkBoxSave12BitData->isChecked();
    map["Save2DMapOnly"] = ui->checkBoxSave2DMapOnly->isChecked();
    map["DrawPixelAspectRatio"] = ui->checkBoxDrawPixelAspectRatio->isChecked();
    map["UseSurfaceFinding"] = ui->checkBoxUseSurfaceFinding->isChecked();
    map["SurfaceFindingDepth"] = ui->lineEditSurfaceDepth->text().trimmed().toInt();
    map["SurfaceFindingOffset"] = ui->lineEditSurfaceOffset->text().trimmed().toInt();
    // Orientation map method index and depth drift in degrees per depth pixel.
    map["OrientationMethod"] = ui->comboBoxOrientationMethod->currentIndex();
    map["OrientationKappa"] = ui->lineEditOrientationKappa->text().trimmed().toDouble();

    map["FocusLayerOffset"] = ui->lineEditFocusOffset->text().trimmed().toInt();
    map["FocusLayerCount"] = ui->lineEditNumberOfLayers->text().trimmed().toInt();
    map["FocusLayerDepth"] = ui->lineEditLayerDepth->text().trimmed().toInt();
    map["SaveMultiLayerMaps"] = ui->checkBoxSaveMultipleLayers->isChecked();

    map["SaveCroppedVolume"] = ui->checkBoxSaveCroppedVolume->isChecked();
    map["SaveSurfaceFinding"] = ui->checkBoxSaveSurfaceFinding->isChecked();
    map["SurfaceFinding3D"] = ui->checkBoxSurfaceFinding3D->isChecked();

    map["SaveCroppedVolumeFocus"] = ui->checkBoxSaveCroppedVolumeFocus->isChecked();
    map["FocusOffset"] = ui->lineEditFocusOffsetForVolume->text().trimmed().toInt();
    map["FocusDepth"] = ui->lineEditFocusDepth->text().trimmed().toInt();

    map["SaveCroppedVolumeFixed"] = ui->checkBoxSaveCroppedVolumeFixed->isChecked();
    map["FixedOffset"] = ui->lineEditCropOffsetFixed->text().trimmed().toInt();
    map["FixedDepth"] = ui->lineEditCropDepthFixed->text().trimmed().toInt();

    return map;
}

void DialogSettings::OnComboStorageFormat(int n)
{
    if (n == 1)
    {
        ui->checkBoxSaveComplexData->setChecked(false);
        ui->checkBoxSave2DMapOnly->setChecked(false);
    }
    ui->checkBoxSaveComplexData->setVisible(n != 1);
    ui->checkBoxSave2DMapOnly->setEnabled(n != 1);
    ui->checkBoxSave12BitData->setVisible(n != 0);
}

void DialogSettings::OnCheckBoxSave2DMapOnly(bool b)
{
    if (b)
    {
        ui->checkBoxSaveComplexData->setChecked(false);
        ui->checkBoxSaveCroppedVolume->setChecked(false);
        ui->checkBoxSaveCroppedVolumeFocus->setChecked(false);
    }
}

void DialogSettings::OnCheckBoxSaveComplexData(bool b)
{
    if (b)
        ui->checkBoxSave2DMapOnly->setChecked(false);
}

void DialogSettings::OnCheckBoxSaveCropped3DVolume(bool b)
{
    if (b)
    {
        ui->checkBoxSave2DMapOnly->setChecked(false);
        ui->checkBoxUseSurfaceFinding->setChecked(true);
    }
}

void DialogSettings::OnCheckBoxSaveCropped3DVolumeFocus(bool b)
{
    if (b)
    {
        ui->checkBoxSave2DMapOnly->setChecked(false);
        ui->checkBoxSaveCroppedVolumeFixed->setChecked(false);
    }
}

void DialogSettings::OnCheckBoxSaveCropped3DVolumeFixed(bool b)
{
    if (b)
    {
        ui->checkBoxSave2DMapOnly->setChecked(false);
        ui->checkBoxSaveCroppedVolumeFocus->setChecked(false);
    }
}

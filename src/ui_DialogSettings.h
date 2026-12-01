/********************************************************************************
** Form generated from reading UI file 'DialogSettings.ui'
**
** Created by: Qt User Interface Compiler version 5.15.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_DIALOGSETTINGS_H
#define UI_DIALOGSETTINGS_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialog>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_DialogSettings
{
public:
    QVBoxLayout *verticalLayout;
    QGroupBox *groupBox;
    QGridLayout *gridLayout;
    QPushButton *pushButtonChangeExportFolder;
    QComboBox *comboBoxExportDataFormat;
    QCheckBox *checkBoxSaveComplexData;
    QLineEdit *lineEditDatasetFolder;
    QLabel *label;
    QLabel *label_5;
    QComboBox *comboBoxStorageFormat;
    QComboBox *comboBoxExportSliceDirection;
    QLabel *labelExportDataFormat;
    QCheckBox *checkBoxOpenImageViewer;
    QCheckBox *checkBoxCompression;
    QLineEdit *lineEditExportFolder;
    QCheckBox *checkBoxSave12BitData;
    QLabel *labelExportFolder;
    QLabel *labelExportSliceDirection;
    QPushButton *pushButtonChangeDatasetFolder;
    QCheckBox *checkBoxContinueFromCsv;
    QLabel *labelStartAtSlice;
    QSpinBox *spinBoxStartAtSlice;
    QLabel *labelFileNameTemplate;
    QLineEdit *lineEditFileNameTemplate;
    QLabel *labelStartChunk;
    QCheckBox *checkBoxWriteRecordingJson;
    QSpinBox *spinBoxStartChunk;
    QLabel *labelTilesInTiling1;
    QSpinBox *spinBoxTilesInTiling1;
    QLabel *labelTilesInTiling2;
    QSpinBox *spinBoxTilesInTiling2;
    QLabel *labelAcquisitionLabels;
    QLineEdit *lineEditAcquisitionLabels;
    QLabel *labelFileNameTemplateHelp;
    QGroupBox *groupBoxMapOutput;
    QVBoxLayout *verticalLayout_3;
    QCheckBox *checkBoxSave2DMapOnly;
    QCheckBox *checkBoxUseSurfaceFinding;
    QWidget *widgetSurfaceFinding;
    QGridLayout *gridLayout_3;
    QLineEdit *lineEditSurfaceOffset;
    QSpacerItem *horizontalSpacer_5;
    QLabel *label_2;
    QLabel *label_3;
    QLineEdit *lineEditSurfaceDepth;
    QSpacerItem *horizontalSpacer_4;
    QLabel *labelOrientationMethod;
    QComboBox *comboBoxOrientationMethod;
    QLabel *labelOrientationKappa;
    QLineEdit *lineEditOrientationKappa;
    QCheckBox *checkBoxSaveSurfaceFinding;
    QCheckBox *checkBoxSaveCroppedVolume;
    QCheckBox *checkBoxSurfaceFinding3D;
    QCheckBox *checkBoxSaveMultipleLayers;
    QWidget *widgetMultipleLayers;
    QGridLayout *gridLayout_2;
    QLabel *label_7;
    QSpacerItem *horizontalSpacer_7;
    QSpacerItem *horizontalSpacer_6;
    QLabel *label_4;
    QLineEdit *lineEditNumberOfLayers;
    QLineEdit *lineEditLayerDepth;
    QLabel *label_8;
    QLineEdit *lineEditFocusOffset;
    QCheckBox *checkBoxSaveCroppedVolumeFocus;
    QWidget *widgetSaveCroppedVolumeFocus;
    QGridLayout *gridLayout_4;
    QLineEdit *lineEditFocusDepth;
    QLabel *label_10;
    QLineEdit *lineEditFocusOffsetForVolume;
    QSpacerItem *horizontalSpacer_8;
    QLabel *label_9;
    QSpacerItem *horizontalSpacer_9;
    QCheckBox *checkBoxSaveCroppedVolumeFixed;
    QWidget *widgetSaveCroppedVolumeFixed;
    QGridLayout *gridLayout_5;
    QLineEdit *lineEditCropDepthFixed;
    QLabel *label_11;
    QLineEdit *lineEditCropOffsetFixed;
    QSpacerItem *horizontalSpacer_10;
    QLabel *label_12;
    QSpacerItem *horizontalSpacer_11;
    QGroupBox *groupBoxModeSwitch;
    QVBoxLayout *verticalLayout_2;
    QCheckBox *checkBoxTransferGeometrySettings;
    QCheckBox *checkBoxActivateDataset;
    QGroupBox *groupBox_3;
    QHBoxLayout *horizontalLayout_4;
    QCheckBox *checkBoxDrawPixelAspectRatio;
    QCheckBox *checkBoxShowMenuBar;
    QSpacerItem *horizontalSpacer_3;
    QGroupBox *groupBoxProbe;
    QVBoxLayout *verticalLayout_4;
    QHBoxLayout *horizontalLayout;
    QLabel *label_6;
    QComboBox *comboBoxProbeConfigurations;
    QHBoxLayout *horizontalLayout_2;
    QPushButton *pushButtonAddProbeConfiguration;
    QSpacerItem *horizontalSpacer;
    QGroupBox *groupBoxDeviceConfiguration;
    QHBoxLayout *horizontalLayout_3;
    QPushButton *pushButtonRestoreDeviceConfiguration;
    QSpacerItem *horizontalSpacer_2;
    QDialogButtonBox *buttonBox;

    void setupUi(QDialog *DialogSettings)
    {
        if (DialogSettings->objectName().isEmpty())
            DialogSettings->setObjectName(QString::fromUtf8("DialogSettings"));
        DialogSettings->resize(850, 1016);
        verticalLayout = new QVBoxLayout(DialogSettings);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        verticalLayout->setSizeConstraint(QLayout::SetFixedSize);
        groupBox = new QGroupBox(DialogSettings);
        groupBox->setObjectName(QString::fromUtf8("groupBox"));
        gridLayout = new QGridLayout(groupBox);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        pushButtonChangeExportFolder = new QPushButton(groupBox);
        pushButtonChangeExportFolder->setObjectName(QString::fromUtf8("pushButtonChangeExportFolder"));

        gridLayout->addWidget(pushButtonChangeExportFolder, 1, 2, 1, 1);

        comboBoxExportDataFormat = new QComboBox(groupBox);
        comboBoxExportDataFormat->addItem(QString());
        comboBoxExportDataFormat->addItem(QString());
        comboBoxExportDataFormat->addItem(QString());
        comboBoxExportDataFormat->addItem(QString());
        comboBoxExportDataFormat->addItem(QString());
        comboBoxExportDataFormat->setObjectName(QString::fromUtf8("comboBoxExportDataFormat"));
        comboBoxExportDataFormat->setFocusPolicy(Qt::ClickFocus);

        gridLayout->addWidget(comboBoxExportDataFormat, 2, 1, 1, 2);

        checkBoxSaveComplexData = new QCheckBox(groupBox);
        checkBoxSaveComplexData->setObjectName(QString::fromUtf8("checkBoxSaveComplexData"));

        gridLayout->addWidget(checkBoxSaveComplexData, 13, 1, 1, 1);

        lineEditDatasetFolder = new QLineEdit(groupBox);
        lineEditDatasetFolder->setObjectName(QString::fromUtf8("lineEditDatasetFolder"));

        gridLayout->addWidget(lineEditDatasetFolder, 0, 1, 1, 1);

        label = new QLabel(groupBox);
        label->setObjectName(QString::fromUtf8("label"));

        gridLayout->addWidget(label, 0, 0, 1, 1);

        label_5 = new QLabel(groupBox);
        label_5->setObjectName(QString::fromUtf8("label_5"));

        gridLayout->addWidget(label_5, 12, 0, 1, 1);

        comboBoxStorageFormat = new QComboBox(groupBox);
        comboBoxStorageFormat->addItem(QString());
        comboBoxStorageFormat->addItem(QString());
        comboBoxStorageFormat->addItem(QString());
        comboBoxStorageFormat->setObjectName(QString::fromUtf8("comboBoxStorageFormat"));
        comboBoxStorageFormat->setFocusPolicy(Qt::ClickFocus);

        gridLayout->addWidget(comboBoxStorageFormat, 12, 1, 1, 2);

        comboBoxExportSliceDirection = new QComboBox(groupBox);
        comboBoxExportSliceDirection->addItem(QString());
        comboBoxExportSliceDirection->addItem(QString());
        comboBoxExportSliceDirection->addItem(QString());
        comboBoxExportSliceDirection->setObjectName(QString::fromUtf8("comboBoxExportSliceDirection"));
        comboBoxExportSliceDirection->setFocusPolicy(Qt::ClickFocus);

        gridLayout->addWidget(comboBoxExportSliceDirection, 3, 1, 1, 2);

        labelExportDataFormat = new QLabel(groupBox);
        labelExportDataFormat->setObjectName(QString::fromUtf8("labelExportDataFormat"));

        gridLayout->addWidget(labelExportDataFormat, 2, 0, 1, 1);

        checkBoxOpenImageViewer = new QCheckBox(groupBox);
        checkBoxOpenImageViewer->setObjectName(QString::fromUtf8("checkBoxOpenImageViewer"));

        gridLayout->addWidget(checkBoxOpenImageViewer, 17, 0, 1, 2);

        checkBoxCompression = new QCheckBox(groupBox);
        checkBoxCompression->setObjectName(QString::fromUtf8("checkBoxCompression"));

        gridLayout->addWidget(checkBoxCompression, 15, 1, 1, 2);

        lineEditExportFolder = new QLineEdit(groupBox);
        lineEditExportFolder->setObjectName(QString::fromUtf8("lineEditExportFolder"));

        gridLayout->addWidget(lineEditExportFolder, 1, 1, 1, 1);

        checkBoxSave12BitData = new QCheckBox(groupBox);
        checkBoxSave12BitData->setObjectName(QString::fromUtf8("checkBoxSave12BitData"));

        gridLayout->addWidget(checkBoxSave12BitData, 14, 1, 1, 1);

        labelExportFolder = new QLabel(groupBox);
        labelExportFolder->setObjectName(QString::fromUtf8("labelExportFolder"));

        gridLayout->addWidget(labelExportFolder, 1, 0, 1, 1);

        labelExportSliceDirection = new QLabel(groupBox);
        labelExportSliceDirection->setObjectName(QString::fromUtf8("labelExportSliceDirection"));

        gridLayout->addWidget(labelExportSliceDirection, 3, 0, 1, 1);

        pushButtonChangeDatasetFolder = new QPushButton(groupBox);
        pushButtonChangeDatasetFolder->setObjectName(QString::fromUtf8("pushButtonChangeDatasetFolder"));

        gridLayout->addWidget(pushButtonChangeDatasetFolder, 0, 2, 1, 1);

        checkBoxContinueFromCsv = new QCheckBox(groupBox);
        checkBoxContinueFromCsv->setObjectName(QString::fromUtf8("checkBoxContinueFromCsv"));
        checkBoxContinueFromCsv->setChecked(true);

        gridLayout->addWidget(checkBoxContinueFromCsv, 5, 1, 1, 2);

        labelStartAtSlice = new QLabel(groupBox);
        labelStartAtSlice->setObjectName(QString::fromUtf8("labelStartAtSlice"));

        gridLayout->addWidget(labelStartAtSlice, 6, 0, 1, 1);

        spinBoxStartAtSlice = new QSpinBox(groupBox);
        spinBoxStartAtSlice->setObjectName(QString::fromUtf8("spinBoxStartAtSlice"));
        spinBoxStartAtSlice->setMinimum(1);
        spinBoxStartAtSlice->setMaximum(99999);
        spinBoxStartAtSlice->setValue(1);

        gridLayout->addWidget(spinBoxStartAtSlice, 6, 1, 1, 2);

        labelFileNameTemplate = new QLabel(groupBox);
        labelFileNameTemplate->setObjectName(QString::fromUtf8("labelFileNameTemplate"));

        gridLayout->addWidget(labelFileNameTemplate, 4, 0, 1, 1);

        lineEditFileNameTemplate = new QLineEdit(groupBox);
        lineEditFileNameTemplate->setObjectName(QString::fromUtf8("lineEditFileNameTemplate"));
        lineEditFileNameTemplate->setMinimumSize(QSize(590, 0));

        gridLayout->addWidget(lineEditFileNameTemplate, 4, 1, 1, 2);

        labelStartChunk = new QLabel(groupBox);
        labelStartChunk->setObjectName(QString::fromUtf8("labelStartChunk"));

        gridLayout->addWidget(labelStartChunk, 7, 0, 1, 1);

        checkBoxWriteRecordingJson = new QCheckBox(groupBox);
        checkBoxWriteRecordingJson->setObjectName(QString::fromUtf8("checkBoxWriteRecordingJson"));
        checkBoxWriteRecordingJson->setChecked(true);

        gridLayout->addWidget(checkBoxWriteRecordingJson, 16, 1, 1, 2);

        spinBoxStartChunk = new QSpinBox(groupBox);
        spinBoxStartChunk->setObjectName(QString::fromUtf8("spinBoxStartChunk"));
        spinBoxStartChunk->setMinimum(1);
        spinBoxStartChunk->setMaximum(999999);
        spinBoxStartChunk->setValue(1);

        gridLayout->addWidget(spinBoxStartChunk, 7, 1, 1, 2);

        labelTilesInTiling1 = new QLabel(groupBox);
        labelTilesInTiling1->setObjectName(QString::fromUtf8("labelTilesInTiling1"));

        gridLayout->addWidget(labelTilesInTiling1, 8, 0, 1, 1);

        spinBoxTilesInTiling1 = new QSpinBox(groupBox);
        spinBoxTilesInTiling1->setObjectName(QString::fromUtf8("spinBoxTilesInTiling1"));
        spinBoxTilesInTiling1->setMaximum(999999);

        gridLayout->addWidget(spinBoxTilesInTiling1, 8, 1, 1, 2);

        labelTilesInTiling2 = new QLabel(groupBox);
        labelTilesInTiling2->setObjectName(QString::fromUtf8("labelTilesInTiling2"));

        gridLayout->addWidget(labelTilesInTiling2, 9, 0, 1, 1);

        spinBoxTilesInTiling2 = new QSpinBox(groupBox);
        spinBoxTilesInTiling2->setObjectName(QString::fromUtf8("spinBoxTilesInTiling2"));
        spinBoxTilesInTiling2->setMaximum(999999);

        gridLayout->addWidget(spinBoxTilesInTiling2, 9, 1, 1, 2);

        labelAcquisitionLabels = new QLabel(groupBox);
        labelAcquisitionLabels->setObjectName(QString::fromUtf8("labelAcquisitionLabels"));

        gridLayout->addWidget(labelAcquisitionLabels, 10, 0, 1, 1);

        lineEditAcquisitionLabels = new QLineEdit(groupBox);
        lineEditAcquisitionLabels->setObjectName(QString::fromUtf8("lineEditAcquisitionLabels"));

        gridLayout->addWidget(lineEditAcquisitionLabels, 10, 1, 1, 2);

        labelFileNameTemplateHelp = new QLabel(groupBox);
        labelFileNameTemplateHelp->setObjectName(QString::fromUtf8("labelFileNameTemplateHelp"));
        labelFileNameTemplateHelp->setWordWrap(true);

        gridLayout->addWidget(labelFileNameTemplateHelp, 11, 0, 1, 3);


        verticalLayout->addWidget(groupBox);

        groupBoxMapOutput = new QGroupBox(DialogSettings);
        groupBoxMapOutput->setObjectName(QString::fromUtf8("groupBoxMapOutput"));
        verticalLayout_3 = new QVBoxLayout(groupBoxMapOutput);
        verticalLayout_3->setObjectName(QString::fromUtf8("verticalLayout_3"));
        checkBoxSave2DMapOnly = new QCheckBox(groupBoxMapOutput);
        checkBoxSave2DMapOnly->setObjectName(QString::fromUtf8("checkBoxSave2DMapOnly"));

        verticalLayout_3->addWidget(checkBoxSave2DMapOnly);

        checkBoxUseSurfaceFinding = new QCheckBox(groupBoxMapOutput);
        checkBoxUseSurfaceFinding->setObjectName(QString::fromUtf8("checkBoxUseSurfaceFinding"));
        checkBoxUseSurfaceFinding->setChecked(false);

        verticalLayout_3->addWidget(checkBoxUseSurfaceFinding);

        widgetSurfaceFinding = new QWidget(groupBoxMapOutput);
        widgetSurfaceFinding->setObjectName(QString::fromUtf8("widgetSurfaceFinding"));
        gridLayout_3 = new QGridLayout(widgetSurfaceFinding);
        gridLayout_3->setObjectName(QString::fromUtf8("gridLayout_3"));
        gridLayout_3->setContentsMargins(30, 3, -1, 6);
        lineEditSurfaceOffset = new QLineEdit(widgetSurfaceFinding);
        lineEditSurfaceOffset->setObjectName(QString::fromUtf8("lineEditSurfaceOffset"));
        lineEditSurfaceOffset->setMaximumSize(QSize(40, 16777215));

        gridLayout_3->addWidget(lineEditSurfaceOffset, 0, 1, 1, 1);

        horizontalSpacer_5 = new QSpacerItem(20, 20, QSizePolicy::Fixed, QSizePolicy::Minimum);

        gridLayout_3->addItem(horizontalSpacer_5, 0, 2, 1, 1);

        label_2 = new QLabel(widgetSurfaceFinding);
        label_2->setObjectName(QString::fromUtf8("label_2"));

        gridLayout_3->addWidget(label_2, 0, 0, 1, 1);

        label_3 = new QLabel(widgetSurfaceFinding);
        label_3->setObjectName(QString::fromUtf8("label_3"));

        gridLayout_3->addWidget(label_3, 0, 3, 1, 1);

        lineEditSurfaceDepth = new QLineEdit(widgetSurfaceFinding);
        lineEditSurfaceDepth->setObjectName(QString::fromUtf8("lineEditSurfaceDepth"));
        lineEditSurfaceDepth->setMaximumSize(QSize(40, 16777215));

        gridLayout_3->addWidget(lineEditSurfaceDepth, 0, 4, 1, 1);

        horizontalSpacer_4 = new QSpacerItem(5, 5, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout_3->addItem(horizontalSpacer_4, 0, 5, 1, 1);

        labelOrientationMethod = new QLabel(widgetSurfaceFinding);
        labelOrientationMethod->setObjectName(QString::fromUtf8("labelOrientationMethod"));

        gridLayout_3->addWidget(labelOrientationMethod, 1, 0, 1, 1);

        comboBoxOrientationMethod = new QComboBox(widgetSurfaceFinding);
        comboBoxOrientationMethod->addItem(QString());
        comboBoxOrientationMethod->addItem(QString());
        comboBoxOrientationMethod->setObjectName(QString::fromUtf8("comboBoxOrientationMethod"));

        gridLayout_3->addWidget(comboBoxOrientationMethod, 1, 1, 1, 2);

        labelOrientationKappa = new QLabel(widgetSurfaceFinding);
        labelOrientationKappa->setObjectName(QString::fromUtf8("labelOrientationKappa"));

        gridLayout_3->addWidget(labelOrientationKappa, 1, 3, 1, 1);

        lineEditOrientationKappa = new QLineEdit(widgetSurfaceFinding);
        lineEditOrientationKappa->setObjectName(QString::fromUtf8("lineEditOrientationKappa"));
        lineEditOrientationKappa->setMaximumSize(QSize(50, 16777215));

        gridLayout_3->addWidget(lineEditOrientationKappa, 1, 4, 1, 1);

        checkBoxSaveSurfaceFinding = new QCheckBox(widgetSurfaceFinding);
        checkBoxSaveSurfaceFinding->setObjectName(QString::fromUtf8("checkBoxSaveSurfaceFinding"));

        gridLayout_3->addWidget(checkBoxSaveSurfaceFinding, 2, 0, 1, 6);

        checkBoxSaveCroppedVolume = new QCheckBox(widgetSurfaceFinding);
        checkBoxSaveCroppedVolume->setObjectName(QString::fromUtf8("checkBoxSaveCroppedVolume"));

        gridLayout_3->addWidget(checkBoxSaveCroppedVolume, 3, 0, 1, 6);

        checkBoxSurfaceFinding3D = new QCheckBox(widgetSurfaceFinding);
        checkBoxSurfaceFinding3D->setObjectName(QString::fromUtf8("checkBoxSurfaceFinding3D"));

        gridLayout_3->addWidget(checkBoxSurfaceFinding3D, 4, 0, 1, 6);


        verticalLayout_3->addWidget(widgetSurfaceFinding);

        checkBoxSaveMultipleLayers = new QCheckBox(groupBoxMapOutput);
        checkBoxSaveMultipleLayers->setObjectName(QString::fromUtf8("checkBoxSaveMultipleLayers"));
        checkBoxSaveMultipleLayers->setChecked(false);

        verticalLayout_3->addWidget(checkBoxSaveMultipleLayers);

        widgetMultipleLayers = new QWidget(groupBoxMapOutput);
        widgetMultipleLayers->setObjectName(QString::fromUtf8("widgetMultipleLayers"));
        gridLayout_2 = new QGridLayout(widgetMultipleLayers);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        gridLayout_2->setContentsMargins(30, 3, -1, 6);
        label_7 = new QLabel(widgetMultipleLayers);
        label_7->setObjectName(QString::fromUtf8("label_7"));

        gridLayout_2->addWidget(label_7, 0, 3, 1, 1);

        horizontalSpacer_7 = new QSpacerItem(20, 20, QSizePolicy::Fixed, QSizePolicy::Minimum);

        gridLayout_2->addItem(horizontalSpacer_7, 0, 2, 1, 1);

        horizontalSpacer_6 = new QSpacerItem(5, 5, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout_2->addItem(horizontalSpacer_6, 0, 5, 1, 1);

        label_4 = new QLabel(widgetMultipleLayers);
        label_4->setObjectName(QString::fromUtf8("label_4"));

        gridLayout_2->addWidget(label_4, 0, 0, 1, 1);

        lineEditNumberOfLayers = new QLineEdit(widgetMultipleLayers);
        lineEditNumberOfLayers->setObjectName(QString::fromUtf8("lineEditNumberOfLayers"));
        lineEditNumberOfLayers->setMaximumSize(QSize(40, 16777215));

        gridLayout_2->addWidget(lineEditNumberOfLayers, 0, 1, 1, 1);

        lineEditLayerDepth = new QLineEdit(widgetMultipleLayers);
        lineEditLayerDepth->setObjectName(QString::fromUtf8("lineEditLayerDepth"));
        lineEditLayerDepth->setMaximumSize(QSize(40, 16777215));

        gridLayout_2->addWidget(lineEditLayerDepth, 0, 4, 1, 1);

        label_8 = new QLabel(widgetMultipleLayers);
        label_8->setObjectName(QString::fromUtf8("label_8"));

        gridLayout_2->addWidget(label_8, 1, 0, 1, 1);

        lineEditFocusOffset = new QLineEdit(widgetMultipleLayers);
        lineEditFocusOffset->setObjectName(QString::fromUtf8("lineEditFocusOffset"));
        lineEditFocusOffset->setMaximumSize(QSize(40, 16777215));

        gridLayout_2->addWidget(lineEditFocusOffset, 1, 1, 1, 1);


        verticalLayout_3->addWidget(widgetMultipleLayers);

        checkBoxSaveCroppedVolumeFocus = new QCheckBox(groupBoxMapOutput);
        checkBoxSaveCroppedVolumeFocus->setObjectName(QString::fromUtf8("checkBoxSaveCroppedVolumeFocus"));
        checkBoxSaveCroppedVolumeFocus->setChecked(false);

        verticalLayout_3->addWidget(checkBoxSaveCroppedVolumeFocus);

        widgetSaveCroppedVolumeFocus = new QWidget(groupBoxMapOutput);
        widgetSaveCroppedVolumeFocus->setObjectName(QString::fromUtf8("widgetSaveCroppedVolumeFocus"));
        gridLayout_4 = new QGridLayout(widgetSaveCroppedVolumeFocus);
        gridLayout_4->setObjectName(QString::fromUtf8("gridLayout_4"));
        gridLayout_4->setContentsMargins(30, 3, -1, 6);
        lineEditFocusDepth = new QLineEdit(widgetSaveCroppedVolumeFocus);
        lineEditFocusDepth->setObjectName(QString::fromUtf8("lineEditFocusDepth"));
        lineEditFocusDepth->setMaximumSize(QSize(40, 16777215));

        gridLayout_4->addWidget(lineEditFocusDepth, 0, 4, 1, 1);

        label_10 = new QLabel(widgetSaveCroppedVolumeFocus);
        label_10->setObjectName(QString::fromUtf8("label_10"));

        gridLayout_4->addWidget(label_10, 0, 0, 1, 1);

        lineEditFocusOffsetForVolume = new QLineEdit(widgetSaveCroppedVolumeFocus);
        lineEditFocusOffsetForVolume->setObjectName(QString::fromUtf8("lineEditFocusOffsetForVolume"));
        lineEditFocusOffsetForVolume->setMaximumSize(QSize(40, 16777215));

        gridLayout_4->addWidget(lineEditFocusOffsetForVolume, 0, 1, 1, 1);

        horizontalSpacer_8 = new QSpacerItem(20, 20, QSizePolicy::Fixed, QSizePolicy::Minimum);

        gridLayout_4->addItem(horizontalSpacer_8, 0, 2, 1, 1);

        label_9 = new QLabel(widgetSaveCroppedVolumeFocus);
        label_9->setObjectName(QString::fromUtf8("label_9"));

        gridLayout_4->addWidget(label_9, 0, 3, 1, 1);

        horizontalSpacer_9 = new QSpacerItem(5, 5, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout_4->addItem(horizontalSpacer_9, 0, 5, 1, 1);


        verticalLayout_3->addWidget(widgetSaveCroppedVolumeFocus);

        checkBoxSaveCroppedVolumeFixed = new QCheckBox(groupBoxMapOutput);
        checkBoxSaveCroppedVolumeFixed->setObjectName(QString::fromUtf8("checkBoxSaveCroppedVolumeFixed"));
        checkBoxSaveCroppedVolumeFixed->setChecked(false);

        verticalLayout_3->addWidget(checkBoxSaveCroppedVolumeFixed);

        widgetSaveCroppedVolumeFixed = new QWidget(groupBoxMapOutput);
        widgetSaveCroppedVolumeFixed->setObjectName(QString::fromUtf8("widgetSaveCroppedVolumeFixed"));
        gridLayout_5 = new QGridLayout(widgetSaveCroppedVolumeFixed);
        gridLayout_5->setObjectName(QString::fromUtf8("gridLayout_5"));
        gridLayout_5->setContentsMargins(30, 3, -1, 6);
        lineEditCropDepthFixed = new QLineEdit(widgetSaveCroppedVolumeFixed);
        lineEditCropDepthFixed->setObjectName(QString::fromUtf8("lineEditCropDepthFixed"));
        lineEditCropDepthFixed->setMaximumSize(QSize(40, 16777215));

        gridLayout_5->addWidget(lineEditCropDepthFixed, 0, 4, 1, 1);

        label_11 = new QLabel(widgetSaveCroppedVolumeFixed);
        label_11->setObjectName(QString::fromUtf8("label_11"));

        gridLayout_5->addWidget(label_11, 0, 0, 1, 1);

        lineEditCropOffsetFixed = new QLineEdit(widgetSaveCroppedVolumeFixed);
        lineEditCropOffsetFixed->setObjectName(QString::fromUtf8("lineEditCropOffsetFixed"));
        lineEditCropOffsetFixed->setMaximumSize(QSize(40, 16777215));

        gridLayout_5->addWidget(lineEditCropOffsetFixed, 0, 1, 1, 1);

        horizontalSpacer_10 = new QSpacerItem(20, 20, QSizePolicy::Fixed, QSizePolicy::Minimum);

        gridLayout_5->addItem(horizontalSpacer_10, 0, 2, 1, 1);

        label_12 = new QLabel(widgetSaveCroppedVolumeFixed);
        label_12->setObjectName(QString::fromUtf8("label_12"));

        gridLayout_5->addWidget(label_12, 0, 3, 1, 1);

        horizontalSpacer_11 = new QSpacerItem(5, 5, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout_5->addItem(horizontalSpacer_11, 0, 5, 1, 1);


        verticalLayout_3->addWidget(widgetSaveCroppedVolumeFixed);


        verticalLayout->addWidget(groupBoxMapOutput);

        groupBoxModeSwitch = new QGroupBox(DialogSettings);
        groupBoxModeSwitch->setObjectName(QString::fromUtf8("groupBoxModeSwitch"));
        verticalLayout_2 = new QVBoxLayout(groupBoxModeSwitch);
        verticalLayout_2->setObjectName(QString::fromUtf8("verticalLayout_2"));
        checkBoxTransferGeometrySettings = new QCheckBox(groupBoxModeSwitch);
        checkBoxTransferGeometrySettings->setObjectName(QString::fromUtf8("checkBoxTransferGeometrySettings"));
        checkBoxTransferGeometrySettings->setChecked(true);

        verticalLayout_2->addWidget(checkBoxTransferGeometrySettings);

        checkBoxActivateDataset = new QCheckBox(groupBoxModeSwitch);
        checkBoxActivateDataset->setObjectName(QString::fromUtf8("checkBoxActivateDataset"));
        checkBoxActivateDataset->setChecked(true);

        verticalLayout_2->addWidget(checkBoxActivateDataset);


        verticalLayout->addWidget(groupBoxModeSwitch);

        groupBox_3 = new QGroupBox(DialogSettings);
        groupBox_3->setObjectName(QString::fromUtf8("groupBox_3"));
        horizontalLayout_4 = new QHBoxLayout(groupBox_3);
        horizontalLayout_4->setObjectName(QString::fromUtf8("horizontalLayout_4"));
        checkBoxDrawPixelAspectRatio = new QCheckBox(groupBox_3);
        checkBoxDrawPixelAspectRatio->setObjectName(QString::fromUtf8("checkBoxDrawPixelAspectRatio"));
        checkBoxDrawPixelAspectRatio->setChecked(true);

        horizontalLayout_4->addWidget(checkBoxDrawPixelAspectRatio);

        checkBoxShowMenuBar = new QCheckBox(groupBox_3);
        checkBoxShowMenuBar->setObjectName(QString::fromUtf8("checkBoxShowMenuBar"));
        checkBoxShowMenuBar->setChecked(true);

        horizontalLayout_4->addWidget(checkBoxShowMenuBar);

        horizontalSpacer_3 = new QSpacerItem(5, 5, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_4->addItem(horizontalSpacer_3);


        verticalLayout->addWidget(groupBox_3);

        groupBoxProbe = new QGroupBox(DialogSettings);
        groupBoxProbe->setObjectName(QString::fromUtf8("groupBoxProbe"));
        verticalLayout_4 = new QVBoxLayout(groupBoxProbe);
        verticalLayout_4->setObjectName(QString::fromUtf8("verticalLayout_4"));
        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        label_6 = new QLabel(groupBoxProbe);
        label_6->setObjectName(QString::fromUtf8("label_6"));

        horizontalLayout->addWidget(label_6);

        comboBoxProbeConfigurations = new QComboBox(groupBoxProbe);
        comboBoxProbeConfigurations->setObjectName(QString::fromUtf8("comboBoxProbeConfigurations"));
        QSizePolicy sizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
        sizePolicy.setHorizontalStretch(1);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(comboBoxProbeConfigurations->sizePolicy().hasHeightForWidth());
        comboBoxProbeConfigurations->setSizePolicy(sizePolicy);
        comboBoxProbeConfigurations->setFocusPolicy(Qt::ClickFocus);

        horizontalLayout->addWidget(comboBoxProbeConfigurations);


        verticalLayout_4->addLayout(horizontalLayout);

        horizontalLayout_2 = new QHBoxLayout();
        horizontalLayout_2->setObjectName(QString::fromUtf8("horizontalLayout_2"));
        pushButtonAddProbeConfiguration = new QPushButton(groupBoxProbe);
        pushButtonAddProbeConfiguration->setObjectName(QString::fromUtf8("pushButtonAddProbeConfiguration"));

        horizontalLayout_2->addWidget(pushButtonAddProbeConfiguration);

        horizontalSpacer = new QSpacerItem(5, 5, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_2->addItem(horizontalSpacer);


        verticalLayout_4->addLayout(horizontalLayout_2);


        verticalLayout->addWidget(groupBoxProbe);

        groupBoxDeviceConfiguration = new QGroupBox(DialogSettings);
        groupBoxDeviceConfiguration->setObjectName(QString::fromUtf8("groupBoxDeviceConfiguration"));
        horizontalLayout_3 = new QHBoxLayout(groupBoxDeviceConfiguration);
        horizontalLayout_3->setObjectName(QString::fromUtf8("horizontalLayout_3"));
        pushButtonRestoreDeviceConfiguration = new QPushButton(groupBoxDeviceConfiguration);
        pushButtonRestoreDeviceConfiguration->setObjectName(QString::fromUtf8("pushButtonRestoreDeviceConfiguration"));

        horizontalLayout_3->addWidget(pushButtonRestoreDeviceConfiguration);

        horizontalSpacer_2 = new QSpacerItem(274, 2, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_3->addItem(horizontalSpacer_2);


        verticalLayout->addWidget(groupBoxDeviceConfiguration);

        buttonBox = new QDialogButtonBox(DialogSettings);
        buttonBox->setObjectName(QString::fromUtf8("buttonBox"));
        buttonBox->setOrientation(Qt::Horizontal);
        buttonBox->setStandardButtons(QDialogButtonBox::Cancel|QDialogButtonBox::Ok);

        verticalLayout->addWidget(buttonBox);


        retranslateUi(DialogSettings);
        QObject::connect(buttonBox, SIGNAL(rejected()), DialogSettings, SLOT(reject()));
        QObject::connect(pushButtonChangeDatasetFolder, SIGNAL(clicked()), DialogSettings, SLOT(OnButtonChangeDatasetFolder()));
        QObject::connect(pushButtonChangeExportFolder, SIGNAL(clicked()), DialogSettings, SLOT(OnButtonChangeExportFolder()));
        QObject::connect(buttonBox, SIGNAL(accepted()), DialogSettings, SLOT(OnOK()));
        QObject::connect(comboBoxStorageFormat, SIGNAL(currentIndexChanged(int)), DialogSettings, SLOT(OnComboStorageFormat(int)));
        QObject::connect(checkBoxSaveComplexData, SIGNAL(toggled(bool)), DialogSettings, SLOT(OnCheckBoxSaveComplexData(bool)));
        QObject::connect(checkBoxSave2DMapOnly, SIGNAL(toggled(bool)), DialogSettings, SLOT(OnCheckBoxSave2DMapOnly(bool)));
        QObject::connect(checkBoxUseSurfaceFinding, SIGNAL(toggled(bool)), widgetSurfaceFinding, SLOT(setVisible(bool)));
        QObject::connect(checkBoxSaveMultipleLayers, SIGNAL(toggled(bool)), widgetMultipleLayers, SLOT(setVisible(bool)));
        QObject::connect(checkBoxSaveCroppedVolume, SIGNAL(toggled(bool)), DialogSettings, SLOT(OnCheckBoxSaveCropped3DVolume(bool)));
        QObject::connect(checkBoxSaveCroppedVolumeFocus, SIGNAL(toggled(bool)), widgetSaveCroppedVolumeFocus, SLOT(setVisible(bool)));
        QObject::connect(checkBoxSaveCroppedVolumeFocus, SIGNAL(toggled(bool)), DialogSettings, SLOT(OnCheckBoxSaveCropped3DVolumeFocus(bool)));
        QObject::connect(checkBoxSaveCroppedVolumeFixed, SIGNAL(toggled(bool)), widgetSaveCroppedVolumeFixed, SLOT(setVisible(bool)));
        QObject::connect(checkBoxSaveCroppedVolumeFixed, SIGNAL(toggled(bool)), DialogSettings, SLOT(OnCheckBoxSaveCropped3DVolumeFixed(bool)));

        QMetaObject::connectSlotsByName(DialogSettings);
    } // setupUi

    void retranslateUi(QDialog *DialogSettings)
    {
        DialogSettings->setWindowTitle(QCoreApplication::translate("DialogSettings", "Settings", nullptr));
        groupBox->setTitle(QCoreApplication::translate("DialogSettings", "Dataset and Export", nullptr));
        pushButtonChangeExportFolder->setText(QCoreApplication::translate("DialogSettings", "Change", nullptr));
        comboBoxExportDataFormat->setItemText(0, QCoreApplication::translate("DialogSettings", "PDF", nullptr));
        comboBoxExportDataFormat->setItemText(1, QCoreApplication::translate("DialogSettings", "BMP", nullptr));
        comboBoxExportDataFormat->setItemText(2, QCoreApplication::translate("DialogSettings", "PNG", nullptr));
        comboBoxExportDataFormat->setItemText(3, QCoreApplication::translate("DialogSettings", "JPG", nullptr));
        comboBoxExportDataFormat->setItemText(4, QCoreApplication::translate("DialogSettings", "TIFF", nullptr));

        checkBoxSaveComplexData->setText(QCoreApplication::translate("DialogSettings", "Save complex processed data", nullptr));
        label->setText(QCoreApplication::translate("DialogSettings", "Dataset Folder", nullptr));
        label_5->setText(QCoreApplication::translate("DialogSettings", "Storage Format", nullptr));
        comboBoxStorageFormat->setItemText(0, QCoreApplication::translate("DialogSettings", "Processed Data", nullptr));
        comboBoxStorageFormat->setItemText(1, QCoreApplication::translate("DialogSettings", "Spectral Raw Data", nullptr));
        comboBoxStorageFormat->setItemText(2, QCoreApplication::translate("DialogSettings", "Spectral and Processed Data", nullptr));

        comboBoxExportSliceDirection->setItemText(0, QCoreApplication::translate("DialogSettings", "YZ Slice", nullptr));
        comboBoxExportSliceDirection->setItemText(1, QCoreApplication::translate("DialogSettings", "XZ Slice", nullptr));
        comboBoxExportSliceDirection->setItemText(2, QCoreApplication::translate("DialogSettings", "XY Slice (enface)", nullptr));

        labelExportDataFormat->setText(QCoreApplication::translate("DialogSettings", "One Click Export Data Format", nullptr));
        checkBoxOpenImageViewer->setText(QCoreApplication::translate("DialogSettings", "Open default image viewer after one click export", nullptr));
#if QT_CONFIG(tooltip)
        checkBoxCompression->setToolTip(QCoreApplication::translate("DialogSettings", "After each NIfTI file closes, compress it to .nii.gz on a background thread. Acquisition continues while compression runs.", nullptr));
#endif // QT_CONFIG(tooltip)
        checkBoxCompression->setText(QCoreApplication::translate("DialogSettings", "Compression", nullptr));
        checkBoxSave12BitData->setText(QCoreApplication::translate("DialogSettings", "Save 12-bit raw data", nullptr));
        labelExportFolder->setText(QCoreApplication::translate("DialogSettings", "Export Folder", nullptr));
        labelExportSliceDirection->setText(QCoreApplication::translate("DialogSettings", "One Click Export Slice Direction", nullptr));
        pushButtonChangeDatasetFolder->setText(QCoreApplication::translate("DialogSettings", "Change", nullptr));
#if QT_CONFIG(tooltip)
        checkBoxContinueFromCsv->setToolTip(QCoreApplication::translate("DialogSettings", "Start the next Record after the last tile in this folder's filenames.csv, so slice and tile numbers carry on after Stop, restarts and deleted files. With no filenames.csv (a new folder), recording starts at Start at Slice and Start Chunk. Turn off to start at Start at Slice for one Record (a new sample or a deliberate redo); it turns back on once that recording starts.", nullptr));
#endif // QT_CONFIG(tooltip)
        checkBoxContinueFromCsv->setText(QCoreApplication::translate("DialogSettings", "Continue from csv file", nullptr));
        labelStartAtSlice->setText(QCoreApplication::translate("DialogSettings", "Start at Slice", nullptr));
#if QT_CONFIG(tooltip)
        spinBoxStartAtSlice->setToolTip(QCoreApplication::translate("DialogSettings", "Used when Continue from csv file is off, or when this folder has no filenames.csv yet: the first tile of the next Record is tile Start Chunk of this slice. Use 1 for a new sample.", nullptr));
#endif // QT_CONFIG(tooltip)
        labelFileNameTemplate->setText(QCoreApplication::translate("DialogSettings", "File Name Template", nullptr));
#if QT_CONFIG(tooltip)
        lineEditFileNameTemplate->setToolTip(QCoreApplication::translate("DialogSettings", "Optional descriptive name recorded in filenames.csv next to each spectral_####.nii file (data files are always numbered). Use {tile} (zero padded to 4 digits by default; {tile:05d} for 5), {slice}, {acq}, and {modality}. With tiling tile counts set, include {slice} and {acq}. When saving spectral and processed data together, include {modality}.", nullptr));
#endif // QT_CONFIG(tooltip)
        lineEditFileNameTemplate->setPlaceholderText(QCoreApplication::translate("DialogSettings", "sub-I58_slab-01_acq-{acq}_tile-{tile:05d}_slice-{slice:04d}_OCT", nullptr));
        labelStartChunk->setText(QCoreApplication::translate("DialogSettings", "Start Chunk", nullptr));
#if QT_CONFIG(tooltip)
        checkBoxWriteRecordingJson->setToolTip(QCoreApplication::translate("DialogSettings", "Save one JSON metadata file for each recording session. Disable this to record data without creating a JSON file.", nullptr));
#endif // QT_CONFIG(tooltip)
        checkBoxWriteRecordingJson->setText(QCoreApplication::translate("DialogSettings", "Write recording JSON metadata", nullptr));
#if QT_CONFIG(tooltip)
        spinBoxStartChunk->setToolTip(QCoreApplication::translate("DialogSettings", "Tile within the slice where Start at Slice begins, counting Tiling 1 tiles first (Tiles in Tiling 1 + 1 is the first tile of Tiling 2). Without tilings it is the first {tile} of each Record. Reset to 1 once used with Start at Slice.", nullptr));
#endif // QT_CONFIG(tooltip)
        labelTilesInTiling1->setText(QCoreApplication::translate("DialogSettings", "Tiles in Tiling 1", nullptr));
#if QT_CONFIG(tooltip)
        spinBoxTilesInTiling1->setToolTip(QCoreApplication::translate("DialogSettings", "Tiles of the first acquisition (normal) per slice. After this many tiles, Tiling 2 starts with {tile} reset to 1 and {acq} advanced; after Tiling 2 the next slice starts. Must equal opticstream grid_size_x_normal x grid_size_y. Zero disables slices and tilings.", nullptr));
#endif // QT_CONFIG(tooltip)
        spinBoxTilesInTiling1->setSpecialValueText(QCoreApplication::translate("DialogSettings", "No automatic reset", nullptr));
        labelTilesInTiling2->setText(QCoreApplication::translate("DialogSettings", "Tiles in Tiling 2", nullptr));
#if QT_CONFIG(tooltip)
        spinBoxTilesInTiling2->setToolTip(QCoreApplication::translate("DialogSettings", "Tiles of the second acquisition (tilted) per slice. Must equal opticstream grid_size_x_tilted x grid_size_y (or grid_size_y_tilted).", nullptr));
#endif // QT_CONFIG(tooltip)
        spinBoxTilesInTiling2->setSpecialValueText(QCoreApplication::translate("DialogSettings", "Not configured", nullptr));
        labelAcquisitionLabels->setText(QCoreApplication::translate("DialogSettings", "Acquisition Labels", nullptr));
#if QT_CONFIG(tooltip)
        lineEditAcquisitionLabels->setToolTip(QCoreApplication::translate("DialogSettings", "Optional semicolon-separated labels used by {acq}, one label per acquisition group.", nullptr));
#endif // QT_CONFIG(tooltip)
        lineEditAcquisitionLabels->setPlaceholderText(QCoreApplication::translate("DialogSettings", "normal0deg; normal90deg", nullptr));
        labelFileNameTemplateHelp->setText(QCoreApplication::translate("DialogSettings", "Data files are named spectral_####; numbers are never reused, even after files are deleted. filenames.csv records each file with its descriptive name, number, slice, acquisition label, tile, creation time and recording-session JSON. Keep filenames.csv when deleting spectral files: recording continues after its last tile.", nullptr));
        groupBoxMapOutput->setTitle(QCoreApplication::translate("DialogSettings", "Map Saving", nullptr));
        checkBoxSave2DMapOnly->setText(QCoreApplication::translate("DialogSettings", "Save 2D maps only (for 3D scan)", nullptr));
        checkBoxUseSurfaceFinding->setText(QCoreApplication::translate("DialogSettings", "Use surface finding for pre-processing", nullptr));
        lineEditSurfaceOffset->setText(QString());
        label_2->setText(QCoreApplication::translate("DialogSettings", "Offset", nullptr));
        label_3->setText(QCoreApplication::translate("DialogSettings", "Depth", nullptr));
        lineEditSurfaceDepth->setText(QString());
        labelOrientationMethod->setText(QCoreApplication::translate("DialogSettings", "Orientation", nullptr));
        comboBoxOrientationMethod->setItemText(0, QCoreApplication::translate("DialogSettings", "Histogram (5\302\260)", nullptr));
        comboBoxOrientationMethod->setItemText(1, QCoreApplication::translate("DialogSettings", "Circular mean (Julia)", nullptr));

#if QT_CONFIG(tooltip)
        comboBoxOrientationMethod->setToolTip(QCoreApplication::translate("DialogSettings", "Orientation map method. Histogram (5\302\260): the old mode of 5-degree bins of half the per-depth phase difference. Circular mean (Julia): half the angle of the summed unit phasors ch1\302\267conj(ch2), the PSOCTRec definition used by the 3D optic axis fit. Both use the Offset/Depth window above; Offset 5 / Depth 31 approximates Julia's surface+5..+35 window.", nullptr));
#endif // QT_CONFIG(tooltip)
        labelOrientationKappa->setText(QCoreApplication::translate("DialogSettings", "Kappa (\302\260/px)", nullptr));
#if QT_CONFIG(tooltip)
        lineEditOrientationKappa->setToolTip(QCoreApplication::translate("DialogSettings", "Depth drift of the optic axis in degrees per depth pixel, removed before averaging (0.341 on the Linc system; 0 disables). Applies to both methods. Offset 5 / Depth 31 approximates Julia's surface+5..+35 window.", nullptr));
#endif // QT_CONFIG(tooltip)
        lineEditOrientationKappa->setText(QString());
        checkBoxSaveSurfaceFinding->setText(QCoreApplication::translate("DialogSettings", "Save surface finding map", nullptr));
        checkBoxSaveCroppedVolume->setText(QCoreApplication::translate("DialogSettings", "Save cropped 3D volume based on surface finding", nullptr));
#if QT_CONFIG(tooltip)
        checkBoxSurfaceFinding3D->setToolTip(QCoreApplication::translate("DialogSettings", "Find the surface once per tile using all frames (smoother; maps are computed when the tile completes)", nullptr));
#endif // QT_CONFIG(tooltip)
        checkBoxSurfaceFinding3D->setText(QCoreApplication::translate("DialogSettings", "Use 3D surface finding (whole tile)", nullptr));
        checkBoxSaveMultipleLayers->setText(QCoreApplication::translate("DialogSettings", "Save 2D maps of multiple layers based on 3D focus", nullptr));
        label_7->setText(QCoreApplication::translate("DialogSettings", "Depth", nullptr));
        label_4->setText(QCoreApplication::translate("DialogSettings", "Number of layers", nullptr));
        lineEditNumberOfLayers->setText(QString());
        lineEditLayerDepth->setText(QString());
        label_8->setText(QCoreApplication::translate("DialogSettings", "Starting offset", nullptr));
        lineEditFocusOffset->setText(QString());
        checkBoxSaveCroppedVolumeFocus->setText(QCoreApplication::translate("DialogSettings", "Save cropped 3D volume based on 3D focus", nullptr));
        lineEditFocusDepth->setText(QCoreApplication::translate("DialogSettings", "100", nullptr));
        label_10->setText(QCoreApplication::translate("DialogSettings", "Offset", nullptr));
        lineEditFocusOffsetForVolume->setText(QCoreApplication::translate("DialogSettings", "25", nullptr));
        label_9->setText(QCoreApplication::translate("DialogSettings", "Depth", nullptr));
        checkBoxSaveCroppedVolumeFixed->setText(QCoreApplication::translate("DialogSettings", "Save cropped 3D volume", nullptr));
        lineEditCropDepthFixed->setText(QCoreApplication::translate("DialogSettings", "100", nullptr));
        label_11->setText(QCoreApplication::translate("DialogSettings", "Offset", nullptr));
        lineEditCropOffsetFixed->setText(QCoreApplication::translate("DialogSettings", "25", nullptr));
        label_12->setText(QCoreApplication::translate("DialogSettings", "Depth", nullptr));
        groupBoxModeSwitch->setTitle(QCoreApplication::translate("DialogSettings", "Mode Switch", nullptr));
        checkBoxTransferGeometrySettings->setText(QCoreApplication::translate("DialogSettings", "Transfer geometry settings between acquisition modes", nullptr));
        checkBoxActivateDataset->setText(QCoreApplication::translate("DialogSettings", "Activate dataset after acquisition", nullptr));
        groupBox_3->setTitle(QCoreApplication::translate("DialogSettings", "View", nullptr));
        checkBoxDrawPixelAspectRatio->setText(QCoreApplication::translate("DialogSettings", "Draw image in actual pixel aspect ratio", nullptr));
        checkBoxShowMenuBar->setText(QCoreApplication::translate("DialogSettings", "Show Menu Bar", nullptr));
        groupBoxProbe->setTitle(QCoreApplication::translate("DialogSettings", "Probe", nullptr));
        label_6->setText(QCoreApplication::translate("DialogSettings", "Probe Configurations", nullptr));
        pushButtonAddProbeConfiguration->setText(QCoreApplication::translate("DialogSettings", "Add/Edit Probe Configuration", nullptr));
        groupBoxDeviceConfiguration->setTitle(QCoreApplication::translate("DialogSettings", "Device Configuration", nullptr));
        pushButtonRestoreDeviceConfiguration->setText(QCoreApplication::translate("DialogSettings", "Restore Device Configuration", nullptr));
    } // retranslateUi

};

namespace Ui {
    class DialogSettings: public Ui_DialogSettings {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_DIALOGSETTINGS_H

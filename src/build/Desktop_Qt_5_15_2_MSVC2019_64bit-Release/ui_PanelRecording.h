/********************************************************************************
** Form generated from reading UI file 'PanelRecording.ui'
**
** Created by: Qt User Interface Compiler version 5.15.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_PANELRECORDING_H
#define UI_PANELRECORDING_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_PanelRecording
{
public:
    QGridLayout *gridLayout;
    QSpinBox *spinBoxNumberOfFrames;
    QSpacerItem *horizontalSpacer;
    QCheckBox *checkBoxStopByFrame;
    QLabel *labelFrames;
    QCheckBox *checkBoxStopByVolume;
    QSpinBox *spinBoxNumberOfVolumes;
    QLabel *labelVolumes;

    void setupUi(QWidget *PanelRecording)
    {
        if (PanelRecording->objectName().isEmpty())
            PanelRecording->setObjectName(QString::fromUtf8("PanelRecording"));
        PanelRecording->resize(273, 62);
        gridLayout = new QGridLayout(PanelRecording);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        gridLayout->setSizeConstraint(QLayout::SetFixedSize);
        gridLayout->setContentsMargins(12, -1, 12, -1);
        spinBoxNumberOfFrames = new QSpinBox(PanelRecording);
        spinBoxNumberOfFrames->setObjectName(QString::fromUtf8("spinBoxNumberOfFrames"));
        spinBoxNumberOfFrames->setEnabled(false);
        spinBoxNumberOfFrames->setMinimum(1);
        spinBoxNumberOfFrames->setMaximum(1000000);
        spinBoxNumberOfFrames->setValue(20);

        gridLayout->addWidget(spinBoxNumberOfFrames, 0, 2, 1, 1);

        horizontalSpacer = new QSpacerItem(5, 5, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout->addItem(horizontalSpacer, 0, 4, 1, 1);

        checkBoxStopByFrame = new QCheckBox(PanelRecording);
        checkBoxStopByFrame->setObjectName(QString::fromUtf8("checkBoxStopByFrame"));

        gridLayout->addWidget(checkBoxStopByFrame, 0, 0, 1, 2);

        labelFrames = new QLabel(PanelRecording);
        labelFrames->setObjectName(QString::fromUtf8("labelFrames"));
        labelFrames->setEnabled(true);
        labelFrames->setAlignment(Qt::AlignCenter);

        gridLayout->addWidget(labelFrames, 0, 3, 1, 1);

        checkBoxStopByVolume = new QCheckBox(PanelRecording);
        checkBoxStopByVolume->setObjectName(QString::fromUtf8("checkBoxStopByVolume"));

        gridLayout->addWidget(checkBoxStopByVolume, 1, 0, 1, 1);

        spinBoxNumberOfVolumes = new QSpinBox(PanelRecording);
        spinBoxNumberOfVolumes->setObjectName(QString::fromUtf8("spinBoxNumberOfVolumes"));
        spinBoxNumberOfVolumes->setEnabled(false);
        spinBoxNumberOfVolumes->setMinimum(1);
        spinBoxNumberOfVolumes->setMaximum(1000000);
        spinBoxNumberOfVolumes->setValue(1);

        gridLayout->addWidget(spinBoxNumberOfVolumes, 1, 2, 1, 1);

        labelVolumes = new QLabel(PanelRecording);
        labelVolumes->setObjectName(QString::fromUtf8("labelVolumes"));
        labelVolumes->setEnabled(true);
        labelVolumes->setAlignment(Qt::AlignCenter);

        gridLayout->addWidget(labelVolumes, 1, 3, 1, 1);


        retranslateUi(PanelRecording);
        QObject::connect(checkBoxStopByFrame, SIGNAL(toggled(bool)), spinBoxNumberOfFrames, SLOT(setEnabled(bool)));
        QObject::connect(checkBoxStopByVolume, SIGNAL(toggled(bool)), spinBoxNumberOfVolumes, SLOT(setEnabled(bool)));

        QMetaObject::connectSlotsByName(PanelRecording);
    } // setupUi

    void retranslateUi(QWidget *PanelRecording)
    {
        PanelRecording->setWindowTitle(QCoreApplication::translate("PanelRecording", "Form", nullptr));
        checkBoxStopByFrame->setText(QCoreApplication::translate("PanelRecording", "Stop recording after", nullptr));
        labelFrames->setText(QCoreApplication::translate("PanelRecording", "frames", nullptr));
        checkBoxStopByVolume->setText(QCoreApplication::translate("PanelRecording", "Stop recording after", nullptr));
        labelVolumes->setText(QCoreApplication::translate("PanelRecording", "volumes", nullptr));
    } // retranslateUi

};

namespace Ui {
    class PanelRecording: public Ui_PanelRecording {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_PANELRECORDING_H

/********************************************************************************
** Form generated from reading UI file 'PanelAveraging.ui'
**
** Created by: Qt User Interface Compiler version 5.15.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_PANELAVERAGING_H
#define UI_PANELAVERAGING_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_PanelAveraging
{
public:
    QGridLayout *gridLayout;
    QLabel *labelSpectrum;
    QLabel *label_3;
    QSpacerItem *verticalSpacer;
    QLabel *labelAScan;
    QLabel *labelBScan;
    QComboBox *comboBoxSpeed;
    QDoubleSpinBox *doubleSpinBoxSpeed;
    QSpinBox *spinBoxSpectrumAveraging;
    QSpacerItem *horizontalSpacer;
    QSpinBox *spinBoxAScanAveraging;
    QSpinBox *spinBoxBScanAveraging;
    QSpacerItem *horizontalSpacer_2;

    void setupUi(QWidget *PanelAveraging)
    {
        if (PanelAveraging->objectName().isEmpty())
            PanelAveraging->setObjectName(QString::fromUtf8("PanelAveraging"));
        PanelAveraging->resize(288, 241);
        gridLayout = new QGridLayout(PanelAveraging);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        gridLayout->setSizeConstraint(QLayout::SetFixedSize);
        gridLayout->setContentsMargins(12, -1, 12, -1);
        labelSpectrum = new QLabel(PanelAveraging);
        labelSpectrum->setObjectName(QString::fromUtf8("labelSpectrum"));

        gridLayout->addWidget(labelSpectrum, 0, 0, 1, 1);

        label_3 = new QLabel(PanelAveraging);
        label_3->setObjectName(QString::fromUtf8("label_3"));

        gridLayout->addWidget(label_3, 4, 0, 1, 1);

        verticalSpacer = new QSpacerItem(1, 1, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout->addItem(verticalSpacer, 6, 1, 1, 1);

        labelAScan = new QLabel(PanelAveraging);
        labelAScan->setObjectName(QString::fromUtf8("labelAScan"));

        gridLayout->addWidget(labelAScan, 1, 0, 1, 1);

        labelBScan = new QLabel(PanelAveraging);
        labelBScan->setObjectName(QString::fromUtf8("labelBScan"));

        gridLayout->addWidget(labelBScan, 2, 0, 1, 1);

        comboBoxSpeed = new QComboBox(PanelAveraging);
        comboBoxSpeed->addItem(QString());
        comboBoxSpeed->addItem(QString());
        comboBoxSpeed->addItem(QString());
        comboBoxSpeed->addItem(QString());
        comboBoxSpeed->setObjectName(QString::fromUtf8("comboBoxSpeed"));

        gridLayout->addWidget(comboBoxSpeed, 4, 1, 1, 2);

        doubleSpinBoxSpeed = new QDoubleSpinBox(PanelAveraging);
        doubleSpinBoxSpeed->setObjectName(QString::fromUtf8("doubleSpinBoxSpeed"));
        doubleSpinBoxSpeed->setMinimum(1.000000000000000);
        doubleSpinBoxSpeed->setMaximum(99.000000000000000);

        gridLayout->addWidget(doubleSpinBoxSpeed, 5, 1, 1, 2);

        spinBoxSpectrumAveraging = new QSpinBox(PanelAveraging);
        spinBoxSpectrumAveraging->setObjectName(QString::fromUtf8("spinBoxSpectrumAveraging"));
        spinBoxSpectrumAveraging->setMinimum(1);
        spinBoxSpectrumAveraging->setMaximum(1000);

        gridLayout->addWidget(spinBoxSpectrumAveraging, 0, 1, 1, 1);

        horizontalSpacer = new QSpacerItem(5, 5, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout->addItem(horizontalSpacer, 1, 2, 1, 1);

        spinBoxAScanAveraging = new QSpinBox(PanelAveraging);
        spinBoxAScanAveraging->setObjectName(QString::fromUtf8("spinBoxAScanAveraging"));
        spinBoxAScanAveraging->setMinimum(1);
        spinBoxAScanAveraging->setMaximum(1000);

        gridLayout->addWidget(spinBoxAScanAveraging, 1, 1, 1, 1);

        spinBoxBScanAveraging = new QSpinBox(PanelAveraging);
        spinBoxBScanAveraging->setObjectName(QString::fromUtf8("spinBoxBScanAveraging"));
        spinBoxBScanAveraging->setMinimum(1);
        spinBoxBScanAveraging->setMaximum(1000);

        gridLayout->addWidget(spinBoxBScanAveraging, 2, 1, 1, 1);

        horizontalSpacer_2 = new QSpacerItem(5, 5, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout->addItem(horizontalSpacer_2, 2, 2, 1, 1);


        retranslateUi(PanelAveraging);

        QMetaObject::connectSlotsByName(PanelAveraging);
    } // setupUi

    void retranslateUi(QWidget *PanelAveraging)
    {
        PanelAveraging->setWindowTitle(QCoreApplication::translate("PanelAveraging", "Form", nullptr));
        labelSpectrum->setText(QCoreApplication::translate("PanelAveraging", "Spectrum Averaging", nullptr));
        label_3->setText(QCoreApplication::translate("PanelAveraging", "Speed / Sensitivity", nullptr));
        labelAScan->setText(QCoreApplication::translate("PanelAveraging", "A-scan Repeats", nullptr));
        labelBScan->setText(QCoreApplication::translate("PanelAveraging", "B-scan Repeats", nullptr));
        comboBoxSpeed->setItemText(0, QCoreApplication::translate("PanelAveraging", "Medium sensitivity (48 kHz)", nullptr));
        comboBoxSpeed->setItemText(1, QCoreApplication::translate("PanelAveraging", "High speed (76 kHz)", nullptr));
        comboBoxSpeed->setItemText(2, QCoreApplication::translate("PanelAveraging", "Video rate (28 kHz)", nullptr));
        comboBoxSpeed->setItemText(3, QCoreApplication::translate("PanelAveraging", "High sensitivity (5.5 kHz)", nullptr));

        doubleSpinBoxSpeed->setSuffix(QCoreApplication::translate("PanelAveraging", " kHz", nullptr));
    } // retranslateUi

};

namespace Ui {
    class PanelAveraging: public Ui_PanelAveraging {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_PANELAVERAGING_H

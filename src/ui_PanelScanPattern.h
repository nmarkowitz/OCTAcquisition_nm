/********************************************************************************
** Form generated from reading UI file 'PanelScanPattern.ui'
**
** Created by: Qt User Interface Compiler version 5.15.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_PANELSCANPATTERN_H
#define UI_PANELSCANPATTERN_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_PanelScanPattern
{
public:
    QGridLayout *gridLayout;
    QGridLayout *gridLayout_2;
    QDoubleSpinBox *doubleSpinBoxOffsetY;
    QLabel *label_10;
    QDoubleSpinBox *doubleSpinBoxOffsetX;
    QHBoxLayout *horizontalLayout_4;
    QSpinBox *spinBoxExtraLinesA;
    QSpinBox *spinBoxExtraLinesB;
    QLabel *label_11;
    QDoubleSpinBox *doubleSpinBoxPixelSizeX;
    QLabel *label_7;
    QLabel *label_5;
    QLabel *labelOffset;
    QDoubleSpinBox *doubleSpinBoxPixelSizeZ;
    QDoubleSpinBox *doubleSpinBoxFovY;
    QLabel *label_6;
    QSpinBox *spinBoxSizeZ;
    QLabel *label_3;
    QLabel *label_9;
    QDoubleSpinBox *doubleSpinBoxFovX;
    QSpinBox *spinBoxSizeX;
    QLabel *label_8;
    QDoubleSpinBox *doubleSpinBoxPixelSizeY;
    QLabel *labelOffset_2;
    QSpinBox *spinBoxSizeY;
    QDoubleSpinBox *doubleSpinBoxFovZ;
    QHBoxLayout *horizontalLayout;
    QCheckBox *checkBoxFixedPixelSize;
    QCheckBox *checkBoxScanY;
    QCheckBox *checkBox2ndAngle;
    QLabel *label_4;
    QLabel *labelY;
    QLabel *labelX;
    QHBoxLayout *horizontalLayout_3;
    QCheckBox *checkBoxAutoStop3D;
    QCheckBox *checkBoxAngiogram;
    QLabel *labelX2;
    QSpinBox *spinBoxSizeX2;
    QDoubleSpinBox *doubleSpinBoxFovX2;
    QDoubleSpinBox *doubleSpinBoxPixelSizeX2;

    void setupUi(QWidget *PanelScanPattern)
    {
        if (PanelScanPattern->objectName().isEmpty())
            PanelScanPattern->setObjectName(QString::fromUtf8("PanelScanPattern"));
        PanelScanPattern->resize(361, 226);
        gridLayout = new QGridLayout(PanelScanPattern);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        gridLayout->setSizeConstraint(QLayout::SetFixedSize);
        gridLayout->setContentsMargins(12, 5, 12, 5);
        gridLayout_2 = new QGridLayout();
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        gridLayout_2->setContentsMargins(0, -1, -1, -1);
        doubleSpinBoxOffsetY = new QDoubleSpinBox(PanelScanPattern);
        doubleSpinBoxOffsetY->setObjectName(QString::fromUtf8("doubleSpinBoxOffsetY"));
        QSizePolicy sizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(doubleSpinBoxOffsetY->sizePolicy().hasHeightForWidth());
        doubleSpinBoxOffsetY->setSizePolicy(sizePolicy);
        doubleSpinBoxOffsetY->setDecimals(3);
        doubleSpinBoxOffsetY->setMinimum(-20.000000000000000);
        doubleSpinBoxOffsetY->setMaximum(20.000000000000000);
        doubleSpinBoxOffsetY->setSingleStep(0.010000000000000);
        doubleSpinBoxOffsetY->setValue(0.000000000000000);

        gridLayout_2->addWidget(doubleSpinBoxOffsetY, 0, 1, 1, 1);

        label_10 = new QLabel(PanelScanPattern);
        label_10->setObjectName(QString::fromUtf8("label_10"));
        QSizePolicy sizePolicy1(QSizePolicy::Preferred, QSizePolicy::Preferred);
        sizePolicy1.setHorizontalStretch(1);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(label_10->sizePolicy().hasHeightForWidth());
        label_10->setSizePolicy(sizePolicy1);
        label_10->setIndent(0);

        gridLayout_2->addWidget(label_10, 0, 2, 1, 1);

        doubleSpinBoxOffsetX = new QDoubleSpinBox(PanelScanPattern);
        doubleSpinBoxOffsetX->setObjectName(QString::fromUtf8("doubleSpinBoxOffsetX"));
        sizePolicy.setHeightForWidth(doubleSpinBoxOffsetX->sizePolicy().hasHeightForWidth());
        doubleSpinBoxOffsetX->setSizePolicy(sizePolicy);
        doubleSpinBoxOffsetX->setDecimals(3);
        doubleSpinBoxOffsetX->setMinimum(-20.000000000000000);
        doubleSpinBoxOffsetX->setMaximum(20.000000000000000);
        doubleSpinBoxOffsetX->setSingleStep(0.010000000000000);
        doubleSpinBoxOffsetX->setValue(0.000000000000000);

        gridLayout_2->addWidget(doubleSpinBoxOffsetX, 0, 0, 1, 1);


        gridLayout->addLayout(gridLayout_2, 4, 1, 1, 5);

        horizontalLayout_4 = new QHBoxLayout();
        horizontalLayout_4->setSpacing(6);
        horizontalLayout_4->setObjectName(QString::fromUtf8("horizontalLayout_4"));
        horizontalLayout_4->setContentsMargins(0, -1, -1, -1);
        spinBoxExtraLinesA = new QSpinBox(PanelScanPattern);
        spinBoxExtraLinesA->setObjectName(QString::fromUtf8("spinBoxExtraLinesA"));
        spinBoxExtraLinesA->setMinimumSize(QSize(80, 0));
        spinBoxExtraLinesA->setMaximum(4999);

        horizontalLayout_4->addWidget(spinBoxExtraLinesA);

        spinBoxExtraLinesB = new QSpinBox(PanelScanPattern);
        spinBoxExtraLinesB->setObjectName(QString::fromUtf8("spinBoxExtraLinesB"));
        spinBoxExtraLinesB->setMinimumSize(QSize(80, 0));
        spinBoxExtraLinesB->setMaximum(1024);

        horizontalLayout_4->addWidget(spinBoxExtraLinesB);

        label_11 = new QLabel(PanelScanPattern);
        label_11->setObjectName(QString::fromUtf8("label_11"));
        sizePolicy1.setHeightForWidth(label_11->sizePolicy().hasHeightForWidth());
        label_11->setSizePolicy(sizePolicy1);
        label_11->setIndent(0);

        horizontalLayout_4->addWidget(label_11);


        gridLayout->addLayout(horizontalLayout_4, 5, 1, 1, 5);

        doubleSpinBoxPixelSizeX = new QDoubleSpinBox(PanelScanPattern);
        doubleSpinBoxPixelSizeX->setObjectName(QString::fromUtf8("doubleSpinBoxPixelSizeX"));
        doubleSpinBoxPixelSizeX->setEnabled(false);
        doubleSpinBoxPixelSizeX->setMinimum(0.000000000000000);
        doubleSpinBoxPixelSizeX->setSingleStep(0.010000000000000);

        gridLayout->addWidget(doubleSpinBoxPixelSizeX, 3, 1, 1, 1);

        label_7 = new QLabel(PanelScanPattern);
        label_7->setObjectName(QString::fromUtf8("label_7"));

        gridLayout->addWidget(label_7, 2, 5, 1, 1);

        label_5 = new QLabel(PanelScanPattern);
        label_5->setObjectName(QString::fromUtf8("label_5"));
        sizePolicy1.setHeightForWidth(label_5->sizePolicy().hasHeightForWidth());
        label_5->setSizePolicy(sizePolicy1);

        gridLayout->addWidget(label_5, 1, 5, 1, 1);

        labelOffset = new QLabel(PanelScanPattern);
        labelOffset->setObjectName(QString::fromUtf8("labelOffset"));
        labelOffset->setMargin(0);

        gridLayout->addWidget(labelOffset, 4, 0, 1, 1);

        doubleSpinBoxPixelSizeZ = new QDoubleSpinBox(PanelScanPattern);
        doubleSpinBoxPixelSizeZ->setObjectName(QString::fromUtf8("doubleSpinBoxPixelSizeZ"));
        doubleSpinBoxPixelSizeZ->setEnabled(false);
        doubleSpinBoxPixelSizeZ->setMinimum(0.010000000000000);
        doubleSpinBoxPixelSizeZ->setSingleStep(0.010000000000000);

        gridLayout->addWidget(doubleSpinBoxPixelSizeZ, 3, 3, 1, 1);

        doubleSpinBoxFovY = new QDoubleSpinBox(PanelScanPattern);
        doubleSpinBoxFovY->setObjectName(QString::fromUtf8("doubleSpinBoxFovY"));
        doubleSpinBoxFovY->setDecimals(3);
        doubleSpinBoxFovY->setMinimum(0.001000000000000);
        doubleSpinBoxFovY->setMaximum(20.000000000000000);
        doubleSpinBoxFovY->setSingleStep(0.001000000000000);

        gridLayout->addWidget(doubleSpinBoxFovY, 2, 2, 1, 1);

        label_6 = new QLabel(PanelScanPattern);
        label_6->setObjectName(QString::fromUtf8("label_6"));
        label_6->setMargin(0);

        gridLayout->addWidget(label_6, 2, 0, 1, 1);

        spinBoxSizeZ = new QSpinBox(PanelScanPattern);
        spinBoxSizeZ->setObjectName(QString::fromUtf8("spinBoxSizeZ"));
        spinBoxSizeZ->setEnabled(false);
        spinBoxSizeZ->setMinimumSize(QSize(48, 0));
        spinBoxSizeZ->setReadOnly(true);
        spinBoxSizeZ->setMinimum(1);
        spinBoxSizeZ->setMaximum(2048);
        spinBoxSizeZ->setValue(1024);

        gridLayout->addWidget(spinBoxSizeZ, 1, 3, 1, 1);

        label_3 = new QLabel(PanelScanPattern);
        label_3->setObjectName(QString::fromUtf8("label_3"));
        label_3->setAlignment(Qt::AlignCenter);

        gridLayout->addWidget(label_3, 0, 3, 1, 1);

        label_9 = new QLabel(PanelScanPattern);
        label_9->setObjectName(QString::fromUtf8("label_9"));

        gridLayout->addWidget(label_9, 3, 5, 1, 1);

        doubleSpinBoxFovX = new QDoubleSpinBox(PanelScanPattern);
        doubleSpinBoxFovX->setObjectName(QString::fromUtf8("doubleSpinBoxFovX"));
        doubleSpinBoxFovX->setDecimals(3);
        doubleSpinBoxFovX->setMinimum(0.001000000000000);
        doubleSpinBoxFovX->setMaximum(20.000000000000000);
        doubleSpinBoxFovX->setSingleStep(0.001000000000000);

        gridLayout->addWidget(doubleSpinBoxFovX, 2, 1, 1, 1);

        spinBoxSizeX = new QSpinBox(PanelScanPattern);
        spinBoxSizeX->setObjectName(QString::fromUtf8("spinBoxSizeX"));
        spinBoxSizeX->setMinimumSize(QSize(48, 0));
        spinBoxSizeX->setMinimum(1);
        spinBoxSizeX->setMaximum(5000);
        spinBoxSizeX->setValue(1024);

        gridLayout->addWidget(spinBoxSizeX, 1, 1, 1, 1);

        label_8 = new QLabel(PanelScanPattern);
        label_8->setObjectName(QString::fromUtf8("label_8"));

        gridLayout->addWidget(label_8, 3, 0, 1, 1);

        doubleSpinBoxPixelSizeY = new QDoubleSpinBox(PanelScanPattern);
        doubleSpinBoxPixelSizeY->setObjectName(QString::fromUtf8("doubleSpinBoxPixelSizeY"));
        doubleSpinBoxPixelSizeY->setEnabled(false);
        doubleSpinBoxPixelSizeY->setMinimum(0.000000000000000);
        doubleSpinBoxPixelSizeY->setSingleStep(0.010000000000000);

        gridLayout->addWidget(doubleSpinBoxPixelSizeY, 3, 2, 1, 1);

        labelOffset_2 = new QLabel(PanelScanPattern);
        labelOffset_2->setObjectName(QString::fromUtf8("labelOffset_2"));
        labelOffset_2->setMargin(0);

        gridLayout->addWidget(labelOffset_2, 5, 0, 1, 1);

        spinBoxSizeY = new QSpinBox(PanelScanPattern);
        spinBoxSizeY->setObjectName(QString::fromUtf8("spinBoxSizeY"));
        spinBoxSizeY->setMinimumSize(QSize(48, 0));
        spinBoxSizeY->setMinimum(1);
        spinBoxSizeY->setMaximum(999900);
        spinBoxSizeY->setValue(16834);

        gridLayout->addWidget(spinBoxSizeY, 1, 2, 1, 1);

        doubleSpinBoxFovZ = new QDoubleSpinBox(PanelScanPattern);
        doubleSpinBoxFovZ->setObjectName(QString::fromUtf8("doubleSpinBoxFovZ"));
        doubleSpinBoxFovZ->setEnabled(false);
        doubleSpinBoxFovZ->setDecimals(3);
        doubleSpinBoxFovZ->setMinimum(0.000000000000000);
        doubleSpinBoxFovZ->setMaximum(20.000000000000000);
        doubleSpinBoxFovZ->setSingleStep(0.010000000000000);

        gridLayout->addWidget(doubleSpinBoxFovZ, 2, 3, 1, 1);

        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        horizontalLayout->setContentsMargins(-1, 0, -1, -1);
        checkBoxFixedPixelSize = new QCheckBox(PanelScanPattern);
        checkBoxFixedPixelSize->setObjectName(QString::fromUtf8("checkBoxFixedPixelSize"));

        horizontalLayout->addWidget(checkBoxFixedPixelSize);

        checkBoxScanY = new QCheckBox(PanelScanPattern);
        checkBoxScanY->setObjectName(QString::fromUtf8("checkBoxScanY"));

        horizontalLayout->addWidget(checkBoxScanY);

        checkBox2ndAngle = new QCheckBox(PanelScanPattern);
        checkBox2ndAngle->setObjectName(QString::fromUtf8("checkBox2ndAngle"));

        horizontalLayout->addWidget(checkBox2ndAngle);


        gridLayout->addLayout(horizontalLayout, 6, 1, 1, 5);

        label_4 = new QLabel(PanelScanPattern);
        label_4->setObjectName(QString::fromUtf8("label_4"));

        gridLayout->addWidget(label_4, 1, 0, 1, 1);

        labelY = new QLabel(PanelScanPattern);
        labelY->setObjectName(QString::fromUtf8("labelY"));
        labelY->setAlignment(Qt::AlignCenter);

        gridLayout->addWidget(labelY, 0, 2, 1, 1);

        labelX = new QLabel(PanelScanPattern);
        labelX->setObjectName(QString::fromUtf8("labelX"));
        labelX->setAlignment(Qt::AlignCenter);

        gridLayout->addWidget(labelX, 0, 1, 1, 1);

        horizontalLayout_3 = new QHBoxLayout();
        horizontalLayout_3->setObjectName(QString::fromUtf8("horizontalLayout_3"));
        horizontalLayout_3->setContentsMargins(-1, 0, -1, -1);
        checkBoxAutoStop3D = new QCheckBox(PanelScanPattern);
        checkBoxAutoStop3D->setObjectName(QString::fromUtf8("checkBoxAutoStop3D"));
        checkBoxAutoStop3D->setChecked(true);

        horizontalLayout_3->addWidget(checkBoxAutoStop3D);

        checkBoxAngiogram = new QCheckBox(PanelScanPattern);
        checkBoxAngiogram->setObjectName(QString::fromUtf8("checkBoxAngiogram"));

        horizontalLayout_3->addWidget(checkBoxAngiogram);


        gridLayout->addLayout(horizontalLayout_3, 8, 1, 1, 5);

        labelX2 = new QLabel(PanelScanPattern);
        labelX2->setObjectName(QString::fromUtf8("labelX2"));
        labelX2->setAlignment(Qt::AlignCenter);

        gridLayout->addWidget(labelX2, 0, 4, 1, 1);

        spinBoxSizeX2 = new QSpinBox(PanelScanPattern);
        spinBoxSizeX2->setObjectName(QString::fromUtf8("spinBoxSizeX2"));
        spinBoxSizeX2->setMinimumSize(QSize(48, 0));
        spinBoxSizeX2->setMinimum(1);
        spinBoxSizeX2->setMaximum(5000);
        spinBoxSizeX2->setValue(1024);

        gridLayout->addWidget(spinBoxSizeX2, 1, 4, 1, 1);

        doubleSpinBoxFovX2 = new QDoubleSpinBox(PanelScanPattern);
        doubleSpinBoxFovX2->setObjectName(QString::fromUtf8("doubleSpinBoxFovX2"));
        doubleSpinBoxFovX2->setDecimals(3);
        doubleSpinBoxFovX2->setMinimum(0.001000000000000);
        doubleSpinBoxFovX2->setMaximum(20.000000000000000);
        doubleSpinBoxFovX2->setSingleStep(0.001000000000000);

        gridLayout->addWidget(doubleSpinBoxFovX2, 2, 4, 1, 1);

        doubleSpinBoxPixelSizeX2 = new QDoubleSpinBox(PanelScanPattern);
        doubleSpinBoxPixelSizeX2->setObjectName(QString::fromUtf8("doubleSpinBoxPixelSizeX2"));
        doubleSpinBoxPixelSizeX2->setEnabled(false);
        doubleSpinBoxPixelSizeX2->setMinimum(0.000000000000000);
        doubleSpinBoxPixelSizeX2->setSingleStep(0.010000000000000);

        gridLayout->addWidget(doubleSpinBoxPixelSizeX2, 3, 4, 1, 1);


        retranslateUi(PanelScanPattern);
        QObject::connect(checkBoxFixedPixelSize, SIGNAL(toggled(bool)), doubleSpinBoxPixelSizeX, SLOT(setEnabled(bool)));
        QObject::connect(checkBoxFixedPixelSize, SIGNAL(toggled(bool)), doubleSpinBoxPixelSizeY, SLOT(setEnabled(bool)));
        QObject::connect(spinBoxSizeX, SIGNAL(valueChanged(int)), PanelScanPattern, SLOT(OnSpinBoxSize(int)));
        QObject::connect(spinBoxSizeY, SIGNAL(valueChanged(int)), PanelScanPattern, SLOT(OnSpinBoxSize(int)));
        QObject::connect(spinBoxSizeZ, SIGNAL(valueChanged(int)), PanelScanPattern, SLOT(OnSpinBoxSize(int)));
        QObject::connect(doubleSpinBoxFovX, SIGNAL(valueChanged(double)), PanelScanPattern, SLOT(OnSpinBoxFOV(double)));
        QObject::connect(doubleSpinBoxFovY, SIGNAL(valueChanged(double)), PanelScanPattern, SLOT(OnSpinBoxFOV(double)));
        QObject::connect(doubleSpinBoxFovZ, SIGNAL(valueChanged(double)), PanelScanPattern, SLOT(OnSpinBoxFOV(double)));
        QObject::connect(doubleSpinBoxPixelSizeX, SIGNAL(valueChanged(double)), PanelScanPattern, SLOT(OnSpinBoxPixelSize(double)));
        QObject::connect(doubleSpinBoxPixelSizeY, SIGNAL(valueChanged(double)), PanelScanPattern, SLOT(OnSpinBoxPixelSize(double)));
        QObject::connect(doubleSpinBoxPixelSizeZ, SIGNAL(valueChanged(double)), PanelScanPattern, SLOT(OnSpinBoxPixelSize(double)));
        QObject::connect(checkBoxFixedPixelSize, SIGNAL(toggled(bool)), doubleSpinBoxFovX, SLOT(setDisabled(bool)));
        QObject::connect(checkBoxFixedPixelSize, SIGNAL(toggled(bool)), doubleSpinBoxFovY, SLOT(setDisabled(bool)));
        QObject::connect(checkBox2ndAngle, SIGNAL(toggled(bool)), doubleSpinBoxPixelSizeX2, SLOT(setVisible(bool)));
        QObject::connect(checkBox2ndAngle, SIGNAL(toggled(bool)), doubleSpinBoxFovX2, SLOT(setVisible(bool)));
        QObject::connect(checkBox2ndAngle, SIGNAL(toggled(bool)), spinBoxSizeX2, SLOT(setVisible(bool)));
        QObject::connect(checkBox2ndAngle, SIGNAL(toggled(bool)), labelX2, SLOT(setVisible(bool)));
        QObject::connect(spinBoxSizeX2, SIGNAL(valueChanged(int)), PanelScanPattern, SLOT(OnSpinBoxSize(int)));
        QObject::connect(doubleSpinBoxPixelSizeX2, SIGNAL(valueChanged(double)), PanelScanPattern, SLOT(OnSpinBoxPixelSize(double)));
        QObject::connect(doubleSpinBoxFovX2, SIGNAL(valueChanged(double)), PanelScanPattern, SLOT(OnSpinBoxFOV(double)));

        QMetaObject::connectSlotsByName(PanelScanPattern);
    } // setupUi

    void retranslateUi(QWidget *PanelScanPattern)
    {
        PanelScanPattern->setWindowTitle(QCoreApplication::translate("PanelScanPattern", "Form", nullptr));
        doubleSpinBoxOffsetY->setPrefix(QCoreApplication::translate("PanelScanPattern", "Y: ", nullptr));
        label_10->setText(QCoreApplication::translate("PanelScanPattern", "mm", nullptr));
        doubleSpinBoxOffsetX->setPrefix(QCoreApplication::translate("PanelScanPattern", "X: ", nullptr));
        spinBoxExtraLinesA->setPrefix(QCoreApplication::translate("PanelScanPattern", "A: ", nullptr));
        spinBoxExtraLinesB->setPrefix(QCoreApplication::translate("PanelScanPattern", "B: ", nullptr));
        label_11->setText(QString());
        label_7->setText(QCoreApplication::translate("PanelScanPattern", "mm", nullptr));
        label_5->setText(QCoreApplication::translate("PanelScanPattern", "pixel", nullptr));
        labelOffset->setText(QCoreApplication::translate("PanelScanPattern", "Offset", nullptr));
        label_6->setText(QCoreApplication::translate("PanelScanPattern", "FOV", nullptr));
        label_3->setText(QCoreApplication::translate("PanelScanPattern", "Z", nullptr));
        label_9->setText(QCoreApplication::translate("PanelScanPattern", "\302\265m", nullptr));
        label_8->setText(QCoreApplication::translate("PanelScanPattern", "Pixel Size", nullptr));
        labelOffset_2->setText(QCoreApplication::translate("PanelScanPattern", "Extra Lines", nullptr));
        checkBoxFixedPixelSize->setText(QCoreApplication::translate("PanelScanPattern", "Fixed pixel size", nullptr));
        checkBoxScanY->setText(QCoreApplication::translate("PanelScanPattern", "Scan Y", nullptr));
        checkBox2ndAngle->setText(QCoreApplication::translate("PanelScanPattern", "2nd Angle", nullptr));
        label_4->setText(QCoreApplication::translate("PanelScanPattern", "Size", nullptr));
        labelY->setText(QCoreApplication::translate("PanelScanPattern", "Y", nullptr));
        labelX->setText(QCoreApplication::translate("PanelScanPattern", "X", nullptr));
        checkBoxAutoStop3D->setText(QCoreApplication::translate("PanelScanPattern", "Auto stop 3D scan", nullptr));
        checkBoxAngiogram->setText(QCoreApplication::translate("PanelScanPattern", "Angiogram", nullptr));
        labelX2->setText(QCoreApplication::translate("PanelScanPattern", "2nd Angle X", nullptr));
    } // retranslateUi

};

namespace Ui {
    class PanelScanPattern: public Ui_PanelScanPattern {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_PANELSCANPATTERN_H

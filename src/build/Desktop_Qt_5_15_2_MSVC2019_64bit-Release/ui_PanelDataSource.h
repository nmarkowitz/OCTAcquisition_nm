/********************************************************************************
** Form generated from reading UI file 'PanelDataSource.ui'
**
** Created by: Qt User Interface Compiler version 5.15.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_PANELDATASOURCE_H
#define UI_PANELDATASOURCE_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_PanelDataSource
{
public:
    QVBoxLayout *verticalLayout;
    QComboBox *comboBoxDataSource;
    QWidget *widgetCameraSettings;
    QGridLayout *gridLayout;
    QSpacerItem *horizontalSpacer0;
    QCheckBox *checkBoxExternalTrigger;
    QCheckBox *checkBoxCamera0;
    QCheckBox *checkBoxCombinedOutputOnly;
    QCheckBox *checkBoxCamera1;

    void setupUi(QFrame *PanelDataSource)
    {
        if (PanelDataSource->objectName().isEmpty())
            PanelDataSource->setObjectName(QString::fromUtf8("PanelDataSource"));
        PanelDataSource->resize(324, 82);
        PanelDataSource->setFrameShape(QFrame::NoFrame);
        PanelDataSource->setFrameShadow(QFrame::Raised);
        verticalLayout = new QVBoxLayout(PanelDataSource);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        verticalLayout->setSizeConstraint(QLayout::SetDefaultConstraint);
        verticalLayout->setContentsMargins(-1, 4, -1, 4);
        comboBoxDataSource = new QComboBox(PanelDataSource);
        comboBoxDataSource->addItem(QString());
        comboBoxDataSource->addItem(QString());
        comboBoxDataSource->addItem(QString());
        comboBoxDataSource->addItem(QString());
        comboBoxDataSource->addItem(QString());
        comboBoxDataSource->addItem(QString());
        comboBoxDataSource->setObjectName(QString::fromUtf8("comboBoxDataSource"));
        QSizePolicy sizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Fixed);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(comboBoxDataSource->sizePolicy().hasHeightForWidth());
        comboBoxDataSource->setSizePolicy(sizePolicy);

        verticalLayout->addWidget(comboBoxDataSource);

        widgetCameraSettings = new QWidget(PanelDataSource);
        widgetCameraSettings->setObjectName(QString::fromUtf8("widgetCameraSettings"));
        gridLayout = new QGridLayout(widgetCameraSettings);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        gridLayout->setContentsMargins(0, 0, 0, 0);
        horizontalSpacer0 = new QSpacerItem(0, 0, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout->addItem(horizontalSpacer0, 0, 4, 1, 1);

        checkBoxExternalTrigger = new QCheckBox(widgetCameraSettings);
        checkBoxExternalTrigger->setObjectName(QString::fromUtf8("checkBoxExternalTrigger"));

        gridLayout->addWidget(checkBoxExternalTrigger, 0, 3, 1, 1);

        checkBoxCamera0 = new QCheckBox(widgetCameraSettings);
        checkBoxCamera0->setObjectName(QString::fromUtf8("checkBoxCamera0"));

        gridLayout->addWidget(checkBoxCamera0, 0, 0, 1, 1);

        checkBoxCombinedOutputOnly = new QCheckBox(widgetCameraSettings);
        checkBoxCombinedOutputOnly->setObjectName(QString::fromUtf8("checkBoxCombinedOutputOnly"));

        gridLayout->addWidget(checkBoxCombinedOutputOnly, 1, 0, 1, 3);

        checkBoxCamera1 = new QCheckBox(widgetCameraSettings);
        checkBoxCamera1->setObjectName(QString::fromUtf8("checkBoxCamera1"));

        gridLayout->addWidget(checkBoxCamera1, 0, 1, 1, 2);


        verticalLayout->addWidget(widgetCameraSettings);


        retranslateUi(PanelDataSource);

        QMetaObject::connectSlotsByName(PanelDataSource);
    } // setupUi

    void retranslateUi(QFrame *PanelDataSource)
    {
        PanelDataSource->setWindowTitle(QCoreApplication::translate("PanelDataSource", "Frame", nullptr));
        comboBoxDataSource->setItemText(0, QCoreApplication::translate("PanelDataSource", "Imaq", nullptr));
        comboBoxDataSource->setItemText(1, QCoreApplication::translate("PanelDataSource", "Imaq 2", nullptr));
        comboBoxDataSource->setItemText(2, QCoreApplication::translate("PanelDataSource", "Dual Camera", nullptr));
        comboBoxDataSource->setItemText(3, QCoreApplication::translate("PanelDataSource", "Dual Camera Monkey", nullptr));
        comboBoxDataSource->setItemText(4, QCoreApplication::translate("PanelDataSource", "Swept Source Digitizer", nullptr));
        comboBoxDataSource->setItemText(5, QCoreApplication::translate("PanelDataSource", "Telesto2", nullptr));

        checkBoxExternalTrigger->setText(QCoreApplication::translate("PanelDataSource", "External trigger", nullptr));
        checkBoxCamera0->setText(QCoreApplication::translate("PanelDataSource", "Camera 1", nullptr));
        checkBoxCombinedOutputOnly->setText(QCoreApplication::translate("PanelDataSource", "Output combined signals only", nullptr));
        checkBoxCamera1->setText(QCoreApplication::translate("PanelDataSource", "Camera 2", nullptr));
    } // retranslateUi

};

namespace Ui {
    class PanelDataSource: public Ui_PanelDataSource {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_PANELDATASOURCE_H

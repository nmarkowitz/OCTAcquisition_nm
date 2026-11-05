/********************************************************************************
** Form generated from reading UI file 'PanelProcessing.ui'
**
** Created by: Qt User Interface Compiler version 5.15.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_PANELPROCESSING_H
#define UI_PANELPROCESSING_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QSlider>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_PanelProcessing
{
public:
    QVBoxLayout *verticalLayout_2;
    QCheckBox *checkBoxImageFieldCorrection;
    QCheckBox *checkBoxUndersamplingFilter;
    QCheckBox *checkBoxAutocorrelationCompensation;
    QCheckBox *checkBoxSpectralShaping;
    QCheckBox *checkBoxAlineJitterCorrection;
    QGroupBox *groupBoxDispersion;
    QVBoxLayout *verticalLayout;
    QHBoxLayout *horizontalLayout;
    QRadioButton *radioButtonDispersionLinear;
    QRadioButton *radioButtonDispersionCubic;
    QSpacerItem *horizontalSpacer;
    QHBoxLayout *horizontalLayout_2;
    QLabel *label;
    QSlider *horizontalSliderDispersionFactor;
    QLineEdit *lineEditDispersionFactor;
    QHBoxLayout *horizontalLayout_3;
    QLabel *labelApodizationWindow;
    QComboBox *comboBoxApodizationWindow;
    QSpacerItem *horizontalSpacer_3;
    QSpacerItem *verticalSpacer;

    void setupUi(QWidget *PanelProcessing)
    {
        if (PanelProcessing->objectName().isEmpty())
            PanelProcessing->setObjectName(QString::fromUtf8("PanelProcessing"));
        PanelProcessing->resize(284, 247);
        verticalLayout_2 = new QVBoxLayout(PanelProcessing);
        verticalLayout_2->setObjectName(QString::fromUtf8("verticalLayout_2"));
        verticalLayout_2->setSizeConstraint(QLayout::SetFixedSize);
        verticalLayout_2->setContentsMargins(12, -1, 12, -1);
        checkBoxImageFieldCorrection = new QCheckBox(PanelProcessing);
        checkBoxImageFieldCorrection->setObjectName(QString::fromUtf8("checkBoxImageFieldCorrection"));

        verticalLayout_2->addWidget(checkBoxImageFieldCorrection);

        checkBoxUndersamplingFilter = new QCheckBox(PanelProcessing);
        checkBoxUndersamplingFilter->setObjectName(QString::fromUtf8("checkBoxUndersamplingFilter"));

        verticalLayout_2->addWidget(checkBoxUndersamplingFilter);

        checkBoxAutocorrelationCompensation = new QCheckBox(PanelProcessing);
        checkBoxAutocorrelationCompensation->setObjectName(QString::fromUtf8("checkBoxAutocorrelationCompensation"));

        verticalLayout_2->addWidget(checkBoxAutocorrelationCompensation);

        checkBoxSpectralShaping = new QCheckBox(PanelProcessing);
        checkBoxSpectralShaping->setObjectName(QString::fromUtf8("checkBoxSpectralShaping"));

        verticalLayout_2->addWidget(checkBoxSpectralShaping);

        checkBoxAlineJitterCorrection = new QCheckBox(PanelProcessing);
        checkBoxAlineJitterCorrection->setObjectName(QString::fromUtf8("checkBoxAlineJitterCorrection"));

        verticalLayout_2->addWidget(checkBoxAlineJitterCorrection);

        groupBoxDispersion = new QGroupBox(PanelProcessing);
        groupBoxDispersion->setObjectName(QString::fromUtf8("groupBoxDispersion"));
        verticalLayout = new QVBoxLayout(groupBoxDispersion);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        radioButtonDispersionLinear = new QRadioButton(groupBoxDispersion);
        radioButtonDispersionLinear->setObjectName(QString::fromUtf8("radioButtonDispersionLinear"));
        radioButtonDispersionLinear->setChecked(true);

        horizontalLayout->addWidget(radioButtonDispersionLinear);

        radioButtonDispersionCubic = new QRadioButton(groupBoxDispersion);
        radioButtonDispersionCubic->setObjectName(QString::fromUtf8("radioButtonDispersionCubic"));
        radioButtonDispersionCubic->setChecked(false);

        horizontalLayout->addWidget(radioButtonDispersionCubic);

        horizontalSpacer = new QSpacerItem(5, 5, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer);


        verticalLayout->addLayout(horizontalLayout);

        horizontalLayout_2 = new QHBoxLayout();
        horizontalLayout_2->setObjectName(QString::fromUtf8("horizontalLayout_2"));
        label = new QLabel(groupBoxDispersion);
        label->setObjectName(QString::fromUtf8("label"));

        horizontalLayout_2->addWidget(label);

        horizontalSliderDispersionFactor = new QSlider(groupBoxDispersion);
        horizontalSliderDispersionFactor->setObjectName(QString::fromUtf8("horizontalSliderDispersionFactor"));
        horizontalSliderDispersionFactor->setMinimum(-1000);
        horizontalSliderDispersionFactor->setMaximum(1000);
        horizontalSliderDispersionFactor->setValue(0);
        horizontalSliderDispersionFactor->setOrientation(Qt::Horizontal);

        horizontalLayout_2->addWidget(horizontalSliderDispersionFactor);

        lineEditDispersionFactor = new QLineEdit(groupBoxDispersion);
        lineEditDispersionFactor->setObjectName(QString::fromUtf8("lineEditDispersionFactor"));
        lineEditDispersionFactor->setMaximumSize(QSize(60, 16777215));

        horizontalLayout_2->addWidget(lineEditDispersionFactor);


        verticalLayout->addLayout(horizontalLayout_2);


        verticalLayout_2->addWidget(groupBoxDispersion);

        horizontalLayout_3 = new QHBoxLayout();
        horizontalLayout_3->setObjectName(QString::fromUtf8("horizontalLayout_3"));
        labelApodizationWindow = new QLabel(PanelProcessing);
        labelApodizationWindow->setObjectName(QString::fromUtf8("labelApodizationWindow"));

        horizontalLayout_3->addWidget(labelApodizationWindow);

        comboBoxApodizationWindow = new QComboBox(PanelProcessing);
        comboBoxApodizationWindow->addItem(QString());
        comboBoxApodizationWindow->addItem(QString());
        comboBoxApodizationWindow->setObjectName(QString::fromUtf8("comboBoxApodizationWindow"));

        horizontalLayout_3->addWidget(comboBoxApodizationWindow);

        horizontalSpacer_3 = new QSpacerItem(5, 5, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_3->addItem(horizontalSpacer_3);


        verticalLayout_2->addLayout(horizontalLayout_3);

        verticalSpacer = new QSpacerItem(1, 1, QSizePolicy::Minimum, QSizePolicy::Expanding);

        verticalLayout_2->addItem(verticalSpacer);


        retranslateUi(PanelProcessing);
        QObject::connect(horizontalSliderDispersionFactor, SIGNAL(valueChanged(int)), PanelProcessing, SLOT(OnSliderDispersionFactor(int)));
        QObject::connect(lineEditDispersionFactor, SIGNAL(textChanged(QString)), PanelProcessing, SLOT(OnLineEditDispersionFactor(QString)));
        QObject::connect(checkBoxSpectralShaping, SIGNAL(toggled(bool)), labelApodizationWindow, SLOT(setEnabled(bool)));
        QObject::connect(checkBoxSpectralShaping, SIGNAL(toggled(bool)), comboBoxApodizationWindow, SLOT(setEnabled(bool)));

        QMetaObject::connectSlotsByName(PanelProcessing);
    } // setupUi

    void retranslateUi(QWidget *PanelProcessing)
    {
        PanelProcessing->setWindowTitle(QCoreApplication::translate("PanelProcessing", "Form", nullptr));
        checkBoxImageFieldCorrection->setText(QCoreApplication::translate("PanelProcessing", "Image Field Correction", nullptr));
        checkBoxUndersamplingFilter->setText(QCoreApplication::translate("PanelProcessing", "Undersampling Filter", nullptr));
        checkBoxAutocorrelationCompensation->setText(QCoreApplication::translate("PanelProcessing", "Autocorrelation Compensation", nullptr));
        checkBoxSpectralShaping->setText(QCoreApplication::translate("PanelProcessing", "Spectral Shaping", nullptr));
        checkBoxAlineJitterCorrection->setText(QCoreApplication::translate("PanelProcessing", "A-line Jitter Correction", nullptr));
#if QT_CONFIG(tooltip)
        checkBoxAlineJitterCorrection->setToolTip(QCoreApplication::translate("PanelProcessing", "Realign A-lines that start 1-3 samples late before reconstruction. Raw spectral files are saved unchanged.", nullptr));
#endif // QT_CONFIG(tooltip)
        groupBoxDispersion->setTitle(QCoreApplication::translate("PanelProcessing", "Dispersion Compensation", nullptr));
        radioButtonDispersionLinear->setText(QCoreApplication::translate("PanelProcessing", "Linear", nullptr));
        radioButtonDispersionCubic->setText(QCoreApplication::translate("PanelProcessing", "Cubic", nullptr));
        label->setText(QCoreApplication::translate("PanelProcessing", "Dispersion Factor", nullptr));
        labelApodizationWindow->setText(QCoreApplication::translate("PanelProcessing", "Apodization Window", nullptr));
        comboBoxApodizationWindow->setItemText(0, QCoreApplication::translate("PanelProcessing", "Gaussian", nullptr));
        comboBoxApodizationWindow->setItemText(1, QCoreApplication::translate("PanelProcessing", "Hanning", nullptr));

    } // retranslateUi

};

namespace Ui {
    class PanelProcessing: public Ui_PanelProcessing {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_PANELPROCESSING_H

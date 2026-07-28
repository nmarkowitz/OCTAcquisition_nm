/********************************************************************************
** Form generated from reading UI file 'WidgetOneDView.ui'
**
** Created by: Qt User Interface Compiler version 5.15.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_WIDGETONEDVIEW_H
#define UI_WIDGETONEDVIEW_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include "qcustomplot.h"

QT_BEGIN_NAMESPACE

class Ui_WidgetOneDView
{
public:
    QVBoxLayout *verticalLayout_2;
    QFrame *framePlot;
    QVBoxLayout *verticalLayout;
    QCustomPlot *widgetPlot;
    QFrame *frame;
    QHBoxLayout *horizontalLayout;
    QCheckBox *checkBoxSpectrum;
    QLineEdit *lineEditSpectralRange;
    QSpacerItem *horizontalSpacer_3;
    QCheckBox *checkBoxProfile;
    QLineEdit *lineEditProcessedRange;
    QSpacerItem *horizontalSpacer_2;
    QPushButton *pushButton;

    void setupUi(QFrame *WidgetOneDView)
    {
        if (WidgetOneDView->objectName().isEmpty())
            WidgetOneDView->setObjectName(QString::fromUtf8("WidgetOneDView"));
        WidgetOneDView->resize(772, 403);
        WidgetOneDView->setStyleSheet(QString::fromUtf8(""));
        WidgetOneDView->setFrameShape(QFrame::NoFrame);
        WidgetOneDView->setFrameShadow(QFrame::Raised);
        verticalLayout_2 = new QVBoxLayout(WidgetOneDView);
        verticalLayout_2->setSpacing(0);
        verticalLayout_2->setObjectName(QString::fromUtf8("verticalLayout_2"));
        verticalLayout_2->setContentsMargins(0, 0, 0, 0);
        framePlot = new QFrame(WidgetOneDView);
        framePlot->setObjectName(QString::fromUtf8("framePlot"));
        QSizePolicy sizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(1);
        sizePolicy.setHeightForWidth(framePlot->sizePolicy().hasHeightForWidth());
        framePlot->setSizePolicy(sizePolicy);
        framePlot->setStyleSheet(QString::fromUtf8("background: white;"));
        framePlot->setFrameShape(QFrame::NoFrame);
        framePlot->setFrameShadow(QFrame::Raised);
        verticalLayout = new QVBoxLayout(framePlot);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        verticalLayout->setContentsMargins(10, 10, 10, 10);
        widgetPlot = new QCustomPlot(framePlot);
        widgetPlot->setObjectName(QString::fromUtf8("widgetPlot"));
        sizePolicy.setHeightForWidth(widgetPlot->sizePolicy().hasHeightForWidth());
        widgetPlot->setSizePolicy(sizePolicy);

        verticalLayout->addWidget(widgetPlot);


        verticalLayout_2->addWidget(framePlot);

        frame = new QFrame(WidgetOneDView);
        frame->setObjectName(QString::fromUtf8("frame"));
        QSizePolicy sizePolicy1(QSizePolicy::Preferred, QSizePolicy::Preferred);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(frame->sizePolicy().hasHeightForWidth());
        frame->setSizePolicy(sizePolicy1);
        frame->setMinimumSize(QSize(0, 0));
        frame->setFrameShape(QFrame::Panel);
        frame->setFrameShadow(QFrame::Raised);
        horizontalLayout = new QHBoxLayout(frame);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        checkBoxSpectrum = new QCheckBox(frame);
        checkBoxSpectrum->setObjectName(QString::fromUtf8("checkBoxSpectrum"));
        checkBoxSpectrum->setChecked(true);

        horizontalLayout->addWidget(checkBoxSpectrum);

        lineEditSpectralRange = new QLineEdit(frame);
        lineEditSpectralRange->setObjectName(QString::fromUtf8("lineEditSpectralRange"));
        lineEditSpectralRange->setMaximumSize(QSize(80, 16777215));

        horizontalLayout->addWidget(lineEditSpectralRange);

        horizontalSpacer_3 = new QSpacerItem(15, 5, QSizePolicy::Fixed, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer_3);

        checkBoxProfile = new QCheckBox(frame);
        checkBoxProfile->setObjectName(QString::fromUtf8("checkBoxProfile"));
        checkBoxProfile->setChecked(true);

        horizontalLayout->addWidget(checkBoxProfile);

        lineEditProcessedRange = new QLineEdit(frame);
        lineEditProcessedRange->setObjectName(QString::fromUtf8("lineEditProcessedRange"));
        lineEditProcessedRange->setMaximumSize(QSize(80, 16777215));

        horizontalLayout->addWidget(lineEditProcessedRange);

        horizontalSpacer_2 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer_2);

        pushButton = new QPushButton(frame);
        pushButton->setObjectName(QString::fromUtf8("pushButton"));

        horizontalLayout->addWidget(pushButton);


        verticalLayout_2->addWidget(frame);


        retranslateUi(WidgetOneDView);
        QObject::connect(checkBoxSpectrum, SIGNAL(toggled(bool)), WidgetOneDView, SLOT(OnCheckBoxSpectrum(bool)));
        QObject::connect(checkBoxProfile, SIGNAL(toggled(bool)), WidgetOneDView, SLOT(OnCheckBoxProfile(bool)));
        QObject::connect(pushButton, SIGNAL(clicked()), WidgetOneDView, SLOT(OnButtonSaveScreenshot()));
        QObject::connect(lineEditSpectralRange, SIGNAL(returnPressed()), WidgetOneDView, SLOT(OnEditSpectralReturnPressed()));
        QObject::connect(lineEditProcessedRange, SIGNAL(returnPressed()), WidgetOneDView, SLOT(OnEditProcessedReturnPressed()));
        QObject::connect(checkBoxSpectrum, SIGNAL(toggled(bool)), lineEditSpectralRange, SLOT(setEnabled(bool)));
        QObject::connect(checkBoxProfile, SIGNAL(toggled(bool)), lineEditProcessedRange, SLOT(setEnabled(bool)));

        QMetaObject::connectSlotsByName(WidgetOneDView);
    } // setupUi

    void retranslateUi(QFrame *WidgetOneDView)
    {
        WidgetOneDView->setWindowTitle(QCoreApplication::translate("WidgetOneDView", "Frame", nullptr));
        checkBoxSpectrum->setText(QCoreApplication::translate("WidgetOneDView", "Spectral", nullptr));
        checkBoxProfile->setText(QCoreApplication::translate("WidgetOneDView", "Processed", nullptr));
        pushButton->setText(QCoreApplication::translate("WidgetOneDView", "Save Screenshot", nullptr));
    } // retranslateUi

};

namespace Ui {
    class WidgetOneDView: public Ui_WidgetOneDView {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_WIDGETONEDVIEW_H

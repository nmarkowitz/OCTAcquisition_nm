/********************************************************************************
** Form generated from reading UI file 'WidgetPhaseView.ui'
**
** Created by: Qt User Interface Compiler version 5.15.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_WIDGETPHASEVIEW_H
#define UI_WIDGETPHASEVIEW_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include "qcustomplot.h"

QT_BEGIN_NAMESPACE

class Ui_WidgetPhaseView
{
public:
    QHBoxLayout *horizontalLayout;
    QCustomPlot *widgetPlotX;
    QCustomPlot *widgetPlotY;

    void setupUi(QFrame *WidgetPhaseView)
    {
        if (WidgetPhaseView->objectName().isEmpty())
            WidgetPhaseView->setObjectName(QString::fromUtf8("WidgetPhaseView"));
        WidgetPhaseView->resize(462, 312);
        WidgetPhaseView->setStyleSheet(QString::fromUtf8("background:white;"));
        WidgetPhaseView->setFrameShape(QFrame::NoFrame);
        WidgetPhaseView->setFrameShadow(QFrame::Raised);
        horizontalLayout = new QHBoxLayout(WidgetPhaseView);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        horizontalLayout->setContentsMargins(15, 15, 15, 15);
        widgetPlotX = new QCustomPlot(WidgetPhaseView);
        widgetPlotX->setObjectName(QString::fromUtf8("widgetPlotX"));

        horizontalLayout->addWidget(widgetPlotX);

        widgetPlotY = new QCustomPlot(WidgetPhaseView);
        widgetPlotY->setObjectName(QString::fromUtf8("widgetPlotY"));

        horizontalLayout->addWidget(widgetPlotY);


        retranslateUi(WidgetPhaseView);

        QMetaObject::connectSlotsByName(WidgetPhaseView);
    } // setupUi

    void retranslateUi(QFrame *WidgetPhaseView)
    {
        WidgetPhaseView->setWindowTitle(QCoreApplication::translate("WidgetPhaseView", "Frame", nullptr));
    } // retranslateUi

};

namespace Ui {
    class WidgetPhaseView: public Ui_WidgetPhaseView {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_WIDGETPHASEVIEW_H

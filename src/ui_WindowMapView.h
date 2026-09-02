/********************************************************************************
** Form generated from reading UI file 'WindowMapView.ui'
**
** Created by: Qt User Interface Compiler version 5.15.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_WINDOWMAPVIEW_H
#define UI_WINDOWMAPVIEW_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QWidget>
#include "MapView.h"

QT_BEGIN_NAMESPACE

class Ui_WindowMapView
{
public:
    QHBoxLayout *horizontalLayout;
    MapView *widgetAip;
    MapView *widgetMip;

    void setupUi(QWidget *WindowMapView)
    {
        if (WindowMapView->objectName().isEmpty())
            WindowMapView->setObjectName(QString::fromUtf8("WindowMapView"));
        WindowMapView->resize(755, 406);
        horizontalLayout = new QHBoxLayout(WindowMapView);
        horizontalLayout->setSpacing(1);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        horizontalLayout->setContentsMargins(0, 0, 0, 0);
        widgetAip = new MapView(WindowMapView);
        widgetAip->setObjectName(QString::fromUtf8("widgetAip"));

        horizontalLayout->addWidget(widgetAip);

        widgetMip = new MapView(WindowMapView);
        widgetMip->setObjectName(QString::fromUtf8("widgetMip"));

        horizontalLayout->addWidget(widgetMip);


        retranslateUi(WindowMapView);

        QMetaObject::connectSlotsByName(WindowMapView);
    } // setupUi

    void retranslateUi(QWidget *WindowMapView)
    {
        WindowMapView->setWindowTitle(QCoreApplication::translate("WindowMapView", "Map View", nullptr));
    } // retranslateUi

};

namespace Ui {
    class WindowMapView: public Ui_WindowMapView {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_WINDOWMAPVIEW_H

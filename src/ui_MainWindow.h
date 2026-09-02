/********************************************************************************
** Form generated from reading UI file 'MainWindow.ui'
**
** Created by: Qt User Interface Compiler version 5.15.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_MAINWINDOW_H
#define UI_MAINWINDOW_H

#include <QtCore/QVariant>
#include <QtWidgets/QAction>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSlider>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QToolBar>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>
#include "RenderView.h"
#include "WidgetOneDView.h"
#include "WidgetPhaseView.h"
#include "WidgetToolBox.h"

QT_BEGIN_NAMESPACE

class Ui_MainWindow
{
public:
    QAction *actionMode1D;
    QAction *actionMode2D;
    QAction *actionMode3D;
    QAction *actionScan;
    QAction *actionStop;
    QAction *actionRecord;
    QAction *actionSettings;
    QAction *actionReference;
    QAction *actionResetView;
    QAction *actionCalibration;
    QAction *actionPlaneXZ;
    QAction *actionPlaneYZ;
    QAction *actionPlaneXY;
    QAction *actionFocus;
    QAction *actionDepthMeasurement;
    QAction *actionPhaseCorrection;
    QAction *actionShow1DView;
    QAction *actionExit;
    QAction *actionConnectServer;
    QAction *actionDisconnectServer;
    QAction *actionConnectFileServer;
    QAction *actionDisconnectFileServer;
    QWidget *centralWidget;
    QHBoxLayout *horizontalLayout;
    QWidget *widget;
    QVBoxLayout *verticalLayout;
    QFrame *frameTopBar;
    QHBoxLayout *horizontalLayout_3;
    QToolBar *toolbar;
    QFrame *widgetViewControls;
    QGridLayout *gridLayout;
    QCheckBox *checkBoxShow1DView;
    QCheckBox *checkBoxShowMIPView;
    QCheckBox *checkBoxNoPreview;
    QSpacerItem *horizontalSpacer_2;
    QToolBar *toolbar2;
    WidgetOneDView *widget1DView;
    WidgetPhaseView *widgetPhaseView;
    RenderView *widgetView;
    QFrame *frameBottomBar;
    QHBoxLayout *horizontalLayout_4;
    QWidget *widget_2;
    QHBoxLayout *horizontalLayout_5;
    QLabel *label;
    QLineEdit *lineEditWindowMin;
    QLineEdit *lineEditWindowMax;
    QSpacerItem *horizontalSpacer;
    QFrame *frame3DViewControls;
    QHBoxLayout *horizontalLayout_2;
    QToolButton *toolButtonPlaneXZ;
    QToolButton *toolButtonPlaneYZ;
    QToolButton *toolButtonPlaneXY;
    QSlider *sliderSliceNumber;
    QSpinBox *spinBoxSliceNumber;
    QScrollArea *scrollAreaToolBox;
    WidgetToolBox *widgetToolBox;
    QMenuBar *menuBar;
    QMenu *menuFile;
    QMenu *menuOperation;
    QMenu *menuView;
    QToolBar *mainToolBar;
    QStatusBar *statusBar;

    void setupUi(QMainWindow *MainWindow)
    {
        if (MainWindow->objectName().isEmpty())
            MainWindow->setObjectName(QString::fromUtf8("MainWindow"));
        MainWindow->resize(1158, 889);
        MainWindow->setIconSize(QSize(48, 32));
        MainWindow->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        MainWindow->setAnimated(true);
        actionMode1D = new QAction(MainWindow);
        actionMode1D->setObjectName(QString::fromUtf8("actionMode1D"));
        actionMode1D->setCheckable(true);
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/resource/icons/1d.png"), QSize(), QIcon::Normal, QIcon::Off);
        actionMode1D->setIcon(icon);
        actionMode2D = new QAction(MainWindow);
        actionMode2D->setObjectName(QString::fromUtf8("actionMode2D"));
        actionMode2D->setCheckable(true);
        QIcon icon1;
        icon1.addFile(QString::fromUtf8(":/resource/icons/2d.png"), QSize(), QIcon::Normal, QIcon::Off);
        actionMode2D->setIcon(icon1);
        actionMode3D = new QAction(MainWindow);
        actionMode3D->setObjectName(QString::fromUtf8("actionMode3D"));
        actionMode3D->setCheckable(true);
        QIcon icon2;
        icon2.addFile(QString::fromUtf8(":/resource/icons/3d.png"), QSize(), QIcon::Normal, QIcon::Off);
        actionMode3D->setIcon(icon2);
        actionScan = new QAction(MainWindow);
        actionScan->setObjectName(QString::fromUtf8("actionScan"));
        QIcon icon3;
        icon3.addFile(QString::fromUtf8(":/resource/icons/scan.png"), QSize(), QIcon::Normal, QIcon::Off);
        actionScan->setIcon(icon3);
        actionStop = new QAction(MainWindow);
        actionStop->setObjectName(QString::fromUtf8("actionStop"));
        actionStop->setEnabled(false);
        QIcon icon4;
        icon4.addFile(QString::fromUtf8(":/resource/icons/stop.png"), QSize(), QIcon::Normal, QIcon::Off);
        actionStop->setIcon(icon4);
        actionRecord = new QAction(MainWindow);
        actionRecord->setObjectName(QString::fromUtf8("actionRecord"));
        QIcon icon5;
        icon5.addFile(QString::fromUtf8(":/resource/icons/record.png"), QSize(), QIcon::Normal, QIcon::Off);
        actionRecord->setIcon(icon5);
        actionSettings = new QAction(MainWindow);
        actionSettings->setObjectName(QString::fromUtf8("actionSettings"));
        QIcon icon6;
        icon6.addFile(QString::fromUtf8(":/resource/icons/settings.png"), QSize(), QIcon::Normal, QIcon::Off);
        actionSettings->setIcon(icon6);
        actionReference = new QAction(MainWindow);
        actionReference->setObjectName(QString::fromUtf8("actionReference"));
        QIcon icon7;
        icon7.addFile(QString::fromUtf8(":/resource/icons/reference.png"), QSize(), QIcon::Normal, QIcon::Off);
        actionReference->setIcon(icon7);
        actionResetView = new QAction(MainWindow);
        actionResetView->setObjectName(QString::fromUtf8("actionResetView"));
        QIcon icon8;
        icon8.addFile(QString::fromUtf8(":/resource/icons/reset_view.png"), QSize(), QIcon::Normal, QIcon::Off);
        actionResetView->setIcon(icon8);
        actionCalibration = new QAction(MainWindow);
        actionCalibration->setObjectName(QString::fromUtf8("actionCalibration"));
        actionCalibration->setCheckable(true);
        QIcon icon9;
        icon9.addFile(QString::fromUtf8(":/resource/icons/calibration.png"), QSize(), QIcon::Normal, QIcon::Off);
        actionCalibration->setIcon(icon9);
        actionPlaneXZ = new QAction(MainWindow);
        actionPlaneXZ->setObjectName(QString::fromUtf8("actionPlaneXZ"));
        actionPlaneXZ->setCheckable(true);
        actionPlaneYZ = new QAction(MainWindow);
        actionPlaneYZ->setObjectName(QString::fromUtf8("actionPlaneYZ"));
        actionPlaneYZ->setCheckable(true);
        actionPlaneXY = new QAction(MainWindow);
        actionPlaneXY->setObjectName(QString::fromUtf8("actionPlaneXY"));
        actionPlaneXY->setCheckable(true);
        actionFocus = new QAction(MainWindow);
        actionFocus->setObjectName(QString::fromUtf8("actionFocus"));
        QIcon icon10;
        icon10.addFile(QString::fromUtf8(":/resource/icons/focus.png"), QSize(), QIcon::Normal, QIcon::Off);
        actionFocus->setIcon(icon10);
        actionDepthMeasurement = new QAction(MainWindow);
        actionDepthMeasurement->setObjectName(QString::fromUtf8("actionDepthMeasurement"));
        QIcon icon11;
        icon11.addFile(QString::fromUtf8(":/resource/icons/depth_measure.png"), QSize(), QIcon::Normal, QIcon::Off);
        actionDepthMeasurement->setIcon(icon11);
        actionPhaseCorrection = new QAction(MainWindow);
        actionPhaseCorrection->setObjectName(QString::fromUtf8("actionPhaseCorrection"));
        actionPhaseCorrection->setCheckable(true);
        actionPhaseCorrection->setIcon(icon9);
        actionShow1DView = new QAction(MainWindow);
        actionShow1DView->setObjectName(QString::fromUtf8("actionShow1DView"));
        actionExit = new QAction(MainWindow);
        actionExit->setObjectName(QString::fromUtf8("actionExit"));
        actionExit->setMenuRole(QAction::QuitRole);
        actionConnectServer = new QAction(MainWindow);
        actionConnectServer->setObjectName(QString::fromUtf8("actionConnectServer"));
        actionDisconnectServer = new QAction(MainWindow);
        actionDisconnectServer->setObjectName(QString::fromUtf8("actionDisconnectServer"));
        actionConnectFileServer = new QAction(MainWindow);
        actionConnectFileServer->setObjectName(QString::fromUtf8("actionConnectFileServer"));
        actionDisconnectFileServer = new QAction(MainWindow);
        actionDisconnectFileServer->setObjectName(QString::fromUtf8("actionDisconnectFileServer"));
        centralWidget = new QWidget(MainWindow);
        centralWidget->setObjectName(QString::fromUtf8("centralWidget"));
        horizontalLayout = new QHBoxLayout(centralWidget);
        horizontalLayout->setSpacing(0);
        horizontalLayout->setContentsMargins(11, 11, 11, 11);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        horizontalLayout->setContentsMargins(0, 0, 0, 0);
        widget = new QWidget(centralWidget);
        widget->setObjectName(QString::fromUtf8("widget"));
        QSizePolicy sizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        sizePolicy.setHorizontalStretch(1);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(widget->sizePolicy().hasHeightForWidth());
        widget->setSizePolicy(sizePolicy);
        verticalLayout = new QVBoxLayout(widget);
        verticalLayout->setSpacing(0);
        verticalLayout->setContentsMargins(11, 11, 11, 11);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        verticalLayout->setContentsMargins(0, 0, 0, 0);
        frameTopBar = new QFrame(widget);
        frameTopBar->setObjectName(QString::fromUtf8("frameTopBar"));
        frameTopBar->setEnabled(true);
        frameTopBar->setFrameShape(QFrame::Panel);
        frameTopBar->setFrameShadow(QFrame::Raised);
        horizontalLayout_3 = new QHBoxLayout(frameTopBar);
        horizontalLayout_3->setSpacing(0);
        horizontalLayout_3->setContentsMargins(11, 11, 11, 11);
        horizontalLayout_3->setObjectName(QString::fromUtf8("horizontalLayout_3"));
        horizontalLayout_3->setContentsMargins(0, 0, 0, 0);
        toolbar = new QToolBar(frameTopBar);
        toolbar->setObjectName(QString::fromUtf8("toolbar"));
        QSizePolicy sizePolicy1(QSizePolicy::Preferred, QSizePolicy::Fixed);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(toolbar->sizePolicy().hasHeightForWidth());
        toolbar->setSizePolicy(sizePolicy1);
        toolbar->setMovable(false);
        toolbar->setAllowedAreas(Qt::TopToolBarArea);
        toolbar->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        toolbar->setFloatable(false);

        horizontalLayout_3->addWidget(toolbar);

        widgetViewControls = new QFrame(frameTopBar);
        widgetViewControls->setObjectName(QString::fromUtf8("widgetViewControls"));
        sizePolicy.setHeightForWidth(widgetViewControls->sizePolicy().hasHeightForWidth());
        widgetViewControls->setSizePolicy(sizePolicy);
        widgetViewControls->setFrameShape(QFrame::NoFrame);
        widgetViewControls->setFrameShadow(QFrame::Raised);
        gridLayout = new QGridLayout(widgetViewControls);
        gridLayout->setSpacing(6);
        gridLayout->setContentsMargins(11, 11, 11, 11);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        checkBoxShow1DView = new QCheckBox(widgetViewControls);
        checkBoxShow1DView->setObjectName(QString::fromUtf8("checkBoxShow1DView"));

        gridLayout->addWidget(checkBoxShow1DView, 0, 0, 1, 1);

        checkBoxShowMIPView = new QCheckBox(widgetViewControls);
        checkBoxShowMIPView->setObjectName(QString::fromUtf8("checkBoxShowMIPView"));

        gridLayout->addWidget(checkBoxShowMIPView, 0, 1, 1, 1);

        checkBoxNoPreview = new QCheckBox(widgetViewControls);
        checkBoxNoPreview->setObjectName(QString::fromUtf8("checkBoxNoPreview"));

        gridLayout->addWidget(checkBoxNoPreview, 0, 2, 1, 1);


        horizontalLayout_3->addWidget(widgetViewControls);

        horizontalSpacer_2 = new QSpacerItem(5, 5, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_3->addItem(horizontalSpacer_2);

        toolbar2 = new QToolBar(frameTopBar);
        toolbar2->setObjectName(QString::fromUtf8("toolbar2"));
        sizePolicy1.setHeightForWidth(toolbar2->sizePolicy().hasHeightForWidth());
        toolbar2->setSizePolicy(sizePolicy1);
        toolbar2->setMovable(false);
        toolbar2->setAllowedAreas(Qt::TopToolBarArea);
        toolbar2->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        toolbar2->setFloatable(false);

        horizontalLayout_3->addWidget(toolbar2);

        horizontalLayout_3->setStretch(2, 1);

        verticalLayout->addWidget(frameTopBar);

        widget1DView = new WidgetOneDView(widget);
        widget1DView->setObjectName(QString::fromUtf8("widget1DView"));
        QSizePolicy sizePolicy2(QSizePolicy::Preferred, QSizePolicy::Preferred);
        sizePolicy2.setHorizontalStretch(0);
        sizePolicy2.setVerticalStretch(1);
        sizePolicy2.setHeightForWidth(widget1DView->sizePolicy().hasHeightForWidth());
        widget1DView->setSizePolicy(sizePolicy2);
        widget1DView->setMinimumSize(QSize(0, 100));

        verticalLayout->addWidget(widget1DView);

        widgetPhaseView = new WidgetPhaseView(widget);
        widgetPhaseView->setObjectName(QString::fromUtf8("widgetPhaseView"));
        sizePolicy2.setHeightForWidth(widgetPhaseView->sizePolicy().hasHeightForWidth());
        widgetPhaseView->setSizePolicy(sizePolicy2);
        widgetPhaseView->setMinimumSize(QSize(0, 100));

        verticalLayout->addWidget(widgetPhaseView);

        widgetView = new RenderView(widget);
        widgetView->setObjectName(QString::fromUtf8("widgetView"));
        QSizePolicy sizePolicy3(QSizePolicy::Preferred, QSizePolicy::Preferred);
        sizePolicy3.setHorizontalStretch(1);
        sizePolicy3.setVerticalStretch(1);
        sizePolicy3.setHeightForWidth(widgetView->sizePolicy().hasHeightForWidth());
        widgetView->setSizePolicy(sizePolicy3);
        widgetView->setStyleSheet(QString::fromUtf8(""));

        verticalLayout->addWidget(widgetView);

        frameBottomBar = new QFrame(widget);
        frameBottomBar->setObjectName(QString::fromUtf8("frameBottomBar"));
        frameBottomBar->setMinimumSize(QSize(0, 0));
        frameBottomBar->setFrameShape(QFrame::Panel);
        frameBottomBar->setFrameShadow(QFrame::Raised);
        horizontalLayout_4 = new QHBoxLayout(frameBottomBar);
        horizontalLayout_4->setSpacing(6);
        horizontalLayout_4->setContentsMargins(11, 11, 11, 11);
        horizontalLayout_4->setObjectName(QString::fromUtf8("horizontalLayout_4"));
        widget_2 = new QWidget(frameBottomBar);
        widget_2->setObjectName(QString::fromUtf8("widget_2"));
        widget_2->setMinimumSize(QSize(0, 0));
        horizontalLayout_5 = new QHBoxLayout(widget_2);
        horizontalLayout_5->setSpacing(6);
        horizontalLayout_5->setContentsMargins(11, 11, 11, 11);
        horizontalLayout_5->setObjectName(QString::fromUtf8("horizontalLayout_5"));
        horizontalLayout_5->setContentsMargins(0, 0, 0, 0);
        label = new QLabel(widget_2);
        label->setObjectName(QString::fromUtf8("label"));

        horizontalLayout_5->addWidget(label);

        lineEditWindowMin = new QLineEdit(widget_2);
        lineEditWindowMin->setObjectName(QString::fromUtf8("lineEditWindowMin"));
        lineEditWindowMin->setMaximumSize(QSize(80, 16777215));

        horizontalLayout_5->addWidget(lineEditWindowMin);

        lineEditWindowMax = new QLineEdit(widget_2);
        lineEditWindowMax->setObjectName(QString::fromUtf8("lineEditWindowMax"));
        lineEditWindowMax->setMaximumSize(QSize(80, 16777215));

        horizontalLayout_5->addWidget(lineEditWindowMax);


        horizontalLayout_4->addWidget(widget_2);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout_4->addItem(horizontalSpacer);

        frame3DViewControls = new QFrame(frameBottomBar);
        frame3DViewControls->setObjectName(QString::fromUtf8("frame3DViewControls"));
        frame3DViewControls->setMinimumSize(QSize(0, 0));
        frame3DViewControls->setFrameShape(QFrame::NoFrame);
        frame3DViewControls->setFrameShadow(QFrame::Raised);
        horizontalLayout_2 = new QHBoxLayout(frame3DViewControls);
        horizontalLayout_2->setSpacing(6);
        horizontalLayout_2->setContentsMargins(11, 11, 11, 11);
        horizontalLayout_2->setObjectName(QString::fromUtf8("horizontalLayout_2"));
        horizontalLayout_2->setContentsMargins(0, 0, 0, 0);
        toolButtonPlaneXZ = new QToolButton(frame3DViewControls);
        toolButtonPlaneXZ->setObjectName(QString::fromUtf8("toolButtonPlaneXZ"));
        QSizePolicy sizePolicy4(QSizePolicy::Fixed, QSizePolicy::Fixed);
        sizePolicy4.setHorizontalStretch(0);
        sizePolicy4.setVerticalStretch(0);
        sizePolicy4.setHeightForWidth(toolButtonPlaneXZ->sizePolicy().hasHeightForWidth());
        toolButtonPlaneXZ->setSizePolicy(sizePolicy4);
        toolButtonPlaneXZ->setCheckable(true);
        toolButtonPlaneXZ->setChecked(true);
        toolButtonPlaneXZ->setToolButtonStyle(Qt::ToolButtonTextOnly);

        horizontalLayout_2->addWidget(toolButtonPlaneXZ);

        toolButtonPlaneYZ = new QToolButton(frame3DViewControls);
        toolButtonPlaneYZ->setObjectName(QString::fromUtf8("toolButtonPlaneYZ"));
        sizePolicy4.setHeightForWidth(toolButtonPlaneYZ->sizePolicy().hasHeightForWidth());
        toolButtonPlaneYZ->setSizePolicy(sizePolicy4);
        toolButtonPlaneYZ->setCheckable(true);
        toolButtonPlaneYZ->setToolButtonStyle(Qt::ToolButtonTextOnly);

        horizontalLayout_2->addWidget(toolButtonPlaneYZ);

        toolButtonPlaneXY = new QToolButton(frame3DViewControls);
        toolButtonPlaneXY->setObjectName(QString::fromUtf8("toolButtonPlaneXY"));
        sizePolicy4.setHeightForWidth(toolButtonPlaneXY->sizePolicy().hasHeightForWidth());
        toolButtonPlaneXY->setSizePolicy(sizePolicy4);
        toolButtonPlaneXY->setCheckable(true);
        toolButtonPlaneXY->setToolButtonStyle(Qt::ToolButtonTextOnly);

        horizontalLayout_2->addWidget(toolButtonPlaneXY);

        sliderSliceNumber = new QSlider(frame3DViewControls);
        sliderSliceNumber->setObjectName(QString::fromUtf8("sliderSliceNumber"));
        sliderSliceNumber->setMinimumSize(QSize(200, 0));
        sliderSliceNumber->setOrientation(Qt::Horizontal);

        horizontalLayout_2->addWidget(sliderSliceNumber);

        spinBoxSliceNumber = new QSpinBox(frame3DViewControls);
        spinBoxSliceNumber->setObjectName(QString::fromUtf8("spinBoxSliceNumber"));

        horizontalLayout_2->addWidget(spinBoxSliceNumber);


        horizontalLayout_4->addWidget(frame3DViewControls);

        horizontalLayout_4->setStretch(1, 1);

        verticalLayout->addWidget(frameBottomBar);


        horizontalLayout->addWidget(widget);

        scrollAreaToolBox = new QScrollArea(centralWidget);
        scrollAreaToolBox->setObjectName(QString::fromUtf8("scrollAreaToolBox"));
        scrollAreaToolBox->setFrameShape(QFrame::Panel);
        scrollAreaToolBox->setFrameShadow(QFrame::Raised);
        scrollAreaToolBox->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
        scrollAreaToolBox->setWidgetResizable(true);
        widgetToolBox = new WidgetToolBox();
        widgetToolBox->setObjectName(QString::fromUtf8("widgetToolBox"));
        widgetToolBox->setGeometry(QRect(0, 0, 69, 844));
        scrollAreaToolBox->setWidget(widgetToolBox);

        horizontalLayout->addWidget(scrollAreaToolBox);

        MainWindow->setCentralWidget(centralWidget);
        menuBar = new QMenuBar(MainWindow);
        menuBar->setObjectName(QString::fromUtf8("menuBar"));
        menuBar->setGeometry(QRect(0, 0, 1158, 22));
        menuFile = new QMenu(menuBar);
        menuFile->setObjectName(QString::fromUtf8("menuFile"));
        menuOperation = new QMenu(menuBar);
        menuOperation->setObjectName(QString::fromUtf8("menuOperation"));
        menuView = new QMenu(menuBar);
        menuView->setObjectName(QString::fromUtf8("menuView"));
        MainWindow->setMenuBar(menuBar);
        mainToolBar = new QToolBar(MainWindow);
        mainToolBar->setObjectName(QString::fromUtf8("mainToolBar"));
        mainToolBar->setMovable(false);
        mainToolBar->setAllowedAreas(Qt::LeftToolBarArea);
        mainToolBar->setIconSize(QSize(48, 32));
        mainToolBar->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        mainToolBar->setFloatable(false);
        MainWindow->addToolBar(Qt::LeftToolBarArea, mainToolBar);
        statusBar = new QStatusBar(MainWindow);
        statusBar->setObjectName(QString::fromUtf8("statusBar"));
        MainWindow->setStatusBar(statusBar);

        toolbar->addAction(actionReference);
        toolbar->addAction(actionScan);
        toolbar->addAction(actionRecord);
        toolbar->addAction(actionStop);
        toolbar->addSeparator();
        toolbar->addAction(actionFocus);
        toolbar->addAction(actionDepthMeasurement);
        toolbar->addSeparator();
        toolbar->addAction(actionResetView);
        toolbar->addSeparator();
        toolbar2->addSeparator();
        toolbar2->addAction(actionSettings);
        menuBar->addAction(menuFile->menuAction());
        menuBar->addAction(menuOperation->menuAction());
        menuBar->addAction(menuView->menuAction());
        menuFile->addAction(actionExit);
        menuOperation->addAction(actionReference);
        menuOperation->addAction(actionScan);
        menuOperation->addAction(actionRecord);
        menuOperation->addAction(actionStop);
        menuOperation->addSeparator();
        menuOperation->addAction(actionFocus);
        menuOperation->addAction(actionDepthMeasurement);
        menuOperation->addSeparator();
        menuOperation->addAction(actionConnectServer);
        menuOperation->addAction(actionDisconnectServer);
        menuOperation->addSeparator();
        menuOperation->addAction(actionConnectFileServer);
        menuOperation->addAction(actionDisconnectFileServer);
        mainToolBar->addAction(actionMode1D);
        mainToolBar->addAction(actionMode2D);
        mainToolBar->addAction(actionMode3D);
        mainToolBar->addAction(actionCalibration);
        mainToolBar->addAction(actionPhaseCorrection);

        retranslateUi(MainWindow);
        QObject::connect(actionSettings, SIGNAL(triggered()), MainWindow, SLOT(OnSettings()));
        QObject::connect(actionScan, SIGNAL(triggered()), MainWindow, SLOT(OnScan()));
        QObject::connect(actionStop, SIGNAL(triggered()), MainWindow, SLOT(OnStop()));
        QObject::connect(actionReference, SIGNAL(triggered()), MainWindow, SLOT(OnReference()));
        QObject::connect(actionResetView, SIGNAL(triggered()), widgetView, SLOT(Reset()));
        QObject::connect(actionRecord, SIGNAL(triggered()), MainWindow, SLOT(OnRecord()));
        QObject::connect(actionFocus, SIGNAL(triggered()), MainWindow, SLOT(OnFocus()));
        QObject::connect(actionDepthMeasurement, SIGNAL(triggered()), MainWindow, SLOT(OnDepthMeasurement()));
        QObject::connect(checkBoxShow1DView, SIGNAL(toggled(bool)), MainWindow, SLOT(OnCheckboxShow1DView(bool)));
        QObject::connect(checkBoxShowMIPView, SIGNAL(toggled(bool)), MainWindow, SLOT(OnCheckboxShowMapView(bool)));
        QObject::connect(actionExit, SIGNAL(triggered()), MainWindow, SLOT(close()));
        QObject::connect(lineEditWindowMin, SIGNAL(returnPressed()), MainWindow, SLOT(OnEditWindowLevel()));
        QObject::connect(lineEditWindowMax, SIGNAL(returnPressed()), MainWindow, SLOT(OnEditWindowLevel()));
        QObject::connect(widgetView, SIGNAL(WindowRangeChanged(double,double)), MainWindow, SLOT(OnImageWindowRangeChanged(double,double)));
        QObject::connect(checkBoxNoPreview, SIGNAL(toggled(bool)), MainWindow, SLOT(OnCheckboxNoPreview(bool)));

        QMetaObject::connectSlotsByName(MainWindow);
    } // setupUi

    void retranslateUi(QMainWindow *MainWindow)
    {
        MainWindow->setWindowTitle(QCoreApplication::translate("MainWindow", "OCT", nullptr));
        actionMode1D->setText(QCoreApplication::translate("MainWindow", "1D", nullptr));
#if QT_CONFIG(tooltip)
        actionMode1D->setToolTip(QCoreApplication::translate("MainWindow", "1D", nullptr));
#endif // QT_CONFIG(tooltip)
        actionMode2D->setText(QCoreApplication::translate("MainWindow", "2D", nullptr));
#if QT_CONFIG(tooltip)
        actionMode2D->setToolTip(QCoreApplication::translate("MainWindow", "2D", nullptr));
#endif // QT_CONFIG(tooltip)
        actionMode3D->setText(QCoreApplication::translate("MainWindow", "3D", nullptr));
#if QT_CONFIG(tooltip)
        actionMode3D->setToolTip(QCoreApplication::translate("MainWindow", "3D", nullptr));
#endif // QT_CONFIG(tooltip)
        actionScan->setText(QCoreApplication::translate("MainWindow", "Scan", nullptr));
#if QT_CONFIG(tooltip)
        actionScan->setToolTip(QCoreApplication::translate("MainWindow", "Scan <span style=\"color:gray\">Ctrl+A</span>", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(shortcut)
        actionScan->setShortcut(QCoreApplication::translate("MainWindow", "Ctrl+A", nullptr));
#endif // QT_CONFIG(shortcut)
        actionStop->setText(QCoreApplication::translate("MainWindow", "Stop", nullptr));
#if QT_CONFIG(tooltip)
        actionStop->setToolTip(QCoreApplication::translate("MainWindow", "Stop <span style=\"color:gray\">Ctrl+T</span>", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(shortcut)
        actionStop->setShortcut(QCoreApplication::translate("MainWindow", "Ctrl+T", nullptr));
#endif // QT_CONFIG(shortcut)
        actionRecord->setText(QCoreApplication::translate("MainWindow", "Record", nullptr));
#if QT_CONFIG(tooltip)
        actionRecord->setToolTip(QCoreApplication::translate("MainWindow", "Record <span style=\"color:gray\">Ctrl+R</span>", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(shortcut)
        actionRecord->setShortcut(QCoreApplication::translate("MainWindow", "Ctrl+R", nullptr));
#endif // QT_CONFIG(shortcut)
        actionSettings->setText(QCoreApplication::translate("MainWindow", "Settings", nullptr));
#if QT_CONFIG(tooltip)
        actionSettings->setToolTip(QCoreApplication::translate("MainWindow", "Settings", nullptr));
#endif // QT_CONFIG(tooltip)
        actionReference->setText(QCoreApplication::translate("MainWindow", "Reference", nullptr));
        actionResetView->setText(QCoreApplication::translate("MainWindow", "Reset View", nullptr));
        actionCalibration->setText(QCoreApplication::translate("MainWindow", "Calibration", nullptr));
        actionPlaneXZ->setText(QCoreApplication::translate("MainWindow", "X-Z", nullptr));
        actionPlaneYZ->setText(QCoreApplication::translate("MainWindow", "Y-Z", nullptr));
        actionPlaneXY->setText(QCoreApplication::translate("MainWindow", "X-Y", nullptr));
        actionFocus->setText(QCoreApplication::translate("MainWindow", "Focus", nullptr));
#if QT_CONFIG(tooltip)
        actionFocus->setToolTip(QCoreApplication::translate("MainWindow", "Focus <span style=\"color:gray\">Ctrl+F</span>", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(shortcut)
        actionFocus->setShortcut(QCoreApplication::translate("MainWindow", "Ctrl+F", nullptr));
#endif // QT_CONFIG(shortcut)
        actionDepthMeasurement->setText(QCoreApplication::translate("MainWindow", "Depth", nullptr));
#if QT_CONFIG(tooltip)
        actionDepthMeasurement->setToolTip(QCoreApplication::translate("MainWindow", "Depth Measurement <span style=\"color:gray\">Ctrl+D</span>", nullptr));
#endif // QT_CONFIG(tooltip)
#if QT_CONFIG(shortcut)
        actionDepthMeasurement->setShortcut(QCoreApplication::translate("MainWindow", "Ctrl+D", nullptr));
#endif // QT_CONFIG(shortcut)
        actionPhaseCorrection->setText(QCoreApplication::translate("MainWindow", "Phase View", nullptr));
#if QT_CONFIG(tooltip)
        actionPhaseCorrection->setToolTip(QCoreApplication::translate("MainWindow", "Phase Correction", nullptr));
#endif // QT_CONFIG(tooltip)
        actionShow1DView->setText(QCoreApplication::translate("MainWindow", "Show 1D View", nullptr));
        actionExit->setText(QCoreApplication::translate("MainWindow", "Exit", nullptr));
#if QT_CONFIG(shortcut)
        actionExit->setShortcut(QCoreApplication::translate("MainWindow", "Ctrl+Q", nullptr));
#endif // QT_CONFIG(shortcut)
        actionConnectServer->setText(QCoreApplication::translate("MainWindow", "Connect to Stage Server...", nullptr));
        actionDisconnectServer->setText(QCoreApplication::translate("MainWindow", "Disconnect From Stage Server", nullptr));
        actionConnectFileServer->setText(QCoreApplication::translate("MainWindow", "Connect to File Server...", nullptr));
#if QT_CONFIG(tooltip)
        actionConnectFileServer->setToolTip(QCoreApplication::translate("MainWindow", "Connect to File Server", nullptr));
#endif // QT_CONFIG(tooltip)
        actionDisconnectFileServer->setText(QCoreApplication::translate("MainWindow", "Disconnect from File Server", nullptr));
        checkBoxShow1DView->setText(QCoreApplication::translate("MainWindow", "Show 1D view", nullptr));
        checkBoxShowMIPView->setText(QCoreApplication::translate("MainWindow", "Show AIP && MIP maps", nullptr));
        checkBoxNoPreview->setText(QCoreApplication::translate("MainWindow", "Do not show processed image", nullptr));
        label->setText(QCoreApplication::translate("MainWindow", "Window level", nullptr));
        toolButtonPlaneXZ->setText(QCoreApplication::translate("MainWindow", "X-Z", nullptr));
        toolButtonPlaneYZ->setText(QCoreApplication::translate("MainWindow", "Y-Z", nullptr));
        toolButtonPlaneXY->setText(QCoreApplication::translate("MainWindow", "X-Y", nullptr));
        menuFile->setTitle(QCoreApplication::translate("MainWindow", "File", nullptr));
        menuOperation->setTitle(QCoreApplication::translate("MainWindow", "Operation", nullptr));
        menuView->setTitle(QCoreApplication::translate("MainWindow", "View", nullptr));
    } // retranslateUi

};

namespace Ui {
    class MainWindow: public Ui_MainWindow {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_MAINWINDOW_H

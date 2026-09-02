/********************************************************************************
** Form generated from reading UI file 'PanelFocusDepth.ui'
**
** Created by: Qt User Interface Compiler version 5.15.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_PANELFOCUSDEPTH_H
#define UI_PANELFOCUSDEPTH_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QSpacerItem>

QT_BEGIN_NAMESPACE

class Ui_PanelFocusDepth
{
public:
    QGridLayout *gridLayout;
    QLabel *label_9;
    QLineEdit *lineEditZMovement;
    QLineEdit *lineEditSurfaceDiff;
    QLineEdit *lineEditIntendedDepth;
    QLabel *label_2;
    QLineEdit *lineEditZPixelSize;
    QLabel *label;
    QLabel *label_3;
    QSpacerItem *verticalSpacer;
    QSpacerItem *horizontalSpacer;
    QLabel *label_10;
    QLabel *label_5;
    QLineEdit *lineEditErrorDepth;
    QLabel *label_4;
    QLabel *label_11;
    QLabel *label_12;
    QLineEdit *lineEditActualDepth;
    QLabel *label_6;
    QLabel *label_7;
    QLineEdit *lineEditDepthStep;

    void setupUi(QFrame *PanelFocusDepth)
    {
        if (PanelFocusDepth->objectName().isEmpty())
            PanelFocusDepth->setObjectName(QString::fromUtf8("PanelFocusDepth"));
        PanelFocusDepth->resize(293, 174);
        PanelFocusDepth->setFrameShape(QFrame::NoFrame);
        PanelFocusDepth->setFrameShadow(QFrame::Raised);
        gridLayout = new QGridLayout(PanelFocusDepth);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        gridLayout->setSizeConstraint(QLayout::SetFixedSize);
        gridLayout->setContentsMargins(12, -1, 12, -1);
        label_9 = new QLabel(PanelFocusDepth);
        label_9->setObjectName(QString::fromUtf8("label_9"));

        gridLayout->addWidget(label_9, 0, 2, 1, 1);

        lineEditZMovement = new QLineEdit(PanelFocusDepth);
        lineEditZMovement->setObjectName(QString::fromUtf8("lineEditZMovement"));
        lineEditZMovement->setMaximumSize(QSize(50, 16777215));
        lineEditZMovement->setAlignment(Qt::AlignCenter);
        lineEditZMovement->setReadOnly(true);

        gridLayout->addWidget(lineEditZMovement, 5, 1, 1, 1);

        lineEditSurfaceDiff = new QLineEdit(PanelFocusDepth);
        lineEditSurfaceDiff->setObjectName(QString::fromUtf8("lineEditSurfaceDiff"));
        lineEditSurfaceDiff->setMaximumSize(QSize(50, 16777215));
        lineEditSurfaceDiff->setAlignment(Qt::AlignCenter);

        gridLayout->addWidget(lineEditSurfaceDiff, 2, 1, 1, 1);

        lineEditIntendedDepth = new QLineEdit(PanelFocusDepth);
        lineEditIntendedDepth->setObjectName(QString::fromUtf8("lineEditIntendedDepth"));
        lineEditIntendedDepth->setMaximumSize(QSize(50, 16777215));
        lineEditIntendedDepth->setAlignment(Qt::AlignCenter);

        gridLayout->addWidget(lineEditIntendedDepth, 1, 1, 1, 1);

        label_2 = new QLabel(PanelFocusDepth);
        label_2->setObjectName(QString::fromUtf8("label_2"));

        gridLayout->addWidget(label_2, 1, 0, 1, 1);

        lineEditZPixelSize = new QLineEdit(PanelFocusDepth);
        lineEditZPixelSize->setObjectName(QString::fromUtf8("lineEditZPixelSize"));
        lineEditZPixelSize->setMaximumSize(QSize(50, 16777215));
        lineEditZPixelSize->setAlignment(Qt::AlignCenter);

        gridLayout->addWidget(lineEditZPixelSize, 0, 1, 1, 1);

        label = new QLabel(PanelFocusDepth);
        label->setObjectName(QString::fromUtf8("label"));

        gridLayout->addWidget(label, 0, 0, 1, 1);

        label_3 = new QLabel(PanelFocusDepth);
        label_3->setObjectName(QString::fromUtf8("label_3"));

        gridLayout->addWidget(label_3, 1, 2, 1, 1);

        verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding);

        gridLayout->addItem(verticalSpacer, 6, 1, 1, 1);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        gridLayout->addItem(horizontalSpacer, 1, 5, 1, 1);

        label_10 = new QLabel(PanelFocusDepth);
        label_10->setObjectName(QString::fromUtf8("label_10"));

        gridLayout->addWidget(label_10, 1, 4, 1, 1);

        label_5 = new QLabel(PanelFocusDepth);
        label_5->setObjectName(QString::fromUtf8("label_5"));

        gridLayout->addWidget(label_5, 5, 0, 1, 1);

        lineEditErrorDepth = new QLineEdit(PanelFocusDepth);
        lineEditErrorDepth->setObjectName(QString::fromUtf8("lineEditErrorDepth"));
        lineEditErrorDepth->setMaximumSize(QSize(50, 16777215));
        lineEditErrorDepth->setAlignment(Qt::AlignCenter);

        gridLayout->addWidget(lineEditErrorDepth, 1, 3, 1, 1);

        label_4 = new QLabel(PanelFocusDepth);
        label_4->setObjectName(QString::fromUtf8("label_4"));

        gridLayout->addWidget(label_4, 4, 0, 1, 1);

        label_11 = new QLabel(PanelFocusDepth);
        label_11->setObjectName(QString::fromUtf8("label_11"));

        gridLayout->addWidget(label_11, 4, 2, 1, 1);

        label_12 = new QLabel(PanelFocusDepth);
        label_12->setObjectName(QString::fromUtf8("label_12"));

        gridLayout->addWidget(label_12, 5, 2, 1, 1);

        lineEditActualDepth = new QLineEdit(PanelFocusDepth);
        lineEditActualDepth->setObjectName(QString::fromUtf8("lineEditActualDepth"));
        lineEditActualDepth->setMaximumSize(QSize(50, 16777215));
        lineEditActualDepth->setAlignment(Qt::AlignCenter);
        lineEditActualDepth->setReadOnly(true);

        gridLayout->addWidget(lineEditActualDepth, 4, 1, 1, 1);

        label_6 = new QLabel(PanelFocusDepth);
        label_6->setObjectName(QString::fromUtf8("label_6"));

        gridLayout->addWidget(label_6, 2, 0, 1, 1);

        label_7 = new QLabel(PanelFocusDepth);
        label_7->setObjectName(QString::fromUtf8("label_7"));

        gridLayout->addWidget(label_7, 3, 0, 1, 1);

        lineEditDepthStep = new QLineEdit(PanelFocusDepth);
        lineEditDepthStep->setObjectName(QString::fromUtf8("lineEditDepthStep"));
        lineEditDepthStep->setMaximumSize(QSize(50, 16777215));
        lineEditDepthStep->setAlignment(Qt::AlignCenter);

        gridLayout->addWidget(lineEditDepthStep, 3, 1, 1, 1);


        retranslateUi(PanelFocusDepth);

        QMetaObject::connectSlotsByName(PanelFocusDepth);
    } // setupUi

    void retranslateUi(QFrame *PanelFocusDepth)
    {
        PanelFocusDepth->setWindowTitle(QCoreApplication::translate("PanelFocusDepth", "Frame", nullptr));
        label_9->setText(QCoreApplication::translate("PanelFocusDepth", "\302\265m", nullptr));
        label_2->setText(QCoreApplication::translate("PanelFocusDepth", "Intended depth", nullptr));
        label->setText(QCoreApplication::translate("PanelFocusDepth", "Z pixel size", nullptr));
        label_3->setText(QCoreApplication::translate("PanelFocusDepth", "+/-", nullptr));
        label_10->setText(QCoreApplication::translate("PanelFocusDepth", "\302\265m", nullptr));
        label_5->setText(QCoreApplication::translate("PanelFocusDepth", "Z movement", nullptr));
        label_4->setText(QCoreApplication::translate("PanelFocusDepth", "Actual depth", nullptr));
        label_11->setText(QCoreApplication::translate("PanelFocusDepth", "\302\265m", nullptr));
        label_12->setText(QCoreApplication::translate("PanelFocusDepth", "\302\265m", nullptr));
        label_6->setText(QCoreApplication::translate("PanelFocusDepth", "Threshold surface diff", nullptr));
        label_7->setText(QCoreApplication::translate("PanelFocusDepth", "Threshold depth step", nullptr));
    } // retranslateUi

};

namespace Ui {
    class PanelFocusDepth: public Ui_PanelFocusDepth {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_PANELFOCUSDEPTH_H

/********************************************************************************
** Form generated from reading UI file 'DialogConnectServer.ui'
**
** Created by: Qt User Interface Compiler version 5.15.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_DIALOGCONNECTSERVER_H
#define UI_DIALOGCONNECTSERVER_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDialog>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>

QT_BEGIN_NAMESPACE

class Ui_DialogConnectServer
{
public:
    QVBoxLayout *verticalLayout;
    QGridLayout *gridLayout;
    QLabel *label;
    QLabel *label_2;
    QLineEdit *lineEditIpAddress;
    QLineEdit *lineEditPort;
    QHBoxLayout *horizontalLayout;
    QSpacerItem *horizontalSpacer;
    QPushButton *pushButtonOk;
    QPushButton *pushButtonCancel;
    QSpacerItem *horizontalSpacer_2;

    void setupUi(QDialog *DialogConnectServer)
    {
        if (DialogConnectServer->objectName().isEmpty())
            DialogConnectServer->setObjectName(QString::fromUtf8("DialogConnectServer"));
        DialogConnectServer->resize(285, 101);
        DialogConnectServer->setMinimumSize(QSize(200, 0));
        verticalLayout = new QVBoxLayout(DialogConnectServer);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        verticalLayout->setSizeConstraint(QLayout::SetFixedSize);
        verticalLayout->setContentsMargins(12, 12, 12, -1);
        gridLayout = new QGridLayout();
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        label = new QLabel(DialogConnectServer);
        label->setObjectName(QString::fromUtf8("label"));

        gridLayout->addWidget(label, 0, 0, 1, 1);

        label_2 = new QLabel(DialogConnectServer);
        label_2->setObjectName(QString::fromUtf8("label_2"));

        gridLayout->addWidget(label_2, 0, 1, 1, 1);

        lineEditIpAddress = new QLineEdit(DialogConnectServer);
        lineEditIpAddress->setObjectName(QString::fromUtf8("lineEditIpAddress"));

        gridLayout->addWidget(lineEditIpAddress, 1, 0, 1, 1);

        lineEditPort = new QLineEdit(DialogConnectServer);
        lineEditPort->setObjectName(QString::fromUtf8("lineEditPort"));
        lineEditPort->setMaximumSize(QSize(40, 16777215));

        gridLayout->addWidget(lineEditPort, 1, 1, 1, 1);


        verticalLayout->addLayout(gridLayout);

        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        horizontalLayout->setContentsMargins(-1, 10, -1, -1);
        horizontalSpacer = new QSpacerItem(40, 5, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer);

        pushButtonOk = new QPushButton(DialogConnectServer);
        pushButtonOk->setObjectName(QString::fromUtf8("pushButtonOk"));

        horizontalLayout->addWidget(pushButtonOk);

        pushButtonCancel = new QPushButton(DialogConnectServer);
        pushButtonCancel->setObjectName(QString::fromUtf8("pushButtonCancel"));

        horizontalLayout->addWidget(pushButtonCancel);

        horizontalSpacer_2 = new QSpacerItem(40, 5, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer_2);


        verticalLayout->addLayout(horizontalLayout);


        retranslateUi(DialogConnectServer);
        QObject::connect(pushButtonCancel, SIGNAL(clicked()), DialogConnectServer, SLOT(reject()));
        QObject::connect(pushButtonOk, SIGNAL(clicked()), DialogConnectServer, SLOT(OnOK()));

        QMetaObject::connectSlotsByName(DialogConnectServer);
    } // setupUi

    void retranslateUi(QDialog *DialogConnectServer)
    {
        DialogConnectServer->setWindowTitle(QCoreApplication::translate("DialogConnectServer", "Connect to Server", nullptr));
        label->setText(QCoreApplication::translate("DialogConnectServer", "IP Address", nullptr));
        label_2->setText(QCoreApplication::translate("DialogConnectServer", "Port", nullptr));
        pushButtonOk->setText(QCoreApplication::translate("DialogConnectServer", "Connect", nullptr));
        pushButtonCancel->setText(QCoreApplication::translate("DialogConnectServer", "Cancel", nullptr));
    } // retranslateUi

};

namespace Ui {
    class DialogConnectServer: public Ui_DialogConnectServer {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_DIALOGCONNECTSERVER_H

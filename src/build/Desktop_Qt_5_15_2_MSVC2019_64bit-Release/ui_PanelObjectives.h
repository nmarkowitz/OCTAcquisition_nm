/********************************************************************************
** Form generated from reading UI file 'PanelObjectives.ui'
**
** Created by: Qt User Interface Compiler version 5.15.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_PANELOBJECTIVES_H
#define UI_PANELOBJECTIVES_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QFrame>
#include <QtWidgets/QVBoxLayout>

QT_BEGIN_NAMESPACE

class Ui_PanelObjectives
{
public:
    QVBoxLayout *verticalLayout;
    QComboBox *comboBoxObjectives;

    void setupUi(QFrame *PanelObjectives)
    {
        if (PanelObjectives->objectName().isEmpty())
            PanelObjectives->setObjectName(QString::fromUtf8("PanelObjectives"));
        PanelObjectives->resize(233, 33);
        PanelObjectives->setFrameShape(QFrame::NoFrame);
        PanelObjectives->setFrameShadow(QFrame::Raised);
        verticalLayout = new QVBoxLayout(PanelObjectives);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        verticalLayout->setSizeConstraint(QLayout::SetDefaultConstraint);
        verticalLayout->setContentsMargins(-1, 4, -1, 4);
        comboBoxObjectives = new QComboBox(PanelObjectives);
        comboBoxObjectives->setObjectName(QString::fromUtf8("comboBoxObjectives"));
        QSizePolicy sizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Fixed);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(comboBoxObjectives->sizePolicy().hasHeightForWidth());
        comboBoxObjectives->setSizePolicy(sizePolicy);

        verticalLayout->addWidget(comboBoxObjectives);


        retranslateUi(PanelObjectives);

        QMetaObject::connectSlotsByName(PanelObjectives);
    } // setupUi

    void retranslateUi(QFrame *PanelObjectives)
    {
        PanelObjectives->setWindowTitle(QCoreApplication::translate("PanelObjectives", "Frame", nullptr));
    } // retranslateUi

};

namespace Ui {
    class PanelObjectives: public Ui_PanelObjectives {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_PANELOBJECTIVES_H

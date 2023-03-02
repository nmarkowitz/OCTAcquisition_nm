#include "PanelObjectives.h"
#include "ui_PanelObjectives.h"
#include <QSettings>
#include <QJsonDocument>
#include <QFile>
#include <QDebug>
#include "Global.h"

PanelObjectives::PanelObjectives(QWidget *parent) :
    QFrame(parent),
    ui(new Ui::PanelObjectives)
{
    ui->setupUi(this);
    // initialize objectives
    QFile file(Global::mConfigPath + "objectives.json");
    if (file.open(QIODevice::ReadOnly))
    {
        QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        Global::mObjectives = doc.toVariant().toMap().value("objectives").toList();
        for (int i = 0; i < Global::mObjectives.size(); i++)
        {
            QVariantMap map = Global::mObjectives[i].toMap();
            ui->comboBoxObjectives->addItem(map["name"].toString());
        }
        file.close();
    }

    QSettings s;
    ui->comboBoxObjectives->setCurrentIndex(s.value("Settings/Objective", 0).toInt());
    connect(ui->comboBoxObjectives, SIGNAL(currentIndexChanged(int)), SIGNAL(ObjectiveChanged(int)));
}

PanelObjectives::~PanelObjectives()
{
    QSettings s;
    s.setValue("Settings/Objective", ui->comboBoxObjectives->currentIndex());
    delete ui;
}

int PanelObjectives::GetCurrentObjective()
{
    return ui->comboBoxObjectives->currentIndex();
}

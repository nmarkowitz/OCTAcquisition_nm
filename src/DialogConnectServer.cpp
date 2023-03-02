#include "DialogConnectServer.h"
#include "ui_DialogConnectServer.h"

DialogConnectServer::DialogConnectServer(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogConnectServer)
{
    ui->setupUi(this);
}

DialogConnectServer::~DialogConnectServer()
{
    delete ui;
}

void DialogConnectServer::SetServerAddress(const QString &url)
{
    QStringList list = url.split("://").last().split(":");
    if (!list.isEmpty())
        ui->lineEditIpAddress->setText(list[0]);
    if (list.size() > 1)
        ui->lineEditPort->setText(list[1]);
}

QString DialogConnectServer::GetServerAddress()
{
    return QString("ws://%1:%2").arg(ui->lineEditIpAddress->text().trimmed())
            .arg(ui->lineEditPort->text().trimmed());
}

void DialogConnectServer::OnOK()
{
    accept();
}

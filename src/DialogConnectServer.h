#ifndef DIALOGCONNECTSERVER_H
#define DIALOGCONNECTSERVER_H

#include <QDialog>

namespace Ui {
class DialogConnectServer;
}

class DialogConnectServer : public QDialog
{
    Q_OBJECT

public:
    explicit DialogConnectServer(QWidget *parent = 0);
    ~DialogConnectServer();

    QString GetServerAddress();

    void SetServerAddress(const QString& url);

public slots:
    void OnOK();

private:
    Ui::DialogConnectServer *ui;
};

#endif // DIALOGCONNECTSERVER_H

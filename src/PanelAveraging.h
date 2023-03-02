#ifndef PANELAVERAGING_H
#define PANELAVERAGING_H

#include <QWidget>
#include <QVariantMap>

namespace Ui {
class PanelAveraging;
}

class PanelAveraging : public QWidget
{
    Q_OBJECT

public:
    explicit PanelAveraging(QWidget *parent = 0);
    ~PanelAveraging();

    QVariantMap GetSettings();
    void SetSettings(const QVariantMap& map);

signals:
    void SettingChanged(const QString& setting_name);

public slots:
    void UpdateUI();
    void OnControlValueChanged();

private:
    Ui::PanelAveraging *ui;
};

#endif // PANELAVERAGING_H

#ifndef PANELRECORDING_H
#define PANELRECORDING_H

#include <QWidget>
#include <QVariantMap>

namespace Ui {
class PanelRecording;
}

class PanelRecording : public QWidget
{
    Q_OBJECT

public:
    explicit PanelRecording(QWidget *parent = 0);
    ~PanelRecording();

    QVariantMap GetSettings();
    void SetSettings(const QVariantMap& map);

signals:
    void SettingChanged(const QString& name);

public slots:
    void OnControlValueChanged();
    void UpdateUI();

private:
    Ui::PanelRecording *ui;
};

#endif // PANELRECORDING_H

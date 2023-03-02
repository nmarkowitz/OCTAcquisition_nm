#ifndef PANELPROCESSING_H
#define PANELPROCESSING_H

#include <QWidget>

namespace Ui {
class PanelProcessing;
}

class PanelProcessing : public QWidget
{
    Q_OBJECT

public:
    explicit PanelProcessing(QWidget *parent = 0);
    ~PanelProcessing();

    void SetSettings(const QVariantMap& map);

    QVariantMap GetSettings();

signals:
    void SettingChanged(const QString& name);

public slots:
    void UpdateUI();
    void OnSliderDispersionFactor(int val);
    void OnLineEditDispersionFactor(const QString& text);
    void OnControlValueChanged();

private:
    Ui::PanelProcessing *ui;
};

#endif // PANELPROCESSING_H

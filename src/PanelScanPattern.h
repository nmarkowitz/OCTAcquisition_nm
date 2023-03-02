#ifndef PANELSCANPATTERN_H
#define PANELSCANPATTERN_H

#include <QWidget>
#include <QVariantMap>

namespace Ui {
class PanelScanPattern;
}

class PanelScanPattern : public QWidget
{
    Q_OBJECT

public:
    explicit PanelScanPattern(QWidget *parent = 0);
    ~PanelScanPattern();

    void showEvent(QShowEvent *);

    QVariantMap GetSettings();

    void SetSettings(const QVariantMap& map);

signals:
    void SettingChanged(const QString& name);

public slots:
    void UpdateUI();
    void OnSpinBoxSize(int val);
    void OnSpinBoxFOV(double val);
    void OnSpinBoxPixelSize(double val);
    void OnControlValueChanged();

private:
    Ui::PanelScanPattern *ui;
};

#endif // PANELSCANPATTERN_H

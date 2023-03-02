#ifndef PANELFOCUSDEPTH_H
#define PANELFOCUSDEPTH_H

#include <QFrame>

namespace Ui {
class PanelFocusDepth;
}

class PanelFocusDepth : public QFrame
{
    Q_OBJECT

public:
    explicit PanelFocusDepth(QWidget *parent = 0);
    ~PanelFocusDepth();

    QVariantMap GetSettings();
    void SetSettings(const QVariantMap& map);

signals:
    void SettingChanged(const QString& setting_name);

public slots:
    void OnDepthInfoAvailable(double z_movement, double depth);
    void OnControlValueChanged();

private:
    Ui::PanelFocusDepth *ui;
};

#endif // PANELFOCUSDEPTH_H

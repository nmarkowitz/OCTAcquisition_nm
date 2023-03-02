#ifndef DIALOGSETTINGS_H
#define DIALOGSETTINGS_H

#include <QDialog>
#include <QVariantMap>

namespace Ui {
class DialogSettings;
}

class DialogSettings : public QDialog
{
    Q_OBJECT

public:
    explicit DialogSettings(QWidget *parent = 0);
    ~DialogSettings();

    QVariantMap GetSettings();
    void SetSettings(const QVariantMap& map);

public slots:
    void OnButtonChangeDatasetFolder();
    void OnButtonChangeExportFolder();
    void OnOK();
    void OnComboStorageFormat(int n);
    void OnCheckBoxSaveComplexData(bool b);
    void OnCheckBoxSave2DMapOnly(bool b);
    void OnCheckBoxSaveCropped3DVolume(bool b);
    void OnCheckBoxSaveCropped3DVolumeFocus(bool b);
    void OnCheckBoxSaveCropped3DVolumeFixed(bool b);

private:
    Ui::DialogSettings *ui;
};

#endif // DIALOGSETTINGS_H

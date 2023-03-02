#ifndef PanelDataSource_H
#define PanelDataSource_H

#include <QFrame>

namespace Ui {
class PanelDataSource;
}

class DataSource;

class PanelDataSource : public QFrame
{
    Q_OBJECT

public:
    explicit PanelDataSource(QWidget *parent = 0);
    ~PanelDataSource();

    QString GetCurrentSource();

    void UpdateCameraSettings(DataSource* source);

signals:
    void SourceChanged(const QString& source_name);
    void Source0Activated(bool bActivated);
    void Source1Activated(bool bActivated);
    void ExternalTriggerChanged(bool bFlag);
    void OutputCombinedChanged(bool bCombinedOnly);

private:
    Ui::PanelDataSource *ui;
};

#endif // PanelDataSource_H

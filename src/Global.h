 #ifndef GLOBAL_H
#define GLOBAL_H

#include <QObject>
#include <QVariantMap>
#include "DataStructures.h"

class Global : public QObject
{
    Q_OBJECT
public:
    Global();
    ~Global();
    void Initialize();
    static Global* ptr();
    static QString GetPropertyName(QObject* obj)
    {
        return obj->property("PropertyName").toString();
    }

    static void SetPropertyName(QObject* obj, const QString& name)
    {
        obj->setProperty("PropertyName", name);
    }

    enum ScanMode
    {
        Mode1D = 0, Mode2D, Mode3D, Calibration, PhaseCorrection
    };

    enum Objective
    {
        Objective_40x = 0, Objective_10x
    };

    enum ErrorLevel
    {
        Information = 0, Warning, Critical
    };

    int GetScanMode()
    {
        return m_nScanMode;
    }

public slots:
    void SetScanMode(int n);

signals:
    void ScanModeChanged(int n);

public:
    static QVariantMap mSettingsGeneral;
    static QVariantMap mSettingsScanPattern;
    static QVariantMap mSettingsAveraging;
    static QVariantMap mSettingsRecording;
    static QVariantMap mSettingsProcessing;
    static QVariantMap mSettingsFocusDepth;
    static QVariantList    mObjectives;
    static QString     mConfigPath;

private:
    int m_nScanMode;

    static Global* SelfPointer;

};

#endif // GLOBAL_H

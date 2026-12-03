#include "Global.h"
#include <QApplication>
#include <QSettings>
#include "DataStructures.h"
#include <QDebug>

Global* Global::SelfPointer = NULL;

QVariantMap Global::mSettingsGeneral = QVariantMap();
QVariantMap Global::mSettingsAveraging = QVariantMap();
QVariantMap Global::mSettingsScanPattern = QVariantMap();
QVariantMap Global::mSettingsRecording = QVariantMap();
QVariantMap Global::mSettingsProcessing = QVariantMap();
QVariantMap Global::mSettingsFocusDepth = QVariantMap();
QVariantList Global::mObjectives = QVariantList();
QString Global::mConfigPath = "e:\\src\\OCTAcquisition\\src\\resource\\config\\";

Global::Global() : QObject()
{
    SelfPointer = this;
    Initialize();
}

Global::~Global()
{
    QSettings s;
    s.setValue("Settings/General", mSettingsGeneral);
    s.setValue("Settings/ScanPattern", mSettingsScanPattern);
    mSettingsAveraging["AScanAveraging"] = 1;
    mSettingsAveraging["BScanAveraging"] = 1;
    s.setValue("Settings/Averaging", mSettingsAveraging);
    s.setValue("Settings/Processing", mSettingsProcessing);
    s.setValue("Settings/Recording", mSettingsRecording);
    s.setValue("Settings/FocusDepth", mSettingsFocusDepth);
}

void Global::Initialize()
{
    qApp->setApplicationName("OCT");
    qApp->setOrganizationName("MGH");
    qApp->setOrganizationDomain("nmr.mgh.harvard.edu");

    m_nScanMode = Global::Mode2D;

    QSettings s;
    mSettingsGeneral = s.value("Settings/General").toMap();
    if (mSettingsGeneral.isEmpty())
    {
        mSettingsGeneral["TransferGeometrySettings"] = true;
        mSettingsGeneral["ActivateDataset"] = true;
        mSettingsGeneral["ShowMenuBar"] = true;
    }
    // Older installations have no naming keys; empty template preserves their legacy filenames.
    if (!mSettingsGeneral.contains("FileNameTemplate"))
        mSettingsGeneral["FileNameTemplate"] = "";
    // Resume numbering defaults to the first chunk and clamps malformed persisted values.
    mSettingsGeneral["StartChunk"] =
        qMax(1, mSettingsGeneral.value("StartChunk", 1).toInt());
    // Continue after the last tile in filenames.csv unless turned off for one Record. Older
    // settings stored this as Start at Slice 0, with a positive slice as the one-time override.
    if (!mSettingsGeneral.contains("ContinueFromCsv"))
        mSettingsGeneral["ContinueFromCsv"] = mSettingsGeneral.value("StartAtSlice", 0).toInt() <= 0;
    // Start at Slice is used when continuing is off or the folder has no filenames.csv yet.
    mSettingsGeneral["StartAtSlice"] =
        qMax(1, mSettingsGeneral.value("StartAtSlice", 1).toInt());
    // Migrate the previous single group size into both tilings so existing behavior is preserved.
    const int legacyTilesPerAcquisition = mSettingsGeneral.value("TilesPerAcquisition", 0).toInt();
    if (!mSettingsGeneral.contains("TilesInTiling1"))
        mSettingsGeneral["TilesInTiling1"] = legacyTilesPerAcquisition;
    if (!mSettingsGeneral.contains("TilesInTiling2"))
        mSettingsGeneral["TilesInTiling2"] = legacyTilesPerAcquisition;
    if (!mSettingsGeneral.contains("AcquisitionLabels"))
        mSettingsGeneral["AcquisitionLabels"] = "";
    // Compression is opt-in so upgrading cannot unexpectedly add CPU/disk work or remove `.nii` files.
    if (!mSettingsGeneral.contains("Compression"))
        mSettingsGeneral["Compression"] = false;
    // Preserve the established metadata output until an operator disables it in Settings.
    if (!mSettingsGeneral.contains("WriteRecordingJson"))
        mSettingsGeneral["WriteRecordingJson"] = true;
    if (mSettingsGeneral["SurfaceFindingDepth"].toInt() == 0)
    {
        mSettingsGeneral["SurfaceFindingDepth"] = 70;
        mSettingsGeneral["SurfaceFindingOffset"] = 15;
    }
    // Orientation maps default to the circular mean matching PSOCTRec, with the Linc system
    // depth drift. Values already saved in the settings are kept. A key that is present but
    // empty (an invalid QVariant, e.g. left by reading it with operator[]) counts as missing.
    if (!mSettingsGeneral.value("OrientationMethod").isValid())
        mSettingsGeneral["OrientationMethod"] = 1;
    if (!mSettingsGeneral.value("OrientationKappa").isValid())
        mSettingsGeneral["OrientationKappa"] = 0.341;
    // The birefringence map (_biref.nii) feeds the 3D optic-axis fit, so it is on by default.
    if (!mSettingsGeneral.value("SaveBirefringence").isValid())
        mSettingsGeneral["SaveBirefringence"] = true;
    if (!mSettingsGeneral.value("BirefringenceWavelengthUm").isValid())
        mSettingsGeneral["BirefringenceWavelengthUm"] = 1.31;
    if (mSettingsGeneral["FocusLayerCount"].toInt() == 0)
    {
        mSettingsGeneral["FocusLayerCount"] = 20;
        mSettingsGeneral["FocusLayerDepth"] = 5;
        mSettingsGeneral["FocusLayerOffset"] = 25;
    }
    mSettingsGeneral["Save12BitRaw"] = false;

    mSettingsScanPattern = s.value("Settings/ScanPattern").toMap();
    mSettingsScanPattern["AutoStop3D"] = true;
    if (mSettingsScanPattern.isEmpty())
    {
        mSettingsScanPattern["SizeX"] = 512;
        mSettingsScanPattern["SizeY"] = 512;
        mSettingsScanPattern["SizeZ"] = 1024;
        mSettingsScanPattern["SizeX2"] = 512;
        mSettingsScanPattern["FovX"] = 1;
        mSettingsScanPattern["FovY"] = 1;
        mSettingsScanPattern["FovZ"] = 3.65;
        mSettingsScanPattern["FovX2"] = 1;

        mSettingsScanPattern["PixelSizeX"] = 1.0*1000/512;
        mSettingsScanPattern["PixelSizeX2"] = 1.0*1000/512;
        mSettingsScanPattern["PixelSizeY"] = 1.0*1000/512;
        mSettingsScanPattern["PixelSizeZ"] = 3.65*1000/1024;
    }
    mSettingsAveraging = s.value("Settings/Averaging").toMap();
    if (mSettingsAveraging.isEmpty())
    {
        mSettingsAveraging["AScanAveraging"] = 1;
        mSettingsAveraging["BScanAveraging"] = 1;
        mSettingsAveraging["SpectrumAveraging"] = 1;
        mSettingsAveraging["Speed"] = 76;
    }

    mSettingsProcessing = s.value("Settings/Processing").toMap();
    if (mSettingsProcessing.isEmpty())
    {
        mSettingsProcessing["UndersamplingFilter"] = true;
        mSettingsProcessing["DispersionCompensation"] = true;
        mSettingsProcessing["DispersionFactor"] = 10;
        mSettingsProcessing["ApodizationWindow"] = SettingsProcessing::Gaussian;
        mSettingsProcessing["AlineJitterCorrection"] = false;
    }

    mSettingsRecording = s.value("Settings/Recording").toMap();
    if (mSettingsRecording.isEmpty())
    {
        mSettingsRecording["NumberOfFrames"] = 20;
    }

    mSettingsFocusDepth = s.value("Settings/FocusDepth").toMap();
    if (mSettingsFocusDepth.isEmpty())
    {
        mSettingsFocusDepth["ZPixelSize"] = 2.9;
        mSettingsFocusDepth["ErrorDepth"] = 5;
        mSettingsFocusDepth["IntendedDepth"] = 50;
        mSettingsFocusDepth["ThresholdSurfaceDiff"] = 5.5;
        mSettingsFocusDepth["ThresholdDepthStep"] = 10;
    }
}

Global* Global::ptr()
{
    return SelfPointer;
}

void Global::SetScanMode(int n)
{
    if (n != m_nScanMode)
    {
        m_nScanMode = n;
        emit ScanModeChanged(n);
    }
}

#ifndef DATASTRUCTURES_H
#define DATASTRUCTURES_H

#include <QString>

struct SettingsGeneral
{
    enum ExportDataFormt {
        PDF = 0, BMP, PNG, JPG, TIFF
    };

    enum ExportSliceDirection {
        YZ = 0, XZ, XY
    };

    enum StorageFormat {
        Processed = 0, Spectral, SpectralAndProcessed
    };

    QString     datasetFolder;
    QString     fileNameTemplate; // Optional stem containing recording filename placeholders.
    int         startChunk; // First positive integer substituted for `$chunk$` in a new session.
    int         tilesInTiling1; // Expected tile count before the first mosaic tiling ends.
    int         tilesInTiling2; // Independently configured tile count for the second mosaic tiling.
    QString     acquisitionLabels; // Semicolon-separated human labels substituted into `$acq$`.
    QString     exportFolder;
    int     exportDataFormat;
    int     exportSliceDirection;
    int     storageFormat;
    bool    transferGeometrySettings;
    bool    activateDataset;
};

struct SettingsScanPattern {
    int     sizeX;
    int     sizeY;
    int     sizeZ;
    double  fovX;
    double  fovY;
    double  fovZ;
    double  pixelSizeX;
    double  pixelSizeY;
    double  pixelSizeZ;
    bool    fixedPixelSize;
};

struct SettingsAveraging
{
    int     aScanAveraging;
    int     bScanAveraging;
    int     spectrumAveraging;
    double  speed;
};

struct SettingsProcessing
{
    enum ApodizationWindow {
        Gaussian = 0, Hanning
    };

    enum InterpolationMethod {
        Linear = 0, Cubic
    };

    bool    imageFieldCorrection;
    bool    undersamplingFilter;
    bool    autocorrelationCompensation;
    int     dispersionCompensationInterpolation;
    int     dispersionFactor;
    int     apodizationWindow;
    bool    spectralShaping;
};

struct SettingsRecording {
    bool    stopRecordingByFrame;
    int     numberOfFrames;
};


#endif // DATASTRUCTURES_H

/// @file ScanMetadataWriter.h
/// Declares the atomic writer for one compact scientific JSON manifest per recording session.
#ifndef SCANMETADATAWRITER_H
#define SCANMETADATAWRITER_H

#include <QString>
#include <QVariantList>
#include <QVariantMap>

/// Serializes only acquisition geometry, live spectral calibration, and en-face projection inputs.
class ScanMetadataWriter
{
  public:
    /// Writes or atomically updates the compact manifest shared by a recording session.
    /// @param manifestFileName Absolute destination path for the session JSON.
    /// @param scanMode Current `Global::ScanMode` integer.
    /// @param liveProcessingState Exact interpolation and dispersion values from the active worker.
    /// @param recordingUnits Accumulated units; each supplies the effective acquisition settings.
    /// @param error Receives a human-readable failure reason when supplied.
    /// @return True only after an atomic JSON commit succeeds.
    static bool Write(const QString& manifestFileName, int scanMode,
                      const QVariantMap& liveProcessingState, const QVariantList& recordingUnits,
                      QString* error = 0);
};

#endif // SCANMETADATAWRITER_H

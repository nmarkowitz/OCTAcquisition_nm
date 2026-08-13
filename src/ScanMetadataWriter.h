/// @file ScanMetadataWriter.h
/// Declares the atomic writer for one portable JSON manifest per manual recording session.
#ifndef SCANMETADATAWRITER_H
#define SCANMETADATAWRITER_H

#include <QString>
#include <QVariantList>
#include <QVariantMap>

/// Serializes all session outputs, settings, processing instructions, and embedded calibration.
class ScanMetadataWriter
{
public:
    /// Writes or atomically updates the one manifest shared by a complete recording session.
    /// @param manifestFileName Absolute destination path for the session JSON.
    /// @param scanMode Current `Global::ScanMode` integer.
    /// @param sessionStartedUtc Stable UTC timestamp retained across automatic tiles/volumes.
    /// @param groupedSettings Original settings grouped by their owning UI panel.
    /// @param liveProcessingState Reference-dependent values copied from the active processor.
    /// @param objective Selected objective definition, including dispersion calibration selection.
    /// @param configPath Directory containing objective dispersion-compensation text files.
    /// @param recordingUnits Accumulated per-tile settings and output files in acquisition order.
    /// @param error Receives a human-readable failure reason when supplied.
    /// @return True only after an atomic JSON commit succeeds.
    static bool Write(const QString& manifestFileName,
                      int scanMode,
                      const QString& sessionStartedUtc,
                      const QVariantMap& groupedSettings,
                      const QVariantMap& liveProcessingState,
                      const QVariantMap& objective,
                      const QString& configPath,
                      const QVariantList& recordingUnits,
                      QString* error = 0);
};

#endif // SCANMETADATAWRITER_H

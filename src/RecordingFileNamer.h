/// @file RecordingFileNamer.h
/// Declares the session-scoped formatter that turns a user filename template into collision-safe
/// processed and spectral filenames for each automatically repeated acquisition tile.
#ifndef RECORDINGFILENAMER_H
#define RECORDINGFILENAMER_H

#include <QString>
#include <QStringList>

/// Names and indices reserved for one tile in the current manual Record session.
struct RecordingFileNames
{
    QString processedFileName; // Processed NIfTI filename, without its dataset-directory prefix.
    QString spectralFileName; // Spectral NIfTI/raw filename, without its dataset-directory prefix.
    qlonglong tileOrdinal; // Zero-based tile position across the complete Record session.
    int acquisitionNumber; // One-based tiling/group number derived from the two configured sizes.
    int chunkNumber; // One-based tile number within the current acquisition group.
    QString acquisitionLabel; // User label for the group, or its zero-padded numeric fallback.
};

/// Expands recording filename placeholders while owning the counter for one Record session.
///
/// Supported placeholders are `$chunk$`, `$acq$`, `$type$`, and `$remote$`. The chunk counter
/// advances once per call to `NextFileNames()`, even when both processed and spectral files are
/// produced, so both files describe the same physical tile.
class RecordingFileNamer
{
public:
    /// Creates a disabled generator whose first generated tile would have ordinal zero.
    RecordingFileNamer();

    /// Applies the persisted naming controls without changing the current session counter.
    /// @param fileNameTemplate Optional filename stem containing `$chunk$` and other placeholders.
    /// @param tilesInTilingOne Number of tiles before Tiling 1 advances to Tiling 2.
    /// @param tilesInTilingTwo Number of tiles in Tiling 2 before any overflow group begins.
    /// @param acquisitionLabels Semicolon-separated labels substituted into successive `$acq$` groups.
    void Configure(const QString& fileNameTemplate,
                   int tilesInTilingOne,
                   int tilesInTilingTwo,
                   const QString& acquisitionLabels);

    /// Resets the next generated name to acquisition 1, chunk 1 for a new manual Record session.
    void StartSession();

    /// Moves the counter back one tile so an error retry reuses the failed tile's intended name.
    void RetryLastTile();

    /// Reports whether a non-empty custom filename template is configured.
    /// @return True when `NextFileNames()` should replace legacy filename construction.
    bool IsEnabled() const;

    /// Reserves and formats the names belonging to the next physical tile.
    /// @param storageFormat `SettingsGeneral::StorageFormat` value selecting processed/raw/both.
    /// @param save12BitRaw True when spectral output uses `.raw`; false uses `.nii`.
    /// @param remoteName Optional name supplied by the OCT network client for `$remote$`.
    /// @return Both possible filenames plus the acquisition/chunk values used to build them.
    RecordingFileNames NextFileNames(int storageFormat,
                                     bool save12BitRaw,
                                     const QString& remoteName);

    /// Checks a proposed Settings-dialog configuration before it is persisted.
    /// @param fileNameTemplate Optional user template to inspect.
    /// @param tilesInTilingOne Expected number of tiles in the first mosaic tiling.
    /// @param tilesInTilingTwo Expected number of tiles in the second mosaic tiling.
    /// @param acquisitionLabels Semicolon-separated `$acq$` values.
    /// @return Empty text when valid; otherwise a message suitable for a warning dialog.
    static QString Validate(const QString& fileNameTemplate,
                            int tilesInTilingOne,
                            int tilesInTilingTwo,
                            const QString& acquisitionLabels);

private:
    /// Splits, trims, and removes empty acquisition labels from the Settings text field.
    static QStringList ParseAcquisitionLabels(const QString& acquisitionLabels);

    /// Replaces characters forbidden in a Windows filename while preserving readable metadata.
    static QString SanitizeFileName(QString fileName);

    /// Removes a user-supplied `.nii` or `.raw` suffix because output type controls the extension.
    static QString RemoveKnownExtension(QString fileName);

    /// Expands one output type using the already calculated tile/acquisition context.
    QString ExpandFileName(const QString& outputType,
                           const QString& extension,
                           const QString& remoteName,
                           int chunkNumber,
                           const QString& acquisitionLabel,
                           bool appendTypeWhenMissing) const;

    QString m_fileNameTemplate; // User-entered filename stem; empty preserves legacy naming.
    int m_tilesInTilingOne; // First tiling size; zero means chunk increases for the whole session.
    int m_tilesInTilingTwo; // Second tiling size; zero leaves the post-Tiling-1 group unbounded.
    QStringList m_acquisitionLabels; // Ordered human-readable values substituted for `$acq$`.
    qlonglong m_nextTileOrdinal; // Zero-based session tile reserved by the next generation call.
};

#endif // RECORDINGFILENAMER_H

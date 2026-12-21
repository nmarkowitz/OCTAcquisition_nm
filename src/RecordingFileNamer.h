/// @file RecordingFileNamer.h
/// Declares the session-scoped slice/tiling counter, descriptive-name formatter, and filenames.csv log.
#ifndef RECORDINGFILENAMER_H
#define RECORDINGFILENAMER_H

#include <QString>
#include <QStringList>

/// Position and descriptive names reserved for one tile in the current manual Record session.
struct RecordingFileNames
{
    QString processedDescName; // Descriptive processed name for filenames.csv; empty without a template.
    QString spectralDescName; // Descriptive spectral name for filenames.csv; empty without a template.
    qlonglong tileOrdinal; // Zero-based tile position across the complete Record session.
    int sliceNumber; // One-based slice; advances after Tiling 1 plus Tiling 2 tiles.
    int acquisitionNumber; // One-based tiling within the slice (1 = Tiling 1, 2 = Tiling 2).
    int chunkNumber; // One-based tile number within the current tiling.
    QString acquisitionLabel; // User label for the tiling, or its zero-padded numeric fallback.
};

/// One completed data file in filenames.csv.
struct FileNameMappingRow
{
    FileNameMappingRow() : number(0), slice(0), tile(0) {}
    QString rawName; // Filename actually written in the dataset directory, e.g. spectral_0001.nii.
    QString descName; // Descriptive name expanded from the template; never written to disk.
    qlonglong number; // Spectral sequence number; zero when the file has none (e.g. derived maps).
    int slice; // One-based slice; zero when unknown.
    QString acq; // Acquisition label of the tiling; empty when unknown.
    int tile; // One-based tile within the tiling; zero when unknown.
    QString dateTime; // UTC ISO-8601 creation time of the completed file.
    QString json; // Recording-session JSON filename, when JSON output is enabled.
    QString flags; // Problems found while recording this file, ';'-separated; empty when none.
};

/// Last tile recorded in filenames.csv, used to resume after Stop or an application restart.
struct RecordedTilePosition
{
    RecordedTilePosition() : valid(false), number(0), slice(0), tile(0) {}
    bool valid; // True when a row with number, slice, and tile was found.
    qlonglong number; // Spectral sequence number of that row.
    int slice; // One-based slice of that row.
    QString acq; // Acquisition label of that row.
    int tile; // One-based tile within the tiling of that row.
};

/// Counts slice/tiling/tile positions and expands descriptive names for one Record session.
///
/// Data files are always written as `spectral_####`; the template only names the
/// filenames.csv `descname` column. Supported placeholders are `{tile}`/`{chunk}` (tile within
/// its tiling), `{slice}` (slice number), `{acq}`, and `{modality}` (`{type}` is a legacy alias for
/// `{modality}`). Numbers are zero padded to four digits by default, or to an explicit width such
/// as `{tile:05d}`. With Tiles in Tiling 1 = N1 and Tiles in Tiling 2 = N2, a slice holds N1 tiles
/// of acquisition 1 followed by N2 tiles of acquisition 2, then the next slice starts.
class RecordingFileNamer
{
public:
    /// Creates a disabled generator positioned at slice 1, tile 1.
    RecordingFileNamer();

    /// Applies the persisted naming controls without changing the current session counter.
    /// @param fileNameTemplate Optional descriptive-name stem containing `{tile}` and other placeholders.
    /// @param tilesInTilingOne Tiles of acquisition 1 per slice (N1); zero disables slice cycling.
    /// @param tilesInTilingTwo Tiles of acquisition 2 per slice (N2); zero means one tiling per slice.
    /// @param acquisitionLabels Semicolon-separated labels substituted into successive `{acq}` tilings.
    void Configure(const QString& fileNameTemplate,
                   int tilesInTilingOne,
                   int tilesInTilingTwo,
                   const QString& acquisitionLabels);

    /// Starts a session whose first tile is `tileInSlice` (1-based, Tiling 1 then Tiling 2) of `slice`.
    void StartSession(int slice = 1, qlonglong tileInSlice = 1);

    /// Starts a session at the tile after `position`, the last tile in filenames.csv.
    /// @return False when the row's acquisition label cannot be matched to a tiling.
    bool StartSessionAfter(const RecordedTilePosition& position);

    /// Moves the counter back one tile so an error retry reuses the failed tile's position.
    void RetryLastTile();

    /// Reports whether a non-empty template is configured.
    /// @return True when `NextFileNames()` produces descriptive names.
    bool IsEnabled() const;

    /// Reports whether Tiles in Tiling 1 is set, so tiles are counted into slices and tilings.
    bool UsesTilings() const;

    /// Reserves the position and descriptive names belonging to the next physical tile.
    /// @param storageFormat `SettingsGeneral::StorageFormat` value selecting processed/raw/both.
    /// @param save12BitRaw True when spectral output uses `.raw`; false uses `.nii`.
    RecordingFileNames NextFileNames(int storageFormat,
                                     bool save12BitRaw);

    /// Checks a proposed Settings-dialog configuration before it is persisted.
    /// @return Empty text when valid; otherwise a message suitable for a warning dialog.
    static QString Validate(const QString& fileNameTemplate,
                            int storageFormat,
                            int tilesInTilingOne,
                            int tilesInTilingTwo,
                            const QString& acquisitionLabels);

    /// Finds the greatest sequence used by a short spectral filename in one dataset directory.
    /// @return Greatest number from `spectral_####.nii`, `.nii.gz`, or `.raw`; zero when absent.
    static qlonglong FindLastSpectralNumber(const QString& datasetDirectory);

    /// Finds the greatest spectral number on disk or in filenames.csv, so a deleted file's number
    /// is never reused.
    static qlonglong FindLastRecordedNumber(const QString& datasetDirectory);

    /// Reads the row with the greatest spectral number that carries a slice and tile.
    static RecordedTilePosition FindLastRecordedPosition(const QString& datasetDirectory);

    /// Atomically adds or replaces (by `rawName`) one row of filenames.csv.
    /// Older CSV layouts are migrated to `rawname,descname,number,slice,acq,tile,datetime,json,flags`.
    /// @return True after the mapping is safely committed; false without replacing the old CSV.
    static bool UpdateFileNameMapping(const QString& datasetDirectory,
                                      const FileNameMappingRow& row,
                                      QString* error = 0);

    /// Adds `flags` (';'-separated) to the `flags` column of an existing row, matched by raw name
    /// with or without a trailing `.gz`. Flags already present are not repeated.
    /// @return False when the CSV could not be read or written; `*found` says whether the row exists.
    static bool AddFileFlags(const QString& datasetDirectory, const QString& rawName,
                             const QString& flags, bool* found = 0, QString* error = 0);

    /// Merges two ';'-separated flag lists, keeping the first list's order and dropping repeats.
    static QString MergeFlags(const QString& existing, const QString& added);

private:
    /// Splits, trims, and removes empty acquisition labels from the Settings text field.
    static QStringList ParseAcquisitionLabels(const QString& acquisitionLabels);

    /// Replaces characters forbidden in a Windows filename while preserving readable metadata.
    static QString SanitizeFileName(QString fileName);

    /// Removes a user-supplied `.nii` or `.raw` suffix because output type controls the extension.
    static QString RemoveKnownExtension(QString fileName);

    /// Quotes one CSV field when needed and doubles embedded quote characters.
    static QString EscapeCsvField(QString value);

    /// Splits one CSV line, honoring double-quoted fields.
    static QStringList SplitCsvLine(const QString& line);

    /// Reads filenames.csv as a header plus rows; false when it exists but cannot be read.
    static bool ReadCsv(const QString& csvFileName, QStringList* header,
                        QList<QStringList>* rows, QString* error);

    /// Spectral sequence number in a `spectral_####` filename; zero when it has none.
    static qlonglong SpectralNumberFromName(const QString& fileName);

    /// Tiles in one slice cycle, or zero when slices are not counted.
    qlonglong SliceCycle() const;

    /// Expands one output type using the already calculated tile/acquisition context.
    QString ExpandFileName(const QString& outputType,
                           const QString& extension,
                           int sliceNumber,
                           int chunkNumber,
                           const QString& acquisitionLabel) const;

    QString m_fileNameTemplate; // User-entered descriptive-name stem; empty disables descnames.
    int m_tilesInTilingOne; // N1; zero means tile numbers increase for the whole session.
    int m_tilesInTilingTwo; // N2; zero means a slice holds only Tiling 1.
    QStringList m_acquisitionLabels; // Ordered human-readable values substituted for `{acq}`.
    int m_startSlice; // Slice of the session's first tile.
    qlonglong m_startOffset; // Zero-based offset of the session's first tile within its slice.
    qlonglong m_nextTileOrdinal; // Zero-based session tile reserved by the next generation call.
};

#endif // RECORDINGFILENAMER_H

/// @file RecordingFileNamer.cpp
/// Implements slice/tiling counting, descriptive naming, spectral sequence discovery, and the atomic
/// filenames.csv log.
#include "RecordingFileNamer.h"

#include "DataStructures.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>

namespace
{
// Column order written by UpdateFileNameMapping; older layouts are migrated to it.
const QStringList kCsvColumns = QStringList()
    << "rawname" << "descname" << "number" << "slice" << "acq" << "tile" << "datetime" << "json"
    << "flags";

/// Value of a named column, or empty when the column or field is absent.
QString Field(const QStringList& header, const QStringList& row, const QString& column)
{
    const int index = header.indexOf(column);
    return index >= 0 && index < row.size() ? row[index].trimmed() : QString();
}

/// Raw filename of a row: `rawname` in current/mapping layouts, `filename` in the previous one.
QString RawNameField(const QStringList& header, const QStringList& row)
{
    return header.contains("rawname") ? Field(header, row, "rawname")
                                      : Field(header, row, "filename");
}

/// Writes a positive number, or an empty field for zero (unknown).
QString NumberField(qlonglong value)
{
    return value > 0 ? QString::number(value) : QString();
}
}

RecordingFileNamer::RecordingFileNamer() :
    m_tilesInTilingOne(0),
    m_tilesInTilingTwo(0),
    m_startSlice(1),
    m_startOffset(0),
    m_nextTileOrdinal(0)
{
}

void RecordingFileNamer::Configure(const QString& fileNameTemplate,
                                   int tilesInTilingOne,
                                   int tilesInTilingTwo,
                                   const QString& acquisitionLabels)
{
    m_fileNameTemplate = fileNameTemplate.trimmed();
    // Defensive clamping also protects callers other than the validated Settings dialog.
    m_tilesInTilingOne = qMax(0, tilesInTilingOne);
    m_tilesInTilingTwo = qMax(0, tilesInTilingTwo);
    m_acquisitionLabels = ParseAcquisitionLabels(acquisitionLabels);
}

void RecordingFileNamer::StartSession(int slice, qlonglong tileInSlice)
{
    m_startSlice = qMax(1, slice);
    m_startOffset = qMax<qlonglong>(1, tileInSlice) - 1;
    m_nextTileOrdinal = 0;
}

bool RecordingFileNamer::StartSessionAfter(const RecordedTilePosition& position)
{
    if (!position.valid)
        return false;

    // Find which tiling the last row belonged to: its label's position, or a numeric fallback label.
    int acquisitionNumber = 0;
    for (int index = 0; index < m_acquisitionLabels.size(); ++index)
    {
        if (m_acquisitionLabels[index].compare(position.acq, Qt::CaseInsensitive) == 0)
            acquisitionNumber = index + 1;
    }
    if (acquisitionNumber == 0)
    {
        bool numeric = false;
        const int value = position.acq.toInt(&numeric);
        if (numeric && value >= 1)
            acquisitionNumber = value;
        else if (!UsesTilings())
            acquisitionNumber = 1;
        else
            return false;
    }

    // Offset of the last tile within its slice; the session starts one tile later.
    const qlonglong lastOffset =
        (acquisitionNumber >= 2 ? m_tilesInTilingOne : 0) + position.tile - 1;
    m_startSlice = qMax(1, position.slice);
    m_startOffset = qMax<qlonglong>(0, lastOffset + 1);
    m_nextTileOrdinal = 0;
    return true;
}

void RecordingFileNamer::RetryLastTile()
{
    // The retry should replace the incomplete output rather than consume a new position.
    if (m_nextTileOrdinal > 0)
        --m_nextTileOrdinal;
}

bool RecordingFileNamer::IsEnabled() const
{
    return !m_fileNameTemplate.isEmpty();
}

bool RecordingFileNamer::UsesTilings() const
{
    return m_tilesInTilingOne > 0;
}

qlonglong RecordingFileNamer::SliceCycle() const
{
    if (m_tilesInTilingOne <= 0)
        return 0;
    return static_cast<qlonglong>(m_tilesInTilingOne) + m_tilesInTilingTwo;
}

RecordingFileNames RecordingFileNamer::NextFileNames(int storageFormat,
                                                     bool save12BitRaw)
{
    RecordingFileNames names; // Complete naming context returned to the recording orchestrator.
    names.tileOrdinal = m_nextTileOrdinal;

    // Tiles cycle through N1 of Tiling 1 then N2 of Tiling 2, then the next slice begins.
    const qlonglong position = m_startOffset + m_nextTileOrdinal;
    const qlonglong cycle = SliceCycle();
    qlonglong withinSlice = position;
    names.sliceNumber = m_startSlice;
    if (cycle > 0)
    {
        names.sliceNumber = m_startSlice + static_cast<int>(position / cycle);
        withinSlice = position % cycle;
    }
    if (m_tilesInTilingOne > 0 && withinSlice >= m_tilesInTilingOne)
    {
        names.acquisitionNumber = 2;
        names.chunkNumber = static_cast<int>(withinSlice - m_tilesInTilingOne) + 1;
    }
    else
    {
        names.acquisitionNumber = 1;
        names.chunkNumber = static_cast<int>(withinSlice) + 1;
    }

    // Prefer the corresponding human label, then fall back to an unambiguous tiling number.
    const int labelIndex = names.acquisitionNumber - 1;
    if (labelIndex >= 0 && labelIndex < m_acquisitionLabels.size())
        names.acquisitionLabel = m_acquisitionLabels[labelIndex];
    else
        names.acquisitionLabel = QString("%1").arg(names.acquisitionNumber, 4, 10, QChar('0'));

    if (IsEnabled())
    {
        const bool writesProcessed =
            storageFormat == SettingsGeneral::Processed ||
            storageFormat == SettingsGeneral::SpectralAndProcessed;
        const bool writesSpectral =
            storageFormat == SettingsGeneral::Spectral ||
            storageFormat == SettingsGeneral::SpectralAndProcessed;
        // Generate both names from the same counters. Validation requires {modality} when both are saved.
        if (writesProcessed)
        {
            names.processedDescName = ExpandFileName(
                "processed", ".nii", names.sliceNumber, names.chunkNumber,
                names.acquisitionLabel);
        }
        if (writesSpectral)
        {
            names.spectralDescName = ExpandFileName(
                "spectral", save12BitRaw ? ".raw" : ".nii", names.sliceNumber,
                names.chunkNumber, names.acquisitionLabel);
        }
    }

    // Commit exactly one tile after every selected output has used the shared context.
    ++m_nextTileOrdinal;
    return names;
}

QString RecordingFileNamer::Validate(const QString& fileNameTemplate,
                                     int storageFormat,
                                     int tilesInTilingOne,
                                     int tilesInTilingTwo,
                                     const QString& acquisitionLabels)
{
    // Tiling settings place every tile in filenames.csv, with or without a template.
    // Tiling 2 cannot be positioned in a slice unless the first tiling has a known boundary.
    if (tilesInTilingTwo > 0 && tilesInTilingOne <= 0)
        return "Set Tiles in Tiling 1 before configuring Tiles in Tiling 2.";

    const QStringList labels = ParseAcquisitionLabels(acquisitionLabels);
    // Labels have no defined transition point when tiling boundaries are disabled.
    if (labels.size() > 1 && tilesInTilingOne <= 0)
        return "Set Tiles in Tiling 1 when more than one acquisition label is provided.";
    if (labels.size() > 2)
        return "Enter at most two acquisition labels, one for each configured tiling.";
    QSet<QString> uniqueLabels;
    // Duplicate labels would make the two tilings indistinguishable, so compare case-insensitively.
    foreach (const QString& label, labels)
    {
        const QString normalizedLabel = SanitizeFileName(label).toLower();
        if (normalizedLabel.isEmpty())
            return QString("Acquisition label '%1' does not contain a usable filename character.")
                .arg(label);
        if (uniqueLabels.contains(normalizedLabel))
            return QString("Acquisition label '%1' duplicates another label after filename cleanup.")
                .arg(label);
        uniqueLabels.insert(normalizedLabel);
    }

    const QString trimmedTemplate = fileNameTemplate.trimmed();
    // Empty intentionally records no descriptive names; data files are spectral_#### either way.
    if (trimmedTemplate.isEmpty())
        return QString();

    if (trimmedTemplate.contains('$'))
        return "Dollar-delimited placeholders are no longer supported. Use curly brackets, for example {tile}.";

    const QRegularExpression placeholderExpression(
        "\\{([A-Za-z_][A-Za-z0-9_]*)(?::([^{}]+))?\\}");
    QRegularExpressionMatchIterator matches = placeholderExpression.globalMatch(trimmedTemplate);
    QSet<QString> placeholders;
    while (matches.hasNext())
    {
        const QRegularExpressionMatch match = matches.next();
        const QString variable = match.captured(1).toLower();
        const QString format = match.captured(2);
        // `{type}` remains a legacy alias for `{modality}` so previously saved templates still work.
        if (variable != "tile" && variable != "slice" && variable != "chunk" && variable != "acq" &&
            variable != "modality" && variable != "type")
        {
            return QString("Unsupported filename placeholder: %1").arg(match.captured(0));
        }
        if (!format.isEmpty())
        {
            if (variable != "tile" && variable != "slice" && variable != "chunk")
                return QString("Only {tile}, {chunk} and {slice} support numeric formatting: %1")
                    .arg(match.captured(0));
            const QRegularExpression numericFormat("^0([1-9][0-9]?)d$");
            const QRegularExpressionMatch formatMatch = numericFormat.match(format);
            if (!formatMatch.hasMatch() || formatMatch.captured(1).toInt() > 32)
            {
                return QString("Unsupported numeric format in %1. Use zero padding such as "
                               "{tile:05d} (up to 32 digits).")
                    .arg(match.captured(0));
            }
        }
        placeholders.insert(variable);
    }

    QString literalText = trimmedTemplate;
    literalText.remove(placeholderExpression);
    if (literalText.contains('{') || literalText.contains('}'))
        return "Every curly bracket must form a supported placeholder such as {tile:05d}.";

    // Every descriptive name must vary by tile. {slice} used to be an alias for {tile}; it now
    // means the slice number, so an old template that used only {slice} must be updated.
    if (!placeholders.contains("tile") && !placeholders.contains("chunk"))
        return "The file name template must contain {tile} (or {chunk}). Note that {slice} now "
               "means the slice number, not the tile number.";
    // Tile numbers restart in each tiling and each slice, so both must appear in the name.
    if (tilesInTilingOne > 0 && !placeholders.contains("acq"))
        return "The template must contain {acq} when a tiling tile count is configured.";
    if (tilesInTilingOne > 0 && !placeholders.contains("slice"))
        return "The template must contain {slice} when a tiling tile count is configured.";
    if (storageFormat == SettingsGeneral::SpectralAndProcessed &&
        !placeholders.contains("modality") && !placeholders.contains("type"))
        return "The template must contain {modality} when both spectral and processed data are saved.";
    // Supplying labels without using them is almost certainly an operator configuration mistake.
    if (!labels.isEmpty() && !placeholders.contains("acq"))
        return "The template must contain {acq} when acquisition labels are provided.";

    return QString();
}

qlonglong RecordingFileNamer::SpectralNumberFromName(const QString& fileName)
{
    const QRegularExpression spectralName(
        "^spectral_(\\d+)\\.(?:nii(?:\\.gz)?|raw)$",
        QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch match = spectralName.match(fileName.trimmed());
    if (!match.hasMatch())
        return 0;
    bool converted = false;
    const qlonglong number = match.captured(1).toLongLong(&converted);
    return converted ? number : 0;
}

qlonglong RecordingFileNamer::FindLastSpectralNumber(const QString& datasetDirectory)
{
    const QDir directory(datasetDirectory);
    const QStringList filters = QStringList()
        << "spectral_*.nii" << "spectral_*.nii.gz" << "spectral_*.raw";
    const QStringList fileNames = directory.entryList(filters, QDir::Files, QDir::Name);

    qlonglong greatestNumber = 0;
    foreach (const QString& fileName, fileNames)
        greatestNumber = qMax(greatestNumber, SpectralNumberFromName(fileName));
    return greatestNumber;
}

qlonglong RecordingFileNamer::FindLastRecordedNumber(const QString& datasetDirectory)
{
    qlonglong greatestNumber = FindLastSpectralNumber(datasetDirectory);

    // filenames.csv outlives deleted spectral files, so its numbers stay reserved.
    QStringList header;
    QList<QStringList> rows;
    QString error;
    const QString csvFileName = QDir(datasetDirectory).filePath("filenames.csv");
    if (!ReadCsv(csvFileName, &header, &rows, &error))
        return greatestNumber;
    foreach (const QStringList& row, rows)
    {
        greatestNumber = qMax(greatestNumber, Field(header, row, "number").toLongLong());
        greatestNumber = qMax(greatestNumber, SpectralNumberFromName(RawNameField(header, row)));
    }
    return greatestNumber;
}

RecordedTilePosition RecordingFileNamer::FindLastRecordedPosition(const QString& datasetDirectory)
{
    RecordedTilePosition last;
    QStringList header;
    QList<QStringList> rows;
    QString error;
    const QString csvFileName = QDir(datasetDirectory).filePath("filenames.csv");
    if (!ReadCsv(csvFileName, &header, &rows, &error))
        return last;
    foreach (const QStringList& row, rows)
    {
        const qlonglong number = Field(header, row, "number").toLongLong();
        const int slice = Field(header, row, "slice").toInt();
        const int tile = Field(header, row, "tile").toInt();
        // Derived maps and old-format rows carry no position and cannot anchor a resume.
        if (number <= 0 || slice <= 0 || tile <= 0 || (last.valid && number <= last.number))
            continue;
        last.valid = true;
        last.number = number;
        last.slice = slice;
        last.tile = tile;
        last.acq = Field(header, row, "acq");
    }
    return last;
}

bool RecordingFileNamer::ReadCsv(const QString& csvFileName, QStringList* header,
                                 QList<QStringList>* rows, QString* error)
{
    header->clear();
    rows->clear();
    QFile file(csvFileName);
    if (!file.exists())
        return true;
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        if (error)
            *error = QString("Could not read filename mapping %1: %2")
                         .arg(csvFileName, file.errorString());
        return false;
    }
    const QStringList lines = QString::fromUtf8(file.readAll())
                                  .split(QRegularExpression("\\r?\\n"), Qt::SkipEmptyParts);
    file.close();
    if (lines.isEmpty())
        return true;

    foreach (const QString& column, SplitCsvLine(lines.first()))
        header->append(column.trimmed().toLower());
    if (header->isEmpty() ||
        (header->first() != "rawname" && header->first() != "filename"))
    {
        if (error)
            *error = QString("Filename log %1 does not have a recognized header.")
                         .arg(csvFileName);
        header->clear();
        return false;
    }
    for (int rowIndex = 1; rowIndex < lines.size(); ++rowIndex)
        rows->append(SplitCsvLine(lines[rowIndex]));
    return true;
}

QStringList RecordingFileNamer::SplitCsvLine(const QString& line)
{
    QStringList fields;
    QString field;
    bool quoted = false;
    for (int index = 0; index < line.size(); ++index)
    {
        const QChar character = line[index];
        if (quoted)
        {
            if (character == '"' && index + 1 < line.size() && line[index + 1] == '"')
            {
                field += '"';
                ++index;
            }
            else if (character == '"')
                quoted = false;
            else
                field += character;
        }
        else if (character == '"')
            quoted = true;
        else if (character == ',')
        {
            fields.append(field);
            field.clear();
        }
        else
            field += character;
    }
    fields.append(field);
    return fields;
}

bool RecordingFileNamer::UpdateFileNameMapping(const QString& datasetDirectory,
                                               const FileNameMappingRow& row,
                                               QString* error)
{
    const QDir directory(datasetDirectory);
    if (!directory.exists())
    {
        if (error)
            *error = QString("The recording directory does not exist: %1")
                         .arg(datasetDirectory);
        return false;
    }

    const QString csvFileName = directory.filePath("filenames.csv");
    QStringList header;
    QList<QStringList> existingRows;
    if (!ReadCsv(csvFileName, &header, &existingRows, error))
        return false;

    // The new row's fields, escaped for CSV.
    const QStringList fields = QStringList()
        << row.rawName << row.descName << NumberField(row.number) << NumberField(row.slice)
        << row.acq << NumberField(row.tile) << row.dateTime << row.json << row.flags;
    QStringList escapedRow;
    foreach (const QString& value, fields)
        escapedRow << EscapeCsvField(value);
    const QByteArray newLine = escapedRow.join(",").toUtf8() + "\r\n";

    // Retain every other completed-file row, migrated to the current columns by name. A row for
    // the same file (a retry, or added flags) is replaced where it stands, keeping the order.
    QByteArray output = kCsvColumns.join(",").toUtf8() + "\r\n";
    bool replaced = false;
    foreach (const QStringList& existingRow, existingRows)
    {
        const QString existingName = RawNameField(header, existingRow);
        if (existingName.isEmpty())
            continue;
        if (existingName.compare(row.rawName, Qt::CaseInsensitive) == 0)
        {
            if (!replaced)
                output += newLine;
            replaced = true;
            continue;
        }
        QStringList existingFields;
        existingFields << existingName;
        for (int column = 1; column < kCsvColumns.size(); ++column)
            existingFields << Field(header, existingRow, kCsvColumns[column]);
        QStringList escaped;
        foreach (const QString& value, existingFields)
            escaped << EscapeCsvField(value);
        output += escaped.join(",").toUtf8() + "\r\n";
    }

    if (!replaced)
        output += newLine;

    QSaveFile outputFile(csvFileName);
    // Write explicit CRLF bytes so the CSV is identical across Qt platform text translations.
    if (!outputFile.open(QIODevice::WriteOnly))
    {
        if (error)
            *error = QString("Could not create filename mapping %1: %2")
                         .arg(csvFileName, outputFile.errorString());
        return false;
    }
    if (outputFile.write(output) != output.size() || !outputFile.commit())
    {
        if (error)
            *error = QString("Could not commit filename mapping %1: %2")
                         .arg(csvFileName, outputFile.errorString());
        return false;
    }
    return true;
}

QString RecordingFileNamer::MergeFlags(const QString& existing, const QString& added)
{
    QStringList merged;
    foreach (const QString& flag, (existing + ";" + added).split(';', Qt::SkipEmptyParts))
    {
        const QString trimmed = flag.trimmed();
        if (!trimmed.isEmpty() && !merged.contains(trimmed))
            merged << trimmed;
    }
    return merged.join(";");
}

bool RecordingFileNamer::AddFileFlags(const QString& datasetDirectory, const QString& rawName,
                                      const QString& flags, bool* found, QString* error)
{
    if (found)
        *found = false;
    const QString csvFileName = QDir(datasetDirectory).filePath("filenames.csv");
    if (!QFile::exists(csvFileName))
        return true; // Nothing logged yet, so there is no row to flag.
    QStringList header;
    QList<QStringList> rows;
    if (!ReadCsv(csvFileName, &header, &rows, error))
        return false;

    // Compressed files are logged as .nii.gz; match either spelling.
    QString wanted = rawName;
    if (wanted.endsWith(".gz", Qt::CaseInsensitive))
        wanted.chop(3);
    foreach (const QStringList& fields, rows)
    {
        QString name = RawNameField(header, fields);
        QString bare = name;
        if (bare.endsWith(".gz", Qt::CaseInsensitive))
            bare.chop(3);
        if (bare.compare(wanted, Qt::CaseInsensitive) != 0)
            continue;

        // Rebuild the row from its named columns and rewrite it with the merged flags.
        FileNameMappingRow row;
        row.rawName = name;
        row.descName = Field(header, fields, "descname");
        row.number = Field(header, fields, "number").toLongLong();
        row.slice = Field(header, fields, "slice").toInt();
        row.acq = Field(header, fields, "acq");
        row.tile = Field(header, fields, "tile").toInt();
        row.dateTime = Field(header, fields, "datetime");
        row.json = Field(header, fields, "json");
        row.flags = MergeFlags(Field(header, fields, "flags"), flags);
        if (found)
            *found = true;
        return UpdateFileNameMapping(datasetDirectory, row, error);
    }
    return true;
}

QStringList RecordingFileNamer::ParseAcquisitionLabels(const QString& acquisitionLabels)
{
    QStringList parsedLabels; // Ordered non-empty labels returned to validation and expansion.
    const QStringList candidates = acquisitionLabels.split(';', Qt::KeepEmptyParts);
    // Preserve label order while discarding whitespace-only entries around repeated semicolons.
    foreach (const QString& candidate, candidates)
    {
        const QString trimmedCandidate = candidate.trimmed();
        if (!trimmedCandidate.isEmpty())
            parsedLabels.append(trimmedCandidate);
    }
    return parsedLabels;
}

QString RecordingFileNamer::SanitizeFileName(QString fileName)
{
    // Windows rejects control characters plus these nine punctuation characters in a component.
    fileName.replace(QRegularExpression("[<>:\"/\\\\|?*\\x00-\\x1F]"), "_");
    fileName = fileName.trimmed();
    // Windows also rejects a filename component ending in a space or period.
    while (fileName.endsWith('.') || fileName.endsWith(' '))
        fileName.chop(1);
    return fileName;
}

QString RecordingFileNamer::RemoveKnownExtension(QString fileName)
{
    // Extensions are selected from the actual processed/spectral writer configuration.
    if (fileName.endsWith(".nii", Qt::CaseInsensitive) ||
        fileName.endsWith(".raw", Qt::CaseInsensitive))
    {
        fileName.chop(4);
    }
    return fileName;
}

QString RecordingFileNamer::EscapeCsvField(QString value)
{
    const bool needsQuotes = value.contains(',') || value.contains('"') ||
                             value.contains('\r') || value.contains('\n');
    value.replace('"', "\"\"");
    return needsQuotes ? QString("\"") + value + "\"" : value;
}

QString RecordingFileNamer::ExpandFileName(const QString& outputType,
                                           const QString& extension,
                                           int sliceNumber,
                                           int chunkNumber,
                                           const QString& acquisitionLabel) const
{
    QString expandedName = RemoveKnownExtension(m_fileNameTemplate); // User-controlled name stem.
    const QRegularExpression placeholderExpression(
        "\\{([A-Za-z_][A-Za-z0-9_]*)(?::([^{}]+))?\\}");
    QRegularExpressionMatchIterator matches = placeholderExpression.globalMatch(expandedName);
    QString formattedName;
    int sourceOffset = 0;
    while (matches.hasNext())
    {
        const QRegularExpressionMatch match = matches.next();
        formattedName += expandedName.mid(sourceOffset, match.capturedStart() - sourceOffset);
        const QString variable = match.captured(1).toLower();
        const QString format = match.captured(2);
        // Unformatted numbers default to four zero-padded digits, e.g. 0001.
        const int width = format.isEmpty() ? 4 : format.mid(1, format.size() - 2).toInt();
        if (variable == "tile" || variable == "chunk")
            formattedName += QString("%1").arg(chunkNumber, width, 10, QChar('0'));
        else if (variable == "slice")
            formattedName += QString("%1").arg(sliceNumber, width, 10, QChar('0'));
        else if (variable == "acq")
            formattedName += acquisitionLabel;
        else if (variable == "modality" || variable == "type")
            formattedName += outputType;
        sourceOffset = match.capturedEnd();
    }
    formattedName += expandedName.mid(sourceOffset);
    expandedName = formattedName;
    expandedName = SanitizeFileName(expandedName);
    // Validation normally prevents an empty result, but retain a deterministic defensive fallback.
    if (expandedName.isEmpty())
        expandedName = outputType + QString("_%1").arg(chunkNumber, 4, 10, QChar('0'));
    return expandedName + extension;
}

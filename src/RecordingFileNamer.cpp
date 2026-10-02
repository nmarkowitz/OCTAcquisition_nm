/// @file RecordingFileNamer.cpp
/// Implements operator-specified naming, legacy sequence discovery, and the atomic filenames.csv log.
#include "RecordingFileNamer.h"

#include "DataStructures.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>

RecordingFileNamer::RecordingFileNamer() :
    m_startChunk(1),
    m_tilesInTilingOne(0),
    m_tilesInTilingTwo(0),
    m_nextTileOrdinal(0)
{
}

void RecordingFileNamer::Configure(const QString& fileNameTemplate,
                                   int startChunk,
                                   int tilesInTilingOne,
                                   int tilesInTilingTwo,
                                   const QString& acquisitionLabels)
{
    m_fileNameTemplate = fileNameTemplate.trimmed();
    // Defensive clamping also protects callers other than the validated Settings dialog.
    m_startChunk = qMax(1, startChunk);
    m_tilesInTilingOne = qMax(0, tilesInTilingOne);
    m_tilesInTilingTwo = qMax(0, tilesInTilingTwo);
    m_acquisitionLabels = ParseAcquisitionLabels(acquisitionLabels);
}

void RecordingFileNamer::StartSession()
{
    m_nextTileOrdinal = 0;
}

void RecordingFileNamer::RetryLastTile()
{
    // The retry should replace the incomplete output rather than consume a new chunk number.
    if (m_nextTileOrdinal > 0)
        --m_nextTileOrdinal;
}

bool RecordingFileNamer::IsEnabled() const
{
    return !m_fileNameTemplate.isEmpty();
}

RecordingFileNames RecordingFileNamer::NextFileNames(int storageFormat,
                                                     bool save12BitRaw)
{
    RecordingFileNames names; // Complete naming context returned to the recording orchestrator.
    names.tileOrdinal = m_nextTileOrdinal;

    // Tiling 1 owns the first configured number of tiles and honors resumed chunk numbering.
    if (m_tilesInTilingOne > 0 && m_nextTileOrdinal < m_tilesInTilingOne)
    {
        names.acquisitionNumber = 1;
        names.chunkNumber = static_cast<int>(m_nextTileOrdinal) + m_startChunk;
    }
    // Tiling 2 may have a different size and restarts its own chunk at 0001.
    else if (m_tilesInTilingOne > 0 && m_tilesInTilingTwo > 0 &&
             m_nextTileOrdinal < m_tilesInTilingOne + m_tilesInTilingTwo)
    {
        names.acquisitionNumber = 2;
        names.chunkNumber = static_cast<int>(m_nextTileOrdinal - m_tilesInTilingOne) + 1;
    }
    // Unexpected pulses after configured tilings receive a unique overflow acquisition and count.
    else if (m_tilesInTilingOne > 0)
    {
        const int completedConfiguredTilings = m_tilesInTilingTwo > 0 ? 2 : 1;
        const qlonglong configuredTileTotal = m_tilesInTilingOne + m_tilesInTilingTwo;
        names.acquisitionNumber = completedConfiguredTilings + 1;
        names.chunkNumber = static_cast<int>(m_nextTileOrdinal - configuredTileTotal) + 1;
    }
    else
    {
        names.acquisitionNumber = 1;
        names.chunkNumber = static_cast<int>(m_nextTileOrdinal) + m_startChunk;
    }

    // Prefer the corresponding human label, then fall back to an unambiguous group number.
    const int labelIndex = names.acquisitionNumber - 1;
    if (labelIndex >= 0 && labelIndex < m_acquisitionLabels.size())
        names.acquisitionLabel = m_acquisitionLabels[labelIndex];
    else
        names.acquisitionLabel = QString("%1").arg(names.acquisitionNumber, 4, 10, QChar('0'));

    const bool writesProcessed =
        storageFormat == SettingsGeneral::Processed ||
        storageFormat == SettingsGeneral::SpectralAndProcessed;
    const bool writesSpectral =
        storageFormat == SettingsGeneral::Spectral ||
        storageFormat == SettingsGeneral::SpectralAndProcessed;
    // Generate both names from the same counters. Validation requires {modality} when both are saved.
    if (writesProcessed)
    {
        names.processedFileName = ExpandFileName(
            "processed", ".nii", names.chunkNumber, names.acquisitionLabel);
    }
    if (writesSpectral)
    {
        names.spectralFileName = ExpandFileName(
            "spectral", save12BitRaw ? ".raw" : ".nii",
            names.chunkNumber, names.acquisitionLabel);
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
    const QString trimmedTemplate = fileNameTemplate.trimmed();
    // Empty intentionally selects the unchanged processed_####/spectral_#### legacy behavior.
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
        // `{slice}` and `{type}` remain legacy aliases for `{tile}` and `{modality}` so previously
        // saved templates still work.
        if (variable != "tile" && variable != "slice" && variable != "chunk" && variable != "acq" &&
            variable != "modality" && variable != "type")
        {
            return QString("Unsupported filename placeholder: %1").arg(match.captured(0));
        }
        if (!format.isEmpty())
        {
            if (variable != "tile" && variable != "slice" && variable != "chunk")
                return QString("Only {tile} and {chunk} support numeric formatting: %1")
                    .arg(match.captured(0));
            const QRegularExpression numericFormat("^0([1-9][0-9]?)d$");
            const QRegularExpressionMatch formatMatch = numericFormat.match(format);
            if (!formatMatch.hasMatch() || formatMatch.captured(1).toInt() > 32)
            {
                return QString("Unsupported numeric format in %1. Use zero padding such as "
                               "{tile:02d} (up to 32 digits).")
                    .arg(match.captured(0));
            }
        }
        placeholders.insert(variable);
    }

    QString literalText = trimmedTemplate;
    literalText.remove(placeholderExpression);
    if (literalText.contains('{') || literalText.contains('}'))
        return "Every curly bracket must form a supported placeholder such as {tile:04d}.";

    // Every custom name must vary by tile to prevent repeated runs from overwriting one another.
    if (!placeholders.contains("tile") && !placeholders.contains("slice") &&
        !placeholders.contains("chunk"))
        return "The file name template must contain {tile} (or {chunk}).";
    // Tiling 2 cannot be positioned in the session unless the first tiling has a known boundary.
    if (tilesInTilingTwo > 0 && tilesInTilingOne <= 0)
        return "Set Tiles in Tiling 1 before configuring Tiles in Tiling 2.";
    // Restarting chunk values also requires a tiling component to keep later groups unique.
    if (tilesInTilingOne > 0 && !placeholders.contains("acq"))
        return "The template must contain {acq} when a tiling tile count is configured.";
    if (storageFormat == SettingsGeneral::SpectralAndProcessed &&
        !placeholders.contains("modality") && !placeholders.contains("type"))
        return "The template must contain {modality} when both spectral and processed data are saved.";

    const QStringList labels = ParseAcquisitionLabels(acquisitionLabels);
    // Labels have no defined transition point when chunk grouping is disabled.
    if (labels.size() > 1 && tilesInTilingOne <= 0)
        return "Set Tiles in Tiling 1 when more than one acquisition label is provided.";
    if (labels.size() > 2)
        return "Enter at most two acquisition labels, one for each configured tiling.";
    // Supplying labels without using them is almost certainly an operator configuration mistake.
    if (!labels.isEmpty() && !placeholders.contains("acq"))
        return "The template must contain {acq} when acquisition labels are provided.";

    QSet<QString> uniqueLabels;
    // Duplicate labels would generate identical names after chunk restarts, so compare case-insensitively.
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

    return QString();
}

qlonglong RecordingFileNamer::FindLastSpectralNumber(const QString& datasetDirectory)
{
    const QDir directory(datasetDirectory);
    const QStringList filters = QStringList()
        << "spectral_*.nii" << "spectral_*.nii.gz" << "spectral_*.raw";
    const QStringList fileNames = directory.entryList(filters, QDir::Files, QDir::Name);
    const QRegularExpression spectralName(
        "^spectral_(\\d+)\\.(?:nii(?:\\.gz)?|raw)$",
        QRegularExpression::CaseInsensitiveOption);

    qlonglong greatestNumber = 0;
    foreach (const QString& fileName, fileNames)
    {
        const QRegularExpressionMatch match = spectralName.match(fileName);
        if (!match.hasMatch())
            continue;

        bool converted = false;
        const qlonglong number = match.captured(1).toLongLong(&converted);
        if (converted && number > greatestNumber)
            greatestNumber = number;
    }
    return greatestNumber;
}

bool RecordingFileNamer::UpdateFileNameMapping(const QString& datasetDirectory,
                                               const QString& fileName,
                                               const QString& creationDateTime,
                                               const QString& jsonFileName,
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
    QStringList retainedRows;
    QFile existingFile(csvFileName);
    if (existingFile.exists())
    {
        if (!existingFile.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            if (error)
                *error = QString("Could not read filename mapping %1: %2")
                             .arg(csvFileName, existingFile.errorString());
            return false;
        }

        const QString existingText = QString::fromUtf8(existingFile.readAll());
        existingFile.close();
        const QStringList existingRows =
            existingText.split(QRegularExpression("\\r?\\n"), Qt::SkipEmptyParts);
        const QString existingHeader = existingRows.isEmpty()
                                           ? QString()
                                           : existingRows.first().trimmed();
        const bool hasLegacyHeader = existingHeader.compare(
            "rawname,descname", Qt::CaseInsensitive) == 0;
        const bool hasMappingHeader = existingHeader.compare(
            "rawname,descname,datetime,json", Qt::CaseInsensitive) == 0;
        const bool hasCurrentHeader = existingHeader.compare(
            "filename,datetime,json", Qt::CaseInsensitive) == 0;
        if (!existingRows.isEmpty() && !hasLegacyHeader && !hasMappingHeader && !hasCurrentHeader)
        {
            if (error)
                *error = QString("Filename log %1 does not have a recognized header.")
                             .arg(csvFileName);
            return false;
        }

        // Retain every other completed-file row, but replace the current name during a retry.
        for (int rowIndex = 1; rowIndex < existingRows.size(); ++rowIndex)
        {
            const QString row = existingRows[rowIndex].trimmed();
            const QString existingName = row.section(',', 0, 0).trimmed();
            if (existingName.compare(fileName, Qt::CaseInsensitive) == 0)
                continue;
            if (hasCurrentHeader)
                retainedRows.append(row);
            else
            {
                // Migrate old mapping rows while keeping the real filename and available metadata.
                const QString dateTime = hasMappingHeader
                                             ? row.section(',', 2, 2).trimmed() : QString();
                const QString json = hasMappingHeader
                                         ? row.section(',', 3).trimmed() : QString();
                retainedRows.append(existingName + "," + dateTime + "," + json);
            }
        }
    }

    QSaveFile outputFile(csvFileName);
    // Write explicit CRLF bytes so the CSV is identical across Qt platform text translations.
    if (!outputFile.open(QIODevice::WriteOnly))
    {
        if (error)
            *error = QString("Could not create filename mapping %1: %2")
                         .arg(csvFileName, outputFile.errorString());
        return false;
    }

    QByteArray output("filename,datetime,json\r\n");
    foreach (const QString& row, retainedRows)
        output += row.toUtf8() + "\r\n";
    output += EscapeCsvField(fileName).toUtf8() + "," +
              EscapeCsvField(creationDateTime).toUtf8() + "," +
              EscapeCsvField(jsonFileName).toUtf8() + "\r\n";

    if (outputFile.write(output) != output.size() || !outputFile.commit())
    {
        if (error)
            *error = QString("Could not commit filename mapping %1: %2")
                         .arg(csvFileName, outputFile.errorString());
        return false;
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
        if (variable == "tile" || variable == "slice" || variable == "chunk")
        {
            // Unformatted tile numbers default to four zero-padded digits, e.g. 0001.
            const int width = format.isEmpty() ? 4 : format.mid(1, format.size() - 2).toInt();
            formattedName += QString("%1").arg(chunkNumber, width, 10, QChar('0'));
        }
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

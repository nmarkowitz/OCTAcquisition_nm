/// @file RecordingFileNamer.cpp
/// Implements descriptive naming, spectral sequence discovery, and the atomic filenames.csv map.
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
                                                     bool save12BitRaw,
                                                     const QString& remoteName)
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
    const bool writesBoth = writesProcessed && writesSpectral;

    // Generate both names from the same counters; `$type$` or an automatic suffix separates them.
    if (writesProcessed)
    {
        names.processedFileName = ExpandFileName(
            "processed", ".nii", remoteName, names.chunkNumber,
            names.acquisitionLabel, writesBoth);
    }
    if (writesSpectral)
    {
        names.spectralFileName = ExpandFileName(
            "spectral", save12BitRaw ? ".raw" : ".nii", remoteName,
            names.chunkNumber, names.acquisitionLabel, writesBoth);
    }

    // Preserve the former long OCT name as metadata rather than using it as an on-disk data name.
    // `$type$` now expands to `oct`, matching the modality suffix used by descriptive examples.
    names.descriptiveFileName = ExpandFileName(
        "oct", writesSpectral && save12BitRaw ? ".raw" : ".nii", remoteName,
        names.chunkNumber, names.acquisitionLabel, false);

    // Commit exactly one tile after every selected output has used the shared context.
    ++m_nextTileOrdinal;
    return names;
}

QString RecordingFileNamer::Validate(const QString& fileNameTemplate,
                                     int tilesInTilingOne,
                                     int tilesInTilingTwo,
                                     const QString& acquisitionLabels)
{
    const QString trimmedTemplate = fileNameTemplate.trimmed();
    // Empty intentionally selects the unchanged processed_####/spectral_#### legacy behavior.
    if (trimmedTemplate.isEmpty())
        return QString();

    // Every custom name must vary by tile to prevent repeated runs from overwriting one another.
    if (!trimmedTemplate.contains("$chunk$"))
        return "The file name template must contain $chunk$.";
    // Tiling 2 cannot be positioned in the session unless the first tiling has a known boundary.
    if (tilesInTilingTwo > 0 && tilesInTilingOne <= 0)
        return "Set Tiles in Tiling 1 before configuring Tiles in Tiling 2.";
    // Restarting chunk values also requires a tiling component to keep later groups unique.
    if (tilesInTilingOne > 0 && !trimmedTemplate.contains("$acq$"))
        return "The template must contain $acq$ when a tiling tile count is configured.";

    const QSet<QString> supportedPlaceholders =
        QSet<QString>() << "$chunk$" << "$acq$" << "$type$" << "$remote$";
    const QRegularExpression placeholderExpression("\\$[^$]+\\$");
    QRegularExpressionMatchIterator matches = placeholderExpression.globalMatch(trimmedTemplate);
    // Reject misspellings instead of silently leaving dollar-delimited text in every output name.
    while (matches.hasNext())
    {
        const QString placeholder = matches.next().captured(0);
        if (!supportedPlaceholders.contains(placeholder))
            return QString("Unsupported filename placeholder: %1").arg(placeholder);
    }

    const QStringList labels = ParseAcquisitionLabels(acquisitionLabels);
    // Labels have no defined transition point when chunk grouping is disabled.
    if (labels.size() > 1 && tilesInTilingOne <= 0)
        return "Set Tiles in Tiling 1 when more than one acquisition label is provided.";
    if (labels.size() > 2)
        return "Enter at most two acquisition labels, one for each configured tiling.";
    // Supplying labels without using them is almost certainly an operator configuration mistake.
    if (!labels.isEmpty() && !trimmedTemplate.contains("$acq$"))
        return "The template must contain $acq$ when acquisition labels are provided.";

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
                                               const QString& rawFileName,
                                               const QString& descriptiveFileName,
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
        const bool hasLegacyHeader =
            existingHeader.compare("rawname,descname", Qt::CaseInsensitive) == 0;
        const bool hasCurrentHeader =
            existingHeader.compare("rawname,descname,datetime,json", Qt::CaseInsensitive) == 0;
        if (!existingRows.isEmpty() && !hasLegacyHeader && !hasCurrentHeader)
        {
            if (error)
                *error = QString("Filename mapping %1 does not have the required "
                                 "rawname,descname,datetime,json header.")
                             .arg(csvFileName);
            return false;
        }

        // Retain every other mapping, but replace the current raw name during a retry.
        for (int rowIndex = 1; rowIndex < existingRows.size(); ++rowIndex)
        {
            const QString row = existingRows[rowIndex].trimmed();
            const QString existingRawName = row.section(',', 0, 0).trimmed();
            if (existingRawName.compare(rawFileName, Qt::CaseInsensitive) != 0)
                // Preserve legacy mappings while adding empty values for the two new columns.
                retainedRows.append(hasLegacyHeader ? row + ",," : row);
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

    QByteArray output("rawname,descname,datetime,json\r\n");
    foreach (const QString& row, retainedRows)
        output += row.toUtf8() + "\r\n";
    output += EscapeCsvField(rawFileName).toUtf8() + "," +
              EscapeCsvField(descriptiveFileName).toUtf8() + "," +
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
                                           const QString& remoteName,
                                           int chunkNumber,
                                           const QString& acquisitionLabel,
                                           bool appendTypeWhenMissing) const
{
    QString expandedName = RemoveKnownExtension(m_fileNameTemplate); // User-controlled name stem.
    const bool templateHasType = expandedName.contains("$type$");

    // Use four digits for stable lexical ordering and direct correspondence with `chunk-0001`.
    expandedName.replace("$chunk$", QString("%1").arg(chunkNumber, 4, 10, QChar('0')));
    expandedName.replace("$acq$", acquisitionLabel);
    expandedName.replace("$type$", outputType);
    expandedName.replace("$remote$", remoteName);
    expandedName = SanitizeFileName(expandedName);

    // Two NIfTI outputs need distinct stems even when the user's template omits `$type$`.
    if (appendTypeWhenMissing && !templateHasType)
        expandedName += "_" + outputType;
    // Validation normally prevents an empty result, but retain a deterministic defensive fallback.
    if (expandedName.isEmpty())
        expandedName = outputType + QString("_%1").arg(chunkNumber, 4, 10, QChar('0'));
    return expandedName + extension;
}

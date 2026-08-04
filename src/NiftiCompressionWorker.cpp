/// @file NiftiCompressionWorker.cpp
/// Implements asynchronous, failure-safe gzip compression for closed NIfTI acquisition files.
#include "NiftiCompressionWorker.h"

#include <QFile>

// zlib supplies the gzip stream API already linked by OCT.pro through the bundled zlib library.
#include <zlib.h>

NiftiCompressionWorker::NiftiCompressionWorker(QObject* parent) :
    QObject(parent)
{
}

void NiftiCompressionWorker::CompressFile(const QString& sourceFileName, bool rawData)
{
    // Reject stale or incorrectly routed paths without touching any existing user file.
    if (!sourceFileName.endsWith(".nii", Qt::CaseInsensitive))
    {
        emit Error(QString("Compression skipped because the output is not a .nii file: %1")
                   .arg(sourceFileName));
        emit FileReady(sourceFileName, rawData);
        return;
    }

    QFile sourceFile(sourceFileName); // Sequential source stream for the finalized NIfTI bytes.
    // A missing or unreadable source must remain a reported acquisition output rather than vanish.
    if (!sourceFile.open(QIODevice::ReadOnly))
    {
        emit Error(QString("Could not open NIfTI file for compression: %1 (%2)")
                   .arg(sourceFileName, sourceFile.errorString()));
        emit FileReady(sourceFileName, rawData);
        return;
    }

    const QString compressedFileName = sourceFileName + ".gz"; // Final operator-visible output.
    const QString temporaryFileName = compressedFileName + ".part"; // Incomplete-output marker.
    // Never overwrite a completed compressed tile or mix bytes with an abandoned partial stream.
    if (QFile::exists(compressedFileName))
    {
        sourceFile.close();
        emit Error(QString("Could not compress %1 because %2 already exists.")
                   .arg(sourceFileName, compressedFileName));
        emit FileReady(sourceFileName, rawData);
        return;
    }
    if (QFile::exists(temporaryFileName) && !QFile::remove(temporaryFileName))
    {
        sourceFile.close();
        emit Error(QString("Could not remove an incomplete compression file: %1")
                   .arg(temporaryFileName));
        emit FileReady(sourceFileName, rawData);
        return;
    }

    const QByteArray encodedTemporaryName = QFile::encodeName(temporaryFileName);
    // Compression level 1 favors acquisition throughput while still producing standard gzip.
    gzFile compressedFile = gzopen(encodedTemporaryName.constData(), "wb1");
    if (!compressedFile)
    {
        sourceFile.close();
        emit Error(QString("Could not create compressed NIfTI file: %1")
                   .arg(temporaryFileName));
        emit FileReady(sourceFileName, rawData);
        return;
    }

    const int bufferSizeBytes = 1024 * 1024; // One MiB limits memory while keeping I/O efficient.
    QByteArray buffer(bufferSizeBytes, '\0'); // Reused transfer block from QFile into zlib.
    QString compressionError; // Empty until a source-read or gzip-write operation fails.
    // Stream the file so multi-gigabyte acquisitions never need to fit in application memory.
    while (!sourceFile.atEnd())
    {
        const qint64 bytesRead = sourceFile.read(buffer.data(), buffer.size());
        if (bytesRead < 0)
        {
            compressionError = sourceFile.errorString();
            break;
        }
        if (bytesRead == 0)
            break;

        const int bytesWritten = gzwrite(
            compressedFile,
            buffer.constData(),
            static_cast<unsigned int>(bytesRead));
        // zlib must consume the complete block; a short write means the gzip is unusable.
        if (bytesWritten != bytesRead)
        {
            int zlibErrorNumber = Z_OK; // Receives the zlib status associated with this stream.
            const char* zlibMessage = gzerror(compressedFile, &zlibErrorNumber);
            compressionError = zlibMessage
                ? QString::fromLocal8Bit(zlibMessage)
                : QString("Unknown zlib write error %1").arg(zlibErrorNumber);
            break;
        }
    }

    sourceFile.close();
    // Closing writes gzip's final checksum/trailer; failure leaves only a removable `.part` file.
    const int closeResult = gzclose(compressedFile);
    if (compressionError.isEmpty() && closeResult != Z_OK)
        compressionError = QString("zlib close failed with status %1").arg(closeResult);

    // Preserve the valid source and remove only the incomplete gzip when compression failed.
    if (!compressionError.isEmpty())
    {
        QFile::remove(temporaryFileName);
        emit Error(QString("Could not compress %1: %2")
                   .arg(sourceFileName, compressionError));
        emit FileReady(sourceFileName, rawData);
        return;
    }

    // Rename within the destination directory so consumers never observe a partially written gzip.
    if (!QFile::rename(temporaryFileName, compressedFileName))
    {
        QFile::remove(temporaryFileName);
        emit Error(QString("Could not finalize compressed NIfTI file: %1")
                   .arg(compressedFileName));
        emit FileReady(sourceFileName, rawData);
        return;
    }

    // Delete the larger uncompressed source only after the final `.nii.gz` safely exists.
    if (!QFile::remove(sourceFileName))
    {
        emit Error(QString("Compressed %1 but could not remove the original file %2.")
                   .arg(compressedFileName, sourceFileName));
    }
    emit FileReady(compressedFileName, rawData);
}

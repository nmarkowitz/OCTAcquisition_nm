/// @file NiftiCompressionWorker.h
/// Declares the background worker that converts finalized `.nii` files into gzip-compressed
/// `.nii.gz` files without delaying acquisition or the external-TTL rearm sequence.
#ifndef NIFTICOMPRESSIONWORKER_H
#define NIFTICOMPRESSIONWORKER_H

#include <QObject>
#include <QString>

/// Compresses one finalized NIfTI file per queued slot invocation.
///
/// `MainWindow` moves this object to a dedicated `QThread`. Qt queues compression requests in
/// signal-delivery order, so only one disk-intensive gzip operation runs at a time. Staged `.nii`
/// and `.nii.gz.part` files remain in `temp`; only a complete `.nii.gz` is published.
class NiftiCompressionWorker : public QObject
{
    Q_OBJECT

public:
    /// Creates a stateless compression worker.
    /// @param parent Optional Qt owner; normally null because the worker moves to another thread.
    explicit NiftiCompressionWorker(QObject* parent = 0);

public slots:
    /// Compresses one closed staged NIfTI, retaining the source whenever any step fails.
    /// @param sourceFileName Absolute acquisition `temp/*.nii` path to read.
    /// @param finalFileName Absolute acquisition-directory `.nii.gz` path to publish.
    /// @param rawData True for spectral/raw NIfTI output and false for processed output.
    void CompressFile(const QString& sourceFileName,
                      const QString& finalFileName,
                      bool rawData);

signals:
    /// Publishes the completed output path after successful compression and atomic rename.
    /// @param filename Final acquisition-directory `.nii.gz` path.
    /// @param rawData Preserves which existing MainWindow saved-file handler must receive the path.
    void FileReady(const QString& filename, bool rawData);

    /// Reports a recoverable compression error; the staged `.nii` remains in `temp`.
    /// @param message Operator-readable description including the affected filename.
    void Error(const QString& message);

    /// Emitted exactly once per CompressFile() call, after FileReady or Error, so callers can
    /// count outstanding compressions.
    void JobFinished();
};

#endif // NIFTICOMPRESSIONWORKER_H

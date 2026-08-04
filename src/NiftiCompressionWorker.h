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
/// signal-delivery order, so only one disk-intensive gzip operation runs at a time. The original
/// `.nii` is deleted only after the temporary gzip stream closes and is renamed successfully.
class NiftiCompressionWorker : public QObject
{
    Q_OBJECT

public:
    /// Creates a stateless compression worker.
    /// @param parent Optional Qt owner; normally null because the worker moves to another thread.
    explicit NiftiCompressionWorker(QObject* parent = 0);

public slots:
    /// Compresses one closed NIfTI file, retaining the source whenever any step fails.
    /// @param sourceFileName Absolute path of the finalized `.nii` file to read.
    /// @param rawData True for spectral/raw NIfTI output and false for processed output.
    void CompressFile(const QString& sourceFileName, bool rawData);

signals:
    /// Publishes the usable output path after success or the retained source path after failure.
    /// @param filename Final `.nii.gz` on success or original `.nii` when compression failed.
    /// @param rawData Preserves which existing MainWindow saved-file handler must receive the path.
    void FileReady(const QString& filename, bool rawData);

    /// Reports a recoverable compression error; the original `.nii` remains available.
    /// @param message Operator-readable description including the affected filename.
    void Error(const QString& message);
};

#endif // NIFTICOMPRESSIONWORKER_H

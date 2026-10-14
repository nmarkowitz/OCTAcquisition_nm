/// @file MjpegAviWriter.h
/// Minimal Motion-JPEG AVI (RIFF AVI 1.0) writer used by the image viewer test harness, so the
/// harness needs no video library. Each frame is stored as a JPEG key frame; the file plays in
/// VLC, ffmpeg/ffplay and the Windows media players.
#ifndef MJPEGAVIWRITER_H
#define MJPEGAVIWRITER_H

#include <QFile>
#include <QImage>
#include <QVector>

class MjpegAviWriter
{
public:
    MjpegAviWriter();
    ~MjpegAviWriter();

    /// Creates the file and writes placeholder headers. All frames must be width x height.
    bool Open(const QString& fileName, int width, int height, int fps, int jpegQuality = 90);

    /// Encodes one frame as JPEG and appends it to the movie list.
    bool WriteFrame(const QImage& frame);

    /// Writes the frame index and patches sizes and frame counts in the headers.
    bool Close();

    int FrameCount() const
    {
        return m_frameSizes.size();
    }

    QString ErrorString() const
    {
        return m_strError;
    }

private:
    void WriteFourCC(const char* fourcc);
    void WriteU32(quint32 value);
    void WriteU16(quint16 value);
    void PatchU32(qint64 position, quint32 value);

    QFile   m_file;
    int     m_nWidth;
    int     m_nHeight;
    int     m_nQuality;
    qint64  m_posRiffSize;
    qint64  m_posTotalFrames;
    qint64  m_posStreamLength;
    qint64  m_posMoviSize;
    qint64  m_posMoviFourCC;
    QVector<quint32> m_frameOffsets;
    QVector<quint32> m_frameSizes;
    quint32 m_nMaxFrameBytes;
    QString m_strError;
};

#endif // MJPEGAVIWRITER_H

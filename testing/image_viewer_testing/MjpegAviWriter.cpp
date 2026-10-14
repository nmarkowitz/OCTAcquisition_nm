/// @file MjpegAviWriter.cpp
/// Writes RIFF AVI 1.0 files with one MJPG video stream:
///
///     RIFF 'AVI '
///         LIST 'hdrl'  avih, LIST 'strl' (strh, strf)
///         LIST 'movi'  one '00dc' chunk per JPEG frame
///         idx1         key-frame index, offsets relative to the 'movi' fourcc

#include "MjpegAviWriter.h"

#include <QBuffer>
#include <QByteArray>

namespace
{
const quint32 kAvifHasIndex = 0x00000010;
const quint32 kAviifKeyFrame = 0x00000010;
}

MjpegAviWriter::MjpegAviWriter() :
    m_nWidth(0),
    m_nHeight(0),
    m_nQuality(90),
    m_posRiffSize(0),
    m_posTotalFrames(0),
    m_posStreamLength(0),
    m_posMoviSize(0),
    m_posMoviFourCC(0),
    m_nMaxFrameBytes(0)
{
}

MjpegAviWriter::~MjpegAviWriter()
{
    if (m_file.isOpen())
        Close();
}

void MjpegAviWriter::WriteFourCC(const char* fourcc)
{
    m_file.write(fourcc, 4);
}

void MjpegAviWriter::WriteU32(quint32 value)
{
    const char bytes[4] = { char(value & 0xFF), char((value >> 8) & 0xFF),
                            char((value >> 16) & 0xFF), char((value >> 24) & 0xFF) };
    m_file.write(bytes, 4);
}

void MjpegAviWriter::WriteU16(quint16 value)
{
    const char bytes[2] = { char(value & 0xFF), char((value >> 8) & 0xFF) };
    m_file.write(bytes, 2);
}

void MjpegAviWriter::PatchU32(qint64 position, quint32 value)
{
    const qint64 end = m_file.pos();
    m_file.seek(position);
    WriteU32(value);
    m_file.seek(end);
}

bool MjpegAviWriter::Open(const QString& fileName, int width, int height, int fps, int jpegQuality)
{
    if (width <= 0 || height <= 0 || fps <= 0)
    {
        m_strError = "Invalid video size or frame rate.";
        return false;
    }
    m_file.setFileName(fileName);
    if (!m_file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        m_strError = m_file.errorString();
        return false;
    }
    m_nWidth = width;
    m_nHeight = height;
    m_nQuality = jpegQuality;
    m_frameOffsets.clear();
    m_frameSizes.clear();
    m_nMaxFrameBytes = 0;

    WriteFourCC("RIFF");
    m_posRiffSize = m_file.pos();
    WriteU32(0);
    WriteFourCC("AVI ");

    // hdrl list: main header (56 bytes) plus one stream list (strh 56 bytes, strf 40 bytes).
    WriteFourCC("LIST");
    WriteU32(4 + (8 + 56) + (8 + 4 + (8 + 56) + (8 + 40)));
    WriteFourCC("hdrl");

    WriteFourCC("avih");
    WriteU32(56);
    WriteU32(1000000 / fps);                // dwMicroSecPerFrame
    WriteU32(0);                            // dwMaxBytesPerSec
    WriteU32(0);                            // dwPaddingGranularity
    WriteU32(kAvifHasIndex);                // dwFlags
    m_posTotalFrames = m_file.pos();
    WriteU32(0);                            // dwTotalFrames
    WriteU32(0);                            // dwInitialFrames
    WriteU32(1);                            // dwStreams
    WriteU32(width * height * 3);           // dwSuggestedBufferSize
    WriteU32(width);
    WriteU32(height);
    for (int i = 0; i < 4; ++i)
        WriteU32(0);                        // dwReserved

    WriteFourCC("LIST");
    WriteU32(4 + (8 + 56) + (8 + 40));
    WriteFourCC("strl");

    WriteFourCC("strh");
    WriteU32(56);
    WriteFourCC("vids");
    WriteFourCC("MJPG");
    WriteU32(0);                            // dwFlags
    WriteU16(0);                            // wPriority
    WriteU16(0);                            // wLanguage
    WriteU32(0);                            // dwInitialFrames
    WriteU32(1);                            // dwScale
    WriteU32(fps);                          // dwRate
    WriteU32(0);                            // dwStart
    m_posStreamLength = m_file.pos();
    WriteU32(0);                            // dwLength
    WriteU32(width * height * 3);           // dwSuggestedBufferSize
    WriteU32(0xFFFFFFFF);                   // dwQuality
    WriteU32(0);                            // dwSampleSize
    WriteU16(0);                            // rcFrame
    WriteU16(0);
    WriteU16(quint16(width));
    WriteU16(quint16(height));

    WriteFourCC("strf");
    WriteU32(40);
    WriteU32(40);                           // biSize
    WriteU32(width);
    WriteU32(height);
    WriteU16(1);                            // biPlanes
    WriteU16(24);                           // biBitCount
    WriteFourCC("MJPG");                    // biCompression
    WriteU32(width * height * 3);           // biSizeImage
    WriteU32(0);
    WriteU32(0);
    WriteU32(0);
    WriteU32(0);

    WriteFourCC("LIST");
    m_posMoviSize = m_file.pos();
    WriteU32(0);
    m_posMoviFourCC = m_file.pos();
    WriteFourCC("movi");

    if (m_file.error() != QFile::NoError)
    {
        m_strError = m_file.errorString();
        return false;
    }
    return true;
}

bool MjpegAviWriter::WriteFrame(const QImage& frame)
{
    if (!m_file.isOpen())
    {
        m_strError = "Video file is not open.";
        return false;
    }
    if (frame.width() != m_nWidth || frame.height() != m_nHeight)
    {
        m_strError = QString("Frame is %1x%2; expected %3x%4.")
                .arg(frame.width()).arg(frame.height()).arg(m_nWidth).arg(m_nHeight);
        return false;
    }

    QByteArray jpeg;
    QBuffer buffer(&jpeg);
    buffer.open(QIODevice::WriteOnly);
    if (!frame.convertToFormat(QImage::Format_RGB888).save(&buffer, "JPG", m_nQuality))
    {
        m_strError = "JPEG encoding failed (is the Qt qjpeg image format plugin available?).";
        return false;
    }

    m_frameOffsets << quint32(m_file.pos() - m_posMoviFourCC);
    m_frameSizes << quint32(jpeg.size());
    m_nMaxFrameBytes = qMax(m_nMaxFrameBytes, quint32(jpeg.size()));

    WriteFourCC("00dc");
    WriteU32(quint32(jpeg.size()));
    m_file.write(jpeg);
    if (jpeg.size() % 2)
        m_file.write("\0", 1);              // RIFF chunks are word aligned

    if (m_file.error() != QFile::NoError)
    {
        m_strError = m_file.errorString();
        return false;
    }
    return true;
}

bool MjpegAviWriter::Close()
{
    if (!m_file.isOpen())
        return false;

    const qint64 moviEnd = m_file.pos();
    PatchU32(m_posMoviSize, quint32(moviEnd - m_posMoviFourCC));

    WriteFourCC("idx1");
    WriteU32(quint32(m_frameSizes.size() * 16));
    for (int i = 0; i < m_frameSizes.size(); ++i)
    {
        WriteFourCC("00dc");
        WriteU32(kAviifKeyFrame);
        WriteU32(m_frameOffsets[i]);
        WriteU32(m_frameSizes[i]);
    }

    const quint32 frames = quint32(m_frameSizes.size());
    PatchU32(m_posTotalFrames, frames);
    PatchU32(m_posStreamLength, frames);
    PatchU32(m_posRiffSize, quint32(m_file.pos() - 8));

    const bool ok = (m_file.error() == QFile::NoError);
    if (!ok)
        m_strError = m_file.errorString();
    m_file.close();
    return ok;
}

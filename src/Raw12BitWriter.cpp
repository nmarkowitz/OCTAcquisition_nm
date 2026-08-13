#include "Raw12BitWriter.h"
#include <stdint.h>

Raw12BitWriter::Raw12BitWriter()
{
    m_fp = NULL;
    m_frameBuffer = NULL;
}

Raw12BitWriter::~Raw12BitWriter()
{
    Close();
    if (m_frameBuffer)
        delete[] m_frameBuffer;
}

bool Raw12BitWriter::Open(const char* filename, int nPixelPerFrame, int nNumberOfFrames)
{
    Close();
    // Two 12-bit samples are packed into each three-byte group, so odd frame sizes cannot be
    // represented by this file layout without an additional padding convention. A zero frame
    // target retains the recorder's existing manually stopped/unbounded behavior.
    if (!filename || nPixelPerFrame <= 0 || (nPixelPerFrame % 2) != 0 || nNumberOfFrames < 0)
        return false;
    m_fp = fopen(filename, "wb");
    m_nPixelPerFrame = nPixelPerFrame;
    m_nNumberOfFrames = nNumberOfFrames;
    if (m_frameBuffer)
        delete[] m_frameBuffer;
    m_frameBuffer = new char[nPixelPerFrame*2];
    m_nPackedBufferSize = nPixelPerFrame*12/8;
    return (m_fp != NULL);
}

void Raw12BitWriter::Close()
{
    if (m_fp)
        fclose(m_fp);
    m_fp = NULL;
}

bool Raw12BitWriter::WriteFrameData(const char* buffer_in, int nframe)
{
    if (!m_fp || !buffer_in || nframe < 0 ||
        (m_nNumberOfFrames > 0 && nframe >= m_nNumberOfFrames))
        return false;

    const uint16_t* p = reinterpret_cast<const uint16_t*>(buffer_in);
    unsigned char* fb = reinterpret_cast<unsigned char*>(m_frameBuffer);
    // Store sample A in bits 0-11 and sample B in bits 12-23, little-endian, for every pair.
    for (int i = 0; i < m_nPixelPerFrame; i+=2)
    {
        const uint32_t packed = (p[i] & 0x0FFFu) |
                                (static_cast<uint32_t>(p[i + 1] & 0x0FFFu) << 12);
        fb[0] = static_cast<unsigned char>(packed & 0xFFu);
        fb[1] = static_cast<unsigned char>((packed >> 8) & 0xFFu);
        fb[2] = static_cast<unsigned char>((packed >> 16) & 0xFFu);
        fb += 3;
    }
    long long pos = _ftelli64(m_fp);
    size_t n;
    if (pos <= m_nPackedBufferSize*nframe)
    {
        while (pos <= m_nPackedBufferSize*nframe)
        {
            n = fwrite(m_frameBuffer, m_nPackedBufferSize, 1, m_fp);
            pos = _ftelli64(m_fp);
        }
    }
    else
    {
        _fseeki64(m_fp, m_nPackedBufferSize*nframe, SEEK_SET);
        n = fwrite(m_frameBuffer, m_nPackedBufferSize, 1, m_fp);
        _fseeki64(m_fp, 0, SEEK_END);
    }

    return (n > 0);
}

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
    uint16_t* p = (uint16_t*)buffer_in;
    char* fb = m_frameBuffer;
    for (int i = 0; i < m_nPixelPerFrame; i+=2)
    {
        ((uint32_t*)fb)[0] = (p[i] & 0xFFF) | ((uint32_t)(p[i+1] & 0xFFF) << 12);
        fb += 3;
    }
    long long pos = _ftelli64(m_fp);
    size_t n;
    if (pos <= m_nPackedBufferSize*nframe)
    {
        while (pos <= m_nPackedBufferSize*nframe)
        {
            n = fwrite(buffer_in, m_nPackedBufferSize, 1, m_fp);
            pos = _ftelli64(m_fp);
        }
    }
    else
    {
        _fseeki64(m_fp, m_nPackedBufferSize*nframe, SEEK_SET);
        n = fwrite(buffer_in, m_nPackedBufferSize, 1, m_fp);
        _fseeki64(m_fp, 0, SEEK_END);
    }

    return (n > 0);
}

#ifndef RAW12BITWRITER_H
#define RAW12BITWRITER_H

#include <stdio.h>

class Raw12BitWriter
{
public:
    Raw12BitWriter();
    ~Raw12BitWriter();

    bool Open(const char* filename, int nPixelPerFrame, int nNumberOfFrames);
    bool WriteFrameData(const char* buffer_in, int nFrame);
    void Close();

    bool IsOpen()
    {
        return (m_fp != NULL);
    }

protected:
    FILE* m_fp;
    int m_nPixelPerFrame;
    int m_nNumberOfFrames;
    char* m_frameBuffer;
    int m_nPackedBufferSize;
};

#endif // RAW12BITWRITER_H

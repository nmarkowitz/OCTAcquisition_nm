#ifndef NIFTIWRITER_H
#define NIFTIWRITER_H

#include "nifti1.h"
#include "nifti1_io.h"

typedef nifti_1_header	NiftiHeader;
typedef nifti_image		NiftiImage;
typedef mat44			Mat44;
typedef mat33			Mat33;

class NiftiWriter
{
public:
    NiftiWriter();
    ~NiftiWriter();

    bool Open(const char* filename, NiftiHeader& header);

    void Close();

    bool IsOpen()
    {
        return (m_fp != NULL);
    }

    bool GetHeader(NiftiHeader* header);

    // With nframe >= 0 the block is written at exactly that frame's position. On the first such
    // write the file is pre-sized to the header's frame count, so the file system allocates the
    // whole volume once; frames that never arrive stay zero.
    bool WriteDataBlock(const void* buffer_in, long long nsize, int nframe = -1);

    // Number of frames covered by indexed writes: highest frame index written plus one.
    long long FrameExtent() const { return m_nFrameExtent; }

    // Cuts a pre-sized file down to nFrames frames (used when a tile ends early).
    bool TruncateToFrames(long long nFrames);

    bool UpdateHeader(NiftiHeader& header);

    void InitializeHeader(NiftiHeader* h, int nNiftiType);

    void UpdateSliceData(const void* buffer_in, int nPlane, int nSlice);

private:
    NiftiImage*		m_image;
    znzFile			m_fp;
    long long m_nExpectedFrames; // Header frame count at Open, used to pre-size the file.
    long long m_nFrameBytes;     // Size of one indexed frame; 0 until the first indexed write.
    long long m_nFrameExtent;    // Highest indexed frame written plus one.
    long long m_nFilePos;        // Known stream position after the last indexed write, or -1.

    // Sets the file's length without writing the bytes in between.
    bool SetFileLength(long long length);
};

#endif // NIFTIWRITER_H

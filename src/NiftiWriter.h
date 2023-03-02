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

    bool WriteDataBlock(const void* buffer_in, long long nsize, int nframe = -1);

    bool UpdateHeader(NiftiHeader& header);

    void InitializeHeader(NiftiHeader* h, int nNiftiType);

    void UpdateSliceData(const void* buffer_in, int nPlane, int nSlice);

private:
    NiftiImage*		m_image;
    znzFile			m_fp;
};

#endif // NIFTIWRITER_H

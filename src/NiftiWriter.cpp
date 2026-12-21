#include "NiftiWriter.h"
#include <QDebug>
#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#else
// Non-Windows builds (the offline write benchmark) use the POSIX 64-bit equivalents.
#include <unistd.h>
#define _fseeki64 fseeko
#define _ftelli64 ftello
#endif

// Image data starts after the 348-byte header and the 4-byte extension flag.
static const long long kHeaderOffset = sizeof(NiftiHeader) + 4;

NiftiWriter::NiftiWriter()
{
    m_image = NULL;
    m_fp = NULL;
    m_nExpectedFrames = 0;
    m_nFrameBytes = 0;
    m_nFrameExtent = 0;
    m_nFilePos = -1;
}

NiftiWriter::~NiftiWriter()
{
    Close();
}

bool NiftiWriter::Open(const char *filename, NiftiHeader &header)
{
    Close();
    znzclose(m_fp);
    m_image = nifti_convert_nhdr2nim(header, filename);
    m_fp = nifti_image_write_hdr_img2(m_image, 2, "wb", NULL, NULL);

    // Pre-sizing happens on the first indexed write, once the frame size is known.
    // 4D layouts (repeat averaging) store dim[3]*dim[4] frames.
    m_nExpectedFrames = header.dim[3] > 0 ? header.dim[3] : 0;
    if (header.dim[0] >= 4 && header.dim[4] > 1)
        m_nExpectedFrames *= header.dim[4];
    m_nFrameBytes = 0;
    m_nFrameExtent = 0;
    m_nFilePos = -1;

    // pre-allocate blocks
    //    long long nsize = ((long long)header.dim[1])*header.dim[2];
    //    if (header.datatype == DT_UINT16)
    //        nsize *= sizeof(short);
    //    else if (header.datatype == DT_FLOAT)
    //        nsize *= sizeof(float);
    //    char* buffer = new char[nsize];
    //    for (int i = 0; i < header.dim[3]; i++)
    //        znzwrite(buffer, nsize, 1, m_fp);
    //    delete[] buffer;
    //     _fseeki64(m_fp->nzfptr, sizeof(NiftiHeader)+4, SEEK_SET);

    return (m_fp != NULL);
}


void NiftiWriter::Close()
{
    if (m_image)
        nifti_image_free(m_image);
    m_image = NULL;

    if (m_fp)
    {
        //    qDebug() << m_fp->nzfptr;
        znzclose(m_fp);
    }
    m_fp = NULL;
}

void NiftiWriter::InitializeHeader(NiftiHeader* h, int nNiftiType)
{
    memset(h, 0, sizeof(NiftiHeader));
    h->sizeof_hdr = sizeof(NiftiHeader);
    h->dim[0] = 1;
    h->xyzt_units = NIFTI_UNITS_MM | NIFTI_UNITS_SEC;
    switch (nNiftiType)
    {
    case NIFTI_FTYPE_NIFTI1_1:
        strcpy(h->magic, "n+1\0");
        break;
    case NIFTI_FTYPE_NIFTI1_2:
        strcpy(h->magic, "ni1\0");
        break;
    }
}

bool NiftiWriter::GetHeader(NiftiHeader *header)
{
    if (m_image)
        *header = nifti_convert_nim2nhdr(m_image);

    return m_image != NULL;
}

bool NiftiWriter::WriteDataBlock(const void* buffer_in, long long nsize, int nframe)
{
    if (!m_fp)
        return false;

    if (nframe < 0)
    {
        m_nFilePos = -1; // Sequential append moves the stream; seek before the next indexed write.
        return nifti_write_buffer(m_fp, buffer_in, nsize) > 0;
    }

    if (!m_fp->nzfptr)
        return false; // Indexed writes need an uncompressed stream.

    // First indexed write: remember the frame size and reserve the whole volume on disk once,
    // instead of growing the file (and its allocation metadata) frame by frame.
    if (m_nFrameBytes == 0)
    {
        m_nFrameBytes = nsize;
        if (m_nExpectedFrames > 0)
            SetFileLength(kHeaderOffset + m_nFrameBytes*m_nExpectedFrames);
    }

    // Write the frame at its exact position. In-order frames need no seek at all.
    const long long target = kHeaderOffset + nsize*(long long)nframe;
    if (m_nFilePos != target && _fseeki64(m_fp->nzfptr, target, SEEK_SET) != 0)
    {
        m_nFilePos = -1;
        return false;
    }
    const size_t n = znzwrite(buffer_in, nsize, 1, m_fp);
    m_nFilePos = (n > 0) ? target + nsize : -1;
    if (n > 0 && nframe + 1 > m_nFrameExtent)
        m_nFrameExtent = nframe + 1;
    return n > 0;
}

bool NiftiWriter::TruncateToFrames(long long nFrames)
{
    if (!m_fp || m_nFrameBytes == 0)
        return false;
    return SetFileLength(kHeaderOffset + m_nFrameBytes*nFrames);
}

bool NiftiWriter::SetFileLength(long long length)
{
    FILE* fp = (FILE*)m_fp->nzfptr; // Plain stdio stream behind the znz wrapper.
    if (!fp)
        return false;
    // Flush buffered bytes first so they land before the length changes.
    fflush(fp);
    m_nFilePos = -1; // The next indexed write seeks explicitly.
#ifdef _WIN32
    // SetEndOfFile reserves the space without writing zeros (unlike _chsize_s), so pre-sizing
    // costs no extra disk traffic. The OS file pointer is moved here, so restore the stream's
    // own position afterwards.
    const long long saved = _ftelli64(fp);
    HANDLE h = (HANDLE)_get_osfhandle(_fileno(fp));
    LARGE_INTEGER li;
    li.QuadPart = length;
    bool ok = (h != INVALID_HANDLE_VALUE) &&
              SetFilePointerEx(h, li, NULL, FILE_BEGIN) && SetEndOfFile(h);
    _fseeki64(fp, saved < length ? saved : length, SEEK_SET);
#else
    bool ok = ftruncate(fileno(fp), (off_t)length) == 0;
#endif
    if (!ok)
        qWarning() << "NiftiWriter: cannot set file length to" << length;
    return ok;
}

bool NiftiWriter::UpdateHeader(NiftiHeader &header)
{
    if (m_fp)
    {
        znzseek(m_fp, 0, SEEK_SET);
        znzwrite(&header, sizeof(header), 1, m_fp);
        znzseek(m_fp, 0, SEEK_END);
        m_nFilePos = -1; // The stream moved; the next indexed write seeks explicitly.
    }

    return (m_fp != NULL);
}

void NiftiWriter::UpdateSliceData(const void* buffer_in, int nPlane, int nSliceNumber)
{
    NiftiHeader header;
    GetHeader(&header);
    int nBytePerPixel = header.bitpix/8;
    long long nDim[3] = { header.dim[1], header.dim[2], header.dim[3] };
    long long nOffset = sizeof(NiftiHeader) + 4;
    m_nFilePos = -1; // The seeks below move the stream.
    if (nPlane == 0)
    {
        int n = 0;
        for (long long i = 0; i < nDim[1]; i++)
        {
            for (long long j = 0; j < nDim[2]; j++)
            {
                _fseeki64(m_fp->nzfptr, nOffset+(i*nDim[0]+nSliceNumber+nDim[1]*nDim[0]*j)*nBytePerPixel, SEEK_SET);
                znzwrite((char*)buffer_in+n*nBytePerPixel, nBytePerPixel, 1, m_fp);
                n++;
            }
        }
    }
    else if (nPlane == 1)
    {
        for (long long i = 0; i < nDim[2]; i++)
        {
            _fseeki64(m_fp->nzfptr, nOffset+(nSliceNumber*nDim[0]+nDim[0]*nDim[1]*i)*nBytePerPixel, SEEK_SET);
            znzwrite((char*)buffer_in+i*nDim[0]*nBytePerPixel, nBytePerPixel, nDim[0], m_fp);
        }
    }
    else
    {
        _fseeki64(m_fp->nzfptr, nOffset + nDim[0]*nDim[1]*nSliceNumber*nBytePerPixel, SEEK_SET);
        znzwrite(buffer_in, nBytePerPixel, nDim[0]*nDim[1], m_fp);
    }
}

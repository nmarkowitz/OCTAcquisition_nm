#include "NiftiWriter.h"
#include <QDebug>

NiftiWriter::NiftiWriter()
{
    m_image = NULL;
    m_fp = NULL;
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
//    return true;
    if (!m_fp)
        return false;

    if (nframe < 0)
        return nifti_write_buffer(m_fp, buffer_in, nsize) > 0;
    else
    {
        long long header_offset = sizeof(NiftiHeader) + 4;
        long long pos = _ftelli64(m_fp->nzfptr);
        if (pos <= header_offset + nsize*nframe)
        {
            while (pos <= header_offset + nsize*nframe)
            {
                nifti_write_buffer(m_fp, buffer_in, nsize);
                pos = _ftelli64(m_fp->nzfptr);
            }
            return true;
        }
        else
        {
            _fseeki64(m_fp->nzfptr, header_offset + nsize*nframe, SEEK_SET);
            size_t n = znzwrite(buffer_in, nsize, 1, m_fp);
            _fseeki64(m_fp->nzfptr, 0, SEEK_END);
            return n > 0;
        }
    }
}

bool NiftiWriter::UpdateHeader(NiftiHeader &header)
{
    if (m_fp)
    {
        znzseek(m_fp, 0, SEEK_SET);
        znzwrite(&header, sizeof(header), 1, m_fp);
        znzseek(m_fp, 0, SEEK_END);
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

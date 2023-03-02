#include "NiftiWriter2.h"
#include <QDebug>

NiftiWriter2::NiftiWriter2(QObject *parent) : QObject(parent)
{

}

NiftiWriter2::~NiftiWriter2()
{
    Close();
}

bool NiftiWriter2::Open(const char *filename, NiftiHeader &header)
{
    Close();
    NiftiImage* image = nifti_convert_nhdr2nim(header, filename);
    znzFile fp = nifti_image_write_hdr_img2(image, 2, "wb", NULL, NULL);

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

    if (fp != NULL)
    {
        nifti_image_free(image);
        znzclose(fp);
        m_file.setFileName(filename);
        if (m_file.open(QIODevice::ReadWrite))
        {
            m_file.resize(sizeof(NiftiHeader)+ 4);
            m_file.seek(sizeof(NiftiHeader)+ 4);
            return true;
        }
        return false;
    }
    else
        return false;
}

void NiftiWriter2::Close()
{
    if (m_file.isOpen())
    {
        m_file.close();
    }
}

void NiftiWriter2::InitializeHeader(NiftiHeader* h, int nNiftiType)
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

bool NiftiWriter2::GetHeader(NiftiHeader *header)
{
    long long pos = m_file.pos();
    m_file.seek(0);
    m_file.read((char*)header, sizeof(NiftiHeader));
    m_file.seek(pos);
    return true;
}

bool NiftiWriter2::WriteDataBlock(const void* buffer_in, long long nsize, int nframe)
{
    if (!m_file.isOpen())
        return false;

    if (nframe < 0)
        return m_file.write((const char*)buffer_in, nsize) == nsize;
    else
    {
        long long header_offset = sizeof(NiftiHeader) + 4;
        long long pos = m_file.pos();
        if (pos <= header_offset + nsize*nframe)
        {
            while (pos <= header_offset + nsize*nframe)
            {
                m_file.write((const char*)buffer_in, nsize);
                pos = m_file.pos();
            }
            return true;
        }
        else
        {
            m_file.seek(header_offset + nsize*nframe);
            bool ret = (m_file.write((const char*)buffer_in, nsize) == nsize);
            m_file.seek(m_file.size());
            return ret;
        }
    }
}

bool NiftiWriter2::UpdateHeader(NiftiHeader &header)
{
    if (m_file.isOpen())
    {
        m_file.seek(0);
        m_file.write((const char*)&header, sizeof(header));
    }

    return m_file.isOpen();
}

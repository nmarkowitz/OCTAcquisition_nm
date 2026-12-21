#ifndef VolumeReader_H
#define VolumeReader_H

#include "nifti1.h"
#include "nifti1_io.h"
#include <QObject>
#include <QMutex>

typedef nifti_1_header	NiftiHeader;
typedef nifti_image		NiftiImage;
typedef mat44			Mat44;
typedef mat33			Mat33;

class VolumeReader : public QObject
{
    Q_OBJECT
public:
    VolumeReader(QObject* parent = 0);
    ~VolumeReader();

    bool Open(const char* filename);

    void GetVolumeInfo(int* dim, double* vs, int* nBytesPerPixel)
    {
        for (int i = 0; i < 3; i++)
        {
            dim[i] = m_nDim[i];
            vs[i] = m_dVoxelSize[i];
        }
        *nBytesPerPixel = m_nBytePerPixel;
    }

    void Close();

    bool GetHeader(NiftiHeader* header);

signals:
    void SliceDataReady(const char* buffer_out, int nPlane, int nSliceNumber);
    void ToReadSlice(int nPlane, int nSliceNumber);
    // Result of Load(): true when the volume is open and GetVolumeInfo() describes it.
    void VolumeLoaded(bool ok);

public slots:
    void RequestSlice(int nPlane, int nSliceNumber);
    // Opens a saved volume on this object's thread and reports the result through VolumeLoaded.
    void Load(const QString& filename);
    bool ReadSlice(int nPlane, int nSliceNumber, void* buffer = NULL);

private:

    NiftiImage*		m_image;
    int             m_nDim[3];
    double          m_dVoxelSize[3];
    int             m_nBytePerPixel;
    int             m_nPlane;
    int             m_nSliceNumber;
    char*           m_bufferSlice;
    QMutex          m_mutex;
    QList<char*>    m_volumeData;
};

#endif // NIFTIWRITER_H

#ifndef NIFTIWRITER2_H
#define NIFTIWRITER2_H

#include <QObject>
#include <QFile>
#include "nifti1.h"
#include "nifti1_io.h"

typedef nifti_1_header	NiftiHeader;
typedef nifti_image		NiftiImage;
typedef mat44			Mat44;
typedef mat33			Mat33;

class NiftiWriter2 : public QObject
{
    Q_OBJECT
public:
    explicit NiftiWriter2(QObject *parent = 0);
    ~NiftiWriter2();

    bool Open(const char* filename, NiftiHeader& header);

    void Close();

    bool IsOpen()
    {
        return m_file.isOpen();
    }

    bool GetHeader(NiftiHeader* header);

    bool WriteDataBlock(const void* buffer_in, long long nsize, int nframe = -1);

    bool UpdateHeader(NiftiHeader& header);

    void InitializeHeader(NiftiHeader* h, int nNiftiType);

signals:

public slots:

private:
    QFile   m_file;
};

#endif // NIFTIWRITER2_H

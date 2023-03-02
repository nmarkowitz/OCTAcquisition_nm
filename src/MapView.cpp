#include "MapView.h"
#include "VolumeReader.h"
#include <QVariantMap>
#include <QDebug>

MapView::MapView(QWidget *parent) : RenderView(parent)
{

}

bool MapView::LoadFile(const QString &filename)
{
    NiftiImage* nimage = nifti_image_read(qPrintable(filename), 0); // Only read header
    if (nimage)
    {
        NiftiHeader header = nifti_convert_nim2nhdr(nimage);
        int dim[3];
        float voxelSize[3];
        dim[0] = header.dim[1];
        dim[1] = header.dim[2];
        dim[2] = header.dim[3];
        voxelSize[0] = header.pixdim[1];
        voxelSize[1] = header.pixdim[2];
        voxelSize[2] = header.pixdim[3];
        float* data = new float[dim[0]*dim[1]];
        FILE* fp = fopen(qPrintable(filename), "rb");
        if (fp)
            fseek(fp, sizeof(NiftiHeader)+4, SEEK_SET);
        fread(data, dim[0]*dim[1]*sizeof(float), 1, fp);
        fclose(fp);
        nifti_image_free(nimage);

        QVariantMap info;
        info["SizeX"] = dim[0];
        info["SizeY"] = dim[1];
        info["SizeZ"] = dim[1]*2;
        info["PixelSizeX"] = voxelSize[0];
        info["PixelSizeY"] = info["PixelSizeZ"] = voxelSize[1];
        SetDataInfo(info);
        OnDataReady(data, dim[0]*dim[1], 0, false);
        delete[] data;
        return true;
    }
    else
        return false;
}

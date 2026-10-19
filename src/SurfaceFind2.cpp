#include "SurfaceFind2.h"
#include <stdio.h>
#include <string.h>
#include <vector>
#include <algorithm>
#include <QDebug>
#include "nifti1_io.h"
#include "nifti1.h"
#include "NiftiWriter.h"

void SmoothFilter2D(float* data_in, float* data_out, int nDimX, int nDimY, int len)
{
    int nHalfLen = len/2;
    for (int i = 0; i < nDimX; i++)
    {
        for (int j = 0; j < nDimY; j++)
        {
            double val = 0;
            int cnt = 0;
            for (int ii = i-nHalfLen; ii <= i+nHalfLen; ii++)
            {
                for (int jj = j-nHalfLen; jj <= j+nHalfLen; jj++)
                {
                    if (ii >= 0 && ii < nDimX && jj >= 0 && jj < nDimY)
                    {
                        val += data_in[jj*nDimX+ii];
                        cnt++;
                    }
                }
            }
            data_out[j*nDimX+i] = (float)(val/cnt);
        }
    }
}

void WriteMap(const QString& fn, float* data, int nX, int nY)
{
    NiftiHeader h;
    NiftiWriter writer;
    writer.InitializeHeader(&h, NIFTI_FTYPE_NIFTI1_1);
    h.datatype = DT_FLOAT;
    h.dim[0] = 3;
    h.dim[1] = nX;
    h.dim[2] = nY;
    h.dim[3] = 1;
    h.pixdim[0] = 3;
    h.pixdim[1] = 1;
    h.pixdim[2] = 1;
    h.pixdim[3] = 1;
    if (!writer.Open(qPrintable(fn), h))
    {
        qDebug() << "Can not open file to write map" << fn;
    }
    else
    {
        writer.WriteDataBlock(data, nX*nY*sizeof(float));
    }
    writer.Close();
}

void SurfaceFind2D(float* data_in, float* surface_out, int nDimX, int nDimY, int nStart, int nEnd, int refine_range)
{
    static int nCnt = 150;
    bool bToSave = (nCnt == 150);

    // qDebug() << "Surface Finding: ";
    // qDebug() << "nDimX: " << nDimX << "; nDimY: " << nDimY << "; nStart: " << nStart << "; nEnd: " << nEnd << "; RefineRange: " << refine_range;

    // for tilted angle, change refine_range to 150
    float* data = new float[nDimX*nDimY];
    SmoothFilter2D(data_in, data, nDimX, nDimY, 5); //original call to SmoothFilter2D
    //SmoothFilter2D(data_in, data, nDimX, nDimY, 25);
    // find diff
    float* diff = new float[nDimX*nDimY];
    memset(diff, 0, sizeof(float)*nDimX); // Row 0 has no previous row; keep it out of the max search.
    for (int i = 0; i < nDimX; i++)
    {
        for (int j = 1; j < nDimY; j++)
        {
        //   diff[j*nDimX+i] = fabs(data[j*nDimX+i] - data[(j-1)*nDimX+i]);
            diff[j*nDimX+i] = - data[j*nDimX+i] + data[(j-1)*nDimX+i];
        }
    }

    if (bToSave)
    {
        WriteMap("e:\\temp\\surface_find_input.nii", data_in, nDimX, nDimY);
        WriteMap("e:\\temp\\surface_find_smoothed.nii", data, nDimX, nDimY);
        WriteMap("e:\\temp\\surface_find_diff.nii", diff, nDimX, nDimY);
    }

    // find max indices
    std::vector<int> max_id(nDimX);
    float* max_val = new float[nDimX];
    memset(max_val, 0, sizeof(float)*nDimX);
    for (int i = 0; i < nDimX; i++)
    {
        for (int j = nDimY-nEnd-1; j < nDimY-nStart; j++)
        {
            float val = diff[j*nDimX+i];
            if (max_val[i] < val)
            {
                max_val[i] = val;
                max_id[i] = j;
            }
        }
    }

    std::sort(max_id.begin(), max_id.end());

    int t = max_id[nDimX/2];
//    qDebug() << t;

    // find max indices using refined range
    memset(max_val, 0, sizeof(float)*nDimX);
    int j_start = t-refine_range;
    if (j_start < 0)
        j_start = 0;
    for (int i = 0; i < nDimX; i++)
    {
        for (int j = j_start; j < nDimY-nStart; j++)
        {
            float val = diff[j*nDimX+i];
            if (max_val[i] < val)
            {
                max_val[i] = val;
                max_id[i] = j;
            }
        }
    }

    if (bToSave)
    {
        float* temp = new float[nDimX*nDimY];
        memset(temp, 0, sizeof(float)*nDimX*nDimY);
        for (int i = 0; i < nDimX; i++)
        {
            temp[max_id[i]*nDimX+i] = 1;
        }
        WriteMap("e:\\temp\\surface_find_max_id.nii", temp, nDimX, nDimY);
        delete[] temp;
    }

    // median filter max_id
    int len = 40;
    for (int i = 0; i < nDimX; i++)
    {
        auto first = max_id.begin() + __max(i-len/2, 0);
        auto last = max_id.begin() + __min(nDimX, i+len/2+1);
        std::vector<int> vec(first, last);
        std::sort(vec.begin(), vec.end());
        surface_out[i] = vec[vec.size()/2];
    }

    if (bToSave)
    {
        float* temp = new float[nDimX*nDimY];
        memset(temp, 0, sizeof(float)*nDimX*nDimY);
        for (int i = 0; i < nDimX; i++)
        {
            temp[((int)(surface_out[i]))*nDimX+i] = 1;
        }
        WriteMap("e:\\temp\\surface_find_output.nii", temp, nDimX, nDimY);
        delete[] temp;
    }

    delete[] max_val;
    delete[] diff;
    delete[] data;

    nCnt++;
}

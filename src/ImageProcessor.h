#ifndef IMAGEPROCESSOR_H
#define IMAGEPROCESSOR_H

#include "SapClassBasic.h"
#include <QString>
#include <QDebug>
#include <QSettings>
#include <QThread>

class ImageProcessor {
private:
    SapBuffer* buffer1;
    SapBufferRoi* roiBuffer1;
    SapAcqToBuf* acqToBuf1;
    SapAcquisition* acq1;
    SapLocation loc;
    QString targetServer;
    QString cameraConfig;

public:
    ImageProcessor(const QString& server, const QString& config);
    ~ImageProcessor();

    void findServerAndCamera();
    void initializeAcquisition();
    void startAcquisition();
    void stopAcquisition();
    void cleanup();
};

#endif // IMAGEPROCESSOR_H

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
    SapLocation* loc1;
    QString targetServer;
    QString cameraConfig;

public:
    ImageProcessor(const QString& server, const QString& config);
    ~ImageProcessor();

    SapBuffer* getBuffer() const;

    bool findServerAndCamera();
    bool initializeAcquisition(int acqWidth, int acqHeight);
    bool startAcquisition();
    bool stopAcquisition();
    bool cleanup();
    short* getCurrentImageData();
    bool releaseCurrentImageData();
    bool setExternalTrigger(bool enable);


};

#endif // IMAGEPROCESSOR_H

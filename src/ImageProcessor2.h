#ifndef IMAGEPROCESSOR2_H
#define IMAGEPROCESSOR2_H

#include "AlazarApi.h"
#include "IoBuffer.h"
#include <QString>
#include <QDebug>
#include <QSettings>
#include <QThread>

#ifndef BUFFER_COUNT
#define BUFFER_COUNT 4
#endif

class ImageProcessor2 {
private:
    U32 systemId;
    U32 boardId;
    HANDLE boardHandle;
    IO_BUFFER *IoBufferArray[BUFFER_COUNT];
    int channelCount;
    U32 channelMask;
    U32 samplesPerBuffer;
    U32 buffersPerAcquisition;
    U32 bytesPerBuffer;

public:
    ImageProcessor2(U32 sId, U32 board);
    ~ImageProcessor2();

    bool initializeAcquisition(int acqWidth, int acqHeight);
    bool startAcquisition();
    bool stopAcquisition();
    bool cleanup();
    short* getCurrentImageData();
    bool releaseCurrentImageData();
    bool setExternalTrigger(bool enable);
};

#endif // IMAGEPROCESSOR_H

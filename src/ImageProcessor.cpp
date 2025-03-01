#include "ImageProcessor.h"
#include <QCoreApplication>

//-------------------------------------------------------------------
// Constructor & Destructor
//-------------------------------------------------------------------
ImageProcessor::ImageProcessor(const QString& server, const QString& config)
    : buffer1(nullptr)
    , roiBuffer1(nullptr)
    , acqToBuf1(nullptr)
    , acq1(nullptr)
    , targetServer(server)
    , cameraConfig(config)
{
    qDebug() << "[Constructor] ImageProcessor created.";
    qDebug() << "[Constructor] Target server:" << targetServer;
    qDebug() << "[Constructor] Camera config:" << cameraConfig;
    findServerAndCamera();
}

ImageProcessor::~ImageProcessor() {
    qDebug() << "[Destructor] ImageProcessor destroyed. Initiating cleanup.";
    cleanup();
    if (acq1) {
        acq1->Destroy();
        delete acq1;
        acq1 = nullptr;
        qDebug() << "[cleanup] Acquisition object destroyed.";
    }
}

//-------------------------------------------------------------------
// findServerAndCamera()
// This function caches all available servers and devices in the config file.
// If both the target server and its device list are cached, no full search is performed.
//-------------------------------------------------------------------
bool ImageProcessor::findServerAndCamera() {
    QSettings settings("serverconfig.ini", QSettings::IniFormat);
    bool useCache = false;
    int serverIndex = -1;
    int numDevices = 0;

    if (settings.contains("Servers/" + targetServer) &&
        settings.contains("Devices/" + targetServer + "/count"))
    {
        serverIndex = settings.value("Servers/" + targetServer).toInt();
        numDevices = settings.value("Devices/" + targetServer + "/count").toInt();
        useCache = true;
        qDebug() << "[findServerAndCamera] Using cached server index:" << serverIndex;
        qDebug() << "[findServerAndCamera] Using cached device count:" << numDevices;
    } else {
        qDebug() << "[findServerAndCamera] Performing full server search...";
        int numServers = SapManager::GetServerCount();
        qDebug() << "[findServerAndCamera] Number of servers found:" << numServers;
        for (int i = 0; i < numServers; i++) {
            char serverName[SapManager::MaxLabelSize] = {0};
            if (SapManager::GetServerName(i, serverName, sizeof(serverName))) {
                QString serverStr = QString(serverName);
                settings.setValue(QString("AllServers/server_%1").arg(i), serverStr);
                qDebug() << "[findServerAndCamera] Server at index" << i << ":" << serverStr;
                if (serverStr.compare(targetServer, Qt::CaseInsensitive) == 0) {
                    serverIndex = i;
                    qDebug() << "[findServerAndCamera] Target server matched at index:" << i;
                }
            } else {
                qDebug() << "[findServerAndCamera] Unable to retrieve server name at index:" << i;
            }
        }
        if (serverIndex == -1) {
            qCritical() << "[findServerAndCamera] Error: Target server" << targetServer << "not found!";
            return false;
        }
        settings.setValue("Servers/" + targetServer, serverIndex);
        qDebug() << "[findServerAndCamera] Cached target server index:" << serverIndex;
        numDevices = SapManager::GetResourceCount(targetServer.toStdString().c_str(), SapManager::ResourceAcq);
        settings.setValue("Devices/" + targetServer + "/count", numDevices);
        qDebug() << "[findServerAndCamera] Retrieved and cached device count:" << numDevices;
    }

    int cameraIndex = -1;
    if (useCache) {
        for (int i = 0; i < numDevices; i++) {
            QString deviceKey = "Devices/" + targetServer + "/device" + QString::number(i);
            if (settings.contains(deviceKey)) {
                QString deviceName = settings.value(deviceKey).toString();
                qDebug() << "[findServerAndCamera] Cached device at index" << i << ":" << deviceName;
                if (deviceName.compare("CameraLink 8-Tap/10-Bit Mono", Qt::CaseInsensitive) == 0) {
                    cameraIndex = i;
                    qDebug() << "[findServerAndCamera] Cached target camera found at index:" << i;
                }
            } else {
                qWarning() << "[findServerAndCamera] Missing cached device key for index" << i;
            }
        }
    } else {
        qDebug() << "[findServerAndCamera] Retrieving device list from SapManager...";
        for (int i = 0; i < numDevices; i++) {
            QString deviceKey = "Devices/" + targetServer + "/device" + QString::number(i);
            char devName[256] = {0};
            if (SapManager::GetResourceName(targetServer.toStdString().c_str(), SapManager::ResourceAcq, i, devName, sizeof(devName))) {
                QString deviceName = QString(devName);
                settings.setValue(deviceKey, deviceName);
                qDebug() << "[findServerAndCamera] Caching device at index" << i << ":" << deviceName;
                if (deviceName.compare("CameraLink 8-Tap/10-Bit Mono", Qt::CaseInsensitive) == 0) {
                    cameraIndex = i;
                    qDebug() << "[findServerAndCamera] Target camera found at index:" << i;
                }
            } else {
                qWarning() << "[findServerAndCamera] Failed to retrieve device name at index" << i;
            }
        }
    }
    if (cameraIndex == -1) {
        qCritical() << "[findServerAndCamera] Error: Camera 'CameraLink 8-Tap/10-Bit Mono' not found!";
        return false;
    }
    qDebug() << "[findServerAndCamera] Setting location using server" << targetServer << "and camera index" << cameraIndex;
    loc1 = new SapLocation(targetServer.toStdString().c_str(), cameraIndex);
    qDebug() << "[findServerAndCamera] Creating acquisition object using config:" << cameraConfig;
    acq1 = new SapAcquisition(*loc1, cameraConfig.toStdString().c_str());
    if (!acq1) {
        qCritical() << "[findServerAndCamera] Error: SapAcquisition allocation failed.";
        return false;
    }
    if (!acq1->Create()) {
        qCritical() << "[findServerAndCamera] Error: Failed to create acquisition object.";
        cleanup();
        if (acq1) {
            acq1->Destroy();
            delete acq1;
            acq1 = nullptr;
            qDebug() << "[findServerAndCamera] Acquisition object destroyed.";
        }
        return false;
    }
    qDebug() << "[initializeAcquisition] Acquisition object created successfully.";
    return true;
}


//-------------------------------------------------------------------
// initializeAcquisition()
// Here we update the configuration to retrieve parameters using the documented API.
//-------------------------------------------------------------------
bool ImageProcessor::initializeAcquisition(int acqWidth, int acqHeight) {

    //acq1->SetParameter(CORACQ_PRM_SCALE_HORZ, acqWidth);
    //acq1->SetParameter(CORACQ_PRM_SCALE_VERT, acqHeight);

    int width = 0, height = 0, format = 0;
    if (!acq1->GetParameter(CORACQ_PRM_SCALE_HORZ, &width)) {
        qCritical() << "[initializeAcquisition] Error: Failed to get horizontal scale (width).";
        cleanup();
        return false;
    }
    if (!acq1->GetParameter(CORACQ_PRM_SCALE_VERT, &height)) {
        qCritical() << "[initializeAcquisition] Error: Failed to get vertical scale (height).";
        cleanup();
        return false;
    }
    if (!acq1->GetParameter(CORACQ_PRM_PIXEL_MASK, &format)) {
        qCritical() << "[initializeAcquisition] Error: Failed to get output format.";
        cleanup();
        return false;
    }
    qDebug() << "[initializeAcquisition] Retrieved acquisition parameters:" << "Width:" << width << "Height:" << height << "Format:" << format;

    int bytesPerPixel = 0;
    if (!acq1->GetParameter(CORACQ_CAP_PIXEL_DEPTH, &bytesPerPixel)) {
        qWarning() << "[initializeAcquisition] Warning: Failed to get bytes per pixel, defaulting to sizeof(short).";
        bytesPerPixel = sizeof(short);
    }
    qDebug() << "[initializeAcquisition] Bytes per pixel:" << bytesPerPixel;
    int m_bufAddrSize = width * height * bytesPerPixel;
    qDebug() << "[initializeAcquisition] Calculated buffer size:" << m_bufAddrSize;

    qDebug() << "[initializeAcquisition] Creating buffer object.";
    buffer1 = new SapBuffer(1, acq1);
    if (!buffer1) {
        qCritical() << "[initializeAcquisition] Error: SapBuffer allocation failed.";
        cleanup();
        return false;
    }
    qDebug() << "[initializeAcquisition] Buffer object allocated.";

    qDebug() << "[initializeAcquisition] Creating ROI buffer object.";
    roiBuffer1 = new SapBufferRoi(buffer1);
    if (!roiBuffer1) {
        qCritical() << "[initializeAcquisition] Error: SapBufferRoi allocation failed.";
        cleanup();
        return false;
    }
    qDebug() << "[initializeAcquisition] ROI buffer object allocated.";

    qDebug() << "[initializeAcquisition] Creating acquisition-to-buffer transfer object.";
    acqToBuf1 = new SapAcqToBuf(acq1, buffer1);
    if (!acqToBuf1) {
        qCritical() << "[initializeAcquisition] Error: SapAcqToBuf allocation failed.";
        cleanup();
        return false;
    }
    qDebug() << "[initializeAcquisition] Acquisition-to-buffer transfer object allocated.";

    qDebug() << "[initializeAcquisition] Creating low-level resources (buffer, transfer, ROI).";
    if (!buffer1->Create()) {
        qCritical() << "[initializeAcquisition] Error: Buffer creation failed.";
        cleanup();
        return false;
    }
    if (!acqToBuf1->Create()) {
        qCritical() << "[initializeAcquisition] Error: Acquisition-to-buffer transfer creation failed.";
        cleanup();
        return false;
    }
    if (!roiBuffer1->Create()) {
        qCritical() << "[initializeAcquisition] Error: ROI buffer creation failed.";
        cleanup();
        return false;
    }
    qDebug() << "[initializeAcquisition] All camera buffers initialized successfully.";
    return true;
}

//-------------------------------------------------------------------
// startAcquisition()
// Starts image acquisition and polls until the image is captured.
//-------------------------------------------------------------------
bool ImageProcessor::startAcquisition() {
    qDebug() << "[startAcquisition] Starting image acquisition process...";
    if (!acqToBuf1) {
        qCritical() << "[startAcquisition] Error: Acquisition-to-buffer transfer object not initialized.";
        return false;
    }
    if (!acqToBuf1->Grab()) {
        qCritical() << "[startAcquisition] Error: Failed to start image acquisition (Grab command failed).";
        return false;
    }
    qDebug() << "[startAcquisition] Grab command issued. Waiting for image to be acquired...";

    SapBuffer::State bufferState = SapBuffer::StateEmpty;
    const int timeoutMs = 5000;
    int elapsedMs = 0;
    const int pollIntervalMs = 10;
    while (elapsedMs < timeoutMs) {
        if (!buffer1->GetState(0, &bufferState)) {
            qWarning() << "[startAcquisition] Warning: Failed to get current buffer state.";
            break;
        }
        if (bufferState == SapBuffer::StateFull) {
            qDebug() << "[startAcquisition] Buffer state is full.";
            break;
        }
        QThread::msleep(pollIntervalMs);
        elapsedMs += pollIntervalMs;
    }
    if (bufferState != SapBuffer::StateFull) {
        qCritical() << "[startAcquisition] Error: Timeout waiting for image acquisition.";
    } else {
        qDebug() << "[startAcquisition] Image acquired successfully.";
    }
    return true;
}

//-------------------------------------------------------------------
// stopAcquisition()
// Stops image acquisition.
//-------------------------------------------------------------------
bool ImageProcessor::stopAcquisition() {
    qDebug() << "[stopAcquisition] Stopping image acquisition...";
    if (!acqToBuf1)
        return false;
    if (!acqToBuf1->Freeze()) {
        qWarning() << "[stopAcquisition] Warning: Freeze command failed.";
    } else {
        qDebug() << "[stopAcquisition] Freeze command succeeded.";
    }
    if (!acqToBuf1->Wait(5000)) {
        qWarning() << "[stopAcquisition] Warning: Timeout waiting for acquisition to stop.";
    } else {
        qDebug() << "[stopAcquisition] Acquisition stopped successfully.";
    }
    return true;
}


//-------------------------------------------------------------------
// cleanup()
// Releases all Sapera resources.
//-------------------------------------------------------------------
bool ImageProcessor::cleanup() {
    qDebug() << "[cleanup] Cleaning up Sapera resources...";
    if (acqToBuf1) {
        acqToBuf1->Destroy();
        delete acqToBuf1;
        acqToBuf1 = nullptr;
        qDebug() << "[cleanup] Acquisition-to-buffer transfer object destroyed.";
    }
    if (roiBuffer1) {
        roiBuffer1->Destroy();
        delete roiBuffer1;
        roiBuffer1 = nullptr;
        qDebug() << "[cleanup] ROI buffer destroyed.";
    }
    if (buffer1) {
        buffer1->Destroy();
        delete buffer1;
        buffer1 = nullptr;
        qDebug() << "[cleanup] Buffer destroyed.";
    }
    qDebug() << "[cleanup] All but acq resources cleaned up.";
    return true;
}

SapBuffer* ImageProcessor::getBuffer() const
{
    return buffer1;
}

short* ImageProcessor::getCurrentImageData()
{
    short* pData = nullptr;
    if (buffer1) {
        // Attempt to get the virtual address of the data in buffer1.
        if (!buffer1->GetAddress(0,(void**)&pData)) {
            qCritical() << "[ImageProcessor] Failed to get address from SapBuffer";
            return nullptr;
        }
    } else {
        qCritical() << "[ImageProcessor] buffer1 is not initialized";
    }
    return pData;
}

bool ImageProcessor::releaseCurrentImageData()
{
    if (buffer1) {
        // Release the address mapping using the same index used in GetAddress.
        if (!buffer1->ReleaseAddress(0)) {
            qWarning() << "[ImageProcessor] Failed to release address for SapBuffer";
        }
        return false;
    }
    return true;
}

bool ImageProcessor::setExternalTrigger(bool enable)
{
    // Enable external trigger if requested
    int triggerEnableValue = enable ? 1 : 0;
    if (!acq1->SetParameter(CORACQ_PRM_EXT_TRIGGER_ENABLE, triggerEnableValue)) {
        qCritical() << "[ImageProcessor] Error: Failed to set external trigger enable to" << triggerEnableValue;
        return false;
    }

    // If enabling, also set the trigger polarity.
    if (enable) {
        // Use the appropriate Sapera LT constant for active-high polarity.
        // (Replace CORACQ_VAL_EXT_TRIGGER_POLARITY_ACTIVEHIGH with your SDK’s correct constant.)
        if (!acq1->SetParameter(CORACQ_PRM_LINE_TRIGGER_POLARITY, CORACQ_PRM_LINE_TRIGGER_POLARITY )) {
            qCritical() << "[ImageProcessor] Error: Failed to set external trigger polarity to active high.";
            return false;
        }
    }
    return true;
}

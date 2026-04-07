#ifndef USB_CONSUMER_HPP
#define USB_CONSUMER_HPP

#include "Consumer.hpp"

namespace html5player {

/**
 * UsbConsumer - USB Video Output (UVC) oder Netzwerk-Streaming
 * 
 * Zwei Modi:
 * 1. UVC (USB Video Class): Verhält sich wie eine Webcam
 *    - Exportiert /dev/videoX als Video-Device
 *    - Andere Software kann es als Input nutzen
 *    
 * 2. Streaming: UDP/RTMP/RTSP Output
 *    - Netzwerk-Streaming
 *    - Für professionelle Video-Systeme
 * 
 * Implementation nutzt v4l2loopback für UVC-Modus
 */
class UsbConsumer : public Consumer {
public:
    explicit UsbConsumer(const Config& config);
    ~UsbConsumer() override;
    
    bool initialize() override;
    void shutdown() override;
    bool sendFrame(const uint8_t* rgba, size_t size, int width, int height) override;
    std::string getInfo() const override;
    
    // Streaming control
    void setBitrate(int kbps);
    void setGopSize(int frames);
    
private:
    // UVC Mode
    bool initUVC();
    bool initV4l2Loopback();
    
    // Streaming Mode
    bool initStreaming();
    bool encodeAndSend(const uint8_t* rgba, int width, int height);
    
    // Encoding
    bool convertToNV12(const uint8_t* rgba, uint8_t* nv12, int width, int height);
    
    // UVC device
    int v4l2Fd_ = -1;
    std::string devicePath_;
    
    // Streaming
    bool isStreamingMode_ = false;
    int streamFd_ = -1;
    
    // Hardware encoder (VideoCore V4L2)
    int encoderFd_ = -1;
    
    // Buffer
    std::vector<uint8_t> encodeBuffer_;
    std::vector<uint8_t> nv12Buffer_;
    
    // State
    bool uvcInitialized_ = false;
};

// Helper für UVC-Geräte-Erkennung
namespace usb {

std::vector<std::string> listUvcDevices();
std::string findV4l2Loopback();
bool isV4l2LoopbackAvailable();

} // namespace usb

#endif // USB_CONSUMER_HPP
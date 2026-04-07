#ifndef HDMI_CONSUMER_HPP
#define HDMI_CONSUMER_HPP

#include "Consumer.hpp"

namespace html5player {

/**
 * HdmiConsumer - Fullscreen HDMI Ausgabe via DRM/EGL
 * 
 * Nutzt Raspberry Pi's KMS/DRM API für:
 * - Fullscreen HDMI Output
 * - Hardware-beschleunigtes Rendering
 * - Synchronisation mit Display-Refresh
 * 
 * Alternativ: EGL-KS (Kernel Mode Setting) für bessere Performance
 */
class HdmiConsumer : public Consumer {
public:
    explicit HdmiConsumer(const Config& config);
    ~HdmiConsumer() override;
    
    bool initialize() override;
    void shutdown() override;
    bool sendFrame(const uint8_t* rgba, size_t size, int width, int height) override;
    std::string getInfo() const override;
    
    // DRM-specific
    void setDisplayMode(int width, int height, int refresh);
    
private:
    bool initDRM();
    bool initEGL();
    bool createDmaBuf();
    void render();
    
    // DRM File Descriptor
    int drmFd_ = -1;
    
    // DRM resources
    uint32_t connectorId_ = 0;
    uint32_t crtcId_ = 0;
    uint32_t planeId_ = 0;
    
    // EGL
    EGLDisplay eglDisplay_ = EGL_NO_DISPLAY;
    EGLContext eglContext_ = EGL_NO_CONTEXT;
    EGLSurface eglSurface_ = EGL_NO_SURFACE;
    
    // Buffer management
    struct DmaBuf {
        int fd = -1;
        uint32_t handle = 0;
        uint32_t fbId = 0;
    };
    std::vector<DmaBuf> dmaBufs_;
    int currentBuf_ = 0;
    
    // Display info
    std::string connectorName_;
    bool initialized_ = false;
};

// EGL/DRM Helper für Raspberry Pi
namespace rpi {

bool initKms(int& drmFd, uint32_t& connector, uint32_t& crtc, uint32_t& plane, int displayId);
void closeKms(int drmFd);
bool createDmaBufFromTexture(int drmFd, const uint8_t* rgba, int width, int height, DmaBuf& buf);

} // namespace rpi

#endif // HDMI_CONSUMER_HPP
#include "HdmiConsumer.hpp"
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>

// DRM/KMS headers
#include <libdrm/drm.h>
#include <libdrm/drm_mode.h>

// EGL headers (for Raspberry Pi)
#include <EGL/egl.h>
#include <EGL/eglext.h>

namespace html5player {

// ============================================================================
// HdmiConsumer Implementation
// ============================================================================

HdmiConsumer::HdmiConsumer(const Config& config)
    : Consumer(config)
{
}

HdmiConsumer::~HdmiConsumer() {
    shutdown();
}

bool HdmiConsumer::initialize() {
    if (running_) return true;
    
    if (!initDRM()) {
        std::cerr << "HdmiConsumer: Failed to initialize DRM" << std::endl;
        return false;
    }
    
    if (!initEGL()) {
        std::cerr << "HdmiConsumer: Failed to initialize EGL" << std::endl;
        shutdown();
        return false;
    }
    
    // Create initial DMA buffers
    if (!createDmaBuf()) {
        std::cerr << "HdmiConsumer: Failed to create DMA buffers" << std::endl;
        shutdown();
        return false;
    }
    
    running_ = true;
    initialized_ = true;
    
    std::cout << "HdmiConsumer initialized: " << connectorName_ 
              << " " << config_.width << "x" << config_.height 
              << " @" << config_.framerate << "Hz" << std::endl;
    
    return true;
}

void HdmiConsumer::shutdown() {
    if (!running_) return;
    
    running_ = false;
    initialized_ = false;
    
    // Cleanup DMA buffers
    for (auto& buf : dmaBufs_) {
        if (buf.fbId) {
            drmModeRmFB(drmFd_, buf.fbId);
        }
        if (buf.fd >= 0) {
            close(buf.fd);
        }
    }
    dmaBufs_.clear();
    
    // EGL cleanup
    if (eglSurface_ != EGL_NO_SURFACE) {
        eglDestroySurface(eglDisplay_, eglSurface_);
        eglSurface_ = EGL_NO_SURFACE;
    }
    if (eglContext_ != EGL_NO_CONTEXT) {
        eglDestroyContext(eglDisplay_, eglContext_);
        eglContext_ = EGL_NO_CONTEXT;
    }
    if (eglDisplay_ != EGL_NO_DISPLAY) {
        eglTerminate(eglDisplay_);
        eglDisplay_ = EGL_NO_DISPLAY;
    }
    
    // DRM cleanup
    rpi::closeKms(drmFd_);
    drmFd_ = -1;
    
    std::cout << "HdmiConsumer shutdown complete" << std::endl;
}

bool HdmiConsumer::initDRM() {
    return rpi::initKms(drmFd_, connectorId_, crtcId_, planeId_, config_.displayId);
}

bool HdmiConsumer::initEGL() {
    // Get EGL display for DRM device
    PFNEGLGETPLATFORMDISPLAYEXTPROC eglGetPlatformDisplayEXT = 
        (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
    
    if (eglGetPlatformDisplayEXT) {
        eglDisplay_ = eglGetPlatformDisplayEXT(EGL_PLATFORM_DEVICE_EXT, 
                                                (void*)(uintptr_t)drmFd_, nullptr);
    } else {
        // Fallback to default display
        eglDisplay_ = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    }
    
    if (eglDisplay_ == EGL_NO_DISPLAY) {
        std::cerr << "Failed to get EGL display" << std::endl;
        return false;
    }
    
    // Initialize EGL
    EGLint major, minor;
    if (!eglInitialize(eglDisplay_, &major, &minor)) {
        std::cerr << "eglInitialize failed" << std::endl;
        return false;
    }
    
    std::cout << "EGL version: " << major << "." << minor << std::endl;
    
    // Choose config
    EGLint configAttribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_NONE
    };
    
    EGLConfig config;
    EGLint numConfigs;
    if (!eglChooseConfig(eglDisplay_, configAttribs, &config, 1, &numConfigs) || numConfigs == 0) {
        std::cerr << "Failed to choose EGL config" << std::endl;
        return false;
    }
    
    // Create EGL context
    EGLint contextAttribs[] = {
        EGL_CONTEXT_CLIENT_VERSION, 2,
        EGL_NONE
    };
    
    eglContext_ = eglCreateContext(eglDisplay_, config, EGL_NO_CONTEXT, contextAttribs);
    if (eglContext_ == EGL_NO_CONTEXT) {
        std::cerr << "Failed to create EGL context" << std::endl;
        return false;
    }
    
    // Create window surface (using DRM plane)
    // Note: For true DRM/KMS, we'd use drmModeSetCrtc directly
    // For now, create a surfaceless context for texture handling
    
    eglSurface_ = eglCreateWindowSurface(eglDisplay_, config, 
                                         (EGLNativeWindowType)nullptr, nullptr);
    if (eglSurface_ == EGL_NO_SURFACE) {
        // Try with a fake window (0)
        eglSurface_ = eglCreateWindowSurface(eglDisplay_, config, 
                                             (EGLNativeWindowType)0, nullptr);
        if (eglSurface_ == EGL_NO_SURFACE) {
            std::cerr << "Failed to create EGL window surface" << std::endl;
            return false;
        }
    }
    
    if (!eglMakeCurrent(eglDisplay_, eglSurface_, eglSurface_, eglContext_)) {
        std::cerr << "Failed to make EGL context current" << std::endl;
        return false;
    }
    
    return true;
}

bool HdmiConsumer::createDmaBuf() {
    // Create double-buffered DMA-BUF for DRM display
    dmaBufs_.resize(2);
    
    for (size_t i = 0; i < dmaBufs_.size(); ++i) {
        // Allocate DMA buffer via dmabuf import
        // This is simplified - real implementation would use prime fd
        
        // For now, just prepare the structure
        dmaBufs_[i].fd = -1;
        dmaBufs_[i].handle = 0;
        dmaBufs_[i].fbId = 0;
    }
    
    return true;
}

bool HdmiConsumer::sendFrame(const uint8_t* rgba, size_t size, int width, int height) {
    if (!running_ || !initialized_) return false;
    
    // Here we would:
    // 1. Convert RGBA to DMA-BUF
    // 2. Submit to DRM plane for display
    
    // For now, just return success (real implementation would be more complex)
    render();
    
    // Swap buffers
    currentBuf_ = (currentBuf_ + 1) % dmaBufs_.size();
    
    return true;
}

void HdmiConsumer::render() {
    // Basic EGL rendering - can be extended with OpenGL
}

void HdmiConsumer::setDisplayMode(int width, int height, int refresh) {
    config_.width = width;
    config_.height = height;
    config_.framerate = refresh;
}

std::string HdmiConsumer::getInfo() const {
    std::ostringstream oss;
    oss << "HDMI consumer id=" << config_.consumerId 
        << " connector=" << connectorName_
        << " " << config_.width << "x" << config_.height 
        << " @" << config_.framerate << "Hz";
    return oss.str();
}

// ============================================================================
// Raspberry Pi DRM/KMS Helpers
// ============================================================================

namespace rpi {

bool initKms(int& drmFd, uint32_t& connector, uint32_t& crtc, uint32_t& plane, int displayId) {
    // Open DRM device
    const char* devices[] = {
        "/dev/dri/card0",
        "/dev/dri/card1",
        "/dev/dri/renderD128"
    };
    
    for (const char* dev : devices) {
        drmFd = open(dev, O_RDWR | O_CLOEXEC);
        if (drmFd >= 0) break;
    }
    
    if (drmFd < 0) {
        std::cerr << "Failed to open DRM device" << std::endl;
        return false;
    }
    
    // Get DRM resources
    drmModeResPtr resources = drmModeGetResources(drmFd);
    if (!resources) {
        std::cerr << "Failed to get DRM resources" << std::endl;
        close(drmFd);
        drmFd = -1;
        return false;
    }
    
    // Find connector (HDMI)
    drmModeConnectorPtr selectedConnector = nullptr;
    for (int i = 0; i < resources->count_connectors; ++i) {
        drmModeConnectorPtr conn = drmModeGetConnector(drmFd, resources->connectors[i]);
        if (!conn) continue;
        
        // Check if connected and is HDMI/DisplayPort
        if (conn->connection == DRM_MODE_CONNECTED && 
            (conn->connector_type == DRM_MODE_CONNECTOR_HDMIA ||
             conn->connector_type == DRM_MODE_CONNECTOR_HDMIB ||
             conn->connector_type == DRM_MODE_CONNECTOR_DisplayPort)) {
            
            if (displayId == 0 || i == displayId) {
                selectedConnector = conn;
                connector = conn->connector_id;
                break;
            }
        }
        drmModeFreeConnector(conn);
    }
    
    if (!selectedConnector) {
        std::cerr << "No HDMI connector found" << std::endl;
        drmModeFreeResources(resources);
        close(drmFd);
        drmFd = -1;
        return false;
    }
    
    // Get encoder and CRTC
    if (selectedConnector->encoder_id) {
        drmModeEncoderPtr enc = drmModeGetEncoder(drmFd, selectedConnector->encoder_id);
        if (enc) {
            crtc = enc->crtc_id;
            drmModeFreeEncoder(enc);
        }
    }
    
    // If no CRTC assigned, find one
    if (!crtc && resources->count_crtcs > 0) {
        crtc = resources->crtcs[0];
    }
    
    // Find overlay plane (for video/layers)
    drmModePlanePtrOverlay(resources);
    // Would need to iterate planes to find the right one
    
    drmModeFreeConnector(selectedConnector);
    drmModeFreeResources(resources);
    
    std::cout << "DRM initialized: connector=" << connector << " crtc=" << crtc << std::endl;
    
    return true;
}

void closeKms(int drmFd) {
    if (drmFd >= 0) {
        close(drmFd);
    }
}

bool createDmaBufFromTexture(int drmFd, const uint8_t* rgba, int width, int height, DmaBuf& buf) {
    // Create DMA-BUF from RGBA texture
    // This would use GBM (Graphics Buffer Manager) on Raspberry Pi
    
    // Simplified implementation
    buf.fd = -1;
    buf.handle = 0;
    buf.fbId = 0;
    
    return false; // Would need GBM for real implementation
}

} // namespace rpi

} // namespace html5player
#include "UsbConsumer.hpp"
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>

// V4L2 headers
#include <linux/videodev2.h>

namespace html5player {

// ============================================================================
// UsbConsumer Implementation
// ============================================================================

UsbConsumer::UsbConsumer(const Config& config)
    : Consumer(config)
    , isStreamingMode_(false)
{
    devicePath_ = config.devicePath.empty() ? "/dev/video0" : config.devicePath;
}

UsbConsumer::~UsbConsumer() {
    shutdown();
}

bool UsbConsumer::initialize() {
    if (running_) return true;
    
    // Determine mode: UVC or Streaming
    if (config_.streamUrl.empty()) {
        // UVC Mode - create virtual camera
        if (!initUVC()) {
            return false;
        }
    } else {
        // Streaming Mode
        isStreamingMode_ = true;
        if (!initStreaming()) {
            return false;
        }
    }
    
    running_ = true;
    uvcInitialized_ = true;
    
    std::cout << "UsbConsumer initialized: " << (isStreamingMode_ ? "STREAM" : "UVC")
              << " " << config_.width << "x" << config_.height 
              << " @" << config_.framerate << "Hz" << std::endl;
    
    return true;
}

void UsbConsumer::shutdown() {
    if (!running_) return;
    
    running_ = false;
    uvcInitialized_ = false;
    
    if (v4l2Fd_ >= 0) {
        close(v4l2Fd_);
        v4l2Fd_ = -1;
    }
    
    if (streamFd_ >= 0) {
        close(streamFd_);
        streamFd_ = -1;
    }
    
    if (encoderFd_ >= 0) {
        close(encoder);
        encoderFd_ = -1;
    }
    
    std::cout << "UsbConsumer shutdown complete" << std::endl;
}

bool UsbConsumer::initUVC() {
    // Check if v4l2loopback is available
    if (!usb::isV4l2LoopbackAvailable()) {
        std::cerr << "UsbConsumer: v4l2loopback not available" << std::endl;
        std::cerr << "Install with: sudo modprobe v4l2loopback" << std::endl;
        return false;
    }
    
    devicePath_ = usb::findV4l2Loopback();
    if (devicePath_.empty()) {
        // Try to create one
        devicePath_ = "/dev/video2";
    }
    
    // Open V4L2 device
    v4l2Fd_ = open(devicePath_.c_str(), O_RDWR);
    if (v4l2Fd_ < 0) {
        std::cerr << "Failed to open " << devicePath_ << ": " << strerror(errno) << std::endl;
        return false;
    }
    
    // Set format
    struct v4l2_format fmt;
    memset(&fmt, 0, sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    fmt.fmt.pix.width = config_.width;
    fmt.fmt.pix.height = config_.height;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_RGB32;
    fmt.fmt.pix.field = V4L2_FIELD_NONE;
    
    if (ioctl(v4l2Fd_, VIDIOC_S_FMT, &fmt) < 0) {
        std::cerr << "Failed to set format: " << strerror(errno) << std::endl;
        return false;
    }
    
    // Request buffers
    struct v4l2_requestbuffers req;
    memset(&req, 0, sizeof(req));
    req.count = 4;
    req.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    req.memory = V4L2_MEMORY_USERPTR;
    
    if (ioctl(v4l2Fd_, VIDIOC_REQBUFS, &req) < 0) {
        std::cerr << "Failed to request buffers: " << strerror(errno) << std::endl;
        return false;
    }
    
    std::cout << "UVC device ready: " << devicePath_ << std::endl;
    
    return true;
}

bool UsbConsumer::initStreaming() {
    // UDP streaming setup
    streamFd_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (streamFd_ < 0) {
        std::cerr << "Failed to create socket" << std::endl;
        return false;
    }
    
    // Parse URL and setup destination
    // Format: udp://host:port
    
    // Try hardware encoder (VideoCore V4L2)
    encoderFd_ = open("/dev/video11", O_RDWR); // Raspberry Pi hardware encoder
    if (encoderFd_ < 0) {
        std::cerr << "Hardware encoder not available, using software" << std::endl;
    }
    
    // Prepare buffers
    size_t frameSize = config_.width * config_.height * 3 / 2; // NV12
    nv12Buffer_.resize(frameSize);
    encodeBuffer_.resize(frameSize * 2);
    
    return true;
}

bool UsbConsumer::sendFrame(const uint8_t* rgba, size_t size, int width, int height) {
    if (!running_) return false;
    
    if (isStreamingMode_) {
        return encodeAndSend(rgba, width, height);
    } else {
        // UVC mode - send directly
        return sendFrameV4l2(rgba, size, width, height);
    }
}

bool UsbConsumer::encodeAndSend(const uint8_t* rgba, int width, int height) {
    // Convert RGBA to NV12
    if (!convertToNV12(rgba, nv12Buffer_.data(), width, height)) {
        return false;
    }
    
    if (encoderFd_ >= 0) {
        // Use hardware encoder
        // ... hardware encode ...
    } else {
        // Software encode (simplified - would use x264 or similar)
    }
    
    // Send via UDP
    if (streamFd_ >= 0) {
        // sendto(streamFd_, ..., ...);
    }
    
    return true;
}

bool UsbConsumer::convertToNV12(const uint8_t* rgba, uint8_t* nv12, int width, int height) {
    // Simplified RGBA to NV12 conversion
    // Y plane
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int idx = (y * width + x) * 4;
            uint8_t r = rgba[idx];
            uint8_t g = rgba[idx + 1];
            uint8_t b = rgba[idx + 2];
            
            // BT.601 conversion
            uint8_t yVal = ((66 * r + 129 * g + 25 * b + 128) >> 8) + 16;
            nv12[y * width + x] = yVal;
        }
    }
    
    // UV plane (interleaved)
    for (int y = 0; y < height; y += 2) {
        for (int x = 0; x < width; x += 2) {
            int idx00 = (y * width + x) * 4;
            int idx10 = ((y + 1) * width + x) * 4;
            
            uint8_t r00 = rgba[idx00], g00 = rgba[idx00 + 1], b00 = rgba[idx00 + 2];
            uint8_t r10 = rgba[idx10], g10 = rgba[idx10 + 1], b10 = rgba[idx10 + 2];
            
            uint8_t u = ((-38 * r00 - 74 * g00 + 112 * b00 + 128) >> 8) + 128;
            uint8_t v = ((112 * r00 - 94 * g00 - 18 * b00 + 128) >> 8) + 128;
            
            int uvIdx = width * height + (y / 2) * width + x;
            nv12[uvIdx] = u;
            nv12[uvIdx + 1] = v;
        }
    }
    
    return true;
}

std::string UsbConsumer::getInfo() const {
    std::ostringstream oss;
    oss << "USB consumer id=" << config_.consumerId 
        << " mode=" << (isStreamingMode_ ? "STREAM" : "UVC")
        << " " << config_.width << "x" << config_.height 
        << " @" << config_.framerate << "Hz"
        << " device=" << devicePath_;
    return oss.str();
}

void UsbConsumer::setBitrate(int kbps) {
    // Configure encoder bitrate
}

void UsbConsumer::setGopSize(int frames) {
    // Configure GOP
}

bool UsbConsumer::sendFrameV4l2(const uint8_t* rgba, size_t size, int width, int height) {
    if (v4l2Fd_ < 0) return false;
    
    struct v4l2_buffer buf;
    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    buf.memory = V4L2_MEMORY_USERPTR;
    buf.length = size;
    buf.m.userptr = (unsigned long)rgba;
    
    if (ioctl(v4l2Fd_, VIDIOC_QBUF, &buf) < 0) {
        return false;
    }
    
    // Stream on
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    ioctl(v4l2Fd_, VIDIOC_STREAMON, &type);
    
    return true;
}

// ============================================================================
// USB Helper Functions
// ============================================================================

namespace usb {

std::vector<std::string> listUvcDevices() {
    std::vector<std::string> devices;
    
    for (int i = 0; i < 10; ++i) {
        std::string path = "/dev/video" + std::to_string(i);
        if (access(path.c_str(), R_OK) == 0) {
            devices.push_back(path);
        }
    }
    
    return devices;
}

std::string findV4l2Loopback() {
    auto devices = listUvcDevices();
    for (const auto& dev : devices) {
        // Check if it's a loopback device
        // Could check sysfs or try to query capabilities
        if (dev.find("video") != std::string::npos) {
            return dev;
        }
    }
    return "";
}

bool isV4l2LoopbackAvailable() {
    // Check if v4l2loopback module is loaded
    FILE* f = fopen("/proc/modules", "r");
    if (!f) return false;
    
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        if (strstr(line, "v4l2loopback")) {
            fclose(f);
            return true;
        }
    }
    fclose(f);
    
    return false;
}

} // namespace usb

} // namespace html5player
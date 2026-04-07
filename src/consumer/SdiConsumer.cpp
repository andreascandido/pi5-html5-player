#include "SdiConsumer.hpp"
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
// SdiConsumer Implementation
// ============================================================================

SdiConsumer::SdiConsumer(const Config& config)
    : Consumer(config)
{
    devicePath_ = config.devicePath.empty() ? "/dev/video0" : config.devicePath;
}

SdiConsumer::~SdiConsumer() {
    shutdown();
}

bool SdiConsumer::initialize() {
    if (running_) return true;
    
    // Detect vendor first
    vendor_ = sdi::detectVendor(devicePath_);
    
    std::cout << "SDI device detected: " << sdi::getVendorName(vendor_) << std::endl;
    
    switch (vendor_) {
        case sdi::Vendor::BLACKMAGIC:
            if (!initBlackmagic()) return false;
            break;
        case sdi::Vendor::MAGEWELL:
            if (!initMagewell()) return false;
            break;
        default:
            if (!initV4l2()) return false;
            break;
    }
    
    running_ = true;
    
    std::cout << "SdiConsumer initialized: " << devicePath_ 
              << " " << config_.width << "x" << config_.height 
              << " @" << config_.framerate << "Hz" << std::endl;
    
    return true;
}

void SdiConsumer::shutdown() {
    if (!running_) return;
    
    running_ = false;
    
    if (v4l2Fd_ >= 0) {
        // Stop streaming
        enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
        ioctl(v4l2Fd_, VIDIOC_STREAMOFF, &type);
        close(v4l2Fd_);
        v4l2Fd_ = -1;
    }
    
    if (encoderFd_ >= 0) {
        close(encoderFd_);
        encoderFd_ = -1;
    }
    
    std::cout << "SdiConsumer shutdown complete" << std::endl;
}

bool SdiConsumer::initV4l2() {
    v4l2Fd_ = open(devicePath_.c_str(), O_RDWR);
    if (v4l2Fd_ < 0) {
        std::cerr << "Failed to open " << devicePath_ << ": " << strerror(errno) << std::endl;
        return false;
    }
    
    // Check capabilities
    struct v4l2_capability cap;
    if (ioctl(v4l2Fd_, VIDIOC_QUERYCAP, &cap) < 0) {
        std::cerr << "Failed to query capabilities" << std::endl;
        return false;
    }
    
    std::cout << "V4L2 device: " << cap.card << std::endl;
    
    // Set format - prefer YUV for SDI
    struct v4l2_format fmt;
    memset(&fmt, 0, sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    fmt.fmt.pix.width = config_.width;
    fmt.fmt.pix.height = config_.height;
    
    // Try different formats in order of preference
    uint32_t formats[] = {
        V4L2_PIX_FMT_UYVY,   // SDI standard
        V4L2_PIX_FMT_YUYV,
        V4L2_PIX_FMT_RGB32,
        V4L2_PIX_FMT_BGR32
    };
    
    for (auto fmtType : formats) {
        fmt.fmt.pix.pixelformat = fmtType;
        if (ioctl(v4l2Fd_, VIDIOC_S_FMT, &fmt) == 0) {
            pixelFormat_ = fmtType;
            break;
        }
    }
    
    // Set framerate
    struct v4l2_streamparm parm;
    memset(&parm, 0, sizeof(parm));
    parm.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    parm.parm.output.timeperframe.numerator = 1;
    parm.parm.output.timeperframe.denominator = config_.framerate;
    ioctl(v4l2Fd_, VIDIOC_S_PARM, &parm);
    
    // Request buffers
    struct v4l2_requestbuffers req;
    memset(&req, 0, sizeof(req));
    req.count = 4;
    req.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    req.memory = V4L2_MEMORY_USERPTR;
    
    if (ioctl(v4l2Fd_, VIDIOC_REQBUFS, &req) < 0) {
        std::cerr << "Failed to request buffers" << std::endl;
        return false;
    }
    
    // Allocate conversion buffer
    size_t yuvSize = config_.width * config_.height * 2; // YUV422
    yuvBuffer_.resize(yuvSize);
    
    return true;
}

bool SdiConsumer::initBlackmagic() {
    // Blackmagic specific initialization
    // Would use DeckLink API: https://github.com/BlackmagicCode/bmdcapture
    
    // For now, fall back to V4L2
    return initV4l2();
}

bool SdiConsumer::initMagewell() {
    // Magewell specific initialization
    // Uses XILINX FPGA, has specific capture mode
    
    return initV4l2();
}

bool SdiConsumer::sendFrame(const uint8_t* rgba, size_t size, int width, int height) {
    if (!running_) return false;
    
    // Convert RGBA to appropriate format
    // For SDI typically UYVY (YUV 4:2:2)
    
    if (pixelFormat_ == V4L2_PIX_FMT_UYVY) {
        // Convert RGBA to UYVY
        rgbaToUyvy(rgba, yuvBuffer_.data(), width, height);
        
        // Send via V4L2
        struct v4l2_buffer buf;
        memset(&buf, 0, sizeof(buf));
        buf.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
        buf.memory = V4L2_MEMORY_USERPTR;
        buf.length = yuvBuffer_.size();
        buf.m.userptr = (unsigned long)yuvBuffer_.data();
        
        if (ioctl(v4l2Fd_, VIDIOC_QBUF, &buf) == 0) {
            enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
            ioctl(v4l2Fd_, VIDIOC_STREAMON, &type);
            return true;
        }
    }
    
    return false;
}

void SdiConsumer::setFormat(int width, int height, int framerate, bool interlaced) {
    config_.width = width;
    config_.height = height;
    config_.framerate = framerate;
    interlaced_ = interlaced;
}

std::string SdiConsumer::getInfo() const {
    std::ostringstream oss;
    oss << "SDI consumer id=" << config_.consumerId 
        << " vendor=" << sdi::getVendorName(vendor_)
        << " " << config_.width << "x" << config_.height 
        << " @" << config_.framerate << "Hz"
        << " device=" << devicePath_;
    return oss.str();
}

// Helper: RGBA to UYVY conversion (simplified)
void SdiConsumer::rgbaToUyvy(const uint8_t* rgba, uint8_t* uyvy, int width, int height) {
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; x += 2) {
            int idx0 = (y * width + x) * 4;
            int idx1 = (y * width + x + 1) * 4;
            
            // Pixel 0
            uint8_t r0 = rgba[idx0], g0 = rgba[idx0 + 1], b0 = rgba[idx0 + 2];
            // Pixel 1
            uint8_t r1 = rgba[idx1], g1 = rgba[idx1 + 1], b1 = rgba[idx1 + 2];
            
            // Y (luminance) - BT.601
            uint8_t y0 = ((66 * r0 + 129 * g0 + 25 * b0 + 128) >> 8) + 16;
            uint8_t y1 = ((66 * r1 + 129 * g1 + 25 * b1 + 128) >> 8) + 16;
            
            // U, V (chrominance) - averaged
            uint8_t u = ((-38 * r0 - 74 * g0 + 112 * b0 + -38 * r1 - 74 * g1 + 112 * b1 + 256) >> 9) + 128;
            uint8_t v = ((112 * r0 - 94 * g0 - 18 * b0 + 112 * r1 - 94 * g1 - 18 * b1 + 256) >> 9) + 128;
            
            uyvy[(y * width + x) * 2 / 2] = u;
            uyvy[(y * width + x) * 2 / 2 + 1] = y0;
            uyvy[(y * width + x) * 2 / 2 + 2] = v;
            uyvy[(y * width + x) * 2 / 2 + 3] = y1;
        }
    }
}

} // namespace html5player

// ============================================================================
// SDI Helper Implementation
// ============================================================================

namespace html5player { namespace sdi {

std::vector<std::string> listSdiDevices() {
    std::vector<std::string> devices;
    
    // Scan /dev/video* for SDI devices
    for (int i = 0; i < 10; ++i) {
        std::string path = "/dev/video" + std::to_string(i);
        if (access(path.c_str(), R_OK) == 0) {
            // Check if it's an SDI capture device
            int fd = open(path.c_str(), O_RDWR);
            if (fd >= 0) {
                struct v4l2_capability cap;
                if (ioctl(fd, VIDIOC_QUERYCAP, &cap) == 0) {
                    // Check for capture capability
                    if (cap.capabilities & V4L2_CAP_VIDEO_CAPTURE ||
                        cap.capabilities & V4L2_CAP_VIDEO_OUTPUT) {
                        devices.push_back(path);
                    }
                }
                close(fd);
            }
        }
    }
    
    return devices;
}

Vendor detectVendor(const std::string& devicePath) {
    int fd = open(devicePath.c_str(), O_RDWR);
    if (fd < 0) return Vendor::UNKNOWN;
    
    struct v4l2_capability cap;
    if (ioctl(fd, VIDIOC_QUERYCAP, &cap) < 0) {
        close(fd);
        return Vendor::UNKNOWN;
    }
    close(fd);
    
    std::string card = (char*)cap.card;
    
    if (card.find("Blackmagic") != std::string::npos || 
        card.find("UltraStudio") != std::string::npos ||
        card.find("DeckLink") != std::string::npos) {
        return Vendor::BLACKMAGIC;
    }
    else if (card.find("Magewell") != std::string::npos) {
        return Vendor::MAGEWELL;
    }
    else if (card.find("AJA") != std::string::npos ||
             card.find("U-TAP") != std::string::npos) {
        return Vendor::AJA;
    }
    
    return Vendor::GENERIC_V4L2;
}

std::string getVendorName(Vendor v) {
    switch (v) {
        case Vendor::BLACKMAGIC: return "Blackmagic Design";
        case Vendor::MAGEWELL: return "Magewell";
        case Vendor::AJA: return "AJA";
        case Vendor::GENERIC_V4L2: return "Generic V4L2";
        default: return "Unknown";
    }
}

} } // namespace html5player::sdi
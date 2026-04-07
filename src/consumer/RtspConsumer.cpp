#include "RtspConsumer.hpp"
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

// FFmpeg headers (would be included in real implementation)
// #include <libavformat/avformat.h>
// #include <libavcodec/avcodec.h>
// #include <libavutil/opt.h>

namespace html5player {

// ============================================================================
// RtspConsumer Implementation
// ============================================================================

RtspConsumer::RtspConsumer(const Config& config)
    : Consumer(config)
{
    // Extract RTSP URL from streamUrl or params
    rtspUrl_ = config.streamUrl.empty() ? "rtsp://localhost:8554/stream" : config.streamUrl;
}

RtspConsumer::~RtspConsumer() {
    shutdown();
}

bool RtspConsumer::initialize() {
    if (running_) return true;
    
    if (!initFFmpeg()) {
        std::cerr << "RtspConsumer: FFmpeg initialization failed" << std::endl;
        return false;
    }
    
    if (!connectRtsp()) {
        std::cerr << "RtspConsumer: Failed to connect to RTSP server" << std::endl;
        return false;
    }
    
    running_ = true;
    
    std::cout << "RtspConsumer initialized: " << rtspUrl_ 
              << " " << config_.width << "x" << config_.height 
              << " @" << config_.framerate << "Hz"
              << " bitrate=" << bitrate_ << "kbps" << std::endl;
    
    return true;
}

void RtspConsumer::shutdown() {
    if (!running_) return;
    
    running_ = false;
    connected_ = false;
    
    // Close FFmpeg
    // if (ofmt_ctx_) avformat_free_context(ofmt_ctx_);
    
    std::cout << "RtspConsumer shutdown complete" << std::endl;
    std::cout << "Total frames sent: " << frameCount_ << std::endl;
}

bool RtspConsumer::initFFmpeg() {
    // Real implementation would initialize FFmpeg:
    // - Allocate output format context (RTSP)
    // - Create H.264/H.265 encoder
    // - Configure bitrate, profile, preset
    
    // Allocate encode buffer
    size_t maxFrameSize = config_.width * config_.height * 3 / 2 * 2; // worst case
    encodeBuffer_.resize(maxFrameSize);
    
    // Log FFmpeg version
    // std::cout << "FFmpeg version: " << av_version_info() << std::endl;
    
    return true;
}

bool RtspConsumer::connectRtsp() {
    // Parse RTSP URL
    rtsp::RtspUrl parsed = rtsp::parse(rtspUrl_);
    
    if (parsed.scheme != "rtsp" && parsed.scheme != "rtsps") {
        std::cerr << "Invalid RTSP URL scheme: " << parsed.scheme << std::endl;
        return false;
    }
    
    // Create RTSP connection
    // Real implementation would use FFmpeg's RTSP protocol or custom implementation
    
    std::cout << "Connecting to RTSP: " << parsed.host << ":" << parsed.port << parsed.path << std::endl;
    
    // Connect and send OPTIONS/ANNOUNCE/SETUP/DESCRIBE
    // This is a simplified connection - real RTSP is more complex
    
    connected_ = true;
    return true;
}

bool RtspConsumer::sendFrame(const uint8_t* rgba, size_t size, int width, int height) {
    if (!running_ || !connected_) return false;
    
    return encodeAndStream(rgba, width, height);
}

bool RtspConsumer::encodeAndStream(const uint8_t* rgba, int width, int height) {
    // 1. Convert RGBA to YUV (NV12 or YUV420P)
    // 2. Encode with H.264/H.265
    // 3. Packetize into RTP
    // 4. Send via RTSP
    
    // Simplified: just track frame count
    frameCount_++;
    
    // Real implementation would:
    // - Convert to AVFrame
    // - avcodec_send_frame(encCtx_, frame)
    // - avcodec_receive_packet(encCtx_, packet)
    // - av_interleaved_write_frame(ofmt_ctx_, packet)
    
    return true;
}

void RtspConsumer::setBitrate(int kbps) {
    bitrate_ = kbps;
    std::cout << "RTSP bitrate set to " << kbps << " kbps" << std::endl;
}

void RtspConsumer::setGopSize(int frames) {
    gopSize_ = frames;
}

void RtspConsumer::setProfile(const std::string& profile) {
    profile_ = profile;
}

void RtspConsumer::setPreset(const std::string& preset) {
    preset_ = preset;
}

void RtspConsumer::setAuth(const std::string& username, const std::string& password) {
    username_ = username;
    password_ = password;
}

void RtspConsumer::setTtl(int ttl) {
    ttl_ = ttl;
}

std::string RtspConsumer::getInfo() const {
    std::ostringstream oss;
    oss << "RTSP consumer id=" << config_.consumerId 
        << " url=" << rtspUrl_
        << " " << config_.width << "x" << config_.height 
        << " @" << config_.framerate << "Hz"
        << " bitrate=" << bitrate_ << "kbps"
        << " profile=" << profile_
        << " preset=" << preset_
        << " frames=" << frameCount_;
    return oss.str();
}

} // namespace html5player

// ============================================================================
// RTSP Helper Implementation
// ============================================================================

namespace html5player { namespace rtsp {

RtspUrl parse(const std::string& url) {
    RtspUrl result;
    
    // Simple URL parser
    // Format: rtsp://[user:pass@]host[:port]/path
    
    size_t pos = 0;
    
    // Scheme
    if (url.find("rtsp://") == 0) {
        result.scheme = "rtsp";
        pos = 7;
    } else if (url.find("rtsps://") == 0) {
        result.scheme = "rtsps";
        pos = 8;
    } else {
        return result;
    }
    
    // Find next slash for path
    size_t pathStart = url.find('/', pos);
    std::string hostPart;
    
    if (pathStart != std::string::npos) {
        hostPart = url.substr(pos, pathStart - pos);
        result.path = url.substr(pathStart);
    } else {
        hostPart = url.substr(pos);
    }
    
    // Extract user:pass@host:port
    size_t atPos = hostPart.find('@');
    if (atPos != std::string::npos) {
        std::string userPart = hostPart.substr(0, atPos);
        std::string hostPortPart = hostPart.substr(atPos + 1);
        
        size_t colonPos = userPart.find(':');
        if (colonPos != std::string::npos) {
            result.username = userPart.substr(0, colonPos);
            result.password = userPart.substr(colonPos + 1);
        }
        
        hostPart = hostPortPart;
    }
    
    // Host and port
    size_t colonPos = hostPart.find(':');
    if (colonPos != std::string::npos) {
        result.host = hostPart.substr(0, colonPos);
        try {
            result.port = std::stoi(hostPart.substr(colonPos + 1));
        } catch (...) {
            result.port = 554;
        }
    } else {
        result.host = hostPart;
        result.port = 554;
    }
    
    return result;
}

std::string build(const RtspUrl& url) {
    std::string result = url.scheme + "://";
    
    if (!url.username.empty()) {
        result += url.username;
        if (!url.password.empty()) {
            result += ":" + url.password;
        }
        result += "@";
    }
    
    result += url.host + ":" + std::to_string(url.port) + url.path;
    
    return result;
}

bool isRtspUrl(const std::string& url) {
    return url.find("rtsp://") == 0 || url.find("rtsps://") == 0;
}

std::vector<std::string> getLocalIPs() {
    std::vector<std::string> ips;
    
    // Read /proc/net/tcp to find local IPs
    FILE* f = fopen("/proc/net/tcp", "r");
    if (!f) return ips;
    
    char line[256];
    // Skip header
    fgets(line, sizeof(line), f);
    
    while (fgets(line, sizeof(line), f)) {
        // Parse local address
        unsigned int localAddr;
        if (sscanf(line, "%*x: %x", &localAddr) == 1) {
            struct in_addr addr;
            addr.s_addr = htonl(localAddr);
            char ip[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &addr, ip, INET_ADDRSTRLEN);
            
            // Skip 0.0.0.0 and localhost
            if (strcmp(ip, "0.0.0.0") != 0 && strcmp(ip, "127.0.0.1") != 0) {
                ips.push_back(ip);
            }
        }
    }
    fclose(f);
    
    return ips;
}

} } // namespace html5player::rtsp
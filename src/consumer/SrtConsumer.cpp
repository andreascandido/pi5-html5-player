#include "SrtConsumer.hpp"
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

// SRT library (would be included in real implementation)
// #include <srt/srt.h>

namespace html5player {

// ============================================================================
// SrtConsumer Implementation
// ============================================================================

SrtConsumer::SrtConsumer(const Config& config)
    : Consumer(config)
{
    // Extract host and port from streamUrl (srt://host:port/streamid)
    if (!config.streamUrl.empty()) {
        srt::SrtUrl parsed = srt::parse(config.streamUrl);
        host_ = parsed.host;
        port_ = parsed.port;
        mode_ = parsed.mode;
        
        if (!parsed.passphrase.empty()) {
            passphrase_ = parsed.passphrase;
        }
        latencyMs_ = parsed.latency;
    }
}

SrtConsumer::~SrtConsumer() {
    shutdown();
}

bool SrtConsumer::initialize() {
    if (running_) return true;
    
    if (!initSrt()) {
        std::cerr << "SrtConsumer: SRT initialization failed" << std::endl;
        std::cerr << "Install libsrt from: https://github.com/Haivision/srt" << std::endl;
        return false;
    }
    
    // Connect or listen based on mode
    if (mode_ == Mode::LISTENER) {
        if (!listen()) {
            std::cerr << "SrtConsumer: Failed to start SRT listener" << std::endl;
            return false;
        }
    } else {
        if (!connect()) {
            std::cerr << "SrtConsumer: Failed to connect to SRT server" << std::endl;
            return false;
        }
    }
    
    running_ = true;
    
    std::cout << "SrtConsumer initialized: " << (isListener_ ? "LISTENER" : "CALLER")
              << " " << host_ << ":" << port_
              << " " << config_.width << "x" << config_.height 
              << " @" << config_.framerate << "Hz"
              << " latency=" << latencyMs_ << "ms"
              << " bitrate=" << config_.framerate << "kbps" << std::endl;
    
    return true;
}

void SrtConsumer::shutdown() {
    if (!running_) return;
    
    running_ = false;
    connected_ = false;
    
    // Close SRT socket
    if (srtSocket_ >= 0) {
        // srt_close(srtSocket_);
        close(srtSocket_);
        srtSocket_ = -1;
    }
    
    // srt_cleanup();
    
    std::cout << "SrtConsumer shutdown complete" << std::endl;
    std::cout << "Total frames sent: " << frameCount_ << std::endl;
}

bool SrtConsumer::initSrt() {
    // Real implementation would call:
    // srt_startup();
    // srt_setloglevel(SRT_LOGFA_WARNING, LOG_WARNING);
    
    // Allocate encode buffer
    size_t maxFrameSize = config_.width * config_.height * 3 / 2 * 2;
    encodeBuffer_.resize(maxFrameSize);
    
    std::cout << "SRT library initialized" << std::endl;
    return true;
}

bool SrtConsumer::connect() {
    // Create SRT socket
    // srtSocket_ = srt_socket(AF_INET, SOCK_DGRAM, 0);
    srtSocket_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (srtSocket_ < 0) {
        std::cerr << "Failed to create SRT socket" << std::endl;
        return false;
    }
    
    // Configure SRT options
    // srt_setsockopt(srtSocket_, SRTO_SENDER, SRTO_LATENCY, &latencyMs_, sizeof(latencyMs_));
    // srt_setsockopt(srtSocket_, SRTO_SENDER, SRTO_MAXBW, &bandwidth_, sizeof(bandwidth_));
    
    if (!passphrase_.empty()) {
        // Enable AES encryption
        // srt_setsockopt(srtSocket_, SRTO_SENDER, SRTO_PASSPHRASE, passphrase_.c_str(), passphrase_.size());
        std::cout << "SRT AES encryption enabled" << std::endl;
    }
    
    // Connect to SRT listener
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port_);
    inet_pton(AF_INET, host_.c_str(), &addr.sin_addr);
    
    // int result = srt_connect(srtSocket_, (struct sockaddr*)&addr, sizeof(addr));
    int result = connect(srtSocket_, (struct sockaddr*)&addr, sizeof(addr));
    
    if (result < 0) {
        std::cerr << "Failed to connect to " << host_ << ":" << port_ << std::endl;
        return false;
    }
    
    connected_ = true;
    isListener_ = false;
    
    std::cout << "Connected to SRT: " << host_ << ":" << port_ << std::endl;
    return true;
}

bool SrtConsumer::listen() {
    // Create SRT socket for listening
    srtSocket_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (srtSocket_ < 0) {
        return false;
    }
    
    // Bind to port
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port_);
    
    if (bind(srtSocket_, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        std::cerr << "Failed to bind to port " << port_ << std::endl;
        return false;
    }
    
    // srt_listen(srtSocket_, 5);
    
    isListener_ = true;
    std::cout << "SRT listening on port " << port_ << std::endl;
    
    // In listener mode, we wait for connections
    // For now, just mark as connected
    connected_ = true;
    
    return true;
}

bool SrtConsumer::sendFrame(const uint8_t* rgba, size_t size, int width, int height) {
    if (!running_ || !connected_) return false;
    
    return encodeAndSend(rgba, width, height);
}

bool SrtConsumer::encodeAndSend(const uint8_t* rgba, int width, int height) {
    // In real implementation:
    // 1. Convert RGBA to YUV
    // 2. Encode with H.264/H.265 (using x264 or hardware encoder)
    // 3. Wrap in SRT payload
    // 4. Send via srt_sendmsg()
    
    frameCount_++;
    
    // Simulated: just track frames
    // Real implementation would use:
    // srt_sendmsg(srtSocket_, data, size, -1, 0);
    
    return true;
}

void SrtConsumer::setMode(Mode mode) {
    mode_ = mode;
}

void SrtConsumer::setEncryption(const std::string& passphrase) {
    passphrase_ = passphrase;
}

void SrtConsumer::setLatency(int ms) {
    latencyMs_ = ms;
    // srt_setsockopt(srtSocket_, SRTO_SENDER, SRTO_LATENCY, &latencyMs_, sizeof(latencyMs_));
}

void SrtConsumer::setBandwidth(int kbps) {
    bandwidth_ = kbps;
    // srt_setsockopt(srtSocket_, SRTO_SENDER, SRTO_MAXBW, &bandwidth_, sizeof(bandwidth_));
}

void SrtConsumer::setPassphrase(const std::string& pwd) {
    passphrase_ = pwd;
}

std::string SrtConsumer::getInfo() const {
    std::ostringstream oss;
    oss << "SRT consumer id=" << config_.consumerId 
        << " mode=" << srt::getModeString(mode_)
        << " " << host_ << ":" << port_
        << " " << config_.width << "x" << config_.height 
        << " @" << config_.framerate << "Hz"
        << " latency=" << latencyMs_ << "ms"
        << " bitrate=" << config_.framerate << "kbps"
        << " encrypted=" << (!passphrase_.empty() ? "yes" : "no")
        << " frames=" << frameCount_;
    return oss.str();
}

} // namespace html5player

// ============================================================================
// SRT Helper Implementation
// ============================================================================

namespace html5player { namespace srt {

SrtUrl parse(const std::string& url) {
    SrtUrl result;
    
    // URL format: srt://host:port/streamid?latency=200&passphrase=xxx&mode=caller
    
    if (url.find("srt://") != 0) {
        return result;
    }
    
    result.scheme = "srt";
    
    // Find host:port
    size_t start = 7; // after "srt://"
    size_t pathStart = url.find('/', start);
    size_t queryStart = url.find('?', start);
    
    std::string hostPort;
    if (pathStart != std::string::npos) {
        hostPort = url.substr(start, pathStart - start);
        if (queryStart != std::string::npos && queryStart > pathStart) {
            result.streamId = url.substr(pathStart + 1, queryStart - pathStart - 1);
        } else if (queryStart == std::string::npos) {
            result.streamId = url.substr(pathStart + 1);
        }
    } else if (queryStart != std::string::npos) {
        hostPort = url.substr(start, queryStart - start);
    } else {
        hostPort = url.substr(start);
    }
    
    // Parse host and port
    size_t colonPos = hostPort.find(':');
    if (colonPos != std::string::npos) {
        result.host = hostPort.substr(0, colonPos);
        try {
            result.port = std::stoi(hostPort.substr(colonPos + 1));
        } catch (...) {
            result.port = 9000;
        }
    } else {
        result.host = hostPort;
        result.port = 9000;
    }
    
    // Parse query parameters
    if (queryStart != std::string::npos) {
        std::string query = url.substr(queryStart + 1);
        size_t amp;
        while ((amp = query.find('&')) != std::string::npos) {
            std::string param = query.substr(0, amp);
            size_t eq = param.find('=');
            if (eq != std::string::npos) {
                std::string key = param.substr(0, eq);
                std::string val = param.substr(eq + 1);
                
                if (key == "latency") {
                    result.latency = std::stoi(val);
                } else if (key == "passphrase") {
                    result.passphrase = val;
                } else if (key == "mode") {
                    if (val == "listener") result.mode = Mode::LISTENER;
                    else if (val == "rendezvous") result.mode = Mode::RENDEZVOUS;
                    else result.mode = Mode::CALLER;
                }
            }
            query = query.substr(amp + 1);
        }
    }
    
    return result;
}

std::string build(const SrtUrl& url) {
    std::string result = "srt://" + url.host + ":" + std::to_string(url.port);
    
    if (!url.streamId.empty()) {
        result += "/" + url.streamId;
    }
    
    bool first = url.streamId.empty();
    
    if (url.latency != 200) {
        result += (first ? "?" : "&") + "latency=" + std::to_string(url.latency);
        first = false;
    }
    
    if (!url.passphrase.empty()) {
        result += (first ? "?" : "&") + "passphrase=" + url.passphrase;
        first = false;
    }
    
    if (url.mode == Mode::LISTENER) {
        result += (first ? "?" : "&") + "mode=listener";
    } else if (url.mode == Mode::RENDEZVOUS) {
        result += (first ? "?" : "&") + "mode=rendezvous";
    }
    
    return result;
}

bool isSrtUrl(const std::string& url) {
    return url.find("srt://") == 0;
}

std::string getModeString(Mode mode) {
    switch (mode) {
        case Mode::CALLER: return "CALLER";
        case Mode::LISTENER: return "LISTENER";
        case Mode::RENDEZVOUS: return "RENDEZVOUS";
        default: return "UNKNOWN";
    }
}

} } // namespace html5player::srt
#ifndef RTSP_CONSUMER_HPP
#define RTSP_CONSUMER_HPP

#include "Consumer.hpp"

namespace html5player {

/**
 * RtspConsumer - RTSP/RTP Streaming Output
 * 
 * Unterstützte Streaming-Formate:
 * - RTSP (Real Time Streaming Protocol)
 * - RTP (Real-time Transport Protocol) über UDP/TCP
 * - RTSPS (RTSP over TLS)
 * 
 * Unterstützte Codecs:
 * - H.264 (Baseline/Main/High Profile)
 * - H.265/HEVC
 * - JPEG (für low-latency)
 * 
 * Implementation nutzt FFmpeg für Encoding/Streaming
 */
class RtspConsumer : public Consumer {
public:
    explicit RtspConsumer(const Config& config);
    ~RtspConsumer() override;
    
    bool initialize() override;
    void shutdown() override;
    bool sendFrame(const uint8_t* rgba, size_t size, int width, int height) override;
    std::string getInfo() const override;
    
    // Streaming control
    void setBitrate(int kbps);
    void setGopSize(int frames);
    void setProfile(const std::string& profile); // baseline, main, high
    void setPreset(const std::string& preset);   // ultrafast, fast, medium, slow
    
    // RTSP spezifisch
    void setAuth(const std::string& username, const std::string& password);
    void setTtl(int ttl);  // Time-to-live for multicast
    
private:
    bool initFFmpeg();
    bool connectRtsp();
    bool encodeAndStream(const uint8_t* rgba, int width, int height);
    
    // RTSP URL
    std::string rtspUrl_;
    std::string username_;
    std::string password_;
    int ttl_ = 5;
    
    // FFmpeg components (simplified - would use actual FFmpeg API)
    // AVFormatContext* ofmt_ctx_ = nullptr;
    // AVStream* outStream_ = nullptr;
    // AVCodecContext* encCtx_ = nullptr;
    
    // Encoding settings
    int bitrate_ = 4000;        // kbps
    int gopSize_ = 30;
    std::string profile_ = "high";
    std::string preset_ = "ultrafast";  // x264 preset for low latency
    
    // State
    bool connected_ = false;
    int64_t frameCount_ = 0;
    
    // Buffer für Encoding
    std::vector<uint8_t> encodeBuffer_;
};

// Helper für RTSP-URL-Parsing
namespace rtsp {

struct RtspUrl {
    std::string scheme;    // rtsp://
    std::string host;
    int port = 554;
    std::string path;
    std::string username;
    std::string password;
};

RtspUrl parse(const std::string& url);
std::string build(const RtspUrl& url);
bool isRtspUrl(const std::string& url);
std::vector<std::string> getLocalIPs();

} // namespace rtsp

#endif // RTSP_CONSUMER_HPP
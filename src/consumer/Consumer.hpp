#ifndef CONSUMER_HPP
#define CONSUMER_HPP

#include <string>
#include <memory>
#include <vector>
#include <functional>
#include <atomic>

namespace html5player {

/**
 * Consumer - Abstrakte Basisklasse für Ausgabekanäle
 * 
 * Verschiedene Consumer-Typen:
 * - WINDOW: Render in SDL2/GLFW Fenster
 * - HDMI: Fullscreen auf HDMI-Ausgang via DRM/EGL
 * - USB: USB Capture Device (z.B. UVC) oder Streaming
 */
class Consumer {
public:
    enum class Type {
        WINDOW,   // SDL2/GLFW Fenster
        HDMI,     // DRM/EGL Fullscreen HDMI
        USB,      // USB Video Device (UVC) oder Streaming
        SDI,      // SDI Output (via USB-SDI Adapter)
        RTSP,     // RTSP/RTP Streaming
        SRT,      // SRT (Secure Reliable Transport) Streaming
        NDI,      // NewTek NDI Streaming
        FILE,     // Recording zu Datei
        STREAM    // Network Stream (UDP/RTMP)
    };
    
    struct Config {
        Type type;
        int width = 1920;
        int height = 1080;
        int framerate = 60;
        int consumerId = 0;
        
        // Window spezifisch
        std::string windowTitle = "HTML5 Player";
        bool fullscreen = false;
        
        // HDMI spezifisch
        int displayId = 0;  // Which display/HDMI port
        
        // USB/Stream spezifisch
        std::string devicePath;  // e.g. /dev/video0
        std::string streamUrl;   // udp://...
        
        // File spezifisch
        std::string filename;
        std::string codec = "h264";
    };
    
    Consumer(const Config& config) : config_(config) {}
    virtual ~Consumer() = default;
    
    // Lifecycle
    virtual bool initialize() = 0;
    virtual void shutdown() = 0;
    
    // Frame handling - receives RGBA buffer from layer composition
    virtual bool sendFrame(const uint8_t* rgba, size_t size, int width, int height) = 0;
    
    // Info
    virtual std::string getInfo() const = 0;
    Type getType() const { return config_.type; }
    int getId() const { return config_.consumerId; }
    bool isRunning() const { return running_; }
    
protected:
    Config config_;
    std::atomic<bool> running_{false};
};

// Factory für Consumer-Erstellung
std::unique_ptr<Consumer> createConsumer(Consumer::Type type, const Consumer::Config& config);

// Helper zum Parsen von Consumer-Parametern
Consumer::Config parseConsumerConfig(Consumer::Type type, const std::vector<std::string>& params);

} // namespace html5player

#endif // CONSUMER_HPP
#ifndef SRT_CONSUMER_HPP
#define SRT_CONSUMER_HPP

#include "Consumer.hpp"

namespace html5player {

/**
 * SrtConsumer - SRT (Secure Reliable Transport) Streaming
 * 
 * SRT ist ein offenes Protokoll von Haivision für sichere,
 * zuverlässige Videoübertragung mit geringer Latenz.
 * 
 * SRT Modi:
 * - CALLER: Initiator der Verbindung (verbindet zu einem Listener)
 * - LISTENER: Wartet auf eingehende Verbindungen
 * - RENDEZVOUS: Beide Seiten verbinden gleichzeitig
 * 
 * Unterstützte Codecs:
 * - H.264 (Baseline/Main/High Profile)
 * - H.265/HEVC
 * 
 * SRT bietet:
 * - AES-128/256 Verschlüsselung
 * - ARQ (Automatic Repeat Request) für Zuverlässigkeit
 * - Packet acknowledgments und Retransmission
 * - Low latency (< 1s)
 * 
 * Implementation nutztlibsrt (https://github.com/Haivision/srt)
 */
class SrtConsumer : public Consumer {
public:
    enum class Mode {
        CALLER,    // Connect to SRT listener
        LISTENER,  // Wait for SRT connections
        RENDEZVOUS // Both sides connect simultaneously
    };
    
    explicit SrtConsumer(const Config& config);
    ~SrtConsumer() override;
    
    bool initialize() override;
    void shutdown() override;
    bool sendFrame(const uint8_t* rgba, size_t size, int width, int height) override;
    std::string getInfo() const override;
    
    // SRT spezifisch
    void setMode(Mode mode);
    void setEncryption(const std::string& passphrase);
    void setLatency(int ms);           // SRT latency (default: 200ms)
    void setBandwidth(int kbps);       // Max bandwidth
    void setPassphrase(const std::string& pwd);  // AES encryption
    
    // Connection status
    bool isConnected() const { return connected_; }
    
private:
    bool initSrt();
    bool connect();
    bool listen();
    bool encodeAndSend(const uint8_t* rgba, int width, int height);
    
    // SRT settings
    Mode mode_ = Mode::CALLER;
    std::string host_;           // Remote host (for caller)
    int port_ = 9000;            // SRT port
    std::string passphrase_;     // AES encryption key
    int latencyMs_ = 200;       // Latency in ms
    int bandwidth_ = 0;         // 0 = unlimited
    int bufferSize_ = 8192;      // Send buffer
    
    // SRT socket
    // SRTSOCKET srtSocket_ = SRT_ERROR;
    int srtSocket_ = -1;
    
    // Connection state
    bool connected_ = false;
    bool isListener_ = false;
    int64_t frameCount_ = 0;
    
    // Encoding buffer
    std::vector<uint8_t> encodeBuffer_;
};

// SRT URL parser
namespace srt {

struct SrtUrl {
    std::string scheme;    // srt://
    std::string host;
    int port = 9000;
    std::string streamId;  // SRT stream ID
    std::string passphrase;
    int latency = 200;
    Mode mode = Mode::CALLER;
};

SrtUrl parse(const std::string& url);
std::string build(const SrtUrl& url);
bool isSrtUrl(const std::string& url);

// Connection helper
std::string getModeString(Mode mode);

} // namespace srt

#endif // SRT_CONSUMER_HPP
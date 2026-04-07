#ifndef NDI_CONSUMER_HPP
#define NDI_CONSUMER_HPP

#include "Consumer.hpp"

namespace html5player {

/**
 * NdiConsumer - NewTek NDI (Network Device Interface) Output
 * 
 * NDI ist ein proprietäres Netzwerk-Videoprotokoll von NewTek.
 * Es ermöglicht niedrige Latenz-Videoübertragung über Ethernet.
 * 
 * Unterstützte NDI-Formate:
 * - NDI (Full/Flexible) - komprimiert
 * - NDI|HX - Low-bandwidth Version
 * - NDI|HX2 - Verbesserte Version
 * 
 * Für Raspberry Pi gibt es das offizielle NDI SDK:
 * https://ndi.newtek.com
 * 
 * Alternativ: ndicapi (Community)
 */
class NdiConsumer : public Consumer {
public:
    explicit NdiConsumer(const Config& config);
    ~NdiConsumer() override;
    
    bool initialize() override;
    void shutdown() override;
    bool sendFrame(const uint8_t* rgba, size_t size, int width, int height) override;
    std::string getInfo() const override;
    
    // NDI spezifisch
    void setSourceName(const std::string& name);
    void setGroup(const std::string& group);  // NDI group (default: "public")
    void setClockSync(bool enabled);           // Sync mit Netzwerk-Zeit
    void setAlpha(bool enabled);               // Alpha-Kanal übertragen
    
    // Metadaten
    void setMetadata(const std::string& key, const std::string& value);
    
private:
    bool initNdi();
    bool createNDISource();
    bool sendNDIVideo(const uint8_t* rgba, int width, int height);
    
    // NDI Einstellungen
    std::string sourceName_;      // Name des NDI-Senders (shown in receivers)
    std::string group_ = "public";   // NDI group
    bool clockSync_ = true;       // NDI timestamp sync
    bool alpha_ = false;          // Send alpha channel
    
    // NDI SDK handles (would use actual NDI API)
    // NDIlib_send_instance_t ndiSender_ = nullptr;
    // NDIlib_video_frame_t ndiFrame_;
    
    // Encoding
    bool ndiInitialized_ = false;
    int64_t frameCount_ = 0;
    
    // Puffer
    std::vector<uint8_t> ndiBuffer_;
    std::vector<uint8_t> yuvBuffer_;
    
    // Performance stats
    double avgLatencyMs_ = 0;
    int droppedFrames_ = 0;
};

// NDI Helper
namespace ndi {

// NDI Version Info
struct Version {
    int major = 0;
    int minor = 0;
    int patch = 0;
    std::string str;
};

Version getVersion();
bool isAvailable();

// NDI Sender discovery
struct NdiSource {
    std::string name;
    std::string address;
    std::string url;
};

std::vector<NdiSource> findSources(int timeoutMs = 2000);
std::vector<NdiSource> findSourcesInGroup(const std::string& group, int timeoutMs = 2000);

// NDI Groups
std::vector<std::string> listGroups();

} // namespace ndi

#endif // NDI_CONSUMER_HPP
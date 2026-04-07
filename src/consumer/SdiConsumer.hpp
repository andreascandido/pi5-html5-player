#ifndef SDI_CONSUMER_HPP
#define SDI_CONSUMER_HPP

#include "Consumer.hpp"

namespace html5player {

/**
 * SdiConsumer - SDI (Serial Digital Interface) Output
 * 
 * USB zu SDI Adapter wie:
 * - Blackmagic Design UltraStudio Recorder 3G
 * - Magewell USB Capture SDI
 * - AJA U-TAP SDI
 * 
 * Nutzt V4L2 oder Hersteller-spezifische APIs
 */
class SdiConsumer : public Consumer {
public:
    explicit SdiConsumer(const Config& config);
    ~SdiConsumer() override;
    
    bool initialize() override;
    void shutdown() override;
    bool sendFrame(const uint8_t* rgba, size_t size, int width, int height) override;
    std::string getInfo() const override;
    
    // SDI spezifisch
    void setFormat(int width, int height, int framerate, bool interlaced = false);
    
private:
    bool initV4l2();
    bool initBlackmagic();
    bool initMagewell();
    
    // Format
    bool interlaced_ = false;
    int pixelFormat_ = 0; // V4L2 pixel format
    
    // Device
    int v4l2Fd_ = -1;
    std::string devicePath_;
    
    // Hardware encoder falls vorhanden
    int encoderFd_ = -1;
    
    // Buffer
    std::vector<uint8_t> yuvBuffer_;
    
    // Hersteller-spezifisch
    enum class Vendor {
        UNKNOWN,
        BLACKMAGIC,
        MAGEWELL,
        AJA,
        GENERIC_V4L2
    };
    Vendor vendor_ = Vendor::UNKNOWN;
};

// Helper für SDI-Geräte-Erkennung
namespace sdi {

enum class Vendor { UNKNOWN, BLACKMAGIC, MAGEWELL, AJA, GENERIC_V4L2 };

std::vector<std::string> listSdiDevices();
Vendor detectVendor(const std::string& devicePath);
std::string getVendorName(Vendor v);

} // namespace sdi

#endif // SDI_CONSUMER_HPP
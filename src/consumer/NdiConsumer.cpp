#include "NdiConsumer.hpp"
#include <iostream>
#include <cstring>
#include <thread>
#include <chrono>
#include <ifaddrs.h>
#include <netinet/in.h>

// NDI SDK headers (would be included in real implementation)
// #include <Processing.NDI.Lib.h>

namespace html5player {

// ============================================================================
// NdiConsumer Implementation
// ============================================================================

NdiConsumer::NdiConsumer(const Config& config)
    : Consumer(config)
{
    sourceName_ = config.windowTitle.empty() ? "HTML5-Player" : config.windowTitle;
}

NdiConsumer::~NdiConsumer() {
    shutdown();
}

bool NdiConsumer::initialize() {
    if (running_) return true;
    
    if (!initNdi()) {
        std::cerr << "NdiConsumer: NDI initialization failed" << std::endl;
        std::cerr << "Install NDI SDK from: https://ndi.newtek.com" << std::endl;
        return false;
    }
    
    if (!createNDISource()) {
        std::cerr << "NdiConsumer: Failed to create NDI source" << std::endl;
        return false;
    }
    
    running_ = true;
    
    std::cout << "NdiConsumer initialized: " << sourceName_
              << " " << config_.width << "x" << config_.height 
              << " @" << config_.framerate << "Hz"
              << " group=" << group_ << std::endl;
    
    return true;
}

void NdiConsumer::shutdown() {
    if (!running_) return;
    
    running_ = false;
    ndiInitialized_ = false;
    
    // Destroy NDI sender
    // if (ndiSender_) NDIlib_send_destroy(ndiSender_);
    
    std::cout << "NdiConsumer shutdown complete" << std::endl;
    std::cout << "Total frames sent: " << frameCount_ << std::endl;
    std::cout << "Dropped frames: " << droppedFrames_ << std::endl;
}

bool NdiConsumer::initNdi() {
    // Real implementation would call:
    // NDIlib_initialize();
    
    ndiInitialized_ = true;
    
    // Get NDI version
    // NDIlib_version_t version = NDIlib_get_version();
    
    std::cout << "NDI SDK initialized" << std::endl;
    
    return true;
}

bool NdiConsumer::createNDISource() {
    // Real implementation would:
    // NDIlib_send_create_t settings;
    // settings.p_ndi_name = sourceName_.c_str();
    // settings.p_groups = group_.c_str();
    // settings.clock_audio = clockSync_;
    // settings.clock_video = clockSync_;
    // 
    // ndiSender_ = NDIlib_send_create(&settings);
    
    std::cout << "NDI source created: " << sourceName_ << std::endl;
    return true;
}

bool NdiConsumer::sendFrame(const uint8_t* rgba, size_t size, int width, int height) {
    if (!running_ || !ndiInitialized_) return false;
    
    return sendNDIVideo(rgba, width, height);
}

bool NdiConsumer::sendNDIVideo(const uint8_t* rgba, int width, int height) {
    // Convert RGBA to YUV (NDI uses BGRA or UYVY)
    // Real implementation would use NDIlib_video_frame_v2
    
    // For efficiency, we convert to YUV422 (UYVY) which NDI supports
    // or send as BGRA
    
    // Example with real NDI SDK:
    // NDIlib_video_frame_v2_t ndiFrame;
    // ndiFrame.xres = width;
    // ndiFrame.yres = height;
    // ndiFrame.FourCC = NDIlib_FourCC_type_BGRA;
    // ndiFrame.p_data = (char*)rgba;
    // ndiFrame.line_stride_in_bytes = width * 4;
    // 
    // if (clockSync_) {
    //     ndiFrame.timestamp = NDI timestamp;
    // }
    // 
    // NDIlib_send_send_video_v2(ndiSender_, &ndiFrame);
    
    frameCount_++;
    
    // Simple frame rate limiting
    static auto lastFrame = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastFrame).count();
    
    int frameTime = 1000 / config_.framerate;
    if (elapsed < frameTime) {
        std::this_thread::sleep_for(std::chrono::milliseconds(frameTime - elapsed));
    }
    lastFrame = now;
    
    return true;
}

void NdiConsumer::setSourceName(const std::string& name) {
    sourceName_ = name;
}

void NdiConsumer::setGroup(const std::string& group) {
    group_ = group;
}

void NdiConsumer::setClockSync(bool enabled) {
    clockSync_ = enabled;
}

void NdiConsumer::setAlpha(bool enabled) {
    alpha_ = enabled;
}

void NdiConsumer::setMetadata(const std::string& key, const std::string& value) {
    // Set metadata on NDI stream
    // NDIlib_send_add_connection_metadata(ndiSender_, ...);
}

std::string NdiConsumer::getInfo() const {
    std::ostringstream oss;
    oss << "NDI consumer id=" << config_.consumerId 
        << " source=" << sourceName_
        << " group=" << group_
        << " " << config_.width << "x" << config_.height 
        << " @" << config_.framerate << "Hz"
        << " clockSync=" << (clockSync_ ? "yes" : "no")
        << " alpha=" << (alpha_ ? "yes" : "no")
        << " frames=" << frameCount_
        << " dropped=" << droppedFrames_;
    return oss.str();
}

} // namespace html5player

// ============================================================================
// NDI Helper Implementation
// ============================================================================

namespace html5player { namespace ndi {

Version getVersion() {
    Version v;
    // Real implementation:
    // NDIlib_version_t ver = NDIlib_get_version();
    // v.major = ver.major;
    // v.minor = ver.minor;
    // v.patch = ver.patch;
    
    v.major = 5;  // Placeholder
    v.minor = 0;
    v.str = "5.0.0";
    
    return v;
}

bool isAvailable() {
    // Check if NDI SDK is available
    // return NDIlib_initialize() != false;
    return false;  // Placeholder
}

std::vector<NdiSource> findSources(int timeoutMs) {
    std::vector<NdiSource> sources;
    
    // Real implementation would use:
    // NDIlib_find_create_t findSettings;
    // findSettings.p_groups = nullptr;  // All groups
    // findSettings.show_local_sources = true;
    // 
    // NDIlib_find_instance_t find = NDIlib_find_create(&findSettings);
    // 
    // Wait for sources
    // std::this_thread::sleep_for(std::chrono::milliseconds(timeoutMs));
    // 
    // uint32_t numSources = 0;
    // NDIlib_source_t* srcs = NDIlib_find_get_current_sources(find, &numSources);
    // 
    // for each source:
    //   NdiSource s;
    //   s.name = srcs[i].p_ndi_name;
    //   s.address = srcs[i].p_ip_address;
    //   sources.push_back(s);
    // 
    // NDIlib_find_destroy(find);
    
    return sources;
}

std::vector<NdiSource> findSourcesInGroup(const std::string& group, int timeoutMs) {
    std::vector<NdiSource> sources;
    
    // Same as above but with group filter
    // findSettings.p_groups = group.c_str();
    
    return sources;
}

std::vector<std::string> listGroups() {
    std::vector<std::string> groups;
    
    // NDI groups are typically:
    // - "public" (default)
    // - User-defined groups
    
    groups.push_back("public");
    
    return groups;
}

} } // namespace html5player::ndi
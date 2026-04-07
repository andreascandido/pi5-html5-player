#include "ConfigValidator.hpp"
#include <sys/stat.h>
#include <unistd.h>
#include <algorithm>
#include <sstream>

namespace html5player {

// ============================================================================
// Validation Implementation
// ============================================================================

bool ConfigValidator::pathExists(const std::string& path) {
    if (path.empty()) return false;
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

bool ConfigValidator::isValidResolution(int width, int height) {
    // Check valid resolution ranges
    if (width < 320 || width > 7680) return false;  // up to 8K
    if (height < 240 || height > 4320) return false;
    
    // Check common resolutions
    std::vector<std::pair<int, int>> validRes = {
        {640, 480}, {720, 480}, {720, 576},      // SD
        {1280, 720}, {1920, 1080}, {2048, 1080}, // HD
        {2560, 1440}, {3840, 2160},              // QHD/4K
        {5120, 2880}, {7680, 4320}               // 5K/8K
    };
    
    for (auto& res : validRes) {
        if (width == res.first && height == res.second) return true;
    }
    
    // Allow any multiple of 8 (required for video encoding)
    return (width % 8 == 0 && height % 8 == 0);
}

bool ConfigValidator::isValidPort(uint16_t port) {
    // Valid port range: 1024-65535 (avoid well-known ports unless explicitly needed)
    return port >= 1024 && port <= 65535;
}

bool ConfigValidator::consumerTypeSupported(const std::string& type) {
    static std::vector<std::string> supported = {
        "WINDOW", "HDMI", "USB", "SDI", "RTSP", "SRT", "NDI", "STREAM", "FILE"
    };
    return std::find(supported.begin(), supported.end(), type) != supported.end();
}

std::string ConfigValidator::findMissingDependency(const ConfigParser::ConsumerConfig& consumer) {
    // Check which libraries/features are needed but may be missing
    if (consumer.type == "WINDOW") {
        #ifndef WITH_SDL2
        return "SDL2 not available (build with -DENABLE_SDL2=ON)";
        #endif
    }
    else if (consumer.type == "HDMI") {
        #ifndef WITH_DRM
        return "DRM/KMS not available (build with -DENABLE_DRM=ON)";
        #endif
    }
    else if (consumer.type == "RTSP" || consumer.type == "STREAM" || consumer.type == "FILE") {
        #ifndef WITH_FFMPEG
        return "FFmpeg not available (install libavformat-dev)";
        #endif
    }
    else if (consumer.type == "SRT") {
        #ifndef WITH_SRT
        return "libsrt not available (install from github.com/Haivision/srt)";
        #endif
    }
    else if (consumer.type == "NDI") {
        #ifndef WITH_NDI
        return "NDI SDK not available (download from ndi.newtek.com)";
        #endif
    }
    
    return "";
}

// ============================================================================
// Validation Functions
// ============================================================================

ConfigValidator::ValidationResult ConfigValidator::validateServer(
    const ConfigParser::ServerConfig& server) 
{
    ValidationResult result;
    
    if (!isValidPort(server.port)) {
        result.errors.push_back({
            "server.port",
            "Port must be between 1024 and 65535",
            101
        });
    }
    
    if (server.maxConnections < 1 || server.maxConnections > 100) {
        result.errors.push_back({
            "server.maxConnections",
            "Max connections must be between 1 and 100",
            102
        });
    }
    
    std::vector<std::string> validLevels = {"debug", "info", "warning", "error"};
    if (std::find(validLevels.begin(), validLevels.end(), server.logLevel) == validLevels.end()) {
        result.warnings.push_back("server.logLevel: Unknown level '" + server.logLevel + "'");
    }
    
    result.valid = !result.hasErrors();
    return result;
}

ConfigValidator::ValidationResult ConfigValidator::validateChannel(
    int id, 
    const ConfigParser::ChannelConfig& channel) 
{
    ValidationResult result;
    
    if (id < 1 || id > 16) {
        result.errors.push_back({
            "channel.id",
            "Channel ID must be between 1 and 16",
            201
        });
    }
    
    if (!isValidResolution(channel.width, channel.height)) {
        result.errors.push_back({
            "channel.resolution",
            "Invalid resolution: " + std::to_string(channel.width) + "x" + std::to_string(channel.height),
            202
        });
    }
    
    if (channel.maxLayers < 1 || channel.maxLayers > 100) {
        result.warnings.push_back("channel.maxLayers: Recommended 1-100, got " + std::to_string(channel.maxLayers));
    }
    
    // Validate each consumer
    for (size_t i = 0; i < channel.consumers.size(); ++i) {
        auto consumerResult = validateConsumer(id, channel.consumers[i]);
        // Prefix consumer field with index
        for (auto& err : consumerResult.errors) {
            err.field = "channels." + std::to_string(id) + ".consumers[" + std::to_string(i) + "]." + err.field;
        }
        result.errors.insert(result.errors.end(), consumerResult.errors.begin(), consumerResult.errors.end());
        result.warnings.insert(result.warnings.end(), consumerResult.warnings.begin(), consumerResult.warnings.end());
    }
    
    result.valid = !result.hasErrors();
    return result;
}

ConfigValidator::ValidationResult ConfigValidator::validateConsumer(
    int channelId, 
    const ConfigParser::ConsumerConfig& consumer) 
{
    ValidationResult result;
    
    // Check consumer type is supported
    if (!consumerTypeSupported(consumer.type)) {
        result.errors.push_back({
            "type",
            "Unknown consumer type: " + consumer.type,
            301
        });
        result.valid = false;
        return result;
    }
    
    // Validate resolution
    if (!isValidResolution(consumer.width, consumer.height)) {
        result.warnings.push_back("Consumer resolution " + 
            std::to_string(consumer.width) + "x" + std::to_string(consumer.height) + 
            " is non-standard (may cause issues)");
    }
    
    // Validate framerate
    if (consumer.framerate < 10 || consumer.framerate > 120) {
        result.warnings.push_back("Framerate " + std::to_string(consumer.framerate) + 
            " is outside recommended range (10-120)");
    }
    
    // Type-specific validation
    if (consumer.type == "WINDOW") {
        if (consumer.width > 4096 || consumer.height > 4096) {
            result.warnings.push_back("Large window resolution may cause performance issues");
        }
    }
    else if (consumer.type == "HDMI") {
        if (consumer.displayId < 0 || consumer.displayId > 3) {
            result.warnings.push_back("Display ID " + std::to_string(consumer.displayId) + " may not exist");
        }
    }
    else if (consumer.type == "USB" || consumer.type == "SDI") {
        if (!consumer.devicePath.empty()) {
            // Check if device path is valid format
            if (consumer.devicePath.find("/dev/video") != 0) {
                result.warnings.push_back("Device path should be /dev/videoX format");
            }
        }
    }
    else if (consumer.type == "RTSP" || consumer.type == "SRT") {
        if (consumer.streamUrl.empty()) {
            result.errors.push_back({
                "streamUrl",
                "Stream URL is required for RTSP/SRT",
                302
            });
        }
        
        if (consumer.bitrate < 500 || consumer.bitrate > 50000) {
            result.warnings.push_back("Bitrate " + std::to_string(consumer.bitrate) + 
                " kbps is outside recommended range (500-50000)");
        }
        
        // Check for missing dependencies
        std::string missing = findMissingDependency(consumer);
        if (!missing.empty()) {
            result.warnings.push_back(missing);
        }
    }
    else if (consumer.type == "NDI") {
        if (consumer.title.empty()) {
            result.warnings.push_back("NDI source name not set, using default");
        }
        
        std::string missing = findMissingDependency(consumer);
        if (!missing.empty()) {
            result.warnings.push_back(missing);
        }
    }
    else if (consumer.type == "FILE") {
        if (consumer.filename.empty()) {
            result.errors.push_back({
                "filename",
                "Filename is required for FILE consumer",
                303
            });
        } else {
            // Check directory exists
            std::string dir = consumer.filename.substr(0, consumer.filename.find_last_of('/'));
            if (!dir.empty() && !pathExists(dir)) {
                result.warnings.push_back("Directory for file does not exist: " + dir);
            }
        }
    }
    
    result.valid = !result.hasErrors();
    return result;
}

ConfigValidator::ValidationResult ConfigValidator::validatePaths(
    const ConfigParser::PathsConfig& paths) 
{
    ValidationResult result;
    
    // Check paths exist (only for existing paths)
    if (!paths.htmlRoot.empty() && !pathExists(paths.htmlRoot)) {
        result.warnings.push_back("paths.htmlRoot: Directory does not exist: " + paths.htmlRoot);
    }
    
    if (!paths.templates.empty() && !pathExists(paths.templates)) {
        result.warnings.push_back("paths.templates: Directory does not exist: " + paths.templates);
    }
    
    if (!paths.logs.empty() && !pathExists(paths.logs)) {
        result.warnings.push_back("paths.logs: Directory does not exist: " + paths.logs);
    }
    
    if (!paths.cache.empty() && !pathExists(paths.cache)) {
        result.warnings.push_back("paths.cache: Directory does not exist: " + paths.cache);
    }
    
    result.valid = true;  // Paths are warnings, not errors
    return result;
}

// Main validation entry point
ConfigValidator::ValidationResult ConfigValidator::validate(
    const ConfigParser::Config& config) 
{
    ValidationResult result;
    
    // Validate server section
    auto serverResult = validateServer(config.server);
    result.errors.insert(result.errors.end(), serverResult.errors.begin(), serverResult.errors.end());
    result.warnings.insert(result.warnings.end(), serverResult.warnings.begin(), serverResult.warnings.end());
    
    // Validate channels
    for (auto& [id, channel] : config.channels) {
        auto channelResult = validateChannel(id, channel);
        result.errors.insert(result.errors.end(), channelResult.errors.begin(), channelResult.errors.end());
        result.warnings.insert(result.warnings.end(), channelResult.warnings.begin(), channelResult.warnings.end());
    }
    
    // Validate paths
    auto pathsResult = validatePaths(config.paths);
    result.warnings.insert(result.warnings.end(), pathsResult.warnings.begin(), pathsResult.warnings.end());
    
    result.valid = !result.hasErrors();
    return result;
}

} // namespace html5player
#ifndef CONFIG_PARSER_HPP
#define CONFIG_PARSER_HPP

#include <string>
#include <memory>
#include <vector>
#include <map>
#include <variant>

namespace html5player {

/**
 * ConfigParser - Liest und verwaltet JSON-Konfiguration
 * 
 * Unterstützt:
 * - Server-Einstellungen (Port, etc.)
 * - Channel-Konfigurationen mit Consumern
 * - Layer-Einstellungen
 * - Pfade und logging
 */
class ConfigParser {
public:
    // Server Config
    struct ServerConfig {
        uint16_t port = 5250;
        int maxConnections = 10;
        std::string logLevel = "info";
    };
    
    // Consumer Config (einzelner Consumer)
    struct ConsumerConfig {
        std::string type;  // WINDOW, HDMI, USB, SDI, RTSP, NDI, SRT, STREAM, FILE
        int width = 1920;
        int height = 1080;
        int framerate = 60;
        int displayId = 0;
        std::string devicePath;
        std::string streamUrl;
        std::string filename;
        std::string title;
        bool fullscreen = false;
        
        // RTSP/NDI/SRT spezifisch
        int bitrate = 4000;
        std::string profile = "high";
        std::string preset = "ultrafast";
        std::string username;
        std::string password;
        int ttl = 5;
        
        // NDI spezifisch
        std::string ndiGroup = "public";
        bool clockSync = true;
    };
    
    // Channel Config
    struct ChannelConfig {
        int id;
        int width = 1920;
        int height = 1080;
        int maxLayers = 100;
        std::vector<ConsumerConfig> consumers;
    };
    
    // Layer Config
    struct LayerConfig {
        int maxPerChannel = 100;
        int defaultWidth = 1920;
        int defaultHeight = 1080;
    };
    
    // Paths Config
    struct PathsConfig {
        std::string htmlRoot = "./www";
        std::string templates = "./templates";
        std::string logs = "./logs";
        std::string cache = "./cache";
    };
    
    // Complete Config
    struct Config {
        ServerConfig server;
        std::map<int, ChannelConfig> channels;  // channelId -> config
        LayerConfig layers;
        PathsConfig paths;
    };
    
    // Load from file
    static std::unique_ptr<Config> loadFromFile(const std::string& path);
    
    // Load from JSON string
    static std::unique_ptr<Config> loadFromString(const std::string& json);
    
    // Validate config
    static bool validate(const Config& config, std::string& error);
    
    // Get default config
    static Config defaultConfig();
    
private:
    // Parse individual sections
    static void parseServerConfig(const std::string& json, ServerConfig& config);
    static void parseChannelConfig(const std::string& json, std::map<int, ChannelConfig>& channels);
    static void parseConsumerConfig(const std::string& json, std::vector<ConsumerConfig>& consumers);
    static void parseLayerConfig(const std::string& json, LayerConfig& config);
    static void parsePathsConfig(const std::string& json, PathsConfig& config);
};

} // namespace html5player

#endif // CONFIG_PARSER_HPP
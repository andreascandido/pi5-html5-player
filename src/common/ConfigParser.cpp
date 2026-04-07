#include "ConfigParser.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>

// Simple JSON parser (without external dependency)
// In production, you'd use nlohmann/json or similar

namespace html5player {

namespace json {
    // Simple JSON value representation
    struct Value;
    using Object = std::map<std::string, Value>;
    using Array = std::vector<Value>;
    
    struct Value {
        enum class Type { NULL_, BOOL, NUMBER, STRING, ARRAY, OBJECT } type;
        
        bool boolVal = false;
        double numberVal = 0;
        std::string stringVal;
        Array arrayVal;
        Object objectVal;
        
        Value() : type(Type::NULL_) {}
        
        static Value null() { return Value(); }
        static Value Bool(bool v) { Value v_; v_.type = Type::BOOL; v_.boolVal = v; return v_; }
        static Value Number(double v) { Value v_; v_.type = Type::NUMBER; v_.numberVal = v; return v_; }
        static Value String(const std::string& v) { Value v_; v_.type = Type::STRING; v_.stringVal = v; return v_; }
        static Value Array(Array v) { Value v_; v_.type = Type::ARRAY; v_.arrayVal = std::move(v); return v_; }
        static Value Object(Object v) { Value v_; v_.type = Type::OBJECT; v_.objectVal = std::move(v); return v_; }
        
        bool isObject() const { return type == Type::OBJECT; }
        bool isArray() const { return type == Type::ARRAY; }
        bool isString() const { return type == Type::STRING; }
        bool isNumber() const { return type == Type::NUMBER; }
        bool isBool() const { return type == Type::BOOL; }
        
        Object& getObject() { return objectVal; }
        Array& getArray() { return arrayVal; }
        std::string& getString() { return stringVal; }
        double& getNumber() { return numberVal; }
        bool& getBool() { return boolVal; }
        
        const Object& getObject() const { return objectVal; }
        const Array& getArray() const { return arrayVal; }
        const std::string& getString() const { return stringVal; }
        double getNumber() const { return numberVal; }
        bool getBool() const { return boolVal; }
    };
    
    // Simple JSON parser
    class Parser {
    public:
        static Value parse(const std::string& json) {
            Parser p(json);
            return p.parseValue();
        }
        
    private:
        std::string json_;
        size_t pos_ = 0;
        
        Parser(const std::string& json) : json_(json) {}
        
        void skipWhitespace() {
            while (pos_ < json_.size() && std::isspace(json_[pos_])) pos_++;
        }
        
        Value parseValue() {
            skipWhitespace();
            if (pos_ >= json_.size()) return Value::null();
            
            char c = json_[pos_];
            if (c == '{') return parseObject();
            if (c == '[') return parseArray();
            if (c == '"') return Value::String(parseString());
            if (c == 't' || c == 'f') return parseBool();
            if (c == 'n') return parseNull();
            if (c == '-' || std::isdigit(c)) return Value::Number(parseNumber());
            
            return Value::null();
        }
        
        Value parseObject() {
            pos_++; // skip {
            Object obj;
            skipWhitespace();
            
            if (pos_ < json_.size() && json_[pos_] == '}') {
                pos_++;
                return Value::Object(obj);
            }
            
            while (pos_ < json_.size()) {
                skipWhitespace();
                std::string key = parseString();
                skipWhitespace();
                if (pos_ < json_.size() && json_[pos_] == ':') pos_++;
                Value val = parseValue();
                obj[key] = val;
                
                skipWhitespace();
                if (pos_ < json_.size() && json_[pos_] == '}') {
                    pos_++;
                    break;
                }
                if (pos_ < json_.size() && json_[pos_] == ',') pos_++;
            }
            
            return Value::Object(obj);
        }
        
        Value parseArray() {
            pos_++; // skip [
            Array arr;
            skipWhitespace();
            
            if (pos_ < json_.size() && json_[pos_] == ']') {
                pos_++;
                return Value::Array(arr);
            }
            
            while (pos_ < json_.size()) {
                arr.push_back(parseValue());
                skipWhitespace();
                if (pos_ < json_.size() && json_[pos_] == ']') {
                    pos_++;
                    break;
                }
                if (pos_ < json_.size() && json_[pos_] == ',') pos_++;
            }
            
            return Value::Array(arr);
        }
        
        std::string parseString() {
            pos_++; // skip "
            std::string str;
            while (pos_ < json_.size() && json_[pos_] != '"') {
                if (json_[pos_] == '\\' && pos_ + 1 < json_.size()) {
                    pos_++;
                    switch (json_[pos_]) {
                        case 'n': str += '\n'; break;
                        case 't': str += '\t'; break;
                        case 'r': str += '\r'; break;
                        case '\\': str += '\\'; break;
                        case '"': str += '"'; break;
                        default: str += json_[pos_]; break;
                    }
                } else {
                    str += json_[pos_];
                }
                pos_++;
            }
            if (pos_ < json_.size()) pos_++; // skip closing "
            return str;
        }
        
        double parseNumber() {
            size_t start = pos_;
            if (json_[pos_] == '-') pos_++;
            while (pos_ < json_.size() && (std::isdigit(json_[pos_]) || json_[pos_] == '.')) pos_++;
            return std::stod(json_.substr(start, pos_ - start));
        }
        
        Value parseBool() {
            if (json_.substr(pos_, 4) == "true") {
                pos_ += 4;
                return Value::Bool(true);
            }
            if (json_.substr(pos_, 5) == "false") {
                pos_ += 5;
                return Value::Bool(false);
            }
            return Value::Bool(false);
        }
        
        Value parseNull() {
            if (json_.substr(pos_, 4) == "null") {
                pos_ += 4;
            }
            return Value::null();
        }
    };
}

// Helper to get value from JSON object
static json::Value getJsonValue(const json::Object& obj, const std::string& key, const json::Value& defaultVal = json::Value::null()) {
    auto it = obj.find(key);
    if (it != obj.end()) return it->second;
    return defaultVal;
}

static std::string getString(const json::Object& obj, const std::string& key, const std::string& defaultVal = "") {
    auto v = getJsonValue(obj, key);
    if (v.isString()) return v.getString();
    return defaultVal;
}

static int getInt(const json::Object& obj, const std::string& key, int defaultVal = 0) {
    auto v = getJsonValue(obj, key);
    if (v.isNumber()) return static_cast<int>(v.getNumber());
    return defaultVal;
}

static double getDouble(const json::Object& obj, const std::string& key, double defaultVal = 0.0) {
    auto v = getJsonValue(obj, key);
    if (v.isNumber()) return v.getNumber();
    return defaultVal;
}

static bool getBool(const json::Object& obj, const std::string& key, bool defaultVal = false) {
    auto v = getJsonValue(obj, key);
    if (v.isBool()) return v.getBool();
    return defaultVal;
}

std::unique_ptr<ConfigParser::Config> ConfigParser::loadFromFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Failed to open config file: " << path << std::endl;
        return nullptr;
    }
    
    std::stringstream ss;
    ss << file.rdbuf();
    return loadFromString(ss.str());
}

std::unique_ptr<ConfigParser::Config> ConfigParser::loadFromString(const std::string& json) {
    auto config = std::make_unique<Config>();
    
    try {
        auto root = json::Parser::parse(json);
        if (!root.isObject()) {
            std::cerr << "Invalid JSON config: root must be object" << std::endl;
            return nullptr;
        }
        
        // Parse server
        auto serverObj = getJsonValue(root.getObject(), "server");
        if (serverObj.isObject()) {
            config->server.port = getInt(serverObj.getObject(), "port", 5250);
            config->server.maxConnections = getInt(serverObj.getObject(), "maxConnections", 10);
            config->server.logLevel = getString(serverObj.getObject(), "logLevel", "info");
        }
        
        // Parse channels
        auto channelsObj = getJsonValue(root.getObject(), "channels");
        if (channelsObj.isObject()) {
            for (auto& [key, val] : channelsObj.getObject()) {
                int channelId = std::stoi(key);
                ChannelConfig ch;
                ch.id = channelId;
                
                if (val.isObject()) {
                    auto& obj = val.getObject();
                    
                    // Resolution
                    auto resObj = getJsonValue(obj, "resolution");
                    if (resObj.isObject()) {
                        ch.width = getInt(resObj.getObject(), "width", 1920);
                        ch.height = getInt(resObj.getObject(), "height", 1080);
                    }
                    
                    ch.maxLayers = getInt(obj, "maxLayers", 100);
                    
                    // Consumers
                    auto consumersArr = getJsonValue(obj, "consumers");
                    if (consumersArr.isArray()) {
                        for (auto& c : consumersArr.getArray()) {
                            if (c.isObject()) {
                                ConsumerConfig cc;
                                cc.type = getString(c.getObject(), "type", "WINDOW");
                                cc.width = getInt(c.getObject(), "width", 1920);
                                cc.height = getInt(c.getObject(), "height", 1080);
                                cc.framerate = getInt(c.getObject(), "framerate", 60);
                                cc.displayId = getInt(c.getObject(), "displayId", 0);
                                cc.devicePath = getString(c.getObject(), "devicePath", "");
                                cc.streamUrl = getString(c.getObject(), "streamUrl", "");
                                cc.filename = getString(c.getObject(), "filename", "");
                                cc.title = getString(c.getObject(), "title", "");
                                cc.fullscreen = getBool(c.getObject(), "fullscreen", false);
                                cc.bitrate = getInt(c.getObject(), "bitrate", 4000);
                                cc.profile = getString(c.getObject(), "profile", "high");
                                cc.preset = getString(c.getObject(), "preset", "ultrafast");
                                cc.ttl = getInt(c.getObject(), "ttl", 5);
                                cc.ndiGroup = getString(c.getObject(), "ndiGroup", "public");
                                cc.clockSync = getBool(c.getObject(), "clockSync", true);
                                ch.consumers.push_back(cc);
                            }
                        }
                    }
                }
                
                config->channels[channelId] = ch;
            }
        }
        
        // Parse layers
        auto layersObj = getJsonValue(root.getObject(), "layers");
        if (layersObj.isObject()) {
            config->layers.maxPerChannel = getInt(layersObj.getObject(), "maxPerChannel", 100);
            config->layers.defaultWidth = getInt(layersObj.getObject(), "defaultWidth", 1920);
            config->layers.defaultHeight = getInt(layersObj.getObject(), "defaultHeight", 1080);
        }
        
        // Parse paths
        auto pathsObj = getJsonValue(root.getObject(), "paths");
        if (pathsObj.isObject()) {
            config->paths.htmlRoot = getString(pathsObj.getObject(), "htmlRoot", "./www");
            config->paths.templates = getString(pathsObj.getObject(), "templates", "./templates");
            config->paths.logs = getString(pathsObj.getObject(), "logs", "./logs");
            config->paths.cache = getString(pathsObj.getObject(), "cache", "./cache");
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Config parse error: " << e.what() << std::endl;
        return nullptr;
    }
    
    return config;
}

bool ConfigParser::validate(const Config& config, std::string& error) {
    if (config.server.port < 1024 || config.server.port > 65535) {
        error = "Invalid port: " + std::to_string(config.server.port);
        return false;
    }
    
    for (auto& [id, ch] : config.channels) {
        if (ch.width <= 0 || ch.height <= 0) {
            error = "Invalid resolution for channel " + std::to_string(id);
            return false;
        }
    }
    
    return true;
}

ConfigParser::Config ConfigParser::defaultConfig() {
    Config config;
    config.server.port = 5250;
    config.server.maxConnections = 10;
    config.server.logLevel = "info";
    config.layers.maxPerChannel = 100;
    config.layers.defaultWidth = 1920;
    config.layers.defaultHeight = 1080;
    config.paths.htmlRoot = "./www";
    config.paths.templates = "./templates";
    config.paths.logs = "./logs";
    config.paths.cache = "./cache";
    return config;
}

} // namespace html5player
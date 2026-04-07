#ifndef CONFIG_VALIDATOR_HPP
#define CONFIG_VALIDATOR_HPP

#include "ConfigParser.hpp"
#include <vector>
#include <string>

namespace html5player {

/**
 * ConfigValidator - Validiert die JSON-Konfiguration
 * 
 * Prüft:
 * - Pfade existieren
 * - Ports gültig sind
 * - Consumer-Typen unterstützt werden
 * - Auflösung gültig ist
 * - Abhängigkeiten verfügbar sind
 */
class ConfigValidator {
public:
    struct ValidationError {
        std::string field;
        std::string message;
        int code;
    };
    
    struct ValidationResult {
        bool valid = true;
        std::vector<ValidationError> errors;
        std::vector<std::string> warnings;
        
        bool hasErrors() const { return !errors.empty(); }
        bool hasWarnings() const { return !warnings.empty(); }
        
        std::string toString() const {
            std::string result;
            if (!errors.empty()) {
                result += "ERRORS:\n";
                for (auto& e : errors) {
                    result += "  [" + std::to_string(e.code) + "] " + e.field + ": " + e.message + "\n";
                }
            }
            if (!warnings.empty()) {
                result += "WARNINGS:\n";
                for (auto& w : warnings) {
                    result += "  - " + w + "\n";
                }
            }
            return result;
        }
    };
    
    // Validate complete config
    static ValidationResult validate(const ConfigParser::Config& config);
    
    // Validate individual sections
    static ValidationResult validateServer(const ConfigParser::ServerConfig& server);
    static ValidationResult validateChannel(int id, const ConfigParser::ChannelConfig& channel);
    static ValidationResult validateConsumer(int channelId, const ConfigParser::ConsumerConfig& consumer);
    static ValidationResult validatePaths(const ConfigParser::PathsConfig& paths);
    
private:
    // Helper checks
    static bool pathExists(const std::string& path);
    static bool isValidResolution(int width, int height);
    static bool isValidPort(uint16_t port);
    static bool consumerTypeSupported(const std::string& type);
    static std::string findMissingDependency(const ConfigParser::ConsumerConfig& consumer);
};

} // namespace html5player

#endif // CONFIG_VALIDATOR_HPP
#ifndef AMCP_PARSER_HPP
#define AMCP_PARSER_HPP

#include <string>
#include <vector>
#include <optional>
#include <map>

namespace amcp {

// AMCP Command Struktur
struct AmcpCommand {
    std::string command;
    std::vector<std::string> params;
    std::optional<int> channel;
    std::optional<int> layer;
    
    // Extrahiert channel-layer aus erstem Parameter (z.B. "1-10")
    void parseChannelLayer() {
        if (params.empty()) return;
        
        const auto& first = params[0];
        auto pos = first.find('-');
        
        if (pos != std::string::npos) {
            try {
                channel = std::stoi(first.substr(0, pos));
                layer = std::stoi(first.substr(pos + 1));
                // Entferne channel-layer von params für weitere Verarbeitung
                params.erase(params.begin());
            } catch (...) {
                // Fallback: nur channel
                try {
                    channel = std::stoi(first);
                } catch (...) {}
            }
        } else {
            try {
                channel = std::stoi(first);
            } catch (...) {}
        }
    }
};

// AMCP Response Codes
enum class ResponseCode {
    OK_200 = 200,           // Command executed, data returned
    OK_201 = 201,           // Command executed, single line data
    OK_202 = 202,           // Command executed, no data
    
    CLIENT_ERROR_400 = 400, // Command not understood
    CLIENT_ERROR_401 = 401, // Illegal video channel
    CLIENT_ERROR_402 = 402, // Parameter missing
    CLIENT_ERROR_403 = 403, // Illegal parameter
    CLIENT_ERROR_404 = 404, // Media file not found
    
    SERVER_ERROR_500 = 500, // Internal server error
    SERVER_ERROR_501 = 501, // Internal server error (command specific)
    SERVER_ERROR_502 = 502, // Media file unreadable
    SERVER_ERROR_503 = 503  // Access error
};

class AmcpParser {
public:
    // Parst einen AMCP-String in ein Command-Objekt
    static std::optional<AmcpCommand> parse(const std::string& input);
    
    // Erstellt eine AMCP-Response
    static std::string buildResponse(ResponseCode code, const std::string& command, const std::string& data = "");
    
    // Hilfreiche Response-Builder
    static std::string ok(const std::string& command, const std::string& data = "");
    static std::string error(int code, const std::string& command, const std::string& msg = "");
    
private:
    // Entfernt \r von String
    static std::string stripCR(const std::string& s);
    
    // Tokenisiert einen String (split by space, respects quotes)
    static std::vector<std::string> tokenize(const std::string& s);
};

} // namespace amcp

#endif // AMCP_PARSER_HPP
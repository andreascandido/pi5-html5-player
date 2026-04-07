#include "AmcpParser.hpp"
#include <sstream>
#include <algorithm>
#include <cctype>

namespace amcp {

std::string AmcpParser::stripCR(const std::string& s) {
    std::string result = s;
    result.erase(std::remove(result.begin(), result.end(), '\r'), result.end());
    return result;
}

std::vector<std::string> AmcpParser::tokenize(const std::string& s) {
    std::vector<std::string> tokens;
    std::string current;
    bool inQuotes = false;
    
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        
        if (c == '"') {
            inQuotes = !inQuotes;
        } else if (c == '\\' && i + 1 < s.size()) {
            // Escape sequence
            char next = s[i + 1];
            if (next == 'n') {
                current += '\n';
            } else if (next == '"') {
                current += '"';
            } else if (next == '\\') {
                current += '\\';
            }
            ++i;
        } else if (c == ' ' && !inQuotes) {
            if (!current.empty()) {
                tokens.push_back(current);
                current.clear();
            }
        } else {
            current += c;
        }
    }
    
    if (!current.empty()) {
        tokens.push_back(current);
    }
    
    return tokens;
}

std::optional<AmcpCommand> AmcpParser::parse(const std::string& input) {
    std::string cleaned = stripCR(input);
    
    // Trim whitespace
    cleaned.erase(cleaned.begin(), std::find_if(cleaned.begin(), cleaned.end(), [](int ch) {
        return !std::isspace(ch);
    }));
    cleaned.erase(std::find_if(cleaned.rbegin(), cleaned.rend(), [](int ch) {
        return !std::isspace(ch);
    }).base(), cleaned.end());
    
    if (cleaned.empty()) {
        return std::nullopt;
    }
    
    std::vector<std::string> tokens = tokenize(cleaned);
    
    if (tokens.empty()) {
        return std::nullopt;
    }
    
    AmcpCommand cmd;
    cmd.command = tokens[0];
    
    // Transform to uppercase for case-insensitive comparison
    std::transform(cmd.command.begin(), cmd.command.end(), cmd.command.begin(),
                   [](unsigned char c) { return std::toupper(c); });
    
    if (tokens.size() > 1) {
        cmd.params = std::vector<std::string>(tokens.begin() + 1, tokens.end());
    }
    
    // Parse channel-layer from first param
    cmd.parseChannelLayer();
    
    return cmd;
}

std::string AmcpParser::buildResponse(ResponseCode code, const std::string& command, const std::string& data) {
    std::ostringstream oss;
    oss << static_cast<int>(code) << " " << command << " OK";
    
    if (!data.empty()) {
        oss << "\r\n" << data;
    }
    
    oss << "\r\n";
    return oss.str();
}

std::string AmcpParser::ok(const std::string& command, const std::string& data) {
    if (data.empty()) {
        return "202 " + command + " OK\r\n";
    }
    return "201 " + command + " OK\r\n" + data + "\r\n";
}

std::string AmcpParser::error(int code, const std::string& command, const std::string& msg) {
    if (msg.empty()) {
        return std::to_string(code) + " ERROR\r\n";
    }
    return std::to_string(code) + " " + command + " ERROR\r\n" + msg + "\r\n";
}

} // namespace amcp
/**
 * HTML5 Multilayer Player für Raspberry Pi 5
 * 
 * AMCP-Protokoll Server mit CEF (Chromium Embedded Framework)
 * zur Steuerung von mehreren HTML5-Layern.
 * 
 * Build:
 *   mkdir build && cd build
 *   cmake ..
 *   make -j$(nproc)
 * 
 * Usage:
 *   ./html5-player --port 5250 --channels 1
 * 
 * AMCP Commands (wie CasparCG):
 *   LOADBG 1-1 http://example.com/index.html
 *   PLAY 1-1
 *   MIXER OPACITY 1-1 0.5
 *   CLEAR 1-1
 */

#include "amcp/AmcpServer.hpp"
#include "layer/LayerManager.hpp"
#include "browser/BrowserManager.hpp"
#include "consumer/Consumer.hpp"
#include "common/ConfigParser.hpp"
#include "common/ConfigValidator.hpp"
#include <iostream>
#include <memory>
#include <csignal>
#include <thread>
#include <boost/asio.hpp>

// Signal Handler für sauberes Shutdown
static std::atomic<bool> g_running{true};

void signalHandler(int /*signum*/) {
    g_running = false;
}

// CLI Optionen
struct Options {
    uint16_t port = 5250;
    int channels = 1;
    int width = 1920;
    int height = 1080;
    std::string htmlRoot = "./www";
    std::string logLevel = "info";
    std::string configFile = "";  // JSON config file
};

void printUsage(const char* programName) {
    std::cout << "Usage: " << programName << " [options]\n"
              << "\nOptions:\n"
              << "  -c, --config <file>    JSON configuration file\n"
              << "  -p, --port <port>      AMCP port (default: 5250)\n"
              << "  -C, --channels <n>    Number of channels (default: 1)\n"
              << "  -w, --width <px>       Layer width (default: 1920)\n"
              << "  -h, --height <px>      Layer height (default: 1080)\n"
              << "  -r, --root <path>      HTML root directory (default: ./www)\n"
              << "  -l, --loglevel <level> Log level (debug/info/warning/error)\n"
              << "  --help                 Show this help\n"
              << "\nExample:\n"
              << "  " << programName << " --config config.json\n"
              << "  " << programName << " --port 5250 --channels 2\n";
}

bool parseArgs(int argc, char* argv[], Options& opts) {
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "--help" || arg == "-?") {
            printUsage(argv[0]);
            return false;
        }
        else if (arg == "-c" || arg == "--config") {
            if (i + 1 < argc) {
                opts.configFile = argv[++i];
            }
        }
        else if (arg == "-p" || arg == "--port") {
            if (i + 1 < argc) {
                opts.port = static_cast<uint16_t>(std::stoi(argv[++i]));
            }
        }
        else if (arg == "-c" || arg == "--channels") {
            if (i + 1 < argc) {
                opts.channels = std::stoi(argv[++i]);
            }
        }
        else if (arg == "-w" || arg == "--width") {
            if (i + 1 < argc) {
                opts.width = std::stoi(argv[++i]);
            }
        }
        else if (arg == "-h" || arg == "--height") {
            if (i + 1 < argc) {
                opts.height = std::stoi(argv[++i]);
            }
        }
        else if (arg == "-r" || arg == "--root") {
            if (i + 1 < argc) {
                opts.htmlRoot = argv[++i];
            }
        }
        else if (arg == "-l" || arg == "--loglevel") {
            if (i + 1 < argc) {
                opts.logLevel = argv[++i];
            }
        }
    }
    return true;
}

int main(int argc, char* argv[]) {
    Options opts;
    
    if (!parseArgs(argc, argv, opts)) {
        return 0; // Help printed
    }
    
    // Signal Handler registrieren
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);
    
    std::cout << "=== HTML5 Multilayer Player ===" << std::endl;
    
    std::unique_ptr<ConfigParser::Config> config;
    
    // Load JSON config file if provided
    if (!opts.configFile.empty()) {
        std::cout << "Loading config: " << opts.configFile << std::endl;
        config = ConfigParser::ConfigParser::loadFromFile(opts.configFile);
        if (!config) {
            std::cerr << "Failed to load config file, using defaults" << std::endl;
        } else {
            // Validate config
            std::cout << "Validating config..." << std::endl;
            auto validation = ConfigValidator::ConfigValidator::validate(*config);
            
            if (validation.hasErrors()) {
                std::cerr << "\n=== CONFIGURATION ERRORS ===" << std::endl;
                std::cerr << validation.toString() << std::endl;
                std::cerr << "Cannot start with errors. Fix config and retry." << std::endl;
                return 1;
            }
            
            if (validation.hasWarnings()) {
                std::cout << "\n=== CONFIGURATION WARNINGS ===" << std::endl;
                std::cout << validation.toString() << std::endl;
            }
            
            opts.port = config->server.port;
            opts.htmlRoot = config->paths.htmlRoot;
            std::cout << "Config validated successfully: port=" << opts.port << std::endl;
        }
    }
    
    std::cout << "Port: " << opts.port << std::endl;
    std::cout << "Channels: " << opts.channels << std::endl;
    std::cout << "Resolution: " << opts.width << "x" << opts.height << std::endl;
    std::cout << "HTML Root: " << opts.htmlRoot << std::endl;
    std::cout << "================================" << std::endl;
    
    // ASIO IO Context
    boost::asio::io_context ioContext;
    
    // CEF/Browser Manager initialisieren
    // BrowserManager::instance().initialize("/tmp/cef-cache", "/tmp/cef.log");
    
    // AMCP Server erstellen und starten
    auto amcpServer = createAmcpServer(ioContext, opts.port);
    
    // Create channels from config or defaults
    if (config && !config->channels.empty()) {
        for (auto& [id, ch] : config->channels) {
            amcpServer->createChannel(id, ch.width, ch.height);
            
            // Add consumers from config
            for (auto& cons : ch.consumers) {
                // Convert config to params
                std::vector<std::string> params;
                if (cons.type == "WINDOW") {
                    params = {std::to_string(cons.width), std::to_string(cons.height), std::to_string(cons.framerate)};
                    if (cons.fullscreen) params.push_back("FULLSCREEN");
                } else if (cons.type == "HDMI") {
                    params = {std::to_string(cons.displayId)};
                } else if (!cons.streamUrl.empty()) {
                    params = {cons.streamUrl};
                } else if (!cons.devicePath.empty()) {
                    params = {cons.devicePath};
                } else if (!cons.filename.empty()) {
                    params = {cons.filename};
                }
                
                // Determine type enum
                Consumer::Type ctype = Consumer::Type::WINDOW;
                if (cons.type == "HDMI") ctype = Consumer::Type::HDMI;
                else if (cons.type == "USB") ctype = Consumer::Type::USB;
                else if (cons.type == "SDI") ctype = Consumer::Type::SDI;
                else if (cons.type == "RTSP") ctype = Consumer::Type::RTSP;
                else if (cons.type == "SRT") ctype = Consumer::Type::SRT;
                else if (cons.type == "NDI") ctype = Consumer::Type::NDI;
                else if (cons.type == "STREAM") ctype = Consumer::Type::STREAM;
                else if (cons.type == "FILE") ctype = Consumer::Type::FILE;
                
                amcpServer->addConsumer(id, ctype, params);
            }
        }
    } else {
        // Default: create channels
        for (int i = 1; i <= opts.channels; ++i) {
            amcpServer->createChannel(i, opts.width, opts.height);
        }
    }
    
    // Server starten
    if (!amcpServer->start()) {
        std::cerr << "Failed to start AMCP server on port " << opts.port << std::endl;
        return 1;
    }
    
    std::cout << "\nServer running. Press Ctrl+C to stop.\n" << std::endl;
    std::cout << "AMCP Commands:\n"
              << "  LOADBG <channel>-<layer> <url>  - Load HTML5 in background\n"
              << "  PLAY <channel>-<layer>          - Show layer\n"
              << "  STOP <channel>-<layer>          - Hide layer\n"
              << "  CLEAR <channel>-<layer>        - Remove layer\n"
              << "  MIXER OPACITY <ch>-<layer> <0-1> - Set opacity\n"
              << "  MIXER BLEND <ch>-<layer> <mode> - Set blend mode\n"
              << "  PING                            - Check connection\n"
              << "  VERSION                         - Server version\n"
              << "  INFO                            - Server info\n"
              << "  BYE                             - Close connection\n"
              << std::endl;
    
    // Main Loop - Arbeitet Events ab
    while (g_running) {
        try {
            // Run IO context mit kurzem Timeout für regelmäßige Checks
            boost::asio::steady_timer timer(ioContext);
            timer.expires_after(std::chrono::milliseconds(100));
            timer.wait();
            
            // CEF Messages verarbeiten
            // BrowserManager::instance().processMessages();
            
        } catch (const std::exception& e) {
            std::cerr << "Exception in main loop: " << e.what() << std::endl;
        }
    }
    
    std::cout << "\nShutting down..." << std::endl;
    
    // Cleanup
    amcpServer->stop();
    // BrowserManager::instance().shutdown();
    
    std::cout << "Server stopped." << std::endl;
    
    return 0;
}
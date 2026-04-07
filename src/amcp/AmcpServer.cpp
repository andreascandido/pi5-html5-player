#include "AmcpServer.hpp"
#include "../layer/LayerManager.hpp"
#include "../consumer/ConsumerFactory.hpp"
#include "AmcpParser.hpp"
#include <iostream>
#include <thread>

using namespace html5player;

// ============================================================================
// Session Implementation
// ============================================================================

AmcpServer::Session::Session(boost::asio::io_context& io, std::weak_ptr<AmcpServer> server)
    : socket_(io)
    , server_(server)
{
}

AmcpServer::Session::~Session() {
    if (socket_.is_open()) {
        boost::system::error_code ec;
        socket_.close(ec);
    }
}

void AmcpServer::Session::start() {
    doRead();
}

void AmcpServer::Session::doRead() {
    auto self = shared_from_this();
    
    boost::asio::async_read_until(socket_, readBuffer_, "\r\n",
        [this, self](boost::system::error_code ec, std::size_t length) {
            if (!ec) {
                // Extract line from buffer
                std::istream is(&readBuffer_);
                std::string line;
                std::getline(is, line);
                
                // Process command (strips CR)
                if (!line.empty()) {
                    processCommand(line);
                }
                
                // Continue reading
                doRead();
            } else {
                // Connection closed or error
                if (ec == boost::asio::error::eof) {
                    // Client disconnected normally
                } else {
                    std::cerr << "Read error: " << ec.message() << std::endl;
                }
            }
        });
}

void AmcpServer::Session::doWrite(const std::string& response) {
    auto self = shared_from_this();
    
    boost::asio::async_write(socket_, boost::asio::buffer(response),
        [this, self](boost::system::error_code ec, std::size_t /*length*/) {
            if (ec) {
                std::cerr << "Write error: " << ec.message() << std::endl;
            }
        });
}

void AmcpServer::Session::processCommand(const std::string& cmd) {
    auto server = server_.lock();
    if (!server) return;
    
    // Parse AMCP command
    auto parsed = amcp::AmcpParser::parse(cmd);
    if (!parsed) {
        doWrite(amcp::AmcpParser::error(400, "UNKNOWN", "Command not understood"));
        return;
    }
    
    // Route to handler if registered
    {
        std::lock_guard<std::mutex> lock(server->handlerMutex_);
        if (server->commandHandler_) {
            std::string response = server->commandHandler_(*parsed);
            doWrite(response);
            return;
        }
    }
    
    // Default handling - process via LayerManager
    int channel = parsed->channel.value_or(1);
    int layer = parsed->layer.value_or(0);
    
    auto channelMgr = server->getChannel(channel);
    if (!channelMgr) {
        // Auto-create channel
        server->createChannel(channel);
        channelMgr = server->getChannel(channel);
    }
    
    std::string response;
    
    // Route command to appropriate handler
    const auto& command = parsed->command;
    
    if (command == "LOADBG") {
        if (parsed->params.size() >= 1) {
            response = channelMgr->loadLayer(layer, parsed->params[0]);
        } else {
            response = amcp::AmcpParser::error(402, "LOADBG", "Parameter missing");
        }
    }
    else if (command == "LOAD") {
        if (parsed->params.size() >= 1) {
            response = channelMgr->loadLayer(layer, parsed->params[0]);
            // LOAD plays immediately after loading
            if (response.find("OK") != std::string::npos) {
                response = channelMgr->playLayer(layer);
            }
        } else {
            response = amcp::AmcpParser::error(402, "LOAD", "Parameter missing");
        }
    }
    else if (command == "PLAY") {
        response = channelMgr->playLayer(layer);
    }
    else if (command == "PAUSE") {
        response = channelMgr->pauseLayer(layer);
    }
    else if (command == "STOP") {
        response = channelMgr->stopLayer(layer);
    }
    else if (command == "CLEAR") {
        if (layer >= 0) {
            response = channelMgr->clearLayer(layer);
        } else {
            response = channelMgr->clearAll();
        }
    }
    else if (command == "MIXER") {
        // Handle MIXER sub-commands
        if (parsed->params.size() >= 2) {
            const auto& mixerCmd = parsed->params[0];
            if (mixerCmd == "OPACITY" && parsed->params.size() >= 2) {
                double opacity = std::stod(parsed->params[1]);
                response = channelMgr->setOpacity(layer, opacity);
            } else if (mixerCmd == "BLEND" && parsed->params.size() >= 2) {
                response = channelMgr->setBlendMode(layer, parsed->params[1]);
            } else if (mixerCmd == "VOLUME" && parsed->params.size() >= 2) {
                double volume = std::stod(parsed->params[1]);
                response = channelMgr->setVolume(layer, volume);
            } else {
                response = amcp::AmcpParser::error(400, "MIXER", "Unknown mixer command");
            }
        } else {
            response = amcp::AmcpParser::error(402, "MIXER", "Parameter missing");
        }
    }
    else if (command == "PING") {
        response = amcp::AmcpParser::ok("PING");
    }
    else if (command == "VERSION") {
        response = "201 VERSION OK\r\nHTML5-AMCP-Server v1.0.0\r\n";
    }
    else if (command == "INFO") {
        response = "201 INFO OK\r\n" + channelMgr->getChannelInfo() + "\r\n";
    }
    else if (command == "BYE") {
        doWrite("200 BYE OK\r\n");
        boost::system::error_code ec;
        socket_.close(ec);
        return;
    }
    else if (command == "ADD") {
        // ADD <channel> <consumer-type> [params...]
        // Example: ADD 1 HDMI 0  or  ADD 1 WINDOW 1920 1080
        if (parsed->params.size() >= 1) {
            std::string consumerType = parsed->params[0];
            std::vector<std::string> consumerParams(parsed->params.begin() + 1, parsed->params.end());
            
            // Convert string to Consumer::Type
            Consumer::Type type = Consumer::Type::WINDOW;
            if (consumerType == "HDMI" || consumerType == "hdmi") {
                type = Consumer::Type::HDMI;
            } else if (consumerType == "USB" || consumerType == "usb") {
                type = Consumer::Type::USB;
            } else if (consumerType == "WINDOW" || consumerType == "window") {
                type = Consumer::Type::WINDOW;
            } else if (consumerType == "SDI" || consumerType == "sdi") {
                type = Consumer::Type::SDI;
            } else if (consumerType == "RTSP" || consumerType == "rtsp") {
                type = Consumer::Type::RTSP;
            } else if (consumerType == "SRT" || consumerType == "srt") {
                type = Consumer::Type::SRT;
            } else if (consumerType == "NDI" || consumerType == "ndi") {
                type = Consumer::Type::NDI;
            } else if (consumerType == "STREAM" || consumerType == "stream") {
                type = Consumer::Type::STREAM;
            } else if (consumerType == "FILE" || consumerType == "file") {
                type = Consumer::Type::FILE;
            }
            
            response = server->addConsumer(channel, type, consumerParams);
        } else {
            response = amcp::AmcpParser::error(402, "ADD", "Parameter missing");
        }
    }
    else if (command == "REMOVE") {
        // REMOVE <channel> <consumer-id>
        if (parsed->params.size() >= 1) {
            int consumerId = std::stoi(parsed->params[0]);
            response = server->removeConsumer(channel, consumerId);
        } else {
            response = amcp::AmcpParser::error(402, "REMOVE", "Parameter missing");
        }
    }
    else {
        response = amcp::AmcpParser::error(400, command, "Command not understood");
    }
    
    doWrite(response);
}

// ============================================================================
// AmcpServer Implementation
// ============================================================================

AmcpServer::AmcpServer(boost::asio::io_context& io, uint16_t port)
    : ioContext_(io)
    , acceptor_(io)
    , port_(port)
    , running_(false)
{
}

AmcpServer::~AmcpServer() {
    stop();
}

bool AmcpServer::start() {
    if (running_) return true;
    
    boost::system::error_code ec;
    
    // Open acceptor
    acceptor_.open(boost::asio::ip::tcp::v4(), ec);
    if (ec) {
        std::cerr << "Failed to open acceptor: " << ec.message() << std::endl;
        return false;
    }
    
    // Allow address reuse
    acceptor_.set_option(boost::asio::ip::tcp::acceptor::reuse_address(true), ec);
    
    // Bind to port
    acceptor_.bind(boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), port_), ec);
    if (ec) {
        std::cerr << "Failed to bind to port " << port_ << ": " << ec.message() << std::endl;
        return false;
    }
    
    // Listen
    acceptor_.listen(boost::asio::socket_base::max_listen_connections, ec);
    if (ec) {
        std::cerr << "Failed to listen: " << ec.message() << std::endl;
        return false;
    }
    
    running_ = true;
    
    // Start accepting
    doAccept();
    
    std::cout << "AMCP Server listening on port " << port_ << std::endl;
    return true;
}

void AmcpServer::stop() {
    if (!running_) return;
    
    running_ = false;
    
    boost::system::error_code ec;
    acceptor_.close(ec);
    
    // Close all sessions by clearing channels
    std::lock_guard<std::shared_mutex> lock(channelMutex_);
    channels_.clear();
}

void AmcpServer::doAccept() {
    if (!running_) return;
    
    auto session = std::make_shared<Session>(ioContext_, shared_from_this());
    
    acceptor_.async_accept(session->socket(),
        [this, session](boost::system::error_code ec) {
            if (!ec) {
                session->start();
            } else {
                std::cerr << "Accept error: " << ec.message() << std::endl;
            }
            
            // Continue accepting
            doAccept();
        });
}

std::shared_ptr<LayerManager> AmcpServer::getChannel(int channelId) {
    std::shared_lock<std::shared_mutex> lock(channelMutex_);
    auto it = channels_.find(channelId);
    if (it != channels_.end()) {
        return it->second;
    }
    return nullptr;
}

void AmcpServer::createChannel(int channelId, int width, int height) {
    std::lock_guard<std::shared_mutex> lock(channelMutex_);
    if (channels_.find(channelId) == channels_.end()) {
        channels_[channelId] = std::make_shared<LayerManager>(channelId);
        std::cout << "Created channel " << channelId << " (" << width << "x" << height << ")" << std::endl;
    }
}

std::string AmcpServer::addConsumer(int channel, Consumer::Type type, const std::vector<std::string>& params) {
    // Parse params based on type
    Consumer::Config config;
    config.type = type;
    
    switch (type) {
        case Consumer::Type::WINDOW:
            if (params.size() >= 1) config.width = std::stoi(params[0]);
            if (params.size() >= 2) config.height = std::stoi(params[1]);
            if (params.size() >= 3) config.framerate = std::stoi(params[2]);
            if (params.size() >= 4 && params[3] == "FULLSCREEN") config.fullscreen = true;
            break;
        case Consumer::Type::HDMI:
            if (!params.empty()) config.displayId = std::stoi(params[0]);
            break;
        case Consumer::Type::USB:
            if (!params.empty()) config.devicePath = params[0];
            break;
        case Consumer::Type::SDI:
            if (!params.empty()) config.devicePath = params[0];
            break;
        case Consumer::Type::RTSP:
            if (!params.empty()) config.streamUrl = params[0];
            break;
        case Consumer::Type::NDI:
            // NDI source name as first param
            if (!params.empty()) config.windowTitle = params[0];
            break;
        case Consumer::Type::SRT:
            if (!params.empty()) config.streamUrl = params[0];
            break;
        case Consumer::Type::STREAM:
            if (!params.empty()) config.streamUrl = params[0];
            break;
        case Consumer::Type::FILE:
            if (!params.empty()) config.filename = params[0];
            break;
    }
    
    // Use ConsumerFactory to create
    return ConsumerFactory::instance().addConsumer(channel, type, "");
}

std::string AmcpServer::removeConsumer(int channel, int consumerId) {
    return ConsumerFactory::instance().removeConsumer(channel, consumerId);
}

void AmcpServer::registerCommandHandler(CommandHandler handler) {
    std::lock_guard<std::mutex> lock(handlerMutex_);
    commandHandler_ = std::move(handler);
}

std::string AmcpServer::getServerInfo() const {
    std::ostringstream oss;
    oss << "AMCP Server v1.0.0\r\n";
    oss << "Port: " << port_ << "\r\n";
    oss << "Channels: " << channels_.size() << "\r\n";
    
    std::shared_lock<std::shared_mutex> lock(channelMutex_);
    for (const auto& [id, channel] : channels_) {
        oss << "  Channel " << id << ": " << channel->getChannelInfo() << "\r\n";
    }
    
    return oss.str();
}

// Factory
std::shared_ptr<AmcpServer> html5player::createAmcpServer(boost::asio::io_context& io, uint16_t port) {
    return std::make_shared<AmcpServer>(io, port);
}
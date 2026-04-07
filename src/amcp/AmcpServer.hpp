#ifndef AMCP_SERVER_HPP
#define AMCP_SERVER_HPP

#include "../layer/LayerManager.hpp"
#include "../consumer/Consumer.hpp"
#include <boost/asio.hpp>
#include <memory>
#include <map>
#include <vector>
#include <functional>
#include <thread>

namespace html5player {

/**
 * AmcpServer - TCP Server für AMCP Protocol
 * 
 * Lauscht auf einem TCP-Port (standard 5250) und verarbeitet
 * AMCP Commands zur Layer-Steuerung.
 * 
 * AMCP ist das gleiche Protocol wie CasparCG verwendet:
 * - ASCII basiert
 * - CR+LF terminiert
 * - Case insensitive
 */
class AmcpServer : public std::enable_shared_from_this<AmcpServer> {
public:
    using CommandHandler = std::function<std::string(const amcp::AmcpCommand&)>;
    
    explicit AmcpServer(boost::asio::io_context& ioContext, uint16_t port = 5250);
    ~AmcpServer();
    
    // Server Lifecycle
    bool start();
    void stop();
    bool isRunning() const { return running_; }
    
    // Channel Management
    std::shared_ptr<LayerManager> getChannel(int channelId);
    void createChannel(int channelId, int width = 1920, int height = 1080);
    
    // Consumer Management
    std::string addConsumer(int channel, Consumer::Type type, const std::vector<std::string>& params);
    std::string removeConsumer(int channel, int consumerId);
    
    // Command Handler (wird von AmcpCommandHandler registriert)
    void registerCommandHandler(CommandHandler handler);
    
    // Info
    uint16_t getPort() const { return port_; }
    std::string getServerInfo() const;
    
private:
    // TCP Connection Session
    class Session : public std::enable_shared_from_this<Session> {
    public:
        Session(boost::asio::io_context& io, std::weak_ptr<AmcpServer> server);
        ~Session();
        
        boost::asio::ip::tcp::socket& socket() { return socket_; }
        void start();
        
    private:
        void doRead();
        void doWrite(const std::string& response);
        void processCommand(const std::string& cmd);
        
        boost::asio::ip::tcp::socket socket_;
        std::weak_ptr<AmcpServer> server_;
        
        boost::asio::streambuf readBuffer_;
        static constexpr size_t maxBufferSize = 8192;
    };
    
    // Accept new connections
    void doAccept();
    
    // Channel Management
    std::map<int, std::shared_ptr<LayerManager>> channels_;
    mutable std::shared_mutex channelMutex_;
    
    // Server State
    boost::asio::io_context& ioContext_;
    boost::asio::ip::tcp::acceptor acceptor_;
    uint16_t port_;
    bool running_ = false;
    
    // Command Handler
    CommandHandler commandHandler_;
    std::mutex handlerMutex_;
};

// Factory function
std::shared_ptr<AmcpServer> createAmcpServer(boost::asio::io_context& io, uint16_t port = 5250);

} // namespace html5player

#endif // AMCP_SERVER_HPP
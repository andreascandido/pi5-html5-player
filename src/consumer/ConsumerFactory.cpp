#include "ConsumerFactory.hpp"
#include "WindowConsumer.hpp"
#include "HdmiConsumer.hpp"
#include "UsbConsumer.hpp"
#include "SdiConsumer.hpp"
#include "RtspConsumer.hpp"
#include "SrtConsumer.hpp"
#include "NdiConsumer.hpp"
#include <iostream>

namespace html5player {

ConsumerFactory& ConsumerFactory::instance() {
    static ConsumerFactory inst;
    return inst;
}

std::shared_ptr<Consumer> ConsumerFactory::create(Consumer::Type type, const Consumer::Config& config) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Create consumer based on type
    std::unique_ptr<Consumer> consumer;
    
    switch (type) {
        case Consumer::Type::WINDOW:
            consumer = std::make_unique<WindowConsumer>(config);
            break;
        case Consumer::Type::HDMI:
            consumer = std::make_unique<HdmiConsumer>(config);
            break;
        case Consumer::Type::USB:
            consumer = std::make_unique<UsbConsumer>(config);
            break;
        case Consumer::Type::SDI:
            consumer = std::make_unique<SdiConsumer>(config);
            break;
        case Consumer::Type::RTSP:
            consumer = std::make_unique<RtspConsumer>(config);
            break;
        case Consumer::Type::SRT:
            consumer = std::make_unique<SrtConsumer>(config);
            break;
        case Consumer::Type::NDI:
            consumer = std::make_unique<NdiConsumer>(config);
            break;
        default:
            std::cerr << "Unknown consumer type" << std::endl;
            return nullptr;
    }
    
    // Initialize
    if (!consumer->initialize()) {
        std::cerr << "Failed to initialize consumer" << std::endl;
        return nullptr;
    }
    
    int id = nextConsumerId_++;
    consumer->config_.consumerId = id;
    
    auto shared = std::shared_ptr<Consumer>(consumer.release());
    allConsumers_[id] = shared;
    
    return shared;
}

void ConsumerFactory::remove(int consumerId) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = allConsumers_.find(consumerId);
    if (it != allConsumers_.end()) {
        it->second->shutdown();
        allConsumers_.erase(it);
    }
}

std::shared_ptr<Consumer> ConsumerFactory::get(int consumerId) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = allConsumers_.find(consumerId);
    if (it != allConsumers_.end()) {
        return it->second;
    }
    return nullptr;
}

std::map<int, std::shared_ptr<Consumer>> ConsumerFactory::getAll() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return allConsumers_;
}

std::string ConsumerFactory::addConsumer(int channel, Consumer::Type type, const std::string& params) {
    Config config;
    config.type = type;
    config.consumerId = channel * 100; // Simple ID scheme
    
    // Parse params (space-separated)
    // Example: "WINDOW 1920 1080 60" or "HDMI 0" or "USB /dev/video0"
    
    auto shared = create(type, config);
    if (!shared) {
        return amcp::AmcpParser::error(502, "ADD", "Failed to create consumer");
    }
    
    channelConsumers_[channel].push_back(shared);
    
    return amcp::AmcpParser::ok("ADD", std::to_string(shared->getId()));
}

std::string ConsumerFactory::removeConsumer(int channel, int consumerId) {
    auto it = channelConsumers_.find(channel);
    if (it == channelConsumers_.end()) {
        return amcp::AmcpParser::error(401, "REMOVE", "Illegal video_channel");
    }
    
    auto& consumers = it->second;
    for (auto it2 = consumers.begin(); it2 != consumers.end(); ++it2) {
        if ((*it2)->getId() == consumerId) {
            (*it2)->shutdown();
            consumers.erase(it2);
            return amcp::AmcpParser::ok("REMOVE");
        }
    }
    
    return amcp::AmcpParser::error(404, "REMOVE", "Consumer not found");
}

// Factory function
std::unique_ptr<Consumer> createConsumer(Consumer::Type type, const Consumer::Config& config) {
    switch (type) {
        case Consumer::Type::WINDOW:
            return std::make_unique<WindowConsumer>(config);
        case Consumer::Type::HDMI:
            return std::make_unique<HdmiConsumer>(config);
        case Consumer::Type::USB:
            return std::make_unique<UsbConsumer>(config);
        case Consumer::Type::SDI:
            return std::make_unique<SdiConsumer>(config);
        case Consumer::Type::RTSP:
            return std::make_unique<RtspConsumer>(config);
        case Consumer::Type::SRT:
            return std::make_unique<SrtConsumer>(config);
        case Consumer::Type::NDI:
            return std::make_unique<NdiConsumer>(config);
        default:
            return nullptr;
    }
}

} // namespace html5player
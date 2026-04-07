#ifndef CONSUMER_FACTORY_HPP
#define CONSUMER_FACTORY_HPP

#include "Consumer.hpp"
#include <memory>
#include <map>
#include <mutex>

namespace html5player {

/**
 * ConsumerFactory - Erstellt und verwaltet Consumer-Instanzen
 * 
 * Verwaltet alle Ausgabekanäle eines Channels.
 * Kann dynamisch Consumer hinzufügen und entfernen.
 */
class ConsumerFactory {
public:
    static ConsumerFactory& instance();
    
    // Consumer erstellen
    std::shared_ptr<Consumer> create(
        Consumer::Type type, 
        const Consumer::Config& config
    );
    
    // Consumer entfernen
    void remove(int consumerId);
    
    // Consumer finden
    std::shared_ptr<Consumer> get(int consumerId);
    
    // Alle Consumer auflisten
    std::map<int, std::shared_ptr<Consumer>> getAll() const;
    
    // Consumer zu Channel hinzufügen (AMCP ADD command)
    std::string addConsumer(int channel, Consumer::Type type, const std::string& params);
    
    // Consumer von Channel entfernen (AMCP REMOVE command)
    std::string removeConsumer(int channel, int consumerId);
    
    // Channels auflisten
    std::map<int, std::vector<std::shared_ptr<Consumer>>>& getChannels() { return channelConsumers_; }
    
private:
    ConsumerFactory() = default;
    ~ConsumerFactory() = default;
    
    ConsumerFactory(const ConsumerFactory&) = delete;
    ConsumerFactory& operator=(const ConsumerFactory&) = delete;
    
    std::map<int, std::vector<std::shared_ptr<Consumer>>> channelConsumers_;
    std::map<int, std::shared_ptr<Consumer>> allConsumers_;
    std::mutex mutex_;
    int nextConsumerId_ = 1;
};

} // namespace html5player

#endif // CONSUMER_FACTORY_HPP
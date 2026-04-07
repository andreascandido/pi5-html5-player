#ifndef LAYER_MANAGER_HPP
#define LAYER_MANAGER_HPP

#include "Layer.hpp"
#include <memory>
#include <vector>
#include <map>
#include <shared_mutex>

namespace html5player {

/**
 * LayerManager - Verwaltet alle Layer eines Channels
 * 
 * Verwaltet mehrere unabhängige Layer (max 100 pro Channel)
 * Jeder Layer ist ein eigenständiger HTML5-Player (CEF Browser)
 */
class LayerManager {
public:
    static constexpr int MAX_LAYERS = 100;
    static constexpr int DEFAULT_LAYER = 0;
    
    explicit LayerManager(int channel);
    ~LayerManager();
    
    // Layer Zugriff
    std::shared_ptr<Layer> getLayer(int layerId);
    std::shared_ptr<Layer> getDefaultLayer();
    
    // Layer Operationen
    std::string loadLayer(int layerId, const std::string& url);
    std::string playLayer(int layerId);
    std::string pauseLayer(int layerId);
    std::string stopLayer(int layerId);
    std::string clearLayer(int layerId);
    std::string clearAll();
    
    // Mixer Commands
    std::string setOpacity(int layerId, double opacity);
    std::string setBlendMode(int layerId, const std::string& mode);
    std::string setVolume(int layerId, double volume);
    
    // Channel Info
    int getChannel() const { return channel_; }
    std::string getChannelInfo() const;
    
    // Bulk Operations (für AMCP Batching)
    void beginBatch();
    void commitBatch();
    void discardBatch();
    
private:
    int channel_;
    std::map<int, std::shared_ptr<Layer>> layers_;
    std::shared_mutex mutex_;
    
    bool batchMode_ = false;
    std::vector<std::function<void()>> batchQueue_;
    
    std::shared_ptr<Layer> createLayerIfNeeded(int layerId);
};

} // namespace html5player

#endif // LAYER_MANAGER_HPP
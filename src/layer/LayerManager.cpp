#include "LayerManager.hpp"
#include "../browser/BrowserManager.hpp"
#include <iostream>

namespace html5player {

LayerManager::LayerManager(int channel)
    : channel_(channel)
{
}

LayerManager::~LayerManager() {
    clearAll();
}

std::shared_ptr<Layer> LayerManager::createLayerIfNeeded(int layerId) {
    if (layerId < 0 || layerId >= MAX_LAYERS) {
        return nullptr;
    }
    
    auto it = layers_.find(layerId);
    if (it != layers_.end()) {
        return it->second;
    }
    
    // Create new layer
    auto layer = std::make_shared<Layer>(channel_, layerId);
    layers_[layerId] = layer;
    
    return layer;
}

std::shared_ptr<Layer> LayerManager::getLayer(int layerId) {
    std::shared_lock lock(mutex_);
    
    if (layerId < 0) {
        layerId = DEFAULT_LAYER;
    }
    
    auto it = layers_.find(layerId);
    if (it != layers_.end()) {
        return it->second;
    }
    
    return nullptr;
}

std::shared_ptr<Layer> LayerManager::getDefaultLayer() {
    return getLayer(DEFAULT_LAYER);
}

std::string LayerManager::loadLayer(int layerId, const std::string& url) {
    auto layer = createLayerIfNeeded(layerId);
    if (!layer) {
        return amcp::AmcpParser::error(403, "LOADBG", "Invalid layer id");
    }
    
    if (url.empty()) {
        return amcp::AmcpParser::error(402, "LOADBG", "Parameter missing: URL");
    }
    
    // Hier Browser erstellen und URL laden
    // BrowserManager::instance()->createBrowserForLayer(layer);
    
    if (layer->load(url)) {
        return amcp::AmcpParser::ok("LOADBG");
    }
    
    return amcp::AmcpParser::error(502, "LOADBG", "Media file unreadable");
}

std::string LayerManager::playLayer(int layerId) {
    auto layer = getLayer(layerId);
    if (!layer) {
        return amcp::AmcpParser::error(401, "PLAY", "Illegal video_channel/layer");
    }
    
    if (layer->getState() == Layer::State::EMPTY) {
        return amcp::AmcpParser::error(404, "PLAY", "Media file not found");
    }
    
    layer->play();
    return amcp::AmcpParser::ok("PLAY");
}

std::string LayerManager::pauseLayer(int layerId) {
    auto layer = getLayer(layerId);
    if (!layer) {
        return amcp::AmcpParser::error(401, "PAUSE", "Illegal video_channel/layer");
    }
    
    layer->pause();
    return amcp::AmcpParser::ok("PAUSE");
}

std::string LayerManager::stopLayer(int layerId) {
    auto layer = getLayer(layerId);
    if (!layer) {
        return amcp::AmcpParser::error(401, "STOP", "Illegal video_channel/layer");
    }
    
    layer->stop();
    return amcp::AmcpParser::ok("STOP");
}

std::string LayerManager::clearLayer(int layerId) {
    std::unique_lock lock(mutex_);
    
    if (layerId < 0) {
        // Clear all layers
        return clearAll();
    }
    
    auto it = layers_.find(layerId);
    if (it != layers_.end()) {
        it->second->clear();
        layers_.erase(it);
    }
    
    return amcp::AmcpParser::ok("CLEAR");
}

std::string LayerManager::clearAll() {
    std::unique_lock lock(mutex_);
    
    for (auto& [id, layer] : layers_) {
        layer->clear();
    }
    layers_.clear();
    
    return amcp::AmcpParser::ok("CLEAR");
}

std::string LayerManager::setOpacity(int layerId, double opacity) {
    auto layer = getLayer(layerId);
    if (!layer) {
        return amcp::AmcpParser::error(401, "MIXER OPACITY", "Illegal video_channel/layer");
    }
    
    layer->setOpacity(opacity);
    return amcp::AmcpParser::ok("MIXER OPACITY");
}

std::string LayerManager::setBlendMode(int layerId, const std::string& mode) {
    auto layer = getLayer(layerId);
    if (!layer) {
        return amcp::AmcpParser::error(401, "MIXER BLEND", "Illegal video_channel/layer");
    }
    
    layer->setBlendMode(mode);
    return amcp::AmcpParser::ok("MIXER BLEND");
}

std::string LayerManager::setVolume(int layerId, double volume) {
    auto layer = getLayer(layerId);
    if (!layer) {
        return amcp::AmcpParser::error(401, "MIXER VOLUME", "Illegal video_channel/layer");
    }
    
    layer->setVolume(volume);
    return amcp::AmcpParser::ok("MIXER VOLUME");
}

std::string LayerManager::getChannelInfo() const {
    std::ostringstream oss;
    oss << "Channel: " << channel_ << "\n";
    oss << "Layers: " << layers_.size() << "\n";
    
    for (const auto& [id, layer] : layers_) {
        oss << "\nLayer " << id << ": " << layer->getInfo();
    }
    
    return oss.str();
}

void LayerManager::beginBatch() {
    std::unique_lock lock(mutex_);
    batchMode_ = true;
}

void LayerManager::commitBatch() {
    std::unique_lock lock(mutex_);
    
    for (const auto& cmd : batchQueue_) {
        cmd();
    }
    batchQueue_.clear();
    batchMode_ = false;
}

void LayerManager::discardBatch() {
    std::unique_lock lock(mutex_);
    batchQueue_.clear();
    batchMode_ = false;
}

} // namespace html5player
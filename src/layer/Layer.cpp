#include "Layer.hpp"
#include "../browser/BrowserInstance.hpp"
#include <stdexcept>

namespace html5player {

Layer::Layer(int channel, int layerId)
    : channel_(channel)
    , layerId_(layerId)
    , state_(State::EMPTY)
    , opacity_(1.0)
    , blendMode_("normal")
    , volume_(1.0)
    , loop_(false)
{
}

Layer::~Layer() {
    clear();
}

void Layer::setState(State s) {
    state_ = s;
}

bool Layer::load(const std::string& url) {
    if (url.empty()) {
        return false;
    }
    
    currentUrl_ = url;
    
    if (browser_) {
        browser_->loadURL(url);
        state_ = State::LOADED;
        return true;
    }
    
    // Kein Browser - Fehler
    state_ = State::ERROR;
    return false;
}

void Layer::play() {
    if (browser_) {
        browser_->show();
        state_ = State::PLAYING;
    }
}

void Layer::pause() {
    if (browser_) {
        state_ = State::PAUSED;
    }
}

void Layer::stop() {
    if (browser_) {
        browser_->hide();
        state_ = State::LOADED;
    }
}

void Layer::clear() {
    if (browser_) {
        browser_->close();
        browser_ = nullptr;
    }
    currentUrl_.clear();
    state_ = State::EMPTY;
}

void Layer::setOpacity(double opacity) {
    opacity_ = std::max(0.0, std::min(1.0, opacity));
    if (browser_) {
        browser_->setOpacity(opacity_);
    }
}

void Layer::setBlendMode(const std::string& mode) {
    blendMode_ = mode;
    if (browser_) {
        browser_->setBlendMode(mode);
    }
}

void Layer::setVolume(double volume) {
    volume_ = std::max(0.0, std::min(1.0, volume));
    if (browser_) {
        browser_->setVolume(volume_);
    }
}

void Layer::setLoop(bool loop) {
    loop_ = loop;
    if (browser_) {
        browser_->setLoop(loop);
    }
}

bool Layer::invokeMethod(const std::string& method, const std::string& jsonData) {
    if (browser_) {
        return browser_->executeJavaScript(method, jsonData);
    }
    return false;
}

void Layer::setBrowser(std::shared_ptr<BrowserInstance> browser) {
    browser_ = browser;
}

std::string Layer::getInfo() const {
    std::string info = "Layer " + std::to_string(channel_) + "-" + std::to_string(layerId_) + ": ";
    
    switch (state_) {
        case State::EMPTY: info += "EMPTY"; break;
        case State::LOADED: info += "LOADED"; break;
        case State::PLAYING: info += "PLAYING"; break;
        case State::PAUSED: info += "PAUSED"; break;
        case State::ERROR: info += "ERROR"; break;
    }
    
    if (!currentUrl_.empty()) {
        info += " | URL: " + currentUrl_;
    }
    
    info += " | Opacity: " + std::to_string(opacity_);
    
    return info;
}

} // namespace html5player
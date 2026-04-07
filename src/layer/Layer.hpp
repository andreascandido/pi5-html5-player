#ifndef LAYER_HPP
#define LAYER_HPP

#include <string>
#include <optional>
#include <memory>
#include <atomic>

namespace html5player {

// Forward declarations
class BrowserInstance;

/**
 * Einzelner Layer für HTML5 Content
 * Jeder Layer repräsentiert einen unabhängigen HTML5-View
 */
class Layer {
public:
    enum class State {
        EMPTY,       // Kein Content geladen
        LOADED,      // Content geladen (background)
        PLAYING,     // Layer ist sichtbar (foreground)
        PAUSED,      // Playback pausiert
        ERROR        // Fehlerzustand
    };
    
    Layer(int channel, int layerId);
    ~Layer();
    
    // Layer Identifikation
    int getChannel() const { return channel_; }
    int getLayerId() const { return layerId_; }
    int getFullId() const { return channel_ * 100 + layerId_; }
    
    // State Management
    State getState() const { return state_; }
    void setState(State s);
    
    // Content Management
    bool load(const std::string& url);
    void play();
    void pause();
    void stop();
    void clear();
    
    // Properties
    void setOpacity(double opacity);   // 0.0 - 1.0
    double getOpacity() const { return opacity_; }
    
    void setBlendMode(const std::string& mode); // normal, multiply, screen, etc.
    std::string getBlendMode() const { return blendMode_; }
    
    void setVolume(double volume);     // 0.0 - 1.0
    double getVolume() const { return volume_; }
    
    void setLoop(bool loop);
    bool isLooping() const { return loop_; }
    
    // Template/HTML5 spezifisch
    bool invokeMethod(const std::string& method, const std::string& jsonData = "");
    
    // Browser Instance
    void setBrowser(std::shared_ptr<BrowserInstance> browser);
    std::shared_ptr<BrowserInstance> getBrowser() const { return browser_; }
    bool hasBrowser() const { return browser_ != nullptr; }
    
    // Info
    std::string getUrl() const { return currentUrl_; }
    std::string getInfo() const;
    
private:
    int channel_;
    int layerId_;
    State state_;
    
    std::string currentUrl_;
    double opacity_;
    std::string blendMode_;
    double volume_;
    bool loop_;
    
    std::shared_ptr<BrowserInstance> browser_;
};

} // namespace html5player

#endif // LAYER_HPP
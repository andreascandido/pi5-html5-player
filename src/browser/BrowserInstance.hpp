#ifndef BROWSER_INSTANCE_HPP
#define BROWSER_INSTANCE_HPP

#include <string>
#include <memory>
#include <functional>
#include <atomic>

namespace html5player {

/**
 * BrowserInstance - CEF Browser Instanz für einen Layer
 * 
 * Repräsentiert eine einzelne Chromium-Instanz, die HTML5 Content
 * rendert. Kann im Offscreen-Modus (headless) oder mit Fenster
 * betrieben werden.
 * 
 * Auf Raspberry Pi 5:
 * - Offscreen-Modus mit GBM/EGL Backend für Hardware-Beschleunigung
 * - Shared Memory für Layer-Kompositionierung
 */
class BrowserInstance {
public:
    BrowserInstance(int layerId, int width, int height);
    ~BrowserInstance();
    
    // Lifecycle
    bool create();
    void close();
    bool isValid() const { return valid_; }
    
    // Content
    void loadURL(const std::string& url);
    void executeJavaScript(const std::string& code);
    
    // JavaScript Communication (AMCP CG commands)
    bool executeMethod(const std::string& method, const std::string& jsonData = "");
    
    // Visibility (für Layer-Management)
    void show();
    void hide();
    bool isVisible() const { return visible_; }
    
    // Properties
    void setOpacity(double opacity);
    double getOpacity() const { return opacity_; }
    
    void setBlendMode(const std::string& mode);
    std::string getBlendMode() const { return blendMode_; }
    
    void setVolume(double volume);
    double getVolume() const { return volume_; }
    
    void setLoop(bool loop);
    bool isLooping() const { return loop_; }
    
    // URL Info
    std::string getURL() const { return currentUrl_; }
    int getLayerId() const { return layerId_; }
    
    // Callbacks
    using LoadCallback = std::function<void(bool success, const std::string& url)>;
    using LoadFinishedCallback = std::function<void(int httpStatus, const std::string& error)>;
    
    void setLoadCallback(LoadCallback cb) { loadCallback_ = std::move(cb); }
    void setLoadFinishedCallback(LoadFinishedCallback cb) { loadFinishedCallback_ = std::move(cb); }
    
private:
    int layerId_;
    int width_;
    int height_;
    
    bool valid_;
    bool visible_;
    double opacity_;
    std::string blendMode_;
    double volume_;
    bool loop_;
    std::string currentUrl_;
    
    LoadCallback loadCallback_;
    LoadFinishedCallback loadFinishedCallback_;
    
    // CEF spezifische Pointer (werden später mit CEF implementiert)
    // CefRefPtr<CefBrowser> cefBrowser_;
    // CefRefPtr<CefBrowserClient> cefClient_;
};

} // namespace html5player

#endif // BROWSER_INSTANCE_HPP
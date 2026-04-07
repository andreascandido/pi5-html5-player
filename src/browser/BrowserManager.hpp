#ifndef BROWSER_MANAGER_HPP
#define BROWSER_MANAGER_HPP

#include "BrowserInstance.hpp"
#include <memory>
#include <map>
#include <vector>
#include <shared_mutex>

namespace html5player {

/**
 * BrowserManager - Verwaltet CEF Browser-Instanzen
 * 
 * CEF (Chromium Embedded Framework) ermöglicht das Rendern von HTML5
 * Content in独立的 Browser-Fenstern, die als Layer verwendet werden.
 * 
 * Auf Raspberry Pi 5 (ARM64) kann CEF im Offscreen-Modus oder 
 * mit EGL/GBM Backend betrieben werden.
 */
class BrowserManager {
public:
    static BrowserManager& instance();
    
    // Initialisierung (muss vor Nutzung aufgerufen werden)
    bool initialize(const std::string& cachePath, const std::string& logPath);
    void shutdown();
    
    // Browser-Instanz erstellen für einen Layer
    std::shared_ptr<BrowserInstance> createBrowser(
        int layerId, 
        int width = 1920, 
        int height = 1080
    );
    
    // Browser entfernen
    void removeBrowser(int layerId);
    
    // Browser finden
    std::shared_ptr<BrowserInstance> getBrowser(int layerId);
    
    // Alle Browser auflisten
    std::map<int, std::shared_ptr<BrowserInstance>> getAllBrowsers() const;
    
    // CEF Message Loop (muss regelmäßig aufgerufen werden)
    void processMessages();
    
    // Konfiguration
    void setBackgroundColor(int r, int g, int b, int a = 255);
    void setUserAgent(const std::string& userAgent);
    
    // JavaScript-Bridge für AMCP
    void registerCallback(const std::string& name, 
        std::function<void(int layerId, const std::string& json)> callback);

private:
    BrowserManager() = default;
    ~BrowserManager();
    
    BrowserManager(const BrowserManager&) = delete;
    BrowserManager& operator=(const BrowserManager&) = delete;
    
    bool initialized_ = false;
    std::map<int, std::shared_ptr<BrowserInstance>> browsers_;
    mutable std::shared_mutex mutex_;
    
    // CEF Settings
    int backgroundColor_[4] = {0, 0, 0, 255};
    std::string userAgent_;
    
    // JavaScript callbacks
    std::map<std::string, std::function<void(int, std::string)>> callbacks_;
};

// Convenience-Makro für Singleton-Zugriff
#define BrowserMgr BrowserManager::instance()

} // namespace html5player

#endif // BROWSER_MANAGER_HPP
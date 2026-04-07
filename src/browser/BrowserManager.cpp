#include "BrowserManager.hpp"
#include "BrowserInstance.hpp"
#include <iostream>
#include <stdexcept>

namespace html5player {

BrowserManager& BrowserManager::instance() {
    static BrowserManager inst;
    return inst;
}

BrowserManager::~BrowserManager() {
    shutdown();
}

bool BrowserManager::initialize(const std::string& cachePath, const std::string& logPath) {
    if (initialized_) {
        std::cerr << "BrowserManager already initialized" << std::endl;
        return true;
    }
    
    // CEF Initialisierung
    // CefInitialize(...) würde hier aufgerufen werden
    
    initialized_ = true;
    std::cout << "BrowserManager initialized (CEF)" << std::endl;
    return true;
}

void BrowserManager::shutdown() {
    if (!initialized_) return;
    
    // Alle Browser schließen
    {
        std::lock_guard<std::shared_mutex> lock(mutex_);
        browsers_.clear();
    }
    
    // CefShutdown() aufrufen
    initialized_ = false;
    
    std::cout << "BrowserManager shutdown" << std::endl;
}

std::shared_ptr<BrowserInstance> BrowserManager::createBrowser(int layerId, int width, int height) {
    if (!initialized_) {
        std::cerr << "BrowserManager not initialized" << std::endl;
        return nullptr;
    }
    
    std::lock_guard<std::shared_mutex> lock(mutex_);
    
    // Prüfen ob bereits vorhanden
    auto it = browsers_.find(layerId);
    if (it != browsers_.end()) {
        return it->second;
    }
    
    // Neuen Browser erstellen
    auto browser = std::make_shared<BrowserInstance>(layerId, width, height);
    if (!browser->create()) {
        std::cerr << "Failed to create browser for layer " << layerId << std::endl;
        return nullptr;
    }
    
    browsers_[layerId] = browser;
    std::cout << "Created browser for layer " << layerId << std::endl;
    
    return browser;
}

void BrowserManager::removeBrowser(int layerId) {
    std::lock_guard<std::shared_mutex> lock(mutex_);
    
    auto it = browsers_.find(layerId);
    if (it != browsers_.end()) {
        it->second->close();
        browsers_.erase(it);
        std::cout << "Removed browser for layer " << layerId << std::endl;
    }
}

std::shared_ptr<BrowserInstance> BrowserManager::getBrowser(int layerId) {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    
    auto it = browsers_.find(layerId);
    if (it != browsers_.end()) {
        return it->second;
    }
    
    return nullptr;
}

std::map<int, std::shared_ptr<BrowserInstance>> BrowserManager::getAllBrowsers() const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    return browsers_;
}

void BrowserManager::processMessages() {
    if (!initialized_) return;
    
    // CEF Message Loop verarbeiten
    // CefDoMessageLoopWork();
}

void BrowserManager::setBackgroundColor(int r, int g, int b, int a) {
    backgroundColor_[0] = r;
    backgroundColor_[1] = g;
    backgroundColor_[2] = b;
    backgroundColor_[3] = a;
}

void BrowserManager::setUserAgent(const std::string& userAgent) {
    userAgent_ = userAgent;
}

void BrowserManager::registerCallback(const std::string& name, 
    std::function<void(int layerId, const std::string& json)> callback) {
    callbacks_[name] = callback;
}

} // namespace html5player
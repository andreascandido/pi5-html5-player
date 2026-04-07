#include "BrowserInstance.hpp"

namespace html5player {

BrowserInstance::BrowserInstance(int layerId, int width, int height)
    : layerId_(layerId)
    , width_(width)
    , height_(height)
    , valid_(false)
    , visible_(false)
    , opacity_(1.0)
    , blendMode_("normal")
    , volume_(1.0)
    , loop_(false)
{
}

BrowserInstance::~BrowserInstance() {
    close();
}

bool BrowserInstance::create() {
    // CEF-spezifische Initialisierung
    // Hier würde die tatsächliche CEF-Instanz erstellt werden
    
    // Beispielhaft (pseudocode):
    // CefBrowserSettings settings;
    // settings.windowless_frame_rate = 30;
    // settings.background_color = CefColor(0, 0, 0, 255);
    // 
    // CefWindowInfo windowInfo;
    // windowInfo.SetAsWindowless(nullptr);
    // 
    // cefBrowser_ = CefBrowserHost::CreateBrowser(
    //     windowInfo, cefClient_, "about:blank", settings, nullptr);
    
    valid_ = true;
    return valid_;
}

void BrowserInstance::close() {
    if (valid_) {
        // CefBrowserHost::Close(true);
        valid_ = false;
    }
}

void BrowserInstance::loadURL(const std::string& url) {
    if (!valid_) return;
    
    currentUrl_ = url;
    
    // CEF:
    // cefBrowser_->GetMainFrame()->LoadURL(url);
}

void BrowserInstance::executeJavaScript(const std::string& code) {
    if (!valid_) return;
    
    // CEF:
    // cefBrowser_->GetMainFrame()->ExecuteJavaScript(
    //     code, "", 0);
}

bool BrowserInstance::executeMethod(const std::string& method, const std::string& jsonData) {
    if (!valid_) return false;
    
    // JavaScript aufrufen: window.amcpInvoke('method', jsonData)
    std::string js = "if (window.amcpInvoke) window.amcpInvoke('" + method + "', " + jsonData + ");";
    executeJavaScript(js);
    return true;
}

void BrowserInstance::show() {
    visible_ = true;
    // CEF: cefBrowser_->GetHost()->SetWindowVisibility(true);
}

void BrowserInstance::hide() {
    visible_ = false;
    // CEF: cefBrowser_->GetHost()->SetWindowVisibility(false);
}

void BrowserInstance::setOpacity(double opacity) {
    opacity_ = std::max(0.0, std::min(1.0, opacity));
    // CEF: Apply via CSS or window alpha
}

double BrowserInstance::getOpacity() const {
    return opacity_;
}

void BrowserInstance::setBlendMode(const std::string& mode) {
    blendMode_ = mode;
    // Apply via CSS mix-blend-mode
}

std::string BrowserInstance::getBlendMode() const {
    return blendMode_;
}

void BrowserInstance::setVolume(double volume) {
    volume_ = std::max(0.0, std::min(1.0, volume));
    // JavaScript: document.body.volume = volume_;
}

double BrowserInstance::getVolume() const {
    return volume_;
}

void BrowserInstance::setLoop(bool loop) {
    loop_ = loop;
}

bool BrowserInstance::isLooping() const {
    return loop_;
}

} // namespace html5player
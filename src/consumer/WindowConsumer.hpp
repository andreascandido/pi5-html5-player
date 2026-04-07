#ifndef WINDOW_CONSUMER_HPP
#define WINDOW_CONSUMER_HPP

#include "Consumer.hpp"

#ifdef WITH_SDL2
#include <SDL2/SDL.h>
#endif

namespace html5player {

/**
 * WindowConsumer - Render in SDL2/GLFW Fenster
 * 
 * SDL2 ist auf Raspberry Pi gut supported und bietet
 * sowohl fenstered als auch Fullscreen-Modus.
 */
class WindowConsumer : public Consumer {
public:
    explicit WindowConsumer(const Config& config);
    ~WindowConsumer() override;
    
    bool initialize() override;
    void shutdown() override;
    bool sendFrame(const uint8_t* rgba, size_t size, int width, int height) override;
    std::string getInfo() const override;
    
private:
    bool createWindow();
    bool createRenderer();
    void updateWindow();
    
    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* texture_ = nullptr;
    
    int currentWidth_ = 0;
    int currentHeight_ = 0;
    
    // Für double-buffering
    std::vector<uint8_t> buffer_;
    std::mutex bufferMutex_;
};

} // namespace html5player

#endif // WINDOW_CONSUMER_HPP
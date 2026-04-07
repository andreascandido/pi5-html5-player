#ifdef WITH_SDL2

#include "WindowConsumer.hpp"
#include <iostream>
#include <cstring>

namespace html5player {

WindowConsumer::WindowConsumer(const Config& config)
    : Consumer(config)
{
}

WindowConsumer::~WindowConsumer() {
    shutdown();
}

bool WindowConsumer::initialize() {
    if (running_) return true;
    
    // SDL Initialization
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << std::endl;
        return false;
    }
    
    if (!createWindow()) {
        return false;
    }
    
    if (!createRenderer()) {
        return false;
    }
    
    running_ = true;
    std::cout << "WindowConsumer initialized: " << config_.width << "x" << config_.height 
              << " @" << config_.framerate << "Hz" << std::endl;
    
    return true;
}

void WindowConsumer::shutdown() {
    if (!running_) return;
    
    running_ = false;
    
    if (texture_) {
        SDL_DestroyTexture(texture_);
        texture_ = nullptr;
    }
    
    if (renderer_) {
        SDL_DestroyRenderer(renderer_);
        renderer_ = nullptr;
    }
    
    if (window_) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }
    
    SDL_Quit();
    
    std::cout << "WindowConsumer shutdown complete" << std::endl;
}

bool WindowConsumer::createWindow() {
    uint32_t flags = SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE;
    
    if (config_.fullscreen) {
        flags |= SDL_WINDOW_FULLSCREEN;
    }
    
    window_ = SDL_CreateWindow(
        config_.windowTitle.c_str(),
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        config_.width,
        config_.height,
        flags
    );
    
    if (!window_) {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << std::endl;
        return false;
    }
    
    return true;
}

bool WindowConsumer::createRenderer() {
    // Prefer hardware acceleration on Raspberry Pi
    // Try EGL first, then GLX, then software
    uint32_t flags = SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC;
    
    renderer_ = SDL_CreateRenderer(window_, -1, flags);
    
    if (!renderer_) {
        std::cerr << "SDL_CreateRenderer failed, trying software: " << SDL_GetError() << std::endl;
        
        // Fallback to software
        renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_SOFTWARE);
        if (!renderer_) {
            std::cerr << "SDL_CreateRenderer (software) failed: " << SDL_GetError() << std::endl;
            return false;
        }
    }
    
    // Query actual hardware capabilities
    SDL_RendererInfo info;
    SDL_GetRendererInfo(renderer_, &info);
    std::cout << "Renderer: " << info.name << std::endl;
    
    return true;
}

bool WindowConsumer::sendFrame(const uint8_t* rgba, size_t size, int width, int height) {
    if (!running_ || !renderer_) return false;
    
    std::lock_guard<std::mutex> lock(bufferMutex_);
    
    // Recreate texture if size changed
    if (width != currentWidth_ || height != currentHeight_) {
        if (texture_) {
            SDL_DestroyTexture(texture_);
            texture_ = nullptr;
        }
        
        texture_ = SDL_CreateTexture(
            renderer_,
            SDL_PIXELFORMAT_RGBA32,
            SDL_TEXTUREACCESS_STREAMING,
            width,
            height
        );
        
        if (!texture_) {
            std::cerr << "SDL_CreateTexture failed: " << SDL_GetError() << std::endl;
            return false;
        }
        
        currentWidth_ = width;
        currentHeight_ = height;
    }
    
    // Update texture
    if (SDL_UpdateTexture(texture_, nullptr, rgba, width * 4) != 0) {
        std::cerr << "SDL_UpdateTexture failed: " << SDL_GetError() << std::endl;
        return false;
    }
    
    // Render
    if (SDL_RenderClear(renderer_) != 0) {
        std::cerr << "SDL_RenderClear failed: " << SDL_GetError() << std::endl;
        return false;
    }
    
    if (SDL_RenderCopy(renderer_, texture_, nullptr, nullptr) != 0) {
        std::cerr << "SDL_RenderCopy failed: " << SDL_GetError() << std::endl;
        return false;
    }
    
    SDL_RenderPresent(renderer_);
    
    return true;
}

std::string WindowConsumer::getInfo() const {
    std::ostringstream oss;
    oss << "WINDOW consumer id=" << config_.consumerId 
        << " " << config_.width << "x" << config_.height 
        << " @" << config_.framerate << "Hz"
        << " fullscreen=" << (config_.fullscreen ? "yes" : "no");
    return oss.str();
}

} // namespace html5player

#endif // WITH_SDL2
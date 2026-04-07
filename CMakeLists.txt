cmake_minimum_required(VERSION 3.15)
project(html5-player VERSION 1.0.0 LANGUAGES CXX)

# C++ Standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler Flags für Raspberry Pi ARM64
if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64")
    message(STATUS "Building for ARM64 (Raspberry Pi 5)")
    add_compile_options(-march=armv8-a -mtune=cortex-a76)
endif()

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Find Boost (für ASIO)
find_package(Boost 1.74 REQUIRED)
if(Boost_FOUND)
    include_directories(${Boost_INCLUDE_DIRS})
    message(STATUS "Boost found: ${Boost_VERSION}")
endif()

# CEF Support (optional - kann auch ohne CEF gebaut werden)
option(ENABLE_CEF "Enable CEF/Chromium support" OFF)

# SDL2 Support (for Window consumer)
option(ENABLE_SDL2 "Enable SDL2 window support" OFF)

# DRM/KMS Support (for HDMI consumer)
option(ENABLE_DRM "Enable DRM/KMS HDMI support" OFF)

if(ENABLE_CEF)
    # CEF muss separat installiert werden
    # Pfad zu CEF Bibliotheken
    find_path(CEF_INCLUDE "cef_version.h" PATHS /opt/cef/include NO_DEFAULT_PATH)
    find_library(CEF_LIB "libcef" PATHS /opt/cef/lib NO_DEFAULT_PATH)
    
    if(CEF_INCLUDE AND CEF_LIB)
        message(STATUS "CEF found, enabling browser support")
        add_definitions(-DENABLE_CEF=1)
        include_directories(${CEF_INCLUDE})
        link_libraries(${CEF_LIB})
    else()
        message(WARNING "CEF not found, building without browser support")
        set(ENABLE_CEF OFF)
    endif()
endif()

# SDL2 (for Window consumer)
if(ENABLE_SDL2)
    find_package(SDL2 REQUIRED)
    if(SDL2_FOUND)
        message(STATUS "SDL2 found, enabling window support")
        add_definitions(-DWITH_SDL2=1)
        include_directories(${SDL2_INCLUDE_DIRS})
        link_libraries(${SDL2_LIBRARIES})
    endif()
endif()

# DRM/KMS (for HDMI consumer)
if(ENABLE_DRM)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(LIBDRM REQUIRED libdrm)
    pkg_check_modules(EGL REQUIRED egl)
    pkg_check_modules(GBM REQUIRED gbm)
    
    if(LIBDRM_FOUND AND EGL_FOUND)
        message(STATUS "DRM/EGL found, enabling HDMI support")
        add_definitions(-DWITH_DRM=1)
        include_directories(${LIBDRM_INCLUDE_DIRS} ${EGL_INCLUDE_DIRS} ${GBM_INCLUDE_DIRS})
        link_libraries(${LIBDRM_LIBRARIES} ${EGL_LIBRARIES} ${GBM_LIBRARIES})
    endif()
endif()

# Source Files
set(SOURCES
    src/main.cpp
    src/amcp/AmcpParser.cpp
    src/amcp/AmcpServer.cpp
    src/layer/Layer.cpp
    src/layer/LayerManager.cpp
    src/browser/BrowserInstance.cpp
    src/browser/BrowserManager.cpp
    src/consumer/ConsumerFactory.cpp
    src/consumer/WindowConsumer.cpp
    src/consumer/HdmiConsumer.cpp
    src/consumer/UsbConsumer.cpp
    src/consumer/SdiConsumer.cpp
    src/consumer/RtspConsumer.cpp
    src/consumer/SrtConsumer.cpp
    src/consumer/NdiConsumer.cpp
    src/common/ConfigParser.cpp
    src/common/ConfigValidator.cpp
)

set(HEADERS
    src/amcp/AmcpParser.hpp
    src/amcp/AmcpServer.hpp
    src/layer/Layer.hpp
    src/layer/LayerManager.hpp
    src/browser/BrowserInstance.hpp
    src/browser/BrowserManager.hpp
    src/consumer/Consumer.hpp
    src/consumer/ConsumerFactory.hpp
    src/consumer/WindowConsumer.hpp
    src/consumer/HdmiConsumer.hpp
    src/consumer/UsbConsumer.hpp
    src/consumer/SdiConsumer.hpp
    src/consumer/RtspConsumer.hpp
    src/consumer/SrtConsumer.hpp
    src/consumer/NdiConsumer.hpp
    src/common/ConfigParser.hpp
    src/common/ConfigValidator.hpp
)

# Executable
add_executable(html5-player ${SOURCES} ${HEADERS})

# Link Boost (System für ASIO)
target_link_libraries(html5-player
    Boost::boost
    Boost::system
    pthread
)

# RP5 spezifische Libraries
if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64")
    target_link_libraries(html5-player
        dl
        rt
    )
endif()

# Installation
install(TARGETS html5-player DESTINATION bin)
install(DIRECTORY www/ DESTINATION share/html5-player/www)

# CMake Config für externe Nutzung
configure_file(html5-player-config.cmake.in ${CMAKE_BINARY_DIR}/html5-player-config.cmake @ONLY)

# Print build info
message(STATUS "")
message(STATUS "=== Build Configuration ===")
message(STATUS "Project: ${PROJECT_NAME}")
message(STATUS "Version: ${PROJECT_VERSION}")
message(STATUS "C++ Standard: C++${CMAKE_CXX_STANDARD}")
message(STATUS "Boost: ${Boost_VERSION}")
message(STATUS "CEF Support: ${ENABLE_CEF}")
message(STATUS "=======================")
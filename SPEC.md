# Raspberry Pi 5 - HTML5 Multilayer Player mit AMCP

## Projekt-Struktur

```
pi5-html5-player/
├── src/
│   ├── main.cpp              # Entry Point
│   ├── amcp/
│   │   ├── AmcpServer.cpp    # TCP Server für AMCP
│   │   ├── AmcpServer.hpp
│   │   ├── AmcpParser.cpp   # Command Parser
│   │   ├── AmcpParser.hpp
│   │   └── AmcpCommands.cpp # Command Handler
│   ├── layer/
│   │   ├── LayerManager.cpp # Verwaltet alle Layer
│   │   ├── LayerManager.hpp
│   │   ├── Layer.cpp        # Einzelner Layer
│   │   └── Layer.hpp
│   ├── browser/
│   │   ├── BrowserManager.cpp # CEF Instanzen
│   │   └── BrowserManager.hpp
│   └── common/
│       ├── Logger.cpp
│       └── Logger.hpp
├── include/                  # Header
├── lib/                     # CEF Bibliotheken
├── www/                     # HTML5 Content
├── CMakeLists.txt
└── README.md
```

## Wichtige AMCP Commands für Layer-Steuerung

| Command | Funktion |
|---------|----------|
| `LOADBG <channel>-<layer> <url>` | Lädt HTML5 im Hintergrund |
| `PLAY <channel>-<layer>` | Bringt Layer nach vorne |
| `STOP <channel>-<layer>` | Stoppt Layer |
| `CLEAR <channel>-<layer>` | Entfernt Layer komplett |
| `MIXER OPACITY <channel>-<layer> <0-1>` | Layer-Transparenz |
| `MIXER BLEND <channel>-<layer> <mode>` | Blend-Modus |
| `CG ADD <channel>-<layer> <template>` | Fügt HTML-Template hinzu |
| `CG UPDATE <channel>-<layer> <data>` | Updated Template-Daten |

## Build-Abhängigkeiten

- CEF (Chromium Embedded Framework) für Raspberry Pi
- CMake 3.15+
- GCC 10+ mit C++17 Support
- Boost (für ASIO TCP Server)

## Installation CEF auf Raspberry Pi

```bash
# CEF für ARM64 (Pi5 64-bit)
# Pre-built CEF Builds:
# https://github.com/chromiumembedded/cef-binary/tree/main
```

## Konfiguration

In `config.json`:
```json
{
  "server": {
    "port": 5250,
    "maxConnections": 10
  },
  "channels": {
    "1": {
      "consumers": [
        { "type": "WINDOW", "width": 1920, "height": 1080 },
        { "type": "HDMI", "displayId": 0 },
        { "type": "USB", "devicePath": "/dev/video2" }
      ]
    }
  },
  "layers": {
    "count": 10,
    "defaultWidth": 1920,
    "defaultHeight": 1080
  },
  "paths": {
    "htmlRoot": "/opt/html5-player/www"
  }
}
```

## Consumer / Ausgabekanäle

Das System unterstützt verschiedene Ausgabetypen:

| Typ | Beschreibung | AMCP Command |
|-----|--------------|---------------|
| WINDOW | SDL2 Fenster (auch fullscreen) | `ADD 1 WINDOW 1920 1080` |
| HDMI | DRM/EGL Fullscreen HDMI-Ausgang | `ADD 1 HDMI 0` |
| USB | UVC Virtual Camera oder UDP Stream | `ADD 1 USB /dev/video2` |
| FILE | Recording zu Datei | `ADD 1 FILE output.mp4` |
| STREAM | Netzwerk-Stream (UDP/RTMP) | `ADD 1 STREAM udp://192.168.1.100:5004` |

### AMCP Consumer Commands

```
ADD <channel> WINDOW [width] [height] [framerate]     # Fenster hinzufügen
ADD <channel> HDMI <displayId>                        # HDMI Ausgang
ADD <channel> USB [device]                            # USB/UVC Output
ADD <channel> STREAM <url>                            # Network Stream
REMOVE <channel> <consumerId>                        # Consumer entfernen
```
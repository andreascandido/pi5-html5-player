# HTML5 Multilayer Player - README

## Projekt-Übersicht

Ein AMCP-basierter Multilayer-Player für HTML5-Content auf Raspberry Pi 5 mit CEF (Chromium Embedded Framework).

## GitHub Repository

```bash
# Projekt klonen
git clone https://github.com/yourusername/pi5-html5-player.git
cd pi5-html5-player

# Oder via SSH
git clone git@github.com:yourusername/pi5-html5-player.git
```

## Abhängigkeiten

### Raspberry Pi 5 (ARM64)

```bash
# Boost installieren
sudo apt-get update
sudo apt-get install libboost-dev libboost-system-dev libboost-thread-dev

# CEF für Raspberry Pi (optional - wird für HTML5 benötigt)
# Siehe: https://github.com/chromiumembedded/cef-binary
```

### CEF Installation auf Raspberry Pi 5

CEF muss separat heruntergeladen und installiert werden:

```bash
# CEF für ARM64 herunterladen
cd /opt
sudo git clone https://github.com/chromiumembedded/cef-binary.git
cd cef-binary
sudo mkdir build && cd build
cmake ..
make -j$(nproc)
sudo make install
```

## Build

```bash
# Projekt klonen
cd /home/pi
git clone https://github.com/your-repo/pi5-html5-player.git
cd pi5-html5-player

# Build erstellen
mkdir build && cd build
cmake ..
make -j$(nproc)

# Oder mit CEF Support
cmake -DENABLE_CEF=ON ..
make
```

## Usage

```bash
# Server starten (Standard-Port 5250)
./bin/html5-player

# Mit JSON Config
./bin/html5-player --config config.json

# Mit Optionen
./bin/html5-player --port 5250 --channels 2 --width 1920 --height 1080

# Config validieren (ohne Start)
./bin/html5-player --config config.json --validate
```

## JSON Konfiguration

Erstelle eine `config.json` Datei:

```json
{
  "server": {
    "port": 5250,
    "maxConnections": 10,
    "logLevel": "info"
  },
  "channels": {
    "1": {
      "resolution": { "width": 1920, "height": 1080 },
      "consumers": [
        { "type": "WINDOW", "width": 1280, "height": 720 },
        { "type": "HDMI", "displayId": 0 },
        { "type": "SRT", "streamUrl": "srt://192.168.1.100:9000?latency=200" }
      ]
    }
  },
  "paths": {
    "htmlRoot": "./www",
    "logs": "./logs"
  }
}
```

Der Server validiert die Konfiguration beim Start:
- **Errors**: Start blockiert (z.B. ungültiger Port, fehlende URL)
- **Warnings**: Nur Hinweise (z.B. fehlende Verzeichnisse, unübliche Werte)

## AMCP Commands

Verbinden Sie sich mit einem AMCP-Client auf Port 5250:

### Basis-Commands

```
LOADBG 1-1 http://example.com/index.html   # Lädt HTML5 im Hintergrund
PLAY 1-1                                     # Zeigt Layer
PAUSE 1-1                                    # Pausiert Layer
STOP 1-1                                     # Stoppt/Hide Layer
CLEAR 1-1                                    # Entfernt Layer
CLEAR 1                                      # Entfernt alle Layer auf Channel 1
```

### Mixer-Commands

```
MIXER OPACITY 1-1 0.5          # Setzt Transparenz (0.0 - 1.0)
MIXER BLEND 1-1 multiply       # Setzt Blend-Modus (normal, multiply, screen, overlay)
MIXER VOLUME 1-1 0.8           # Setzt Lautstärke
```

### Consumer/Ausgabe-Commands

```
ADD 1 WINDOW 1920 1080 60                 # Fenster hinzufügen
ADD 1 WINDOW 1920 1080 60 FULLSCREEN      # Fullscreen Fenster
ADD 1 HDMI 0                               # HDMI Ausgang (display 0)
ADD 1 USB /dev/video2                      # USB Virtual Camera
ADD 1 STREAM udp://192.168.1.100:5004      # UDP Stream
ADD 1 FILE output.mp4                       # Recording
REMOVE 1 101                               # Consumer entfernen (ID aus INFO)
```

### Query-Commands

```
PING                           # Verbindung prüfen
VERSION                        # Server-Version
INFO                           # Server-Info (zeigt auch Consumer-IDs)
BYE                            # Verbindung schließen
```

## Channel/Layer Struktur

- **Channel**: Ein Video-Ausgabe-Kanal (z.B. 1, 2, 3)
- **Layer**: Unabhängiger HTML5-Player innerhalb eines Channels
- Layer 0 ist der unterste Layer
- Höhere Layer-Nummern liegen oben

Beispiel:
```
Channel 1:
  Layer 10 (oberstes)
  Layer 5
  Layer 1 (unterstes)
```

## HTML5 Template API

HTML5-Dateien können mit der JavaScript-Bridge kommunizieren:

```javascript
// Daten von AMCP empfangen (CG UPDATE)
window.amcpInvoke = function(method, data) {
    console.log('Method:', method, 'Data:', data);
};

// Callback an Server senden
function sendCallback(name, data) {
    fetch('/__amcp__?callback=' + name + '&data=' + encodeURIComponent(JSON.stringify(data)));
}
```

## Beispiel: telnet Verbindung

```bash
# Verbindung zum Server
telnet localhost 5250

# Commands testen
PING

LOADBG 1-1 http://localhost:8080/test.html
PLAY 1-1
MIXER OPACITY 1-1 0.5
CLEAR 1-1
```

## Produktion

Für den produktiven Einsatz auf Raspberry Pi 5:

1. **Systemd Service** erstellen
2. **Autostart** konfigurieren
3. **Logging** einrichten
4. **CEF Performance** optimieren (Hardware-Beschleunigung)

##Lizenz

MIT License
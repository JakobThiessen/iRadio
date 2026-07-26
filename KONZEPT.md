# iRadio – Konzept & Architektur

> ESP32-S3 Internetradio mit I²S-Verstärker, WS2812-LED, Potentiometer-Lautstärke,
> AccessPoint-Konfiguration und modernem Web-Interface.
>
> **Zwei Hardware-Varianten über PlatformIO-Build-Flags:**
> - `esp32s3` – MAX98357A (Mono, DevKit-Aufbau)
> - `esp32s3_tas5805` – TAS5805M (Stereo, eigene iRadio-Platine)

---

## 1. Projektübersicht

| Merkmal              | Beschreibung                                           |
|----------------------|--------------------------------------------------------|
| Mikrocontroller      | ESP32-S3 (Xtensa LX7 Dual-Core, 240 MHz)              |
| Audio-Verstärker     | MAX98357A (Mono, DevKit) **oder** TAS5805M (Stereo, Platine) |
| Lautsprecher         | 4 Ω / 3 W (DevKit) oder 2× 4–8 Ω / 10–20 W (Platine) |
| Lautstärke           | Potentiometer → ADC1 (WiFi-sicher)                    |
| Statusanzeige        | WS2812 RGB-LED (1× Pixel)                              |
| Display              | 1,5" RGB OLED SSD1351, 128×128 px, SPI (Hardware-SPI)  |
| Konfiguration        | AccessPoint + Webinterface, Fallback-AP                |
| Firmware             | Arduino Framework via PlatformIO                       |
| Dateisystem          | LittleFS (Senderliste, Web-Assets)                     |

---

## 2. Hardware

### 2.1 Blockdiagramm

**Variante A – MAX98357A (DevKit)**

```
┌─────────────────────────────────────────────────────────────┐
│                         ESP32-S3                            │
│                                                             │
│  GPIO14 ──BCLK──┐                                          │
│  GPIO15 ──LRC───┤──► MAX98357A ──► 4Ω/3W Lautsprecher     │
│  GPIO16 ──DOUT──┘                                          │
│  GPIO17 ──SD────► (AMP Enable, aktiv HIGH)                  │
│                                                             │
│  GPIO48 ────────► WS2812 RGB-LED (DIN)                      │
│                                                             │
│  GPIO4  ────────◄ Potentiometer (Wiper, ADC1_CH3)          │
│  3.3V ──────────► Potentiometer (VCC)                       │
│  GND ───────────► Potentiometer (GND)                       │
│                                                             │
│  GPIO11 ──MOSI──┐                                          │
│  GPIO12 ──SCK───┤                                          │
│  GPIO10 ──CS────┤──► SSD1351 RGB OLED 128×128 (SPI)        │
│  GPIO13 ──DC────┤                                          │
│  GPIO18 ──RST───┘                                          │
│                                                             │
│  GPIO0  ────────◄ BOOT/Reset-Taster (optional)             │
└─────────────────────────────────────────────────────────────┘
```

**Variante B – TAS5805M (eigene Platine)**

```
┌─────────────────────────────────────────────────────────────┐
│                         ESP32-S3                            │
│                                                             │
│  GPIO14 ──SCLK──┐                                          │
│  GPIO15 ──LRCLK─┤──► TAS5805M ──► 2× LS (Stereo)          │
│  GPIO16 ──SDIN──┘  (I²S)                                   │
│  GPIO17 ──PDN───► (Power-Down, HIGH = aktiv)               │
│  GPIO18 ◄──FAULT── (Fault-Ausgang, LOW = Fehler)           │
│  GPIO8  ──SDA───┐                                          │
│  GPIO9  ──SCL───┘──► TAS5805M (I²C 0x2C)                  │
│                                                             │
│  GPIO48 ────────► WS2812 RGB-LED extern (J5)               │
│                                                             │
│  GPIO4  ────────◄ Potentiometer (Wiper, ADC1_CH3)          │
│                                                             │
│  GPIO11 ──MOSI──┐                                          │
│  GPIO12 ──SCK───┤                                          │
│  GPIO10 ──CS────┤──► SSD1351 RGB OLED 128×128 (SPI)        │
│  GPIO5  ──DC────┤                                          │
│  GPIO6  ──RES───┤                                          │
│  GPIO7  ──BL────┘                                          │
└─────────────────────────────────────────────────────────────┘
```

### 2.2 MAX98357A Pinbelegung (Variante A)

| MAX98357A Pin | ESP32-S3 GPIO | Beschreibung           |
|---------------|---------------|------------------------|
| BCLK          | GPIO 14       | Bit-Clock              |
| LRC / WS      | GPIO 15       | Left/Right Clock (WS)  |
| DIN           | GPIO 16       | I²S Daten              |
| SD            | GPIO 17       | Shutdown (HIGH = aktiv)|
| GAIN          | GND           | 9 dB Gain              |
| VDD           | 3.3 V         | Versorgung             |
| GND           | GND           | Masse                  |

> **Gain-Optionen:** GND = 9 dB | Float = 15 dB | 3.3V = 12 dB

### 2.2b TAS5805M Pinbelegung (Variante B – eigene Platine)

| TAS5805M Signal | ESP32-S3 GPIO | Beschreibung              |
|-----------------|---------------|---------------------------|
| SCLK            | GPIO 14       | I²S Bit-Clock             |
| LRCLK           | GPIO 15       | I²S Word-Select           |
| SDIN            | GPIO 16       | I²S Daten                 |
| PDN             | GPIO 17       | Power-Down (LOW = aus)    |
| ADR/FAULT       | GPIO 18       | Fault-Ausgang (LOW = Err) |
| SDA             | GPIO 8        | I²C Daten (ADC1)          |
| SCL             | GPIO 9        | I²C Takt (ADC1)           |

> I²C-Adresse: 0x2C (ADR/FAULT-Strapping auf GND beim Start)

### 2.3 WS2812 RGB-LED

| WS2812 Pin | ESP32-S3 GPIO | Beschreibung           |
|------------|---------------|------------------------|
| DIN        | GPIO 48       | Daten (1-Wire-Protokoll)|
| VDD        | 3.3 V         | Versorgung             |
| GND        | GND           | Masse                  |

> GPIO 48 = onboard RGB auf ESP32-S3-DevKitC-1. Bei eigenem Pixel auf anderen GPIO wechseln.

### 2.4 Potentiometer (Lautstärke)

```
3.3V ──┬──[10kΩ Poti]──┬── GND
       │               │
       └──────────────►GPIO 4 (ADC1_CH3)
```

> ADC2 (GPIO 11–20) ist **nicht** nutzbar wenn WiFi aktiv ist!
> Immer ADC1 (GPIO 1–10) für analoge Eingaben verwenden.

### 2.5 PCB – Platinendesign

Die iRadio-Platine vereint alle Komponenten auf einer kompakten Leiterplatte:

| Bereich | Inhalt |
|---|---|
| Mitte | ESP32-S3-DevKitC-1 (eingesteckt) |
| Rechts | TAS5805M Class-D-Verstärker, Ausgangsinduktivitäten, Elko-Puffer |
| Rechts außen | 2× Stereo-Lautsprecherklemmen (J1/J2, J3/J4 – 10–20 W / 4–8 Ω) |
| Oben rechts | 12 V / 2 A Stromversorgung (J8/J9), LED-Statusanzeige (U7, D19) |
| Oben links | Displayanschluss J6 (SPI) + J7 (I²C) |
| Links | GPIO-Pinleisten J3/J4 (Erweiterung), WS2812-Anschluss J5 |
| Unten | Volumenpotentiometer-Anschluss J10, RGB-LED J5 |
| Montage | 5× Montagebohrungen (H1–H5) |

**Draufsicht (KiCad 3D-Render):**

![PCB Draufsicht](hardware/TOP.png)

**3D-Perspektive – Vorderseite:**

![PCB 3D Vorderseite](hardware/pict_1.png)

**3D-Perspektive – Rückseite:**

![PCB 3D Rückseite](hardware/pict_2.png)

---

## 3. Software-Architektur

### 3.1 Schichtenmodell

```
┌──────────────────────────────────────────────────┐
│              Web-Interface (LittleFS)             │  ← index.html, CSS, JS
├──────────────────────────────────────────────────┤
│           WebMgr  (ESPAsyncWebServer)             │  ← REST-API, WebSocket
├──────────────┬────────────┬───────────────────────┤
│  WiFiMgr     │ StationMgr │   DisplayMgr          │
│  (AP/STA)    │ (JSON/FS)  │   (SSD1351 SPI OLED)  │
├──────────────┴────────────┴───────────────────────┤
│   AudioPlayer          LedMgr       VolumeMgr     │
│   (ESP32-audioI2S)     (FastLED)    (ADC/smooth)  │
├──────────────────────────────────────────────────┤
│            ESP32-S3 Arduino Framework             │
└──────────────────────────────────────────────────┘
```

### 3.2 FreeRTOS Task-Aufteilung

| Task          | Core | Priorität | Funktion                             |
|---------------|------|-----------|--------------------------------------|
| `audioTask`   | 0    | 5         | `audio.loop()`, Poti-Auslesen        |
| `loop()` (AT) | 1    | 1         | WiFi, WebServer, LED, Display, Reconnect |

> Audio auf Core 0 isoliert → keine WiFi-Interrupts stören den I2S-Stream.

### 3.3 Zustandsautomat (State Machine)

```
         ┌──────────────┐
         │  INIT / Boot │
         └──────┬───────┘
                │ Lade Einstellungen (Preferences)
                ▼
         ┌──────────────┐     Timeout / kein WLAN
         │  CONNECTING  ├─────────────────────────►┌──────────┐
         └──────┬───────┘                          │  AP-MODE │
                │ Verbunden                         │(Fallback)│
                ▼                                  └────┬─────┘
         ┌──────────────┐                              │ WLAN konfig.
         │   CONNECTED  │◄─────────────────────────────┘
         └──────┬───────┘
                │ Stream starten
                ▼
         ┌──────────────┐
         │   PLAYING    │◄──┐
         └──────┬───────┘   │ Reconnect
                │ Fehler     │
                ▼           │
         ┌──────────────┐   │
         │    ERROR     ├───┘
         └──────────────┘
```

---

## 4. WiFi-Management

### 4.1 Ersteinrichtung

1. Gerät startet ohne gespeicherte Zugangsdaten
2. Access Point wird geöffnet: **`iRadio-Setup`** (Passwort: `iRadio123`)
3. Nutzer verbindet sich mit AP, öffnet `http://192.168.4.1`
4. Im Webinterface: WLAN-Netzwerk und Passwort eingeben
5. ESP32 speichert Daten (Preferences) und versucht zu verbinden
6. Bei Erfolg: WLAN-Client-Modus aktiv, IP via DHCP

### 4.2 Normalbetrieb

- Gespeicherte Zugangsdaten → Verbindung mit Timeout (15 s)
- Bei Erfolg: STA-Modus, Web-Interface unter zugewiesener IP erreichbar

### 4.3 Fallback AP

- Bei fehlgeschlagener WLAN-Verbindung → AP-Modus aktivieren
- AP läuft parallel zu weiterem Verbindungsversuch
- Nutzer kann neue Zugangsdaten eingeben

### 4.4 AP + STA Parallel (optional)

```cpp
WiFi.mode(WIFI_AP_STA);  // Beide Modi gleichzeitig aktiv
```

---

## 5. Audio-System

### 5.1 Bibliothek

**ESP32-audioI2S** (schreiber-ian) – unterstützt:
- MP3, AAC, FLAC, WAV, OGG, OPUS
- HTTP / HTTPS Streams
- ICY-Metadaten (Stationsname, Songtitel)
- Automatisches Reconnect

### 5.2 Lautstärke

- Potentiometer → 12-Bit ADC (0–4095)
- Moving-Average-Filter (16 Samples) gegen Rauschen
- Mapping: ADC → 0–21 (Audio-Library Skala)
- Hysterese ±15 ADC-Ticks → kein Flackern

### 5.3 ICY-Metadaten

Die Audio-Library liefert Callback `audio_showstation()` und `audio_showstreamtitle()`.  
Diese Daten werden per WebSocket an verbundene Browser gesendet.

---

## 6. Senderverwaltung

### 6.1 Speicherformat (`/stations.json`)

```json
{
  "stations": [
    { "id": 1, "name": "Bayern 3",        "url": "https://...", "genre": "Pop" },
    { "id": 2, "name": "Deutschlandfunk", "url": "https://...", "genre": "Info" }
  ],
  "current": 0
}
```

### 6.2 Funktionen

| Funktion         | API-Endpoint         | Beschreibung                    |
|------------------|---------------------|---------------------------------|
| Sender spielen   | `GET /api/play/{id}` | Startet Stream                  |
| Nächster Sender  | `GET /api/next`      | Nächster in Liste               |
| Vorheriger Sender| `GET /api/prev`      | Vorheriger in Liste             |
| Stop             | `GET /api/stop`      | Stream pausieren                |
| Liste holen      | `GET /api/stations`  | JSON-Liste                      |
| Sender hinzufügen| `POST /api/stations` | JSON-Body: name, url, genre     |
| Sender löschen   | `DELETE /api/stations/{id}` | Sender entfernen        |
| Status           | `GET /api/status`    | Aktueller Zustand, Metadaten    |

---

## 7. LED-Statusanzeige (WS2812)

| Farbe                    | Bedeutung                   |
|--------------------------|-----------------------------|
| 🔴 Rot, Pulsieren         | Fehler / kein Internet      |
| 🟡 Gelb, Pulsieren        | WLAN-Verbindungsaufbau      |
| 🔵 Blau, Pulsieren        | AP-Modus aktiv              |
| 🟢 Grün, Dauerlicht       | Spielt                      |
| 🟣 Lila, Pulsieren        | Buffering / Reconnect       |
| ⚪ Weiß, kurz             | Boot / Init                  |
| 💜 Cyan, Dauerlicht       | Verbunden, gestoppt         |

---

## 8. Display (SSD1351 RGB OLED)

### 8.1 Hardware

| Parameter     | Wert                          |
|---------------|-------------------------------|
| Controller    | SSD1351                       |
| Auflösung    | 128 × 128 px                  |
| Farben        | 65.536 (16 Bit RGB565)        |
| Interface     | Hardware-SPI, 20 MHz          |
| Bibliothek    | Adafruit_SSD1351 + Adafruit_GFX |

**SPI-Pinbelegung:**

| Signal | GPIO | Beschreibung    |
|--------|------|-----------------|
| MOSI   | 11   | DIN (Daten)     |
| SCK    | 12   | CLK (Takt)      |
| CS     | 10   | Chip-Select     |
| DC     | 13   | Data/Command    |
| RST    | 18   | Reset           |

### 8.2 Layout – Normal-Betrieb

```
┌───────────────────────────────┐  y=0
│ [ch]  iRadio       [WiFi●]  │  Header: Kanalindex, Titel (Orange), WiFi-Icon
├───────────────────────────────┤  y=21
│ Sendername (Lauftext)        │  Cyan
│                              │
│ ICY-Songtitel (2 Zeilen)     │  Weiß
├───────────────────────────────┤  y=80
│ Vol: ██████░░░  [▶|■]        │  Grüner Balken + Play/Stop-Icon
│                              │
│ 192.168.1.42     ▁▃▅▇█      │  IP + Qualitätsbalken (Bitrate 5-stufig)
└───────────────────────────────┘  y=128
```

### 8.3 Layout – AP-Modus (Ersteinrichtung)

```
┌───────────────────────────────┐  y=0
│       iRadio       [~~~~]   │  WiFi-Icon grau (kein Netz)
├───────────────────────────────┤  y=21
│                              │
│       SETUP MODE             │  Orange, TextSize 2
│                              │
├───────────────────────────────┤  y=53
│ SSID:                        │  Hellgrau
│ iRadio-Setup                 │  Cyan
│ PW:                          │  Hellgrau
│ iRadio123                    │  Cyan
│ IP:                          │  Hellgrau
│ 192.168.4.1                  │  Weiß
└───────────────────────────────┘  y=128
```

### 8.4 Render-Strategie

| Trigger                  | Render-Art      | Debounce |
|--------------------------|-----------------|----------|
| WiFi-Status, AP-Modus    | Vollrender      | 80 ms    |
| Stream PLAYING           | Vollrender      | 400 ms   |
| Lautstärke, Bitrate      | Teilrender (Vol-Zeile) | 80 ms |
| Sendername (Lauftext)    | Teilrender (Station-Zeile) | 0 ms |
| ICY-Metadaten            | Teilrender (Meta-Bereich) | 400 ms |

---

## 9. Web-Interface

### 9.1 Design-Prinzipien

- **Selbst gehostet** (LittleFS → kein CDN nötig → funktioniert auch im AP-Modus)
- Dark Theme, glassmorphism Akzente
- Vollständig **responsiv** (Mobile First)
- **WebSocket** für Echtzeit-Status (Metadaten, Lautstärke)

### 9.2 Seiten / Bereiche

```
┌─────────────────────────────────┐
│  🎵 iRadio              [WiFi●] │  ← Header + Status
├─────────────────────────────────┤
│  ▶ Now Playing                  │
│  Bayern 3 – "Song Title"        │  ← Player-Bereich
│  ████████████░░░░  Vol: 75%     │  ← Volume-Slider
│  [◀ Prev]  [■ Stop]  [Next ▶]  │  ← Controls
├─────────────────────────────────┤
│  📻 Sender                      │
│  ┌─────────────────────────┐    │
│  │ Bayern 3  (Pop)    [▶] [✕]│   │  ← Station-Cards
│  │ SWR3      (Pop)    [▶] [✕]│   │
│  └─────────────────────────┘    │
│  [+ Sender hinzufügen]          │
├─────────────────────────────────┤
│  ⚙ Einstellungen               │
│  WLAN: SSID / Passwort          │  ← WiFi-Config
│  [Speichern]  [AP zurücksetzen] │
└─────────────────────────────────┘
```

---

## 10. Pin-Übersicht (Zusammenfassung)

| GPIO | Funktion          | Richtung | Anmerkung                          |
|------|-------------------|----------|------------------------------------|
| 4    | Potentiometer     | IN (ADC) | ADC1_CH3 – WiFi-sicher             |
| 10   | Display CS        | OUT      | SSD1351 SPI Chip-Select            |
| 11   | Display MOSI      | OUT      | SSD1351 SPI Daten (DIN)            |
| 12   | Display SCK       | OUT      | SSD1351 SPI Takt (CLK)             |
| 13   | Display DC        | OUT      | SSD1351 Data/Command               |
| 14   | I2S BCLK          | OUT      | MAX98357A                          |
| 15   | I2S LRC/WS        | OUT      | MAX98357A                          |
| 16   | I2S DOUT          | OUT      | MAX98357A                          |
| 17   | AMP Shutdown      | OUT      | HIGH = aktiv                       |
| 18   | Display RST       | OUT      | SSD1351 Reset                      |
| 48   | WS2812 LED        | OUT      | Onboard LED DevKitC-1              |
| 0    | BOOT-Taster       | IN       | Reset/Config optional              |

---

## 11. Bibliotheken

| Bibliothek                   | Version  | Zweck                          |
|------------------------------|----------|--------------------------------|
| ESP32-audioI2S (schreiber)   | ≥ 2.0    | MP3/AAC I2S-Streaming          |
| FastLED                      | ≥ 3.6    | WS2812 RGB-LED                 |
| ArduinoJson                  | ≥ 7.0    | JSON-Parsing (Senderliste)     |
| ESPAsyncWebServer            | ≥ 1.2    | Async HTTP + WebSocket         |
| AsyncTCP                     | ≥ 1.1    | Basis für ESPAsyncWebServer    |
| Adafruit_SSD1351             | ≥ 1.2    | SSD1351 RGB OLED Treiber       |
| Adafruit_GFX                 | ≥ 1.11   | Grafikprimitiven fürs Display  |
| LittleFS                     | Built-in | Dateisystem für Web-Assets     |
| Preferences                  | Built-in | WiFi-Credentials persistent    |

---

## 12. Erweiterungen (Roadmap)

| Feature              | Aufwand | Beschreibung                             |
|----------------------|---------|------------------------------------------|
| Tasten-Navigation    | gering  | Prev/Next/Vol per Taster (BTN_PIN GPIO 0) |
| OTA-Update           | mittel  | Firmware-Update über Web-Interface      |
| Sleep-Timer          | gering  | Auto-Stop nach X Minuten               |
| Equalizer            | mittel  | Basis-EQ über Audio-Library             |
| Last.fm Scrobbling   | hoch    | Songdaten senden                        |
| MQTT-Integration     | mittel  | Smarthome-Anbindung                     |

---

## 13. Build-Anleitung

```bash
# 1. PlatformIO installieren (VS Code Extension: platformio.platformio-ide)

# 2. Abhängigkeiten installieren (automatisch via platformio.ini)

# 3. Filesystem-Image bauen und flashen
pio run --target uploadfs   # LittleFS mit Web-Assets flashen

# 4. Firmware bauen und flashen
pio run --target upload

# 5. Serieller Monitor
pio device monitor --baud 115200
```

---

## 14. Sicherheitshinweise

- AP-Passwort vor Produktion ändern (in `config.h`)
- Web-Interface optional mit HTTP Basic Auth absichern
- HTTPS für Streams bevorzugen (ESP32-S3 hat genug RAM für TLS)
- Keine Passwörter im Klartext im Quellcode (→ Preferences)

---

## 15. Versionsverwaltung

### 15.1 Version-Definition

Die Firmware-Version ist **einzig** in `src/config.h` definiert:

```cpp
#define FW_VERSION  "1.3.0"   // MAJOR.MINOR.PATCH (SemVer)
```

Sie wird:
- beim Boot auf dem Serial-Monitor ausgegeben: `=== iRadio v1.1.0 ===`
- von `WebMgr::buildStatusJson()` im Feld `"version"` der REST-API `GET /api/status` ausgeliefert
- als Badge in der `README.md` referenziert

### 15.2 Semantic Versioning

| Änderungstyp | Bump | Beispiel |
|---|---|---|
| Bugfix ohne API-Änderung | PATCH | 1.1.0 → 1.1.1 |
| Neue Funktion, abwärtskompatibel | MINOR | 1.1.0 → 1.2.0 |
| Brechende API- oder Hardware-Änderung | MAJOR | 1.1.0 → 2.0.0 |

### 15.3 Release-Prozess

```
1. src/config.h  → FW_VERSION erhöhen
2. README.md     → Badge + Changelog-Eintrag (Abschnitt "Changelog")
3. KONZEPT.md    → Versionsnummer in der Fußzeile anpassen
4. Git-Commit    → git commit -am "Release v1.x.x"
5. Git-Tag       → git tag v1.x.x
6. Flash         → upload + uploadfs (komplett)
```

> Der Changelog wird **ausschließlich in `README.md`** gepflegt.

---

*Konzept v1.5 – iRadio ESP32-S3 Projekt*

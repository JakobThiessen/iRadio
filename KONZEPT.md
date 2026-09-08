# iRadio – Konzept & Architektur

> ESP32-S3 Internetradio mit I²S-Verstärker, WS2812-LED, Potentiometer-Lautstärke,
> AccessPoint-Konfiguration und modernem Web-Interface.
>
> **Ab v3.0.0 ausschließlich für die eigene iRadio-Platine mit TAS5805MPWPR** – der frühere
> MAX98357A-DevKit-Pfad (Environment `esp32s3` alter Zählung) wurde vollständig entfernt.
> PlatformIO-Environments: `esp32s3` (Standard) und `esp32s3_ota` (OTA-Variante).

---

## 1. Projektübersicht

| Merkmal              | Beschreibung                                           |
|----------------------|--------------------------------------------------------|
| Mikrocontroller      | ESP32-S3 (Xtensa LX7 Dual-Core, 240 MHz)              |
| Audio-Verstärker     | TAS5805MPWPR (Stereo, Class-D, I²S + I²C)             |
| Lautsprecher         | 2× 4–8 Ω / 10–20 W (eigene Platine)                   |
| Lautstärke           | Potentiometer → ADC1 (WiFi-sicher)                    |
| Statusanzeige        | WS2812 RGB-LED (6× Pixel extern, GPIO 46)            |
| Display              | 1,5" RGB OLED SSD1351, 128×128 px, SPI (Hardware-SPI)  |
| Konfiguration        | AccessPoint + Webinterface, Fallback-AP                |
| Firmware             | Arduino Framework via PlatformIO                       |
| Dateisystem          | LittleFS (Senderliste, EQ-Profile, Web-Assets)         |

---

## 2. Hardware

### 2.1 Blockdiagramm

**TAS5805M (eigene Platine)**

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
│  GPIO9  ──SCL───┘──► TAS5805M (I²C 0x2F)                  │
│                                                             │
│  GPIO46 ────────► WS2812 RGB-LED-Streifen extern (J5), 6× Pixel      │
│                     (Index 0-4 = Kanal-Anzeige, Index 5 = Status)    │
│                                                             │
│  GPIO4  ────────◄ Potentiometer (Wiper, ADC1_CH3)          │
│                                                             │
│  GPIO1  ◄──────── Taster "leiser" (Pull-Up)                │
│  GPIO2  ◄──────── Taster "lauter" (Pull-Up)                │
│                                                             │
│  GPIO11 ──MOSI──┐                                          │
│  GPIO12 ──SCK───┤                                          │
│  GPIO10 ──CS────┤──► SSD1351 RGB OLED 128×128 (SPI)        │
│  GPIO5  ──DC────┤                                          │
│  GPIO6  ──RES───┤                                          │
│  GPIO7  ──BL────┘                                          │
└─────────────────────────────────────────────────────────────┘
```

### 2.2 TAS5805M Pinbelegung (eigene Platine)

| TAS5805M Signal | ESP32-S3 GPIO | Beschreibung              |
|-----------------|---------------|---------------------------|
| SCLK            | GPIO 14       | I²S Bit-Clock             |
| LRCLK           | GPIO 15       | I²S Word-Select           |
| SDIN            | GPIO 16       | I²S Daten                 |
| PDN             | GPIO 17       | Power-Down (LOW = aus)    |
| ADR/FAULT       | GPIO 18       | Fault-Ausgang (LOW = Err) |
| SDA             | GPIO 8        | I²C Daten (ADC1)          |
| SCL             | GPIO 9        | I²C Takt (ADC1)           |

> I²C-Adresse: 0x2F (ADR/FAULT wird beim Power-Up als mehrstufiger Spannungsteiler-Wahlschalter
> gesampelt; siehe Changelog v2.0.1 für Details zur Adress-Korrektur von 0x2C auf 0x2F).

### 2.3 WS2812 RGB-LED-Streifen (6 Pixel)

| WS2812 Pin | ESP32-S3 GPIO | Beschreibung           |
|------------|---------------|------------------------|
| DIN        | GPIO 46       | Daten (1-Wire-Protokoll)|
| VDD        | 3.3 V         | Versorgung             |
| GND        | GND           | Masse                  |

> 6 Pixel in Reihe: Index 0–4 zeigen den aktiven Kanal (erste 5 Sender der Liste)
> in einer je Kanal einstellbaren Farbe (Web → Settings), Index 5 (letzter Pixel)
> zeigt weiterhin den Gerätestatus (Boot/Connecting/Playing/Stopped/Buffering/Error).

### 2.4 Lautstärke-Taster (extern)

| Taster | ESP32-S3 GPIO | Beschreibung                     |
|--------|---------------|----------------------------------|
| Leiser | GPIO 1        | Gegen GND, interner Pull-Up      |
| Lauter | GPIO 2        | Gegen GND, interner Pull-Up      |

> Software-Entprellung + Auto-Repeat bei gehaltener Taste (`handleVolumeButtons()` in `main.cpp`).

### 2.5 Taster-Board (Kanal-Direktwahl + Play/Stop)

| Taster       | ESP32-S3 GPIO | Beschreibung                              |
|--------------|---------------|-------------------------------------------|
| Play/Stop    | GPIO 38       | Gegen GND, interner Pull-Up               |
| Kanal 1 (CH1)| GPIO 37       | Sender-Index 0 direkt abspielen           |
| Kanal 2 (CH2)| GPIO 36       | Sender-Index 1 direkt abspielen           |
| Kanal 3 (CH3)| GPIO 35       | Sender-Index 2 direkt abspielen           |
| Kanal 4 (CH4)| GPIO 45       | Sender-Index 3 direkt abspielen           |
| Kanal 5 (CH5)| GPIO 48       | Sender-Index 4 direkt abspielen           |

> Einmalig auslösen pro Tastendruck (kein Auto-Repeat). Play/Stop togglet: läuft → Stop,
> gestoppt/Fehler → aktuellen Sender spielen. CH1–CH5 springen direkt auf Sender-Index 0–4
> (`handleStationButtons()` in `main.cpp`).

### 2.5 Potentiometer (Lautstärke)

```
3.3V ──┬──[10kΩ Poti]──┬── GND
       │               │
       └──────────────►GPIO 4 (ADC1_CH3)
```

> ADC2 (GPIO 11–20) ist **nicht** nutzbar wenn WiFi aktiv ist!
> Immer ADC1 (GPIO 1–10) für analoge Eingaben verwenden.

### 2.6 PCB – Platinendesign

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

### 4.5 Geräte-Discovery (Fallback zu mDNS)

`http://iradio.local` (mDNS/Bonjour, `WiFiMgr` via `MDNS.begin()`) ist der Standardweg,
funktioniert aber nicht auf jeder Plattform zuverlässig – vor allem Android-Browser lösen
`.local`-Hostnamen mangels System-mDNS für Apps meist nicht auf. iOS/macOS (natives Bonjour)
und Windows sind in der Regel unproblematisch.

Als Fallback antwortet `DiscoveryMgr` (`src/DiscoveryMgr.h/.cpp`) auf einen UDP-Broadcast –
ähnlich der Discovery bei Tasmota/Shelly-Geräten:

| Parameter | Wert |
|---|---|
| Port | `4210` (`DISCOVERY_PORT`) |
| Anfrage | UDP-Broadcast/-Unicast mit Payload `IRADIO_DISCOVER` (`DISCOVERY_MAGIC`) |
| Antwort | Unicast JSON: `{"name","host","ip","mac","version"}` |
| Aktiv seit | `discoveryMgr.begin()` in `main.cpp` (parallel zu `WiFiMgr`, sowohl STA- als auch AP-Modus) |

Passende Discovery-Clients liegen unter `tools/` (`find_iradio.ps1` für Windows ohne
Zusatzsoftware, `find_iradio.py` für Windows/macOS/Linux/Android via Termux). Broadcasts
werden von Routern nicht über Subnetz-/Gastnetz-Grenzen hinweg weitergeleitet – Client und
Gerät müssen im selben WLAN/Subnetz sein.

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
| 8    | I2C SDA           | I/O      | TAS5805M Steuerung                 |
| 9    | I2C SCL           | OUT      | TAS5805M Steuerung                 |
| 10   | Display CS        | OUT      | SSD1351 SPI Chip-Select            |
| 11   | Display MOSI      | OUT      | SSD1351 SPI Daten (DIN)            |
| 12   | Display SCK       | OUT      | SSD1351 SPI Takt (CLK)             |
| 5    | Display DC        | OUT      | SSD1351 Data/Command               |
| 6    | Display RES       | OUT      | SSD1351 Reset                      |
| 7    | Display BL        | OUT      | SSD1351 Backlight                  |
| 14   | I2S SCLK/BCLK     | OUT      | TAS5805M                           |
| 15   | I2S LRCLK/WS      | OUT      | TAS5805M                           |
| 16   | I2S SDIN/DOUT     | OUT      | TAS5805M                           |
| 17   | AMP PDN           | OUT      | Power-Down (HIGH = aktiv)          |
| 18   | AMP FAULT         | IN       | Fault-Ausgang (LOW = Fehler)       |
| 48   | WS2812 LED        | OUT      | Extern (J5)                        |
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
| Sleep-Timer          | gering  | Auto-Stop nach X Minuten                  |
| OTA-Update           | mittel  | Firmware-Update über Web-Interface      |
| Sleep-Timer          | gering  | Auto-Stop nach X Minuten               |
| Equalizer            | mittel  | Basis-EQ über Audio-Library             |
| Last.fm Scrobbling   | hoch    | Songdaten senden                        |
| MQTT-Integration     | mittel  | Smarthome-Anbindung                     |

### 12.1 Music Assistant / Home Assistant Integration (Analyse 2026-08-16)

Vorbild: Louder-ESP32 (sonocotta.com, ESPHome-basiert, gleiche TAS5805M-DAC-
Familie). Übertragung auf iRadios eigene Firmware in vier Phasen, aufsteigender
Aufwand:

1. **Generic-URL-Play-Endpoint** (gering) – `AudioPlayer::play(url)` existiert
   bereits, fehlt nur als REST-Route (`/api/play/url`) unabhängig von
   `StationMgr`-Index.
2. **DLNA/UPnP-Renderer** (mittel) – SSDP-Responder + minimaler
   AVTransport/RenderingControl-SOAP-Handler. Music Assistant erkennt iRadio
   dann als nativen Player-Provider, **ganz ohne Home Assistant**.
3. **Metadaten-/Lautstärke-Rücksync** (mittel) – Cover/Titel von MA aufs
   OLED-Display, TAS5805M-HW-Lautstärke mit MA-UI abgleichen.
4. **Snapcast-Client** (hoch) – echtes sample-genaues Multiroom-Sync;
   eigenes TCP-Binärprotokoll + PCM/FLAC/Opus-Dekodierung **parallel** zur
   bestehenden ESP32-audioI2S-HTTP-Pipeline, Clock-Sync/Drift-Korrektur.

**Abwägung (alle vier Phasen, vorausgesetzt alles funktioniert):**
- Vorteil: volle Streaming-Quellenvielfalt via MA (Spotify/Tidal/TTS/etc.)
  ohne eigene Entwicklung, sample-genaues Multiroom, Smarthome-Automationen
  (Ansagen, Ducking), eigene Alleinstellungsmerkmale (15-Band-HW-EQ, Display,
  Taster) bleiben als Vorteil gegenüber generischen Snapclients erhalten.
- Nachteil: deutlich mehr Wartungsfläche (SSDP/SOAP/MQTT/Snapcast-Protokoll
  parallel zur bestehenden Audio-Pipeline auf isoliertem Core-0-Task),
  erhöhtes Stotter-Risiko durch zusätzliche Netzwerklast auf Core 1, zweite
  parallele Audio-Engine (Phase 4) verkompliziert den Zustandsautomat
  (Kanaltasten vs. aktive Snapcast-Sync), größere Angriffsfläche
  (UDP-Multicast/SOAP-Parsing), Abhängigkeit von dauerhaft laufendem
  MA-Server für den vollen Nutzen von Phase 3/4.
- Empfehlung: Phasen 1–3 haben gutes Aufwand/Nutzen-Verhältnis und gefährden
  die bestehende Radio-Funktion nicht. Phase 4 (Snapcast) nur angehen, wenn
  echtes synchrones Multiroom-Audio ein tatsächlich gewünschtes Feature ist.
- **Hinweis:** Sollte der ESP32-S31 (Dual-Core RISC-V, WiFi6 + BT5.4 LE Audio
  + Bluetooth Classic + Ethernet in einem Chip) verfügbar/ausgereift sein,
  könnte ein Board-Wechsel mehr Rechen-/Netzwerk-Headroom für Phase 4
  (Snapcast) bringen – dann ggf. Funktionsumfang erneut aufstocken.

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

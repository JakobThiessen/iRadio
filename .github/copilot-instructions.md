# iRadio – Copilot Instructions

Diese Datei wird bei jeder Copilot-Interaktion im iRadio-Workspace automatisch geladen und steuert das Verhalten von GitHub Copilot.

---

## Projektüberblick

**iRadio** ist ein ESP32-S3-basiertes Internetradio (eigene Platine) mit:
- **Audio:** TAS5805MPWPR I²S/I²C-Verstärker (Class-D Stereo, 10–20 W / 4–8 Ω), 15-Band Hardware-EQ
- **LED:** WS2812 RGB extern (J5)
- **Display:** 1,5" RGB OLED SSD1351, 128×128 px, Hardware-SPI
- **Lautstärke:** Potentiometer an ADC1 (GPIO 4) oder Web-Steuerung
- **Web-Interface:** ESPAsyncWebServer + WebSocket, selbst gehostet via LittleFS, Bottom-Tabbar (Home/Expert/Settings/Info), inkl. Offline-Demo-Modus
- **Framework:** Arduino via PlatformIO, ESP-IDF unter der Haube

---

## Verzeichnisstruktur

```
iRadio/
├── .github/
│   └── copilot-instructions.md ← Diese Datei (immer aktiv)
├── platformio.ini          ← Build-Konfiguration, Bibliotheken
├── README.md               ← Kurzreferenz, Pinbelegung, Workflows
├── KONZEPT.md              ← Vollständige Architektur-Dokumentation
├── src/
│   ├── config.h            ← Firmware-Version + alle Pin/Konstanten-Definitionen
│   ├── main.cpp            ← Setup, Loop, FreeRTOS-Task, Callback-Verkabelung
│   ├── AudioPlayer.cpp/h   ← ESP32-audioI2S Wrapper, TAS5805M-Steuerung, 15-Band-HW-EQ
│   ├── DebugLog.cpp/h      ← Ringpuffer-Debug-Log (/debug), NVS-Enable/Disable
│   ├── DisplayMgr.cpp/h    ← SSD1351 Rendering, Teilrender, Debounce
│   ├── EQProfileMgr.cpp/h  ← Eigene 15-Band-EQ-Profile (LittleFS JSON), CRUD
│   ├── LedMgr.cpp/h        ← WS2812 Zustandsautomat via FastLED
│   ├── StationMgr.cpp/h    ← Senderliste (LittleFS JSON), CRUD
│   ├── VolumeMgr.cpp/h     ← ADC-Lautstärke, Moving-Average, NVS
│   ├── WebMgr.cpp/h        ← REST-API, WebSocket, Datei-Serving
│   ├── WiFiMgr.cpp/h       ← STA/AP-Modus, mDNS, Credentials (NVS)
└── data/
    ├── index.html          ← Web-UI (Bottom-Tabbar Home/Expert/Settings/Info, Offline-Demo-Modus)
    ├── index.html.gz       ← Komprimierte Version (bevorzugt ausgeliefert)
    └── stations.json       ← Senderliste
```

---

## Versionsverwaltung

### Aktuelle Firmware-Version

Die Firmware-Version ist **ausschließlich** in `src/config.h` definiert:

```cpp
#define FW_VERSION  "1.3.0"   // MAJOR.MINOR.PATCH
```

Sie wird bei Boot auf dem Serial-Monitor ausgegeben und kann über die REST-API abgefragt werden.

### Semantic Versioning (SemVer)

| Änderungstyp | Bump | Beispiel |
|---|---|---|
| Bugfix, kein API-Bruch | PATCH | 1.1.0 → 1.1.1 |
| Neue Funktion, abwärtskompatibel | MINOR | 1.1.0 → 1.2.0 |
| Brechende API/Hardware-Änderung | MAJOR | 1.1.0 → 2.0.0 |

### Pflichtschritte bei jedem Release

1. `FW_VERSION` in `src/config.h` erhöhen
2. `README.md` – Badge (`img.shields.io`) + Changelog-Eintrag (Abschnitt **Changelog**) aktualisieren
3. Git-Tag setzen: `git tag v1.x.x`

> **Changelog nur in `README.md`** – nicht in `KONZEPT.md`.

### Version in der REST-API

`GET /api/status` liefert das Feld `"version": "1.3.0"` – wird von `WebMgr::buildStatusJson()` befüllt.

---

## Coding-Konventionen

### Allgemein

- **Sprache:** C++17, Arduino-Framework-Stil
- **Kommentare:** Deutsch (entsprechend bestehender Codebasis)
- **Klassen:** Jede in eigenem `.h`/`.cpp`-Paar, kein Header-only außer `config.h`
- **Namensgebung:** `camelCase` für Methoden, `UPPER_SNAKE_CASE` für `#define`-Konstanten
- **Keine `delay()` im Loop** – stattdessen `millis()`-basierte Debounce-Muster

### Wichtige Hardware-Constraints

| Constraint | Begründung |
|---|---|
| **Kein ADC2 (GPIO 11–20) wenn WiFi aktiv** | ADC2 ist intern mit dem WiFi-Subsystem verschränkt |
| **Audio auf Core 0** | Isoliert den I2S-Stream von WiFi-Interrupts auf Core 1 |
| **I2S-Pegel: 3,3 V** | TAS5805M akzeptiert 3,3 V I2S direkt, kein Pegelwandler |
| **LittleFS statt SPIFFS** | SPIFFS ist deprecated; LittleFS für Web-Assets und JSON |
| **Upload: nativer USB (COM7)** | Nur der native USB-Port des ESP32-S3 unterstützt esptool-Upload |

### Callback-Muster

Alle Manager verwenden Lambda-Callbacks, die in `main.cpp` verdrahtet werden:

```cpp
audioPlayer.onStateChange([](PlayState state) { ... });
audioPlayer.onMetaTitle([](const String& title) { ... });
```

Callbacks **nicht** innerhalb von ISRs oder dem Audio-Task aufrufen, der auf Core 0 läuft – sie greifen auf Core-1-Objekte zu.

### NVS-Persistenz

Persistente Einstellungen (WiFi-Credentials, Lautstärke, letzter Sender) werden über `Preferences` im NVS-Namespace `"iradio"` gespeichert. Schlüssel sind in `config.h` als `NVS_*`-Defines dokumentiert.

---

## Build & Upload (Kurzreferenz für Copilot)

| Aktion | Befehl |
|---|---|
| Firmware bauen | `platformio run` |
| Firmware uploaden | `platformio run --target upload --upload-port COM7` |
| Filesystem-Image flashen | `platformio run --target uploadfs --upload-port COM7` |
| Serial-Monitor | `platformio device monitor --baud 115200` |
| OTA-Variante bauen | `platformio run -e esp32s3_ota` |

> Board muss vor dem Upload **manuell in den Bootloader-Modus** versetzt werden (BOOT + RESET). Nach dem Upload normalen RESET drücken.

### index.html komprimieren (nach HTML-Änderungen)

```powershell
$bytes = [System.IO.File]::ReadAllBytes("D:\Proj\iRadio\data\index.html")
$ms    = New-Object System.IO.MemoryStream
$gz    = New-Object System.IO.Compression.GZipStream($ms, [System.IO.Compression.CompressionMode]::Compress)
$gz.Write($bytes, 0, $bytes.Length)
$gz.Close()
[System.IO.File]::WriteAllBytes("D:\Proj\iRadio\data\index.html.gz", $ms.ToArray())
```

---

## REST-API Übersicht

| Methode | Endpoint | Beschreibung |
|---|---|---|
| GET | `/api/status` | Status, Metadaten, Version, IP, Lautstärke |
| GET | `/api/stations` | Alle Sender als JSON |
| GET | `/api/play/{id}` | Sender nach ID abspielen |
| GET | `/api/next` | Nächster Sender |
| GET | `/api/prev` | Vorheriger Sender |
| GET | `/api/stop` | Stream stoppen |
| POST | `/api/stations` | Sender hinzufügen (JSON-Body: name, url, genre) |
| POST | `/api/stations/update` | Sender bearbeiten |
| DELETE | `/api/stations/{id}` | Sender löschen |
| POST | `/api/wifi` | WLAN-Credentials setzen |
| POST | `/api/wifi/reset` | AP-Reset (WLAN-Daten löschen) |
| POST | `/api/volume` | Lautstärke setzen (0–100) |
| GET/POST | `/api/eq15` | 15-Band Hardware-EQ (±15 dB, TAS5805M) |
| GET | `/api/eq/profiles` | Eigene EQ-Profile auflisten |
| POST | `/api/eq/profiles` | EQ-Profil speichern |
| POST | `/api/eq/profiles/update` | EQ-Profil bearbeiten |
| DELETE | `/api/eq/profiles/{id}` | EQ-Profil löschen |
| GET/POST | `/api/debug/enabled` | Debug-Logging an/aus (NVS-persistiert) |
| GET | `/api/export` | Backup (Sender, EQ, Debug-Status) als JSON |
| POST | `/api/import` | Backup wiederherstellen |
| POST | `/api/ota` | Firmware-Update (OTA) |
| POST | `/api/ota/fs` | Filesystem-Update (OTA) |

WebSocket: `ws://iradio.local/ws` – sendet JSON bei Statusänderungen.

---

## LED-Zustände

| `LedState` | Farbe | Muster | Bedeutung |
|---|---|---|---|
| `BOOT` | Weiß | Einmalig | Boot/Init |
| `CONNECTING` | Gelb | Pulsieren | WLAN-Verbindungsaufbau |
| `AP_MODE` | Blau | Pulsieren | AP-Modus aktiv |
| `PLAYING` | Grün | Dauerlicht | Stream aktiv |
| `STOPPED` | Cyan | Dauerlicht | Verbunden, gestoppt |
| `BUFFERING` | Lila | Pulsieren | Buffering / Reconnect |
| `ERROR` | Rot | Pulsieren | Fehler / kein Internet |

---

## Typische Entwicklungs-Workflows

### Neue Funktion hinzufügen

1. Feature in eigenem Manager-Modul implementieren (`.h`/`.cpp`)
2. Callback in `main.cpp` verdrahten
3. REST-Endpoint in `WebMgr.cpp` ergänzen
4. Web-UI in `data/index.html` anpassen, GZ neu erzeugen
5. MINOR-Version erhöhen, Changelog-Eintrag schreiben
6. Build + Upload + Filesystem-Upload

### Senderliste bearbeiten

- Direkt über Web-UI: `http://iradio.local` → kein Flashen nötig
- Via `data/stations.json` bearbeiten → `uploadfs` ausführen

### Display-Layout anpassen

- `DisplayMgr.cpp`: Render-Methoden sind nach Bereich aufgeteilt
- Teilrender-Trigger in `DisplayMgr.h` prüfen (Debounce-Zeiten)
- `DISPLAY_ENABLED false` in `config.h` zum Deaktivieren (z. B. ohne Display testen)

---

## Roadmap / Bekannte TODOs

| Feature | Priorität | Status |
|---|---|---|
| Taster-Navigation (CH1-CH5, Play/Stop) | gering | erledigt |
| OTA-Update über Web-Interface | mittel | erledigt |
| Sleep-Timer | gering | offen |
| Basis-Equalizer (Audio-Library) | mittel | offen |
| MQTT-Integration | mittel | offen |

---

## Sicherheitshinweise

- `AP_PASSWORD` und `AP_SSID` in `config.h` vor Produktion ändern
- HTTPS-Streams bevorzugen (ESP32-S3 hat genug RAM für TLS)
- WiFi-Passwörter nur in NVS speichern, **nie im Quellcode hardcoden**
- Web-Interface bei Bedarf mit HTTP Basic Auth absichern (WebMgr)

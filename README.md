<p align="center">
  <img src="doc/icon.svg" alt="iRadio Icon" width="180"/>
</p>

# iRadio – ESP32-S3 Internet Radio

<p align="center">
  <a href="https://x.com/JakobThiessen"><img src="https://img.shields.io/badge/X-Follow-000000?style=for-the-badge&logo=x&logoColor=white" alt="X"></a>
  <a href="https://www.linkedin.com/in/jakob-thie%C3%9Fen-06369038a"><img src="https://img.shields.io/badge/LinkedIn-Profile-blue?style=for-the-badge" alt="LinkedIn"></a>
  <a href="https://github.com/JakobThiessen/iRadio/releases/latest"><img src="https://img.shields.io/github/v/release/JakobThiessen/iRadio?sort=semver&label=release&style=for-the-badge" alt="Release"></a>
  <a href="https://github.com/JakobThiessen/iRadio/releases"><img src="https://img.shields.io/github/downloads/JakobThiessen/iRadio/total?style=for-the-badge" alt="Downloads"></a>
  <a href="https://github.com/JakobThiessen/iRadio"><img src="https://img.shields.io/endpoint?url=https%3A%2F%2Fraw.githubusercontent.com%2FJakobThiessen%2FiRadio%2Ftraffic-data%2Fbadge-clones.json&style=for-the-badge" alt="Clones"></a>
  <a href="https://github.com/JakobThiessen/iRadio/commits/main"><img src="https://img.shields.io/github/last-commit/JakobThiessen/iRadio?style=for-the-badge" alt="Last commit"></a>
  <a href="https://github.com/JakobThiessen/iRadio/stargazers"><img src="https://img.shields.io/github/stars/JakobThiessen/iRadio?style=for-the-badge" alt="Stars"></a>
  <a href="https://github.com/JakobThiessen/iRadio/issues"><img src="https://img.shields.io/github/issues/JakobThiessen/iRadio?style=for-the-badge" alt="Issues"></a>
  <img src="https://img.shields.io/badge/Platform-ESP32--S3-green?style=for-the-badge" alt="Platform ESP32-S3">
  <img src="https://img.shields.io/badge/Framework-Arduino%20%7C%20PlatformIO-orange?style=for-the-badge" alt="Framework">
  <a href="LICENSE"><img src="https://img.shields.io/github/license/JakobThiessen/iRadio?style=for-the-badge" alt="MIT license"></a>
</p>

Internet-Radio auf Basis eines ESP32-S3-DevKitC-1 mit I²S-Verstärker, WS2812-LED und moderner Web-Oberfläche.

> **Hinweis:** Seit v3.0.0 unterstützt die Firmware ausschließlich die dedizierte **iRadio-Platine** mit **TAS5805MPWPR**
> (Class-D Stereo, 10–20 W / 4–8 Ω, I²C-Steuerung). Der frühere MAX98357A-DevKit-Pfad wurde vollständig entfernt.

---

## Hardware

### Aktuell unterstützt – eigene iRadio-Platine (TAS5805M)

| Bauteil | Details |
|---|---|
| Mikrocontroller | ESP32-S3-WROOM-1-N16R8 (16 MB Flash, 8 MB Octal-PSRAM), auf DevKitC-1 (eingesteckt) |
| Verstärker | TAS5805MPWPR (I²S + I²C, Class-D Stereo, 10–20 W / 4–8 Ω) |
| Lautsprecher | 2× Stereo-Klemmen |
| LED | WS2812 extern (J5), 6× Pixel |
| Display | 1,5" RGB OLED SSD1351, 128×128 px, SPI |
| Stromversorgung | 12 V / 2 A (Barrel-Jack J8) |

> Die Platinen-Dateien (KiCad, Gerber, STEP) liegen unter `hardware/`.

**Pinbelegung TAS5805M (eigene Platine):**

| Signal | GPIO | Beschreibung |
|---|---|---|
| SCLK (BCLK) | 14 | I²S Bit-Clock |
| LRCLK (WS) | 15 | I²S Word-Select |
| SDIN (DIN) | 16 | I²S Daten |
| PDN | 17 | Power-Down (LOW = aus) |
| FAULT | 18 | Fault-Ausgang (LOW = Fehler) |
| SDA | 8 | I²C Daten |
| SCL | 9 | I²C Takt |

**Pinbelegung WS2812-Streifen (6 Pixel, extern):**

| Signal | GPIO | Beschreibung |
|---|---|---|
| DIN | 46 | Daten (Index 0–4 = Kanal-Anzeige, Index 5 = Status) |

**Pinbelegung Lautstärke-Taster (extern):**

| Signal | GPIO | Beschreibung |
|---|---|---|
| Taster "leiser" | 1 | Gegen GND, interner Pull-Up |
| Taster "lauter" | 2 | Gegen GND, interner Pull-Up |

**Pinbelegung SSD1351 (SPI) – eigene Platine:**

| Signal | GPIO | Beschreibung |
|---|---|---|
| DIN (MOSI) | 11 | Daten |
| CLK (SCK) | 12 | Takt |
| CS | 10 | Chip-Select |
| DC | 5 | Data/Command |
| RES | 6 | Reset |
| BL | 7 | Backlight |

**USB-Ports am Board:**

| Port | Funktion |
|---|---|
| `UART` (CH343-Chip) | Serieller Monitor (COM4 o.ä.) |

### PCB – Platine

Die iRadio-Platine vereint ESP32-S3-DevKitC-1, TAS5805M Class-D-Stereoverstärker (10–20 W / 4–8 Ω), Displayanschluss (SPI + I²C), WS2812-RGB-Anschluss, Lautstärke-Potentiometer und 12 V Stromversorgung auf einer kompakten Platine.

| Merkmal | Beschreibung |
|---|---|
| Verstärker | TAS5805M – Class-D, Stereo, 10–20 W / 4–8 Ω |
| Stromversorgung | 12 V / 2 A (Barrel-Jack J8) |
| Lautsprecher | 2× Stereo-Klemme (J1/J2: LS+/LS−, J3/J4: LS+/LS−) |
| Display | J6 (SPI: SC/MO/CS/DC/RE/BL/+) + J7 (I²C: SCL/SDA/GND/VCC) |
| WS2812 | J5 (+5 V / GND / DATA) |
| Lautstärke | J10 (VCC / GND / VOL) – Potentiometer |
| Montagelöcher | H1–H5 |

**Draufsicht (KiCad 3D-Render):**

![PCB Draufsicht](hardware/TOP.png)

**3D-Ansicht Vorderseite:**

![PCB 3D Vorderseite](hardware/pict_1.png)

**3D-Ansicht Rückseite:**

![PCB 3D Rückseite](hardware/pict_2.png)

**Lautsprechergehäuse (FreeCAD, MDF 12 mm, Visaton FRS 8, Bassreflex-Rohr):**

![Lautsprecher 3D Ansicht](hardware/speaker_iso.png)

**Durchsicht – Treiber, Bassreflex-Rohr (ID 25 / L 84 mm, ca. 85 Hz) und Platine:**

![Lautsprecher 3D Durchsicht](hardware/speaker_iso_transparent.png)

| `USB` (native ESP32-S3) | Firmware-Upload + Serieller Monitor (COM7 o.ä.) |

> Der tatsächliche COM-Port kann abweichen. In der Geräteverwaltung unter *Anschlüsse (COM & LPT)* nachsehen.

---

## Projekt bauen

### Voraussetzungen

- [VS Code](https://code.visualstudio.com/) + [PlatformIO Extension](https://platformio.org/install/ide?install=vscode)
- Python 3.x mit `intelhex`-Paket (einmalig): `pip install intelhex`

### Firmware bauen

```
PlatformIO: Build   (Strg+Alt+B)
```

oder im Terminal:

```powershell
cd D:\Proj\iRadio
platformio run
```

---

## Firmware uploaden

> **Upload-Port:** Nativer USB-Port des ESP32-S3 (`USB`-Beschriftung am Board), z. B. **COM7**.  
> Nicht den UART-Port verwenden – der ist nur für den Serial-Monitor.

### Via PlatformIO

```
PlatformIO: Upload  (Strg+Alt+U)
```

oder im Terminal:

```powershell
cd D:\Proj\iRadio
platformio run --target upload --upload-port COM7
```

> COM7 ggf. durch den tatsächlichen Port ersetzen.

---

## Filesystem uploaden (index.html + stations.json)

Das Webinterface und die Senderliste liegen als **LittleFS-Partition** im Flash.  
Bei jeder Änderung an `data/index.html` oder `data/stations.json` muss das Filesystem neu geflasht werden.

### Schritt 1 – index.html komprimieren (PowerShell)

Der Webserver liefert `index.html.gz` bevorzugt aus. Nach jeder HTML-Änderung neu erzeugen:

```powershell
$bytes = [System.IO.File]::ReadAllBytes("D:\Proj\iRadio\data\index.html")
$ms    = New-Object System.IO.MemoryStream
$gz    = New-Object System.IO.Compression.GZipStream($ms, [System.IO.Compression.CompressionMode]::Compress)
$gz.Write($bytes, 0, $bytes.Length)
$gz.Close()
[System.IO.File]::WriteAllBytes("D:\Proj\iRadio\data\index.html.gz", $ms.ToArray())
```

### Schritt 2 – Filesystem flashen

> **Upload-Port:** Gleicher Port wie Firmware-Upload (**COM7**, nativer USB).

```powershell
cd D:\Proj\iRadio
platformio run --target uploadfs --upload-port COM7
```

Dabei werden alle Dateien aus dem `data/`-Ordner übertragen:

```
data/
  index.html       ← Web-Oberfläche (Quellcode)
  index.html.gz    ← Komprimierte Version (wird bevorzugt ausgeliefert)
  stations.json    ← Senderliste
```

---

## Manuelles Flashen mit esptool (ohne PlatformIO)

Für Nutzer, die nur die fertigen Binaries (z. B. aus einem GitHub-Release) haben und kein PlatformIO installiert ist: Board vorher manuell in den **Bootloader-Modus** versetzen (BOOT gedrückt halten + RESET), dann alle vier Dateien an den jeweiligen Flash-Adressen schreiben (Partitionstabelle: `default_16MB.csv`, 16 MB Flash):

| Datei | Flash-Adresse | Inhalt |
|---|---|---|
| `bootloader.bin` | `0x0` | 2nd-Stage-Bootloader |
| `partitions.bin` | `0x8000` | Partitionstabelle (`default_16MB.csv`) |
| `firmware.bin` | `0x10000` | Firmware (App-Partition `app0`) |
| `littlefs.bin` | `0xc90000` | Web-UI + `stations.json` (LittleFS-Partition) |

```powershell
esptool.py --chip esp32s3 --port COM7 --baud 460800 write_flash `
  0x0      bootloader.bin `
  0x8000   partitions.bin `
  0x10000  firmware.bin `
  0xc90000 littlefs.bin
```

Nach dem Flashen einmal normalen RESET drücken. Die Adressen stammen aus `platformio.ini` (`board_build.partitions = default_16MB.csv`) bzw. lassen sich jederzeit per `platformio run -t buildfs` / `platformio run` neu erzeugen (Ausgabe unter `.pio/build/esp32s3/`).

> ⚠️ Seit v3.0.2 gilt `default_16MB.csv` statt `default_8MB.csv` – beim Update von einer älteren Firmware **müssen alle vier Dateien** neu geflasht werden, nicht nur `firmware.bin`, da sich sowohl die Partitionstabelle als auch die Lage der LittleFS-Partition geändert haben.

---

## Senderliste bearbeiten (stations.json)

Die Datei `data/stations.json` enthält alle Radiosender. Sie wird beim Start des ESP32 aus dem LittleFS geladen.

### Format

```json
{
  "stations": [
    { "id": 1, "name": "Sendername",  "url": "http://stream.example.com/stream.mp3", "genre": "Pop" },
    { "id": 2, "name": "Zweiter Sender", "url": "https://stream2.example.com/128k",  "genre": "Info" }
  ],
  "current": 0
}
```

| Feld | Pflicht | Beschreibung |
|---|---|---|
| `id` | ja | Eindeutige Ganzzahl, fortlaufend |
| `name` | ja | Anzeigename in der Web-Oberfläche |
| `url` | ja | Stream-URL (HTTP oder HTTPS, mp3/aac) |
| `genre` | nein | Genre-Anzeige (kann leer `""` sein) |
| `current` | ja | Index des Standard-Senders beim Start (0-basiert) |

### Regeln

- IDs müssen **eindeutig** und **positiv** sein
- `current` ist ein 0-basierter Index in das `stations`-Array (nicht die ID!)
- HTTP- und HTTPS-Streams werden unterstützt
- Sender können auch über die **Web-Oberfläche** hinzugefügt/gelöscht werden (Änderungen werden direkt in `stations.json` auf dem ESP32 gespeichert)

### Workflow nach Änderung

```
1. data/stations.json bearbeiten
2. Filesystem flashen (siehe oben: Schritt 2)
```

> Alternativ: Sender direkt in der Web-Oberfläche unter `http://iradio.local` oder `http://192.168.4.1` (AP-Modus) hinzufügen – kein Flashen nötig.

---

## Web-Oberfläche

Nach dem Start ist das Gerät erreichbar unter:

| Modus | Adresse |
|---|---|
| Heimnetz (STA) | `http://iradio.local` |
| Ersteinrichtung (AP) | `http://192.168.4.1` |

**AP-WLAN:** SSID `iRadio-Setup`, Passwort `iRadio123`

---

## Gerät im Netzwerk finden (wenn iradio.local nicht auflösbar ist)

`http://iradio.local` funktioniert nicht überall zuverlässig:

| Plattform | mDNS/Bonjour (`.local`) |
|---|---|
| iOS / macOS | funktioniert nativ (Apple Bonjour) |
| Windows 10/11 | meist ok, sonst Bonjour-Dienst (z. B. via iTunes) installieren |
| Android | **löst `.local` im Browser i. d. R. nicht auf** – kein System-mDNS für Apps |

Für diesen Fall gibt es einen UDP-Broadcast-Discovery-Responder in der Firmware (`DiscoveryMgr`, Port `4210`, ähnlich Tasmota/Shelly): Ein Discovery-Client schickt einen Broadcast mit dem Magic-String `IRADIO_DISCOVER`, das Gerät antwortet per Unicast mit JSON (`name`, `host`, `ip`, `mac`, `version`).

Passende Clients liegen unter `tools/`:

| Tool | Plattform | Voraussetzung |
|---|---|---|
| `tools/find_iradio.ps1` | Windows | keine (reines PowerShell/.NET) |
| `tools/find_iradio.py` | Windows/macOS/Linux/Android | Python 3 (auf Android z. B. via Termux) |

```powershell
.\tools\find_iradio.ps1
```

> Voraussetzung: Discovery-Client und iRadio müssen im selben Subnetz/WLAN sein – Broadcasts werden von Routern normalerweise nicht über Subnetz- oder Gastnetz-Grenzen hinweg weitergeleitet.

---

## Display

Das 1,5" RGB OLED (SSD1351, 128×128 px) zeigt je nach Betriebszustand unterschiedliche Inhalte:

### Normal-Betrieb (WLAN verbunden)

```
┌─────────────────────────────┐
│ [ch]  iRadio       [WiFi●] │  Kanalindex, Titel, WiFi-Icon (blau/grau)
├─────────────────────────────┤
│ Sendername                  │  Cyan, mit Lauftext bei Überlänge
│                             │
│ ICY-Metadaten (Songtitel)   │  Weiß, 2 Zeilen
├─────────────────────────────┤
│ Vol: ████████░░  [▶/■]     │  Grüner Balken, Play/Stop-Icon
│                             │
│ 192.168.1.42      ▁▃▅▇█   │  IP-Adresse + Qualitätsbalken (Bitrate)
└─────────────────────────────┘
```

### AP-Modus / Ersteinrichtung

```
┌─────────────────────────────┐
│       iRadio       [~~~~]  │  Titel, WiFi-Icon grau
├─────────────────────────────┤
│                             │
│       SETUP MODE            │  Orange, groß
│                             │
├─────────────────────────────┤
│ SSID:                       │
│ iRadio-Setup                │  Cyan
│ PW:                         │
│ iRadio123                   │  Cyan
│ IP:                         │
│ 192.168.4.1                 │  Weiß
└─────────────────────────────┘
```

### Funktionen

- Sender auswählen, Play / Stop
- Lautstärke (wird dauerhaft gespeichert, startet max. bei 30 %)
- Sender hinzufügen / löschen
- WLAN-Zugangsdaten eingeben

---

## Lautstärke-Verhalten

- Lautstärke wird in NVS (nichtflüchtigem Speicher) gespeichert
- Beim Start wird die letzte Lautstärke geladen, **maximal 30 %**, um ungewollte laute Starts zu vermeiden
- Bereich: 0–100 %

---

## Typischer Arbeitsablauf (Kurzreferenz)

```
Firmware geändert?      → platformio run --target upload --upload-port COM7
stations.json geändert? → platformio run --target uploadfs --upload-port COM7
index.html geändert?    → 1. GZ erzeugen (PowerShell-Skript oben)
                          2. platformio run --target uploadfs --upload-port COM7
Alles zusammen:         → upload + uploadfs nacheinander ausführen
```

---

## Versionsverwaltung

Die Firmware-Version wird nach **Semantic Versioning (SemVer)** gepflegt.

### Wo ist die Version definiert?

```
src/config.h  →  #define FW_VERSION  "3.0.0"
```

### Versionsschema

| Änderung | Bump | Beispiel |
|---|---|---|
| Bugfix, kein API-Bruch | PATCH | 1.1.0 → 1.1.1 |
| Neue Funktion, abwärtskompatibel | MINOR | 1.1.0 → 1.2.0 |
| Brechende Änderung (API / Hardware) | MAJOR | 1.1.0 → 2.0.0 |

### Release-Checkliste

```
1. FW_VERSION in src/config.h erhöhen
2. Changelog-Eintrag unten hinzufügen
3. KONZEPT.md – Versionsnummer am Ende anpassen
4. Git-Commit: git commit -am "Release v1.x.x"
5. Git-Tag:    git tag v1.x.x
6. Firmware + Filesystem flashen (vollständiger Upload)
```

> `GET /api/status` liefert das Feld `"version"` – so lässt sich die aufgespielte Version jederzeit remote prüfen.

---

## Changelog

### v4.5.0
- **Neu:** Test-MP3-Upload im Expert-Tab (`POST /api/testmp3`, `GET /api/testmp3/play`, `DELETE /api/testmp3`) – eigene MP3-Datei hochladen und zum A/B-Vergleich mit dem HW-EQ abspielen (Wiedergabe direkt aus LittleFS via `AudioPlayer::play()`/`connecttoFS()`, kein Umweg über einen Stream)
  - Upload-Größe wird zur Laufzeit gegen den tatsächlich freien LittleFS-Speicher geprüft (Partition ist mit ca. 3,4 MB knapp bemessen); zu große Dateien werden abgelehnt statt den Speicher vollzuschreiben
  - **→ Firmware- und Filesystem-Update nötig.**

### v4.4.0
- **Neu:** UDP-Broadcast-Discovery (`DiscoveryMgr`, Port 4210, ähnlich Tasmota/Shelly) als Fallback, wenn `http://iradio.local` nicht auflösbar ist (v. a. Android-Browser ohne mDNS/Bonjour-Unterstützung) – Gerät antwortet auf den Magic-String `IRADIO_DISCOVER` per Unicast mit JSON (Name, Hostname, IP, MAC, Firmware-Version)
  - Neue Discovery-Client-Tools unter `tools/`: `find_iradio.ps1` (Windows, keine Abhängigkeiten) und `find_iradio.py` (Windows/macOS/Linux/Android via Termux)
  - **→ Nur Firmware-Update nötig, kein Filesystem-Update.**

### v4.3.0
- **Neu:** `AudioPlayer` löst Sender-URLs jetzt selbst per `HTTPClient` (inkl. HTTP-3xx-Redirects und .m3u/.pls-Playlist-Inhalten) auf, bevor `connecttohost()` aufgerufen wird – die ESP32-audioI2S-Bibliothek folgt selbst keinen Redirects. Betrifft z. B. „ERF Plus“, dessen URL über mehrere CDN-Hops (addradio.de → radiohost.de) umleitet und bisher nach kurzer Zeit abbrach bzw. gar nicht erst spielte
  - Fallback: schlägt die Auflösung fehl (Timeout/Fehler), wird die Original-URL unverändert an `connecttohost()` übergeben – bestehende Direkt-Stream-URLs sind nicht betroffen
  - **→ Nur Firmware-Update nötig, kein Filesystem-Update.**

### v4.2.2
- **Bugfix (Hardware):** Reihenfolge der Taster-Board-Kanäle CH1/CH3 war vertauscht – die reale Verdrahtung ist CH1=GPIO41, CH2=GPIO40, CH3=GPIO39 (v4.2.1 hatte CH1=39, CH3=41 angenommen)
  - Fix: `BTN_CH1_PIN`/`BTN_CH3_PIN` in `src/config.h` getauscht (CH2/GPIO40 unverändert)
  - **→ Nur Firmware-Update nötig, kein Filesystem-Update.**

### v4.2.1
- **Bugfix (Hardware):** CH1–CH3 des Taster-Boards lagen auf GPIO37/36/35 – diese Pins sind auf dem verbauten ESP32-S3-WROOM-1-**N16R8**-Modul (Octal-PSRAM, `memory_type=qio_opi`) intern für den PSRAM-SPI-Bus reserviert. Schon das reine `pinMode(INPUT_PULLUP)` auf diesen Pins (auch ohne angeschlossenen Taster) störte die PSRAM-Anbindung und führte zu Bootloops/Dauerabstürzen – das Display kam nie hoch
  - Fix: CH1–CH3 auf GPIO39/40/41 (JTAG MTCK/MTDO/MTDI, unkritisch ohne JTAG-Debugging) umverdrahtet
  - **Hardware-Hinweis:** Auf bereits gefertigten Platinen (inkl. v4.2.0) müssen CH1–CH3 per Bodge-Wire von GPIO37/36/35 auf GPIO39/40/41 umgelötet werden; für eine künftige PCB-Revision sollte J4 direkt auf die neuen Pins geroutet werden
  - **→ Vollständiger Reflash (Firmware) erforderlich, kein Filesystem-Update nötig.**

### v4.2.0
- **Neu (Hardware):** Taster-Board mit Kanal-Direktwahl (CH1–CH5, GPIO 37/36/35/45/48) und Play/Stop-Taster (GPIO 38) – einmaliges Auslösen pro Druck, keine automatische Wiederholung (`handleStationButtons()` in `main.cpp`)
- **Bugfix:** Lautstärke über das Web-Interface war auf ~21 % limitiert, weil die `index.html.gz` auf dem LittleFS veraltet war (alter 0–21-API-Bereich statt 0–100); GZ aktualisiert, Slider-Sync-Bug (leere Prozentanzeige beim zweiten Slider) behoben
- **Doku:** README und Copilot-Instructions auf Lautstärke-Bereich 0–100 % aktualisiert

### v4.1.0
- **Neu:** `/debug`-Seite hat jetzt einen „Log leeren“-Button (`POST /api/debuglog/clear`) und stellt Fehler-/Warnzeilen farbig hervor (rot = Fehler/Aussetzer, gelb = Warnung/Reconnect)
- **Neu:** ESP-IDF-Log-Ausgaben (`log_e`/`log_w`, auch aus der ESP32-audioI2S-Bibliothek, z. B. „Can't stuff any more in I2S“ bei Pufferunterlauf) werden per `esp_log_set_vprintf()`-Hook zusätzlich in den Debug-Ringpuffer gespiegelt (`DebugLog::installLogHook()`) statt nur auf Serial ausgegeben zu werden
- **Neu:** Stream-Aussetzer (`audio_eof_stream`), ID3-Fehler, Reconnect-Versuche und der Wechsel in `PlayState::ERROR` loggen jetzt zusätzlich WLAN-RSSI und freien Heap ins Debug-Log – erleichtert die Unterscheidung zwischen WLAN-Ursachen (schwaches Signal) und anderen Faktoren (Heap/Puffer)

### v4.0.0
- **Breaking (Hardware):** WS2812-Statuspixel von GPIO 48 (1× Pixel) auf GPIO 46 (6× Pixel, extern über J5) verlegt
  - Index 0–4 zeigen den aktuell aktiven Kanal der ersten 5 Sender in einer je Kanal frei wählbaren Farbe an (Default: Rot/Grün/Blau/Gelb/Magenta)
  - Index 5 (letzter Pixel) übernimmt weiterhin die bisherige Gerätestatusanzeige (Boot/Connecting/Playing/Stopped/Buffering/Error)
  - Kanalfarben sind unter Settings → „LED-Kanalfarben“ per Farbwähler einstellbar, persistiert in NVS, neue REST-Endpunkte `GET/POST /api/leds`, Teil von Export/Import
- **Neu (Hardware):** Taster für Lautstärke lauter/leiser an GPIO 2 / GPIO 1 (interner Pull-Up, entprellt mit Auto-Repeat bei gehaltener Taste)

### v3.0.4
- Bugfix: Stream-Aussetzer bei 96/128 kbps und stark verzögerte Reaktion auf „Stop“
  - Ursache: `AudioPlayer::play()`/`stop()` wurden direkt aus dem Web-/AsyncTCP-Task heraus aufgerufen und riefen dabei `Audio::connecttohost()`/`stopSong()` auf, während gleichzeitig `Audio::loop()` in der Audio-Task auf Core 0 lief. ESP32-audioI2S ist **nicht thread-safe** – dieser parallele Zugriff aus zwei Tasks verursachte Race-Conditions (Aussetzer bei hoher Bitrate) und ein verzögertes, unzuverlässiges Stop-Verhalten
  - Fix: `play()`/`stop()` legen jetzt nur noch ein Kommando in eine FreeRTOS-Queue (`AudioCommand`); die eigentliche Ausführung (`_doPlay()`/`_doStop()`) passiert ausschließlich innerhalb der Audio-Task in `AudioPlayer::loop()`, direkt vor dem nächsten `Audio::loop()`-Aufruf – Stop reagiert dadurch innerhalb von ~1 ms statt mit spürbarer Verzögerung

### v3.0.3
- Bugfix: PSRAM initialisierte auf der echten Platine trotz korrekter `qio_opi`-Konfiguration nicht (`psramInit()` schlug fehl, siehe v3.0.2). Fehlende Build-Flags waren die Ursache
  - Fix: `-DBOARD_HAS_PSRAM` und `-mfix-esp32-psram-cache-issue` zu `build_flags` in `platformio.ini` ergänzt
  - Auf echter Hardware verifiziert: `psramFound()` meldet jetzt `true` mit ca. 8 MB (8386231 Bytes) verfügbarem PSRAM
  - Der in v3.0.2 eingebaute 64-KB-RAM-Fallback-Puffer in `AudioPlayer::begin()` bleibt als Sicherheitsnetz bestehen (greift nur noch, falls `psramFound()` in Zukunft wieder `false` liefert), ESP32-audioI2S nutzt jetzt automatisch den großen 300-KB-PSRAM-Ringpuffer

### v3.0.2
- Bugfix (Fortsetzung von v3.0.1): Auf der echten Platine initialisiert das Octal-PSRAM trotz korrekter `qio_opi`-Konfiguration **nicht** (`psramInit()` schlägt beim Booten fehl, sdkconfig-Option `CONFIG_SPIRAM_IGNORE_NOTFOUND` verhindert dabei zumindest einen Bootloop). ESP32-audioI2S fiel dadurch weiterhin auf den winzigen 8 KB-RAM-Eingangspuffer zurück
  - Fix: RAM-Eingangspuffer wird beim Fehlen von PSRAM jetzt explizit per `_audio.setBufsize(65536, -1)` auf 64 KB vergrößert (freier Heap liegt im Betrieb bei ~150–160 KB) – das federt WLAN-Jitter deutlich besser ab als der bisherige 8 KB-Default

### v3.0.1
- Bugfix: Stream stotterte nach ca. 1 Minute Spielzeit und konnte sich kaum noch fangen
  - `WiFi.setSleep(false)` nach jedem Verbindungsaufbau: WLAN-Modem-Powersave (Default: `WIFI_PS_MIN_MODEM`) erzeugte periodische Latenzspitzen (100–300 ms) zwischen DTIM-Beacons
  - Reales Modul ist **ESP32-S3-WROOM-1-N16R8** (16 MB Flash, 8 MB Octal-PSRAM), wurde bisher aber als PSRAM-lose Standard-Variante gebaut → PlatformIO-Board-Konfiguration korrigiert (`board_build.arduino.memory_type = qio_opi`, `default_16MB.csv`-Partitionen, 16 MB Flash-Größe). *(Hinweis: PSRAM initialisiert auf der echten Platine trotzdem nicht – siehe v3.0.2)*

### v3.0.0
- **Breaking:** MAX98357A-Unterstützung vollständig entfernt – Firmware ist jetzt ausschließlich für die TAS5805M-Platine
- 3-Band Software-EQ (`setEQ()`, war MAX98357A-spezifisch) entfernt – nur noch 15-Band Hardware-EQ (`GET/POST /api/eq15`)
- Neues `EQProfileMgr`-Modul: eigene, benannte 15-Band-EQ-Profile speicherbar/editierbar/löschbar (`/api/eq/profiles*`), zusätzlich zu den Genre-Presets
- Debug-Logging über die Web-Oberfläche an-/abschaltbar, persistiert in NVS (`GET/POST /api/debug/enabled`)
- Neue Export-/Import-Funktion: Sender, EQ-Profile, EQ-Einstellung und Debug-Status als JSON-Datei sichern/wiederherstellen (`GET /api/export`, `POST /api/import`) – WLAN-Passwort wird aus Sicherheitsgründen nie exportiert
- Web-Interface komplett neu gestaltet: responsive Bottom-Tabbar mit **Home**, **Expert**, **Settings** und **Info**
- Neuer Offline-Demo-Modus in `data/index.html`: beim Öffnen per `file://` simuliert die Seite das komplette Backend, sodass die UI ohne angeschlossenes Gerät im Browser getestet werden kann
- PlatformIO-Environments bereinigt: nur noch `esp32s3` (Standard, TAS5805-only) und `esp32s3_ota`

### v2.1.0
- 3-Band Software-EQ (Bass / Mid / Treble, ±10 dB) für MAX98357A-Variante (`setEQ()` in AudioPlayer)
- 15-Band Hardware-EQ für TAS5805M (Biquad-Filter, ±15 dB pro Band, Book 0xAA) mit `setHWEQ()`
- Neue REST-Endpoints: `GET/POST /api/eq` (3-Band SW-EQ) und `GET/POST /api/eq15` (15-Band HW-EQ)
- EQ-Steuerung in der Web-Oberfläche (Slider-UI für beide Varianten)
- DebugLog-Modul (`src/DebugLog.cpp/h`): Ringpuffer für Debug-Ausgaben, abrufbar via `GET /api/debuglog`
- Live-Debug-Seite unter `/debug` (Auto-Refresh, kein Serial-Monitor nötig)
- TAS5805M: Startup-EQ-Bypass (`tas5805InitEQBypass`) verhindert Rauschen beim Hochfahren
- TAS5805M: Periodische Re-Assertion der Registereinstellungen nach I²C-Assertion-Verlust

### v2.0.1
- Bugfix: TAS5805M I²C-Adresse korrigiert (0x2C → 0x2F) – der ADR/FAULT-Pin wird beim Power-Up als mehrstufiger analoger Adress-Wahlschalter (Spannungsteiler) gesampelt, nicht als einfaches High/Low; hartes GPIO-LOW auf `AMP_FAULT_PIN` ergibt in Kombination mit dem Board-Spannungsteiler Adresse 0x2F
- Neues Web-Debug-Log (`/debug`, `GET /api/debuglog`) als Ersatz für unzuverlässigen Serial-Monitor bei USB-CDC-Re-Enumerierung
- Register-Readback-Diagnose für TAS5805M (`tas5805ReadReg()`) zur Live-Prüfung von CTRL2/Fault-Registern

### v2.0.0
- TAS5805MPWPR-Unterstützung für eigene iRadio-Platine (`-DAMPLIFIER_TAS5805`)
- Neues PlatformIO-Environment `esp32s3_tas5805` (+ OTA-Variante)
- I²C-Initialisierungssequenz: PDN → Wire → Hi-Z → Play
- Stereo-Betrieb (kein `forceMono()` mehr beim TAS5805M)
- Display-Pins für eigene Platine: DC=IO5, RES=IO6, BL=IO7
- Backlight-Pin (DISP_BL) in DisplayMgr aktiviert
- `GET /api/status` liefert jetzt `"amplifier"` und `"version"`
- Web-UI zeigt Verstärker-Typ und Firmware-Version im Header

### v1.3.0
- OTA Filesystem-Update über Web-Interface (`POST /api/ota/fs`, LittleFS .bin)
- Sender direkt im Web-UI bearbeiten (Edit-Modal, `POST /api/stations/update`)
- UTF-8-Sanitisierung für ICY-Metadaten (korrigiert fehlerhafte Sonderzeichen)

### v1.2.0
- OTA-Firmware-Update über Web-Interface (`POST /api/ota`)
- Neue OTA-Card in der Web-UI mit Fortschrittsbalken und automatischem Neustart

### v1.1.0
- Display-Rendering: Teilrender-Strategie (Debounce pro Bereich)
- `setStreamReady()`-Flag verhindert flackernden Bildschirm beim Stream-Aufbau
- Bitrate-Qualitätsbalken im Display
- Lautstärke-Limit beim Start (max. 30 %)
- OTA-Variante als separates PlatformIO-Environment (`esp32s3_ota`)
- `POT_ENABLED`-Flag: Potentiometer optional deaktivierbar

### v1.0.0
- Erstveröffentlichung
- Audio-Streaming via ESP32-audioI2S (MP3, AAC, HTTPS)
- WS2812 LED-Statusanzeige
- SSD1351 OLED-Display
- Web-Interface mit WebSocket-Echtzeit-Updates
- Senderverwaltung via LittleFS (JSON)
- WiFi STA/AP-Modus mit Fallback
- NVS-Persistenz für WiFi-Credentials, Sender, Lautstärke

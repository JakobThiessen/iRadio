<p align="center">
  <img src="doc/icon.svg" alt="iRadio Icon" width="180"/>
</p>

# iRadio – ESP32-S3 Internet Radio

![Firmware](https://img.shields.io/badge/Firmware-v1.3.0-blue.png)
![Platform](https://img.shields.io/badge/Platform-ESP32--S3-green.png)
![Framework](https://img.shields.io/badge/Framework-Arduino%20%7C%20PlatformIO-orange.png)
![License](https://img.shields.io/badge/License-MIT-yellow.png)

Internet-Radio auf Basis eines ESP32-S3-DevKitC-1 mit I²S-Verstärker, WS2812-LED und moderner Web-Oberfläche.

> **Hinweis:** Die eigene Platine ist bereits für den **TAS5805MPWPR** (Class-D Stereo, 10–20 W / 4–8 Ω, I²C-Steuerung) vorbereitet.
> Das Projekt wird so erweitert, dass **beide I²S-Treiber** unterstützt werden – der einfache **MAX98357A** (Mono, kein I²C) für DevKit-Aufbauten
> sowie der **TAS5805M** (Stereo, I²C-Konfiguration) für die dedizierte Platine.

---

## Hardware

### Aktuell unterstützt

| Bauteil | Details |
|---|---|
| Mikrocontroller | ESP32-S3-DevKitC-1 (8 MB Flash, kein PSRAM) |
| Verstärker | MAX98357A (I²S, Mono, GAIN-Pin floating = 9 dB) |
| Lautsprecher | 3 W / 4 Ω |
| LED | WS2812 onboard (GPIO 48) |
| Display | 1,5" RGB OLED SSD1351, 128×128 px, SPI |
| Stromversorgung | 5 V / min. 1 A (USB-Netzteil empfohlen) |

### Geplant – dedizierte iRadio-Platine

| Bauteil | Details |
|---|---|
| Verstärker | **TAS5805MPWPR** – Class-D, Stereo, 10–20 W / 4–8 Ω, I²C-Steuerung |
| Stromversorgung | 12 V / 2 A (Barrel-Jack) |
| Lautsprecher | 2× Stereo-Klemmen (LS+/LS−) |
| Sonstiges | Display (SPI + I²C), WS2812-Anschluss, Potentiometer-Anschluss |

> Die Platinen-Dateien (KiCad, Gerber, STEP) liegen unter `hardware/`.

**Pinbelegung MAX98357A:**

| Signal | GPIO |
|---|---|
| BCLK | 14 |
| LRC (WS) | 15 |
| DIN | 16 |
| SD (Shutdown) | 17 |

**Pinbelegung SSD1351 (SPI):**

| Signal | GPIO | Beschreibung |
|---|---|---|
| DIN (MOSI) | 11 | Daten |
| CLK (SCK) | 12 | Takt |
| CS | 10 | Chip-Select |
| DC | 13 | Data/Command |
| RST | 18 | Reset |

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
- Beim Start wird die letzte Lautstärke geladen, **maximal 30 % (Stufe 6 von 21)**, um ungewollte laute Starts zu vermeiden
- Bereich: 0–21 (entspricht 0–100 % im Slider)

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
src/config.h  →  #define FW_VERSION  "1.3.0"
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

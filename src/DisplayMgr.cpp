// ============================================================
//  DisplayMgr – 1.5" RGB OLED SSD1351 Implementierung
//  Render-Strategie:
//    • showStation/Meta/Volume → nur wenn Stream PLAYING (setStreamReady)
//    • showStatus/showIP       → sofort (unabhängig vom Stream)
//    • Debounce: min. 400 ms nach letzter Änderung vor Render
//    • loop() muss aus dem Haupt-Loop (Core 1) aufgerufen werden
// ============================================================
#include "DisplayMgr.h"

// ── Farbpalette ─────────────────────────────────────────────
#define COL_BG       0x0000  // Schwarz
#define COL_TITLE    0xFD20  // Orange
#define COL_STATION  0x07FF  // Cyan
#define COL_META     0xFFFF  // Weiß
#define COL_STATUS   0x7BEF  // Hellgrau
#define COL_VOL_BAR  0x07E0  // Grün
#define COL_VOL_BG   0x2945  // Dunkelgrau
#define COL_WIFI_ON  0x001F  // Blau (WLAN verbunden)
#define COL_WIFI_OFF 0x4208  // Dunkelgrau (kein WLAN)
#define COL_PLAY     0x07E0  // Grün (Play-Dreieck)
#define COL_STOP     0xF800  // Rot (Stop-Rechteck)

void DisplayMgr::begin() {
#if DISPLAY_ENABLED
    // Backlight einschalten (nur wenn Pin definiert)
#if DISP_BL >= 0
    pinMode(DISP_BL, OUTPUT);
    digitalWrite(DISP_BL, HIGH);
#endif
    SPI.begin(DISP_SCK, -1, DISP_MOSI, -1);  // Hardware-SPI, kein MISO
    _display.begin(20000000);                  // 20 MHz SPI-Takt
    _display.fillScreen(COL_BG);
    _display.setTextWrap(false);               // kein Zeilenumbruch (Lauftext)
    Serial.println("[Display] SSD1351 Hardware-SPI 20 MHz");
#else
    Serial.println("[Display] Stub-Modus (nicht bestückt)");
#endif
}

// ── Stream-Daten: nur rendern wenn Stream läuft ──────────────

void DisplayMgr::showStation(const String& name) {
#if DISPLAY_ENABLED
    _stationName   = name;
    _metaTitle     = "";
    // _streamReady NICHT hier rücksetzen – ICY-Metadaten kommen oft nach PLAYING.
    // Der Reset erfolgt durch setStreamReady(false) via onStateChange(CONNECTING).
    _stationScroll = 0;
    _nextScrollMs  = millis() + 1500;
    _dirty         = true;
#endif
    (void)name;
}

void DisplayMgr::showMeta(const String& title) {
#if DISPLAY_ENABLED
    _metaTitle = title;
    if (_streamReady) {
        _metaDirty       = true;
        _metaRenderAfter = millis() + DEBOUNCE_STREAM_MS;  // Teilrender, kein Flimmern
    }
#endif
    (void)title;
}

void DisplayMgr::showVolume(uint8_t percent) {
#if DISPLAY_ENABLED
    _volume            = percent;
    _volumeDirty       = true;
    _volumeRenderAfter = millis() + DEBOUNCE_STATUS_MS;  // Teilrender, kein Flimmern
#endif
    (void)percent;
}

// ── Status / IP: sofort rendern (WiFi-Setup, Fehler) ─────────

void DisplayMgr::showStatus(const String& status) {
#if DISPLAY_ENABLED
    _statusMsg = status;
    scheduleRender(DEBOUNCE_STATUS_MS);
#endif
    (void)status;
}

void DisplayMgr::showIP(const String& ip) {
#if DISPLAY_ENABLED
    _statusMsg = ip;
    scheduleRender(DEBOUNCE_STATUS_MS);
#endif
    (void)ip;
}

void DisplayMgr::showAPInfo(const String& ssid, const String& pass, const String& ip) {
#if DISPLAY_ENABLED
    _apMode = !ssid.isEmpty();
    _apSsid = ssid;
    _apPass = pass;
    _apIp   = ip;
    scheduleRender(DEBOUNCE_STATUS_MS);
#endif
    (void)ssid; (void)pass; (void)ip;
}

void DisplayMgr::clear() {
#if DISPLAY_ENABLED
    _display.fillScreen(COL_BG);
    _dirty = false;
#endif
}

// ── Stream-Freigabe ──────────────────────────────────────────

void DisplayMgr::setStreamReady(bool ready) {
#if DISPLAY_ENABLED
    _streamReady = ready;
    if (ready && _dirty) {
        scheduleRender(DEBOUNCE_STREAM_MS);  // Vollrender nach PLAYING
    }
    // Play/Stop-Icon immer sofort als Teilrender aktualisieren (80 ms)
    _volumeDirty       = true;
    _volumeRenderAfter = millis() + DEBOUNCE_STATUS_MS;
#endif
    (void)ready;
}

void DisplayMgr::setChannel(uint8_t idx) {
#if DISPLAY_ENABLED
    _channelIdx = idx;
    scheduleRender(DEBOUNCE_STATUS_MS);
#endif
    (void)idx;
}

void DisplayMgr::setWiFiConnected(bool connected) {
#if DISPLAY_ENABLED
    _wifiConnected = connected;
    scheduleRender(DEBOUNCE_STATUS_MS);
#endif
    (void)connected;
}

void DisplayMgr::setBitrate(uint32_t kbps) {
#if DISPLAY_ENABLED
    if (_bitrateKbps == kbps) return;
    _bitrateKbps = kbps;
    scheduleRender(DEBOUNCE_STATUS_MS);
#endif
    (void)kbps;
}

// ── Loop (Core 1) ────────────────────────────────────────────

void DisplayMgr::loop() {
#if DISPLAY_ENABLED
    // Lauftext – Teilrender (kein Vollrender/Flimmern)
    if (_streamReady && _stationName.length() > STATION_MAX_CHARS) {
        if (millis() >= _nextScrollMs) {
            uint16_t maxScroll = _stationName.length() - STATION_MAX_CHARS;
            _stationScroll++;
            if (_stationScroll > maxScroll) {
                _stationScroll = 0;
                _nextScrollMs  = millis() + 1000;
            } else {
                _nextScrollMs = millis() + SCROLL_INTERVAL_MS;
            }
            _stationDirty       = true;
            _stationRenderAfter = millis();
        }
    }
    // Priorität: Vollrender > Station > Meta > Volume
    if (_dirty && millis() >= _renderAfter) {
        _dirty = _volumeDirty = _stationDirty = _metaDirty = false;
        render();
    } else if (_stationDirty && millis() >= _stationRenderAfter) {
        _stationDirty = false;
        renderStation();
    } else if (_metaDirty && millis() >= _metaRenderAfter) {
        _metaDirty = false;
        renderMeta();
    } else if (_volumeDirty && millis() >= _volumeRenderAfter) {
        _volumeDirty = false;
        renderVolume();
    }
#endif
}

// ── Private ──────────────────────────────────────────────────

#if DISPLAY_ENABLED
void DisplayMgr::scheduleRender(uint32_t delayMs) {
    _dirty       = true;
    _renderAfter = millis() + delayMs;
}

void DisplayMgr::render() {
    if (_apMode) { renderAP(); return; }
    _display.fillScreen(COL_BG);

    // ── HEADER (y=0..20) ─────────────────────────────────────

    // Kanal-Box oben links: abgerundeter Rahmen 20×14 bei (0,3)
    _display.drawRoundRect(0, 3, 20, 14, 3, COL_STATION);
    uint8_t chNum = _channelIdx + 1;
    _display.setTextSize(1);
    _display.setTextColor(COL_STATION);
    if (chNum < 10) {
        _display.setCursor(7, 6);       // x=(20-6)/2=7, y=3+(14-8)/2=6
    } else if (chNum < 100) {
        _display.setCursor(4, 6);       // x=(20-12)/2=4
    } else {
        _display.setCursor(1, 6);       // x=(20-18)/2=1
    }
    _display.print(chNum);

    // "iRadio" zentriert: 6 Zeichen × 12 px = 72 px → x=(128-72)/2=28
    _display.setTextSize(2);
    _display.setTextColor(COL_TITLE);
    _display.setCursor(28, 3);
    _display.print("iRadio");

    // WiFi-Icon oben rechts
    drawWiFiIcon(113, 3, _wifiConnected);

    // Trennlinie Header
    _display.drawFastHLine(0, 21, DISP_WIDTH, COL_TITLE);

    // ── SENDERNAME (y=27) ────────────────────────────────────
    _display.setTextSize(1);
    _display.setTextColor(COL_STATION);
    _display.setCursor(2, 27);
    if (_stationName.length() > STATION_MAX_CHARS) {
        _display.print(_stationName.substring(_stationScroll,
                                               _stationScroll + STATION_MAX_CHARS));
    } else {
        _display.print(_stationName);
    }

    // ── METADATEN – zentriert zwischen y=35 und y=80 (Mitte=57) ─
    _display.setTextSize(1);
    _display.setTextColor(COL_META);
    if (_metaTitle.length() > STATION_MAX_CHARS) {
        _display.setCursor(2, 45);
        _display.print(_metaTitle.substring(0, STATION_MAX_CHARS));
        _display.setCursor(2, 57);
        _display.print(_metaTitle.substring(STATION_MAX_CHARS,
                                            STATION_MAX_CHARS * 2));
    } else if (_metaTitle.length() > 0) {
        _display.setCursor(2, 53);
        _display.print(_metaTitle);
    }

    // ── TRENNLINIE ───────────────────────────────────────────
    _display.drawFastHLine(0, 80, DISP_WIDTH, COL_STATUS);

    // ── VOLUMEN + PLAY/STOP ──────────────────────────────────
    _display.setTextSize(1);
    _display.setTextColor(COL_STATUS);
    _display.setCursor(2, 86);
    _display.print("Vol:");
    drawVolumeBar(_volume);
    drawPlayStop(113, 84, _streamReady);

    // ── STATUS / IP ──────────────────────────────────────────
    if (_statusMsg.length() > 0) {
        _display.setTextSize(1);
        _display.setTextColor(COL_STATUS);
        _display.setCursor(2, 110);
        // max. 17 Zeichen lassen Platz für 5 Qualitätsbalken rechts
        String st = _statusMsg.length() > 17
                  ? _statusMsg.substring(0, 17) : _statusMsg;
        _display.print(st);
    }

    // Qualitätsbalken (rechte untere Ecke, 5 Balken, 19×8 px)
    {
        uint8_t level = 0;
        if      (_bitrateKbps >= 192) level = 5;
        else if (_bitrateKbps >= 128) level = 4;
        else if (_bitrateKbps >=  96) level = 3;
        else if (_bitrateKbps >=  64) level = 2;
        else if (_bitrateKbps >=  32) level = 1;
        drawSignalBars(109, 110, level);
    }
}

void DisplayMgr::renderStation() {
    // Nur Sendername-Zeile (y=22..34), Trennlinie bei y=21 bleibt
    _display.fillRect(0, 22, DISP_WIDTH, 13, COL_BG);
    _display.setTextSize(1);
    _display.setTextColor(COL_STATION);
    _display.setCursor(2, 27);
    if (_stationName.length() > STATION_MAX_CHARS) {
        _display.print(_stationName.substring(_stationScroll,
                                               _stationScroll + STATION_MAX_CHARS));
    } else {
        _display.print(_stationName);
    }
}

void DisplayMgr::renderMeta() {
    // Nur Meta-Bereich (y=35..79), Trennlinien bleiben
    _display.fillRect(0, 35, DISP_WIDTH, 45, COL_BG);
    _display.setTextSize(1);
    _display.setTextColor(COL_META);
    if (_metaTitle.length() > STATION_MAX_CHARS) {
        _display.setCursor(2, 45);
        _display.print(_metaTitle.substring(0, STATION_MAX_CHARS));
        _display.setCursor(2, 57);
        _display.print(_metaTitle.substring(STATION_MAX_CHARS,
                                            STATION_MAX_CHARS * 2));
    } else if (_metaTitle.length() > 0) {
        _display.setCursor(2, 53);
        _display.print(_metaTitle);
    }
}

void DisplayMgr::renderVolume() {
    // Nur Volumen-Zeile neu zeichnen (y=82..95), Separator bei y=80 bleibt
    _display.fillRect(0, 82, DISP_WIDTH, 14, COL_BG);
    _display.setTextSize(1);
    _display.setTextColor(COL_STATUS);
    _display.setCursor(2, 86);
    _display.print("Vol:");
    drawVolumeBar(_volume);
    drawPlayStop(113, 84, _streamReady);
}

void DisplayMgr::drawVolumeBar(uint8_t percent) {
    const int16_t x = 32;
    const int16_t y = 86;
    const int16_t w = 74;   // schmal → Platz für Play/Stop-Icon rechts
    const int16_t h = 8;
    _display.fillRect(x, y, w, h, COL_VOL_BG);
    int16_t filled = (int16_t)(w * percent / 100);
    if (filled > 0) _display.fillRect(x, y, filled, h, COL_VOL_BAR);
    _display.drawRect(x, y, w, h, COL_STATUS);
}

// WiFi-Symbol: 3 konzentrische Bögen (obere Hälfte von Kreisen) + Punkt
void DisplayMgr::drawWiFiIcon(int16_t ox, int16_t oy, bool connected) {
    uint16_t col = connected ? COL_WIFI_ON : COL_WIFI_OFF;
    int16_t cx = ox + 6;
    int16_t cy = oy + 11;  // Bogenmittelpunkt knapp unterhalb Icon
    _display.fillRect(ox - 2, oy, 18, 14, COL_BG);  // Icon-Fläche löschen
    _display.drawCircle(cx, cy, 3, col);
    _display.drawCircle(cx, cy, 5, col);
    _display.drawCircle(cx, cy, 7, col);
    _display.fillRect(cx - 8, cy, 17, 9, COL_BG);   // untere Bogen-Hälften maskieren
    _display.fillCircle(cx, cy - 1, 1, col);         // Punkt
}

// Play-Dreieck (grün) oder Stop-Quadrat (rot)
void DisplayMgr::drawPlayStop(int16_t x, int16_t y, bool playing) {
    _display.fillRect(x, y, 12, 12, COL_BG);
    if (playing) {
        // Dreieck ▶ gleiche Größe wie Stop-Quadrat: 8×8 px bei (x+2, y+2)
        for (int8_t i = 0; i < 4; i++) {
            _display.drawFastVLine(x + 2 + i, y + 2 + i, 8 - 2 * i, COL_PLAY);
        }
    } else {
        // Gefülltes Stop-Quadrat ■ 8×8 px bei (x+2, y+2)
        _display.fillRect(x + 2, y + 2, 8, 8, COL_STOP);
    }
}

void DisplayMgr::renderAP() {
    _display.fillScreen(COL_BG);

    // ── HEADER (y=0..20) ─────────────────────────────────────
    // "iRadio" zentriert (kein Kanal-Box im Setup-Modus)
    _display.setTextSize(2);
    _display.setTextColor(COL_TITLE);
    _display.setCursor(28, 3);   // (128-72)/2 = 28
    _display.print("iRadio");

    // WiFi-Icon grau (kein Netz im AP-Modus)
    drawWiFiIcon(113, 3, false);

    // Trennlinie Header
    _display.drawFastHLine(0, 21, DISP_WIDTH, COL_TITLE);

    // ── "SETUP MODE" (y=30) ───────────────────────────────────
    // 10 Zeichen × 12 px = 120 px → x = (128-120)/2 = 4
    _display.setTextSize(2);
    _display.setTextColor(COL_TITLE);
    _display.setCursor(4, 30);
    _display.print("SETUP MODE");

    // ── Zweite Trennlinie (y=53) ─────────────────────────────
    _display.drawFastHLine(0, 53, DISP_WIDTH, COL_STATUS);

    // ── SSID ─────────────────────────────────────────────────
    _display.setTextSize(1);
    _display.setTextColor(COL_STATUS);
    _display.setCursor(2, 60);
    _display.print("SSID:");
    _display.setTextColor(COL_STATION);
    _display.setCursor(2, 70);
    _display.print(_apSsid.substring(0, 21));

    // ── Passwort ─────────────────────────────────────────────
    _display.setTextSize(1);
    _display.setTextColor(COL_STATUS);
    _display.setCursor(2, 84);
    _display.print("PW:");
    _display.setTextColor(COL_STATION);
    _display.setCursor(2, 94);
    _display.print(_apPass.substring(0, 21));

    // ── IP ───────────────────────────────────────────────────
    _display.setTextSize(1);
    _display.setTextColor(COL_STATUS);
    _display.setCursor(2, 108);
    _display.print("IP:");
    _display.setTextColor(COL_META);
    _display.setCursor(2, 118);
    _display.print(_apIp.substring(0, 21));
}

// 5 Qualitätsbalken rechts neben IP-Adresse, unten bündig
// x/y = obere linke Ecke der Balkengrafik (Breite 19, Höhe 8)
// level 0-5: Anzahl aktiver (farbiger) Balken, Rest grau
void DisplayMgr::drawSignalBars(int16_t x, int16_t y, uint8_t level) {
    const uint8_t BAR_W      = 3;
    const uint8_t GAP        = 1;
    const uint8_t BOX_H      = 8;
    const uint8_t heights[5] = {2, 3, 5, 6, 8};  // aufsteigend
    const uint16_t COL_ON    = COL_STATION;  // Cyan  (aktive Balken)
    const uint16_t COL_OFF   = COL_VOL_BG;  // Dunkelgrau (inaktive Balken)

    for (uint8_t i = 0; i < 5; i++) {
        int16_t bx  = x + i * (BAR_W + GAP);
        int16_t bh  = heights[i];
        int16_t by  = y + BOX_H - bh;  // unten bündig
        _display.fillRect(bx, by, BAR_W, bh, (i < level) ? COL_ON : COL_OFF);
    }
}
#endif

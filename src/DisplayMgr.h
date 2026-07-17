#pragma once
// ============================================================
//  DisplayMgr – 1.5" RGB OLED SSD1351 (SPI)
//  Aktivieren: DISPLAY_ENABLED = true in config.h
// ============================================================
#include <Arduino.h>
#include "config.h"

#if DISPLAY_ENABLED
#include <Adafruit_SSD1351.h>
#include <Adafruit_GFX.h>
#endif

class DisplayMgr {
public:
    void begin();

    // Daten nur speichern – render() läuft debounced über loop()
    void showStation(const String& name);
    void showMeta(const String& title);
    void showVolume(uint8_t percent);

    // Status/IP werden sofort gerendert (unabhängig vom Stream-Status)
    void showStatus(const String& status);
    void showIP(const String& ip);

    // AP-Modus: eigener Vollscreen mit SSID/PW/IP
    void showAPInfo(const String& ssid, const String& pass, const String& ip);

    void clear();

    // Aufrufen wenn Stream PLAYING erreicht → gibt Renderfreigabe
    void setStreamReady(bool ready);

    // Kanalindex (0-basiert) und WiFi-Status für Header-Icons
    void setChannel(uint8_t idx);
    void setWiFiConnected(bool connected);

    // Stream-Bitrate für Qualitätsbalken (kbps, 0 = kein Stream)
    void setBitrate(uint32_t kbps);

    // In loop() aufrufen (Core 1) – führt debounced render + Lauftext aus
    void loop();

private:
#if DISPLAY_ENABLED
#include <SPI.h>
    Adafruit_SSD1351 _display{DISP_WIDTH, DISP_HEIGHT, &SPI,
                               DISP_CS, DISP_DC, DISP_RST};
    String  _stationName;
    String  _metaTitle;
    uint8_t _volume        = 0;
    String  _statusMsg;
    uint8_t _channelIdx    = 0;
    bool    _wifiConnected = false;

    bool    _apMode  = false;
    String  _apSsid;
    String  _apPass;
    String  _apIp;

    bool     _streamReady = false;
    bool     _dirty       = false;
    uint32_t _renderAfter = 0;
    uint32_t _bitrateKbps = 0;  // zuletzt empfangener Bitraten-Wert

    bool     _volumeDirty       = false;
    uint32_t _volumeRenderAfter = 0;

    bool     _stationDirty       = false;  // Teilrender nur Sendername-Zeile
    uint32_t _stationRenderAfter = 0;
    bool     _metaDirty          = false;  // Teilrender nur Meta-Bereich
    uint32_t _metaRenderAfter    = 0;

    uint16_t _stationScroll = 0;
    uint32_t _nextScrollMs  = 0;

    static constexpr uint32_t DEBOUNCE_STREAM_MS = 400;
    static constexpr uint32_t DEBOUNCE_STATUS_MS = 80;
    static constexpr uint32_t SCROLL_INTERVAL_MS = 350;
    static constexpr uint8_t  STATION_MAX_CHARS  = 21;

    void scheduleRender(uint32_t delayMs);
    void render();
    void renderVolume();
    void renderStation();
    void renderMeta();
    void drawVolumeBar(uint8_t percent);
    void drawWiFiIcon(int16_t x, int16_t y, bool connected);
    void drawPlayStop(int16_t x, int16_t y, bool playing);
    void drawSignalBars(int16_t x, int16_t y, uint8_t level);  // 0-5 aktive Balken
    void renderAP();
#endif
};

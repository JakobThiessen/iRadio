#pragma once
// ============================================================
//  LedMgr – WS2812 RGB-LED Statusanzeige
//  6 Pixel extern (GPIO46, J5):
//    Index 0..4 = Kanal-Anzeige (erste 5 Sender, Farbe konfigurierbar)
//    Index 5    = Statusanzeige (Play/Stop/Fehler/usw., wie bisher)
// ============================================================
#include <FastLED.h>
#include <Preferences.h>
#include "config.h"

enum class LedState {
    OFF,
    BOOT,
    CONNECTING,   // Gelb pulsierend
    AP_MODE,      // Blau pulsierend
    PLAYING,      // Grün dauerhaft
    STOPPED,      // Cyan dauerhaft
    BUFFERING,    // Lila pulsierend
    ERROR         // Rot pulsierend
};

class LedMgr {
public:
    void begin();
    void setState(LedState state);
    void loop();   // Aufrufen in main loop()

    // Kanal-Anzeige (erste 5 Sender)
    void     setActiveChannel(int8_t idx);           // -1 = kein Kanal aus der Liste aktiv
    void     setChannelColor(uint8_t idx, uint32_t rgb);  // rgb = 0xRRGGBB, persistiert in NVS
    uint32_t getChannelColor(uint8_t idx) const;

private:
    CRGB     _leds[LED_COUNT];
    CRGB     _channelColors[LED_CHANNEL_COUNT];
    int8_t   _activeChannel = -1;
    LedState _state      = LedState::OFF;
    uint8_t  _brightness = 0;
    int8_t   _direction  = 1;
    uint32_t _lastTick   = 0;
    Preferences _prefs;

    CRGB stateColor() const;
    bool isPulsing() const;
    void loadChannelColors();
};

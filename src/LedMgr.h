#pragma once
// ============================================================
//  LedMgr – WS2812 RGB-LED Statusanzeige
// ============================================================
#include <FastLED.h>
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

private:
    CRGB _leds[LED_COUNT];
    LedState _state      = LedState::OFF;
    uint8_t  _brightness = 0;
    int8_t   _direction  = 1;
    uint32_t _lastTick   = 0;

    CRGB stateColor() const;
    bool isPulsing() const;
};

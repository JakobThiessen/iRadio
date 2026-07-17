// ============================================================
//  LedMgr – Implementierung
// ============================================================
#include "LedMgr.h"

void LedMgr::begin() {
    FastLED.addLeds<WS2812, LED_PIN, GRB>(_leds, LED_COUNT);
    FastLED.setBrightness(50);
    setState(LedState::BOOT);
}

void LedMgr::setState(LedState state) {
    _state      = state;
    _brightness = isPulsing() ? 0 : 200;
    _direction  = 1;
    loop();
}

void LedMgr::loop() {
    uint32_t now = millis();
    if (now - _lastTick < 12) return;  // ~80 Hz Aktualisierung
    _lastTick = now;

    if (_state == LedState::OFF) {
        _leds[0] = CRGB::Black;
        FastLED.show();
        return;
    }

    if (isPulsing()) {
        _brightness += _direction * 3;
        if (_brightness >= 240) { _brightness = 240; _direction = -1; }
        if (_brightness <= 5)   { _brightness = 5;   _direction =  1; }
        _leds[0] = stateColor();
        _leds[0].nscale8_video(_brightness);
    } else {
        _leds[0] = stateColor();
    }
    FastLED.show();
}

CRGB LedMgr::stateColor() const {
    switch (_state) {
        case LedState::BOOT:       return CRGB::White;
        case LedState::CONNECTING: return CRGB::Yellow;
        case LedState::AP_MODE:    return CRGB::Blue;
        case LedState::PLAYING:    return CRGB::Green;
        case LedState::STOPPED:    return CRGB::Cyan;
        case LedState::BUFFERING:  return CRGB::Purple;
        case LedState::ERROR:      return CRGB::Red;
        default:                   return CRGB::Black;
    }
}

bool LedMgr::isPulsing() const {
    return _state == LedState::CONNECTING
        || _state == LedState::AP_MODE
        || _state == LedState::BUFFERING
        || _state == LedState::ERROR;
}

// ============================================================
//  LedMgr – Implementierung
// ============================================================
#include "LedMgr.h"

// Default-Kanalfarben (Rot, Grün, Blau, Gelb, Magenta) – überschreibbar
// per Web-Interface (Settings), persistiert in NVS.
static const CRGB DEFAULT_CHANNEL_COLORS[LED_CHANNEL_COUNT] = {
    CRGB::Red, CRGB::Green, CRGB::Blue, CRGB::Yellow, CRGB::Magenta
};

void LedMgr::begin() {
    FastLED.addLeds<WS2812, LED_PIN, GRB>(_leds, LED_COUNT);
    FastLED.setBrightness(50);
    loadChannelColors();
    setState(LedState::BOOT);
}

void LedMgr::loadChannelColors() {
    _prefs.begin(NVS_NAMESPACE, true);
    char key[16];
    for (uint8_t i = 0; i < LED_CHANNEL_COUNT; i++) {
        snprintf(key, sizeof(key), NVS_LED_COLOR_FMT, i);
        const CRGB& def = DEFAULT_CHANNEL_COLORS[i];
        uint32_t defPacked = ((uint32_t)def.r << 16) | ((uint32_t)def.g << 8) | def.b;
        uint32_t stored = _prefs.getUInt(key, defPacked);
        _channelColors[i] = CRGB((stored >> 16) & 0xFF, (stored >> 8) & 0xFF, stored & 0xFF);
    }
    _prefs.end();
}

void LedMgr::setChannelColor(uint8_t idx, uint32_t rgb) {
    if (idx >= LED_CHANNEL_COUNT) return;
    rgb &= 0xFFFFFF;
    _channelColors[idx] = CRGB((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
    char key[16];
    snprintf(key, sizeof(key), NVS_LED_COLOR_FMT, idx);
    _prefs.begin(NVS_NAMESPACE, false);
    _prefs.putUInt(key, rgb);
    _prefs.end();
}

uint32_t LedMgr::getChannelColor(uint8_t idx) const {
    if (idx >= LED_CHANNEL_COUNT) return 0;
    const CRGB& c = _channelColors[idx];
    return ((uint32_t)c.r << 16) | ((uint32_t)c.g << 8) | c.b;
}

void LedMgr::setActiveChannel(int8_t idx) {
    _activeChannel = (idx >= 0 && idx < LED_CHANNEL_COUNT) ? idx : -1;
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

    // Kanal-Anzeige (Index 0..LED_CHANNEL_COUNT-1) – nur der aktive Kanal leuchtet
    for (uint8_t i = 0; i < LED_CHANNEL_COUNT; i++) {
        _leds[i] = (i == _activeChannel) ? _channelColors[i] : CRGB::Black;
    }

    // Statusanzeige (letzter Pixel) – wie bisher
    if (_state == LedState::OFF) {
        _leds[LED_STATUS_IDX] = CRGB::Black;
        FastLED.show();
        return;
    }

    if (isPulsing()) {
        _brightness += _direction * 3;
        if (_brightness >= 240) { _brightness = 240; _direction = -1; }
        if (_brightness <= 5)   { _brightness = 5;   _direction =  1; }
        _leds[LED_STATUS_IDX] = stateColor();
        _leds[LED_STATUS_IDX].nscale8_video(_brightness);
    } else {
        _leds[LED_STATUS_IDX] = stateColor();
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

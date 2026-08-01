#pragma once
// ============================================================
//  VolumeMgr – Potentiometer-Auslesen mit Moving-Average
// ============================================================
#include <Arduino.h>
#include <Preferences.h>
#include <functional>
#include "config.h"

class VolumeMgr {
public:
    void begin();

    // Soll in der Audio-Task aufgerufen werden (~50 ms Intervall)
    // Gibt true zurück wenn sich der Wert geändert hat
    bool update();

    uint8_t getVolume()  const { return _volume; }  // 0..100 (%)
    uint8_t getPercent() const { return _volume; }   // identisch, Volume ist bereits Prozent

    // Manuelle Setzung (z.B. über Webinterface oder Poti)
    void setVolume(uint8_t vol);

    // Callback wird bei jeder Lautstärkeänderung aufgerufen (Poti + Web)
    void onVolumeChange(std::function<void(uint8_t vol, uint8_t percent)> cb) { _onVolChange = cb; }

private:
    Preferences _prefs;
    uint8_t  _volume     = 10;
    uint16_t _samples[POT_SAMPLES] = {};
    uint8_t  _sampleIdx  = 0;
    uint16_t _lastAvg    = 0;
    uint32_t _lastRead   = 0;

    std::function<void(uint8_t, uint8_t)> _onVolChange;

    uint16_t readAvg();
    void notifyChange();
};

// ============================================================
//  VolumeMgr – Implementierung
// ============================================================
#include "VolumeMgr.h"

void VolumeMgr::begin() {
#if POT_ENABLED
    analogReadResolution(12);   // 0–4095
    analogSetAttenuation(ADC_11db);  // 0–3.3 V Bereich
    // Puffer vorwärmen
    for (uint8_t i = 0; i < POT_SAMPLES; i++) {
        _samples[i] = analogRead(POT_PIN);
    }
    _lastAvg = readAvg();
    _volume  = map(_lastAvg, 0, 4095, VOLUME_MIN, VOLUME_MAX);
#else
    // Lautstärke aus NVS laden, beim Start max. 30 % (= vol 6)
    _prefs.begin(NVS_NAMESPACE, true);
    uint8_t saved = _prefs.getUChar(NVS_VOLUME, 10);
    _prefs.end();
    _volume = constrain(saved, (uint8_t)VOLUME_MIN, (uint8_t)(VOLUME_MAX * 30 / 100));
    Serial.printf("[Vol] NVS geladen: %d (gespeichert: %d)\n", _volume, saved);
#endif
}

bool VolumeMgr::update() {
#if !POT_ENABLED
    return false;
#endif
    uint32_t now = millis();
    if (now - _lastRead < 50) return false;  // 50 ms Abtastrate
    _lastRead = now;

    _samples[_sampleIdx] = analogRead(POT_PIN);
    _sampleIdx = (_sampleIdx + 1) % POT_SAMPLES;

    uint16_t avg = readAvg();

    // Hysterese: Änderung ignorieren wenn kleiner als Schwellwert
    if (abs((int)avg - (int)_lastAvg) < POT_HYSTERESIS) return false;

    _lastAvg = avg;
    uint8_t newVol = (uint8_t)map(avg, 0, 4095, VOLUME_MIN, VOLUME_MAX);
    if (newVol == _volume) return false;

    _volume = newVol;
    notifyChange();
    return true;
}

void VolumeMgr::setVolume(uint8_t vol) {
    _volume = constrain(vol, VOLUME_MIN, VOLUME_MAX);
    _prefs.begin(NVS_NAMESPACE, false);
    _prefs.putUChar(NVS_VOLUME, _volume);
    _prefs.end();
    notifyChange();
}

void VolumeMgr::notifyChange() {
    if (_onVolChange) _onVolChange(_volume, getPercent());
}

uint16_t VolumeMgr::readAvg() {
    uint32_t sum = 0;
    for (uint8_t i = 0; i < POT_SAMPLES; i++) sum += _samples[i];
    return (uint16_t)(sum / POT_SAMPLES);
}

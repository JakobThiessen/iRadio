#pragma once
// ============================================================
//  EQProfileMgr – Benutzerdefinierte 15-Band EQ-Profile (LittleFS/JSON)
//  Die vorbelegten Genre-Presets (Flat, Rock, Pop, ...) leben rein im
//  Web-Interface (JS-Konstanten) – hier werden nur eigene, vom Nutzer
//  angelegte Profile persistiert.
// ============================================================
#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <vector>
#include "config.h"

struct EQProfile {
    uint8_t id;
    String  name;
    int8_t  gains[15];
};

class EQProfileMgr {
public:
    void begin();

    bool load();               // Aus LittleFS laden
    bool save();               // In LittleFS speichern

    const std::vector<EQProfile>& getAll() const { return _profiles; }
    const EQProfile* getById(uint8_t id) const;

    bool add(const String& name, const int8_t gains[15]);
    bool remove(uint8_t id);
    bool update(uint8_t id, const String& name, const int8_t gains[15]);

    // Für Import: komplette Liste ersetzen
    void replaceAll(const std::vector<EQProfile>& profiles);

    // JSON-Serialisierung für API
    String toJson() const;

private:
    std::vector<EQProfile> _profiles;
    uint8_t                 _nextId = 1;
};

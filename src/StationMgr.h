#pragma once
// ============================================================
//  StationMgr – Senderverwaltung (LittleFS / JSON)
// ============================================================
#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <vector>
#include "config.h"

struct Station {
    uint8_t  id;
    String   name;
    String   url;
    String   genre;
};

class StationMgr {
public:
    void    begin();

    bool    load();               // Aus LittleFS laden
    bool    save();               // In LittleFS speichern

    const std::vector<Station>& getAll() const { return _stations; }
    const Station* getById(uint8_t id) const;
    const Station* getCurrent() const;

    bool    add(const String& name, const String& url, const String& genre = "");
    bool    remove(uint8_t id);
    bool    update(uint8_t id, const String& name, const String& url, const String& genre);

    void    setCurrent(uint8_t idx);  // Index in der Liste (nicht ID)
    uint8_t getCurrentIndex() const  { return _currentIdx; }
    void    next();
    void    prev();

    // JSON-Serialisierung für API
    String  toJson() const;

private:
    std::vector<Station> _stations;
    uint8_t              _currentIdx = 0;
    uint8_t              _nextId     = 1;

    void installDefaults();
};

// ============================================================
//  EQProfileMgr – Implementierung
// ============================================================
#include "EQProfileMgr.h"

void EQProfileMgr::begin() {
    load();
    Serial.printf("[EQProfile] %d benutzerdefinierte Profile geladen\n", (int)_profiles.size());
}

bool EQProfileMgr::load() {
    if (!LittleFS.exists(EQ_PROFILES_FILE)) return false;

    File f = LittleFS.open(EQ_PROFILES_FILE, "r");
    if (!f) return false;

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, f);
    f.close();
    if (err) {
        Serial.printf("[EQProfile] JSON-Fehler: %s\n", err.c_str());
        return false;
    }

    _profiles.clear();
    _nextId = 1;

    JsonArray arr = doc["profiles"].as<JsonArray>();
    for (JsonObject obj : arr) {
        EQProfile p;
        p.id   = obj["id"]   | _nextId;
        p.name = obj["name"].as<String>();
        JsonArray gArr = obj["gains"].as<JsonArray>();
        for (uint8_t i = 0; i < 15; i++)
            p.gains[i] = (i < gArr.size()) ? constrain((int)(gArr[i] | 0), -15, 15) : 0;
        _profiles.push_back(p);
        if (p.id >= _nextId) _nextId = p.id + 1;
    }
    return true;
}

bool EQProfileMgr::save() {
    File f = LittleFS.open(EQ_PROFILES_FILE, "w");
    if (!f) {
        Serial.println("[EQProfile] Konnte Datei nicht schreiben");
        return false;
    }
    JsonDocument doc;
    JsonArray arr = doc["profiles"].to<JsonArray>();
    for (const auto& p : _profiles) {
        JsonObject obj = arr.add<JsonObject>();
        obj["id"]   = p.id;
        obj["name"] = p.name;
        JsonArray gArr = obj["gains"].to<JsonArray>();
        for (uint8_t i = 0; i < 15; i++) gArr.add(p.gains[i]);
    }
    serializeJson(doc, f);
    f.close();
    return true;
}

bool EQProfileMgr::add(const String& name, const int8_t gains[15]) {
    if (name.isEmpty()) return false;
    EQProfile p;
    p.id = _nextId++;
    p.name = name;
    memcpy(p.gains, gains, 15);
    _profiles.push_back(p);
    return save();
}

bool EQProfileMgr::remove(uint8_t id) {
    for (auto it = _profiles.begin(); it != _profiles.end(); ++it) {
        if (it->id == id) {
            _profiles.erase(it);
            return save();
        }
    }
    return false;
}

bool EQProfileMgr::update(uint8_t id, const String& name, const int8_t gains[15]) {
    if (name.isEmpty()) return false;
    for (auto& p : _profiles) {
        if (p.id == id) {
            p.name = name;
            memcpy(p.gains, gains, 15);
            return save();
        }
    }
    return false;
}

const EQProfile* EQProfileMgr::getById(uint8_t id) const {
    for (const auto& p : _profiles)
        if (p.id == id) return &p;
    return nullptr;
}

void EQProfileMgr::replaceAll(const std::vector<EQProfile>& profiles) {
    _profiles = profiles;
    _nextId = 1;
    for (const auto& p : _profiles)
        if (p.id >= _nextId) _nextId = p.id + 1;
    save();
}

String EQProfileMgr::toJson() const {
    JsonDocument doc;
    JsonArray arr = doc["profiles"].to<JsonArray>();
    for (const auto& p : _profiles) {
        JsonObject obj = arr.add<JsonObject>();
        obj["id"]   = p.id;
        obj["name"] = p.name;
        JsonArray gArr = obj["gains"].to<JsonArray>();
        for (uint8_t i = 0; i < 15; i++) gArr.add(p.gains[i]);
    }
    String out;
    serializeJson(doc, out);
    return out;
}

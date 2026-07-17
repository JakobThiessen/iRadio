// ============================================================
//  StationMgr – Implementierung
// ============================================================
#include "StationMgr.h"

void StationMgr::begin() {
    if (!load()) {
        Serial.println("[Stations] Keine Datei gefunden – lade Standardsender");
        installDefaults();
        save();
    }
    Serial.printf("[Stations] %d Sender geladen\n", (int)_stations.size());
}

bool StationMgr::load() {
    if (!LittleFS.exists(STATIONS_FILE)) return false;

    File f = LittleFS.open(STATIONS_FILE, "r");
    if (!f) return false;

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, f);
    f.close();
    if (err) {
        Serial.printf("[Stations] JSON-Fehler: %s\n", err.c_str());
        return false;
    }

    _stations.clear();
    _nextId = 1;

    JsonArray arr = doc["stations"].as<JsonArray>();
    for (JsonObject obj : arr) {
        Station s;
        s.id    = obj["id"]    | _nextId;
        s.name  = obj["name"].as<String>();
        s.url   = obj["url"].as<String>();
        s.genre = obj["genre"] | "";
        _stations.push_back(s);
        if (s.id >= _nextId) _nextId = s.id + 1;
    }
    _currentIdx = doc["current"] | 0;
    if (_currentIdx >= _stations.size()) _currentIdx = 0;
    return !_stations.empty();
}

bool StationMgr::save() {
    File f = LittleFS.open(STATIONS_FILE, "w");
    if (!f) {
        Serial.println("[Stations] Konnte Datei nicht schreiben");
        return false;
    }
    JsonDocument doc;
    JsonArray arr = doc["stations"].to<JsonArray>();
    for (const auto& s : _stations) {
        JsonObject obj = arr.add<JsonObject>();
        obj["id"]    = s.id;
        obj["name"]  = s.name;
        obj["url"]   = s.url;
        obj["genre"] = s.genre;
    }
    doc["current"] = _currentIdx;
    serializeJson(doc, f);
    f.close();
    return true;
}

bool StationMgr::add(const String& name, const String& url, const String& genre) {
    if (name.isEmpty() || url.isEmpty()) return false;
    Station s;
    s.id    = _nextId++;
    s.name  = name;
    s.url   = url;
    s.genre = genre;
    _stations.push_back(s);
    return save();
}

bool StationMgr::remove(uint8_t id) {
    for (auto it = _stations.begin(); it != _stations.end(); ++it) {
        if (it->id == id) {
            _stations.erase(it);
            if (_currentIdx >= _stations.size() && !_stations.empty())
                _currentIdx = _stations.size() - 1;
            return save();
        }
    }
    return false;
}

bool StationMgr::update(uint8_t id, const String& name, const String& url, const String& genre) {
    if (name.isEmpty() || url.isEmpty()) return false;
    for (auto& s : _stations) {
        if (s.id == id) {
            s.name  = name;
            s.url   = url;
            s.genre = genre;
            return save();
        }
    }
    return false;
}

const Station* StationMgr::getById(uint8_t id) const {
    for (const auto& s : _stations)
        if (s.id == id) return &s;
    return nullptr;
}

const Station* StationMgr::getCurrent() const {
    if (_stations.empty()) return nullptr;
    return &_stations[_currentIdx];
}

void StationMgr::setCurrent(uint8_t idx) {
    if (idx < _stations.size()) _currentIdx = idx;
}

void StationMgr::next() {
    if (_stations.empty()) return;
    _currentIdx = (_currentIdx + 1) % _stations.size();
}

void StationMgr::prev() {
    if (_stations.empty()) return;
    _currentIdx = (_currentIdx == 0) ? _stations.size() - 1 : _currentIdx - 1;
}

String StationMgr::toJson() const {
    JsonDocument doc;
    JsonArray arr = doc["stations"].to<JsonArray>();
    for (const auto& s : _stations) {
        JsonObject obj = arr.add<JsonObject>();
        obj["id"]    = s.id;
        obj["name"]  = s.name;
        obj["url"]   = s.url;
        obj["genre"] = s.genre;
    }
    doc["current"] = _currentIdx;
    String out;
    serializeJson(doc, out);
    return out;
}

void StationMgr::installDefaults() {
    _stations.clear();
    _nextId = 1;
    add("Bayern 3",         "https://br-br3-live.cast.addradio.de/br/br3/live/mp3/128/stream.mp3",    "Pop");
    add("SWR3",             "https://liveradio.swr.de/sw282p3/swr3/play.mp3",                         "Pop");
    add("Deutschlandfunk",  "https://st01.sslstream.dlf.de/dlf/01/128/mp3/stream.mp3",                "Info");
    add("1LIVE",            "https://wdr-1live-live.icecastssl.wdr.de/wdr/1live/live/mp3/128/stream.mp3", "Pop");
    add("Radio Paradise",   "http://stream.radioparadise.com/mp3-128",                                "Rock/Mix");
    add("Antenne Bayern",   "https://s3-webradio.antenne.de/antenne/stream/mp3",                      "Pop");
}

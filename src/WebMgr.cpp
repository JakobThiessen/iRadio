// ============================================================
//  WebMgr – Implementierung
// ============================================================
#include "WebMgr.h"
#include <AsyncJson.h>

void WebMgr::begin() {
    setupWebSocket();
    setupRoutes();
    _server.begin();
    Serial.println("[Web] Server gestartet auf Port 80");
}

void WebMgr::setupWebSocket() {
    _ws.onEvent([this](AsyncWebSocket* server, AsyncWebSocketClient* client,
                        AwsEventType type, void* arg, uint8_t* data, size_t len) {
        if (type == WS_EVT_CONNECT) {
            Serial.printf("[WS] Client #%u verbunden\n", client->id());
            // Aktuellen Status sofort senden
            client->text(buildStatusJson());
        } else if (type == WS_EVT_DISCONNECT) {
            Serial.printf("[WS] Client #%u getrennt\n", client->id());
        }
    });
    _server.addHandler(&_ws);
}

void WebMgr::setupRoutes() {
    // ── GET /api/status ─────────────────────────────────────
    _server.on("/api/status", HTTP_GET, [this](AsyncWebServerRequest* req) {
        req->send(200, "application/json", buildStatusJson());
    });

    // ── GET /api/stations ───────────────────────────────────
    _server.on("/api/stations", HTTP_GET, [this](AsyncWebServerRequest* req) {
        req->send(200, "application/json", _stations.toJson());
    });

    // ── POST /api/stations/update (vor addStation registrieren – Prefix-Match-Fix) ──
    AsyncCallbackJsonWebHandler* editStation = new AsyncCallbackJsonWebHandler(
        "/api/stations/update",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            JsonObject obj = json.as<JsonObject>();
            uint8_t id   = obj["id"]    | 0;
            String name  = obj["name"]  | "";
            String url   = obj["url"]   | "";
            String genre = obj["genre"] | "";
            if (_stations.update(id, name, url, genre)) {
                req->send(200, "application/json", "{\"ok\":true}");
                broadcastStatus();
            } else {
                req->send(400, "application/json", "{\"ok\":false,\"error\":\"Update fehlgeschlagen\"}");
            }
        }
    );
    _server.addHandler(editStation);

    // ── POST /api/stations ──────────────────────────────────
    AsyncCallbackJsonWebHandler* addStation = new AsyncCallbackJsonWebHandler(
        "/api/stations",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            JsonObject obj = json.as<JsonObject>();
            String name  = obj["name"]  | "";
            String url   = obj["url"]   | "";
            String genre = obj["genre"] | "";
            if (_stations.add(name, url, genre)) {
                req->send(200, "application/json", "{\"ok\":true}");
                broadcastStatus();
            } else {
                req->send(400, "application/json", "{\"ok\":false,\"error\":\"Ungültige Daten\"}");
            }
        }
    );
    _server.addHandler(addStation);

    // ── DELETE /api/stations/{id} ───────────────────────────
    _server.on("^/api/stations/([0-9]+)$", HTTP_DELETE,
        [this](AsyncWebServerRequest* req) {
            uint8_t id = (uint8_t)req->pathArg(0).toInt();
            if (_stations.remove(id)) {
                req->send(200, "application/json", "{\"ok\":true}");
                broadcastStatus();
            } else {
                req->send(404, "application/json", "{\"ok\":false}");
            }
        }
    );

    // ── GET /api/play/{id} ──────────────────────────────────
    _server.on("^/api/play/([0-9]+)$", HTTP_GET,
        [this](AsyncWebServerRequest* req) {
            uint8_t id = (uint8_t)req->pathArg(0).toInt();
            const Station* s = _stations.getById(id);
            if (s) {
                // Index in der Liste setzen
                const auto& all = _stations.getAll();
                for (size_t i = 0; i < all.size(); i++) {
                    if (all[i].id == id) { _stations.setCurrent(i); break; }
                }
                _audio.play(*s);
                req->send(200, "application/json", "{\"ok\":true}");
                broadcastStatus();
            } else {
                req->send(404, "application/json", "{\"ok\":false}");
            }
        }
    );

    // ── GET /api/stop ───────────────────────────────────────
    _server.on("/api/stop", HTTP_GET, [this](AsyncWebServerRequest* req) {
        _audio.stop();
        req->send(200, "application/json", "{\"ok\":true}");
        broadcastStatus();
    });

    // ── GET /api/next ───────────────────────────────────────
    _server.on("/api/next", HTTP_GET, [this](AsyncWebServerRequest* req) {
        _stations.next();
        const Station* s = _stations.getCurrent();
        if (s) _audio.play(*s);
        req->send(200, "application/json", "{\"ok\":true}");
        broadcastStatus();
    });

    // ── GET /api/prev ───────────────────────────────────────
    _server.on("/api/prev", HTTP_GET, [this](AsyncWebServerRequest* req) {
        _stations.prev();
        const Station* s = _stations.getCurrent();
        if (s) _audio.play(*s);
        req->send(200, "application/json", "{\"ok\":true}");
        broadcastStatus();
    });

    // ── POST /api/volume ────────────────────────────────────
    AsyncCallbackJsonWebHandler* setVolume = new AsyncCallbackJsonWebHandler(
        "/api/volume",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            uint8_t vol = json["volume"] | 255;
            if (vol <= 21) {
                _volume.setVolume(vol);
                _audio.setVolume(vol);
                req->send(200, "application/json", "{\"ok\":true}");
            } else {
                req->send(400, "application/json", "{\"ok\":false}");
            }
        }
    );
    _server.addHandler(setVolume);

    // ── POST /api/wifi ──────────────────────────────────────
    AsyncCallbackJsonWebHandler* setWifi = new AsyncCallbackJsonWebHandler(
        "/api/wifi",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            String ssid = json["ssid"] | "";
            String pass = json["pass"] | "";
            if (_wifi.saveCredentials(ssid, pass)) {
                req->send(200, "application/json", "{\"ok\":true}");
            } else {
                req->send(400, "application/json", "{\"ok\":false}");
            }
        }
    );
    _server.addHandler(setWifi);

    // ── POST /api/wifi/reset ────────────────────────────────
    _server.on("/api/wifi/reset", HTTP_POST, [this](AsyncWebServerRequest* req) {
        req->send(200, "application/json", "{\"ok\":true}");
        delay(500);
        _wifi.resetCredentials();
    });

    // ── POST /api/ota/fs ─────────────────────────────────────
    // Filesystem-Update via HTTP-Upload (LittleFS .bin) – kein Neustart
    _server.on("/api/ota/fs", HTTP_POST,
        [](AsyncWebServerRequest* req) {
            bool ok = !Update.hasError();
            req->send(200, "application/json",
                ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"FS-Flash fehlgeschlagen\"}");
            if (ok) {
                LittleFS.begin(false);  // Neu einbinden nach Flash
            }
        },
        [](AsyncWebServerRequest* req, String filename,
           size_t index, uint8_t* data, size_t len, bool final) {
            if (index == 0) {
                Serial.printf("[OTA-FS] Start: %s\n", filename.c_str());
                LittleFS.end();  // Aushängen vor dem Flash
                if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_SPIFFS)) {
                    Serial.print("[OTA-FS] Fehler: ");
                    Update.printError(Serial);
                }
            }
            if (Update.isRunning()) {
                if (Update.write(data, len) != len) {
                    Serial.print("[OTA-FS] Schreibfehler: ");
                    Update.printError(Serial);
                }
            }
            if (final) {
                if (Update.end(true)) {
                    Serial.printf("[OTA-FS] Fertig: %u Bytes\n", index + len);
                } else {
                    Serial.print("[OTA-FS] Abschlussfehler: ");
                    Update.printError(Serial);
                }
            }
        }
    );

    // ── POST /api/ota ────────────────────────────────────────
    // Firmware-Update via HTTP-Upload (.bin)
    _server.on("/api/ota", HTTP_POST,
        // Antwort nach Abschluss des Uploads
        [](AsyncWebServerRequest* req) {
            bool ok = !Update.hasError();
            AsyncWebServerResponse* res = req->beginResponse(
                200, "application/json",
                ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"Flash fehlgeschlagen\"}"
            );
            res->addHeader("Connection", "close");
            req->send(res);
            if (ok) {
                delay(500);
                ESP.restart();
            }
        },
        // Chunk-Handler für eingehende Binärdaten
        [](AsyncWebServerRequest* req, String filename,
           size_t index, uint8_t* data, size_t len, bool final) {
            if (index == 0) {
                Serial.printf("[OTA] Start: %s\n", filename.c_str());
                if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) {
                    Serial.print("[OTA] Fehler: ");
                    Update.printError(Serial);
                }
            }
            if (Update.isRunning()) {
                if (Update.write(data, len) != len) {
                    Serial.print("[OTA] Schreibfehler: ");
                    Update.printError(Serial);
                }
            }
            if (final) {
                if (Update.end(true)) {
                    Serial.printf("[OTA] Fertig: %u Bytes\n", index + len);
                } else {
                    Serial.print("[OTA] Abschlussfehler: ");
                    Update.printError(Serial);
                }
            }
        }
    );

    // ── Statische Dateien aus LittleFS (muss zuletzt stehen!) ─
    _server.serveStatic("/", LittleFS, "/")
           .setDefaultFile("index.html")
           .setCacheControl("no-store");  // kein Browser-Cache

    // ── Fallback 404 ────────────────────────────────────────
    _server.onNotFound([this](AsyncWebServerRequest* req) {
        handleNotFound(req);
    });
}

// Stellt sicher dass ein String valides UTF-8 ist.
// Latin-1-Bytes (>0x7F) werden in ihre UTF-8-Entsprechung umgewandelt;
// bereits valide Multi-Byte-UTF-8-Sequenzen werden unverändert durchgereicht.
static String sanitizeUtf8(const String& s) {
    String out;
    out.reserve(s.length() + 16);
    size_t i = 0;
    while (i < s.length()) {
        uint8_t b = (uint8_t)s[i];
        if (b < 0x80) {
            out += (char)b; i++;                          // ASCII
        } else if (b >= 0xC2 && b <= 0xDF
                   && i + 1 < s.length()
                   && ((uint8_t)s[i+1] & 0xC0) == 0x80) {
            out += (char)s[i]; out += (char)s[i+1]; i += 2; // valides 2-Byte-UTF-8
        } else if (b >= 0xE0 && b <= 0xEF
                   && i + 2 < s.length()
                   && ((uint8_t)s[i+1] & 0xC0) == 0x80
                   && ((uint8_t)s[i+2] & 0xC0) == 0x80) {
            out += (char)s[i]; out += (char)s[i+1]; out += (char)s[i+2]; i += 3; // valides 3-Byte-UTF-8
        } else if (b >= 0xF0 && b <= 0xF4
                   && i + 3 < s.length()
                   && ((uint8_t)s[i+1] & 0xC0) == 0x80
                   && ((uint8_t)s[i+2] & 0xC0) == 0x80
                   && ((uint8_t)s[i+3] & 0xC0) == 0x80) {
            out += (char)s[i]; out += (char)s[i+1]; out += (char)s[i+2]; out += (char)s[i+3]; i += 4; // valides 4-Byte-UTF-8
        } else {
            // Ungültiges UTF-8 → als Latin-1 interpretieren und zu UTF-8 konvertieren
            if (b < 0xC0) { out += (char)0xC2; out += (char)b; }
            else           { out += (char)0xC3; out += (char)(b - 0x40); }
            i++;
        }
    }
    return out;
}

void WebMgr::broadcastStatus() {
    if (_ws.count() == 0) return;
    _ws.textAll(buildStatusJson());
}

void WebMgr::broadcastMeta(const String& station, const String& title) {
    if (_ws.count() == 0) return;
    JsonDocument doc;
    doc["type"]    = "meta";
    doc["station"] = sanitizeUtf8(station);
    doc["title"]   = sanitizeUtf8(title);
    String out;
    serializeJson(doc, out);
    _ws.textAll(out);
}

String WebMgr::buildStatusJson() const {
    JsonDocument doc;
    doc["type"]    = "status";
    doc["playing"] = _audio.isPlaying();
    doc["volume"]  = _audio.getVolume();
    doc["volPct"]  = _volume.getPercent();
    doc["station"] = sanitizeUtf8(_audio.getStationName());
    doc["title"]   = sanitizeUtf8(_audio.getMetaTitle());
    doc["bitrate"] = _audio.getBitrate();   // kbps, 0 = kein Stream
    doc["wifiConnected"] = _wifi.isConnected();
    doc["apMode"]        = _wifi.isAPMode();
    doc["ip"]    = _wifi.getIP();
    doc["ssid"]  = _wifi.getSSID();
    doc["currentIdx"] = _stations.getCurrentIndex();

    const Station* cur = _stations.getCurrent();
    if (cur) doc["currentId"] = cur->id;

    String out;
    serializeJson(doc, out);
    return out;
}

void WebMgr::handleNotFound(AsyncWebServerRequest* req) {
    req->send(404, "text/plain", "Nicht gefunden");
}

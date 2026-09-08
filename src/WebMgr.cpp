// ============================================================
//  WebMgr – Implementierung
// ============================================================
#include "WebMgr.h"
#include "config.h"
#include "DebugLog.h"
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

    // ── GET /api/debuglog – Ringpuffer der letzten Debug-Meldungen ──
    _server.on("/api/debuglog", HTTP_GET, [](AsyncWebServerRequest* req) {
        req->send(200, "text/plain; charset=utf-8", DebugLog::getAll());
    });

    // ── POST /api/debuglog/clear – Ringpuffer leeren ─────────
    _server.on("/api/debuglog/clear", HTTP_POST, [](AsyncWebServerRequest* req) {
        DebugLog::clear();
        req->send(200, "text/plain", "ok");
    });

    // ── GET /debug – einfache Live-Log-Seite (kein Serial-Monitor nötig) ──
    _server.on("/debug", HTTP_GET, [](AsyncWebServerRequest* req) {
        static const char page[] PROGMEM = R"HTML(<!DOCTYPE html>
<html><head><meta charset="utf-8"><title>iRadio Debug-Log</title>
<style>
body{background:#111;color:#0f0;font-family:monospace;margin:0;padding:8px;}
pre{white-space:pre-wrap;word-break:break-all;font-size:13px;line-height:1.4;margin:0;}
h3{color:#0ff;font-family:sans-serif;display:inline-block;margin:0 12px 8px 0;}
.err{color:#f33;font-weight:bold;}
.warn{color:#fc3;}
button{background:#222;color:#0ff;border:1px solid #0ff;border-radius:4px;padding:4px 10px;font-family:sans-serif;cursor:pointer;}
button:active{background:#0ff;color:#111;}
</style></head><body>
<h3>iRadio Debug-Log (Auto-Refresh 1s)</h3>
<button id="clearBtn">Log leeren</button>
<pre id="log">lade...</pre>
<script>
function escapeHtml(s){
  return s.replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');
}
function colorize(text){
  return text.split('\n').map(line => {
    const esc = escapeHtml(line);
    if (/\[ESP-E\]|FEHLER|Fehler|Stream-Ende|Aussetzer/.test(line)) return '<span class="err">'+esc+'</span>';
    if (/\[ESP-W\]|Reconnect|WARN/.test(line)) return '<span class="warn">'+esc+'</span>';
    return esc;
  }).join('\n');
}
async function tick(){
  try{
    const r = await fetch('/api/debuglog');
    const t = await r.text();
    const el = document.getElementById('log');
    const atBottom = (window.innerHeight + window.scrollY) >= document.body.offsetHeight - 40;
    el.innerHTML = colorize(t);
    if (atBottom) window.scrollTo(0, document.body.scrollHeight);
  }catch(e){}
}
document.getElementById('clearBtn').addEventListener('click', async () => {
  try{ await fetch('/api/debuglog/clear', {method:'POST'}); tick(); }catch(e){}
});
setInterval(tick, 1000);
tick();
</script>
</body></html>)HTML";
        req->send_P(200, "text/html; charset=utf-8", page);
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
            if (vol <= 100) {
                _volume.setVolume(vol);   // löst Callback aus: setzt Audio-Lautstärke, Display, Broadcast
                req->send(200, "application/json", "{\"ok\":true}");
            } else {
                req->send(400, "application/json", "{\"ok\":false}");
            }
        }
    );
    _server.addHandler(setVolume);

    // ── GET /api/eq15 (15-Band Hardware-EQ) ─────────────────
    _server.on("/api/eq15", HTTP_GET, [this](AsyncWebServerRequest* req) {
        JsonDocument doc;
        doc["ok"] = true;
        JsonArray arr = doc["gains"].to<JsonArray>();
        for (uint8_t i = 0; i < 15; i++)
            arr.add(_audio.getHWEQGain(i));
        String out;
        serializeJson(doc, out);
        req->send(200, "application/json", out);
    });

    // ── POST /api/eq15 (15-Band Hardware-EQ setzen) ──────────
    AsyncCallbackJsonWebHandler* setEQ15 = new AsyncCallbackJsonWebHandler(
        "/api/eq15",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            JsonArray arr = json["gains"].as<JsonArray>();
            if (!arr || arr.size() < 15) {
                req->send(400, "application/json", "{\"ok\":false}");
                return;
            }
            int8_t gains[15];
            for (uint8_t i = 0; i < 15; i++)
                gains[i] = (int8_t)constrain((int)(arr[i] | 0), -15, 15);
            _audio.setHWEQ(gains);
            req->send(200, "application/json", "{\"ok\":true}");
        }
    );
    _server.addHandler(setEQ15);

    // ── GET /api/eq/profiles (benutzerdefinierte EQ-Profile) ──
    _server.on("/api/eq/profiles", HTTP_GET, [this](AsyncWebServerRequest* req) {
        req->send(200, "application/json", _eqProfiles.toJson());
    });

    // ── POST /api/eq/profiles/update (vor add registrieren – Prefix-Match) ──
    AsyncCallbackJsonWebHandler* editEQProfile = new AsyncCallbackJsonWebHandler(
        "/api/eq/profiles/update",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            JsonObject obj = json.as<JsonObject>();
            uint8_t id   = obj["id"]   | 0;
            String  name = obj["name"] | "";
            JsonArray gArr = obj["gains"].as<JsonArray>();
            int8_t gains[15] = {};
            for (uint8_t i = 0; i < 15 && i < gArr.size(); i++)
                gains[i] = (int8_t)constrain((int)(gArr[i] | 0), -15, 15);
            if (_eqProfiles.update(id, name, gains)) {
                req->send(200, "application/json", "{\"ok\":true}");
            } else {
                req->send(400, "application/json", "{\"ok\":false,\"error\":\"Update fehlgeschlagen\"}");
            }
        }
    );
    _server.addHandler(editEQProfile);

    // ── POST /api/eq/profiles (neues Profil anlegen) ─────────
    AsyncCallbackJsonWebHandler* addEQProfile = new AsyncCallbackJsonWebHandler(
        "/api/eq/profiles",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            JsonObject obj = json.as<JsonObject>();
            String name = obj["name"] | "";
            JsonArray gArr = obj["gains"].as<JsonArray>();
            int8_t gains[15] = {};
            for (uint8_t i = 0; i < 15 && i < gArr.size(); i++)
                gains[i] = (int8_t)constrain((int)(gArr[i] | 0), -15, 15);
            if (_eqProfiles.add(name, gains)) {
                req->send(200, "application/json", "{\"ok\":true}");
            } else {
                req->send(400, "application/json", "{\"ok\":false,\"error\":\"Ung\u00fcltige Daten\"}");
            }
        }
    );
    _server.addHandler(addEQProfile);

    // ── DELETE /api/eq/profiles/{id} ─────────────────────────
    _server.on("^/api/eq/profiles/([0-9]+)$", HTTP_DELETE,
        [this](AsyncWebServerRequest* req) {
            uint8_t id = (uint8_t)req->pathArg(0).toInt();
            if (_eqProfiles.remove(id)) {
                req->send(200, "application/json", "{\"ok\":true}");
            } else {
                req->send(404, "application/json", "{\"ok\":false}");
            }
        }
    );

    // ── GET /api/leds (Kanal-LED-Farben, erste 5 Sender) ─────
    _server.on("/api/leds", HTTP_GET, [this](AsyncWebServerRequest* req) {
        JsonDocument doc;
        doc["ok"] = true;
        JsonArray arr = doc["colors"].to<JsonArray>();
        for (uint8_t i = 0; i < LED_CHANNEL_COUNT; i++) {
            char buf[8];
            snprintf(buf, sizeof(buf), "#%06X", (unsigned)_leds.getChannelColor(i));
            arr.add(buf);
        }
        String out;
        serializeJson(doc, out);
        req->send(200, "application/json", out);
    });

    // ── POST /api/leds (Kanal-LED-Farben setzen) ─────────────
    AsyncCallbackJsonWebHandler* setLeds = new AsyncCallbackJsonWebHandler(
        "/api/leds",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            JsonArray arr = json["colors"].as<JsonArray>();
            if (!arr || arr.size() < LED_CHANNEL_COUNT) {
                req->send(400, "application/json", "{\"ok\":false}");
                return;
            }
            for (uint8_t i = 0; i < LED_CHANNEL_COUNT; i++) {
                String hex = arr[i].as<String>();
                hex.replace("#", "");
                uint32_t rgb = (uint32_t)strtoul(hex.c_str(), nullptr, 16);
                _leds.setChannelColor(i, rgb);
            }
            req->send(200, "application/json", "{\"ok\":true}");
        }
    );
    _server.addHandler(setLeds);

    // ── GET /api/debug/enabled ───────────────────────────────
    _server.on("/api/debug/enabled", HTTP_GET, [](AsyncWebServerRequest* req) {
        JsonDocument doc;
        doc["enabled"] = DebugLog::isEnabled();
        String out;
        serializeJson(doc, out);
        req->send(200, "application/json", out);
    });

    // ── POST /api/debug/enabled ──────────────────────────────
    AsyncCallbackJsonWebHandler* setDebugEnabled = new AsyncCallbackJsonWebHandler(
        "/api/debug/enabled",
        [](AsyncWebServerRequest* req, JsonVariant& json) {
            bool en = json["enabled"] | true;
            DebugLog::setEnabled(en);
            req->send(200, "application/json", "{\"ok\":true}");
        }
    );
    _server.addHandler(setDebugEnabled);

    // ── GET /api/export (Sender + EQ-Profile + Einstellungen als JSON) ──
    _server.on("/api/export", HTTP_GET, [this](AsyncWebServerRequest* req) {
        req->send(200, "application/json", buildExportJson());
    });

    // ── POST /api/import (Sicherung wiederherstellen) ────────
    AsyncCallbackJsonWebHandler* importHandler = new AsyncCallbackJsonWebHandler(
        "/api/import",
        [this](AsyncWebServerRequest* req, JsonVariant& json) {
            JsonObject obj = json.as<JsonObject>();

            if (obj["stations"].is<JsonArray>()) {
                JsonArray arr = obj["stations"].as<JsonArray>();
                // Bestehende Sender löschen, dann importierte übernehmen
                for (int i = (int)_stations.getAll().size() - 1; i >= 0; i--)
                    _stations.remove(_stations.getAll()[i].id);
                for (JsonObject s : arr)
                    _stations.add(s["name"] | "", s["url"] | "", s["genre"] | "");
            }

            if (obj["eqProfiles"].is<JsonArray>()) {
                std::vector<EQProfile> profiles;
                for (JsonObject p : obj["eqProfiles"].as<JsonArray>()) {
                    EQProfile prof;
                    prof.id   = p["id"]   | 0;
                    prof.name = p["name"].as<String>();
                    JsonArray gArr = p["gains"].as<JsonArray>();
                    for (uint8_t i = 0; i < 15; i++)
                        prof.gains[i] = (i < gArr.size()) ? (int8_t)constrain((int)(gArr[i] | 0), -15, 15) : 0;
                    profiles.push_back(prof);
                }
                _eqProfiles.replaceAll(profiles);
            }

            if (obj["eq15"].is<JsonArray>()) {
                JsonArray gArr = obj["eq15"].as<JsonArray>();
                int8_t gains[15] = {};
                for (uint8_t i = 0; i < 15 && i < gArr.size(); i++)
                    gains[i] = (int8_t)constrain((int)(gArr[i] | 0), -15, 15);
                _audio.setHWEQ(gains);
            }

            if (obj["debugEnabled"].is<bool>())
                DebugLog::setEnabled(obj["debugEnabled"].as<bool>());

            if (obj["ledColors"].is<JsonArray>()) {
                JsonArray lArr = obj["ledColors"].as<JsonArray>();
                for (uint8_t i = 0; i < LED_CHANNEL_COUNT && i < lArr.size(); i++) {
                    String hex = lArr[i].as<String>();
                    hex.replace("#", "");
                    _leds.setChannelColor(i, (uint32_t)strtoul(hex.c_str(), nullptr, 16));
                }
            }

            req->send(200, "application/json", "{\"ok\":true}");
            broadcastStatus();
        }
    );
    _server.addHandler(importHandler);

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

    // ── GET /api/testmp3/play (vor GET /api/testmp3 registrieren – Prefix-Match-Fix,
    //    siehe AsyncCallbackWebHandler::canHandle: "/api/testmp3" matcht sonst auch
    //    "/api/testmp3/play" und faengt die Anfrage zuerst ab) ──
    _server.on("/api/testmp3/play", HTTP_GET, [this](AsyncWebServerRequest* req) {
        if (!LittleFS.exists(TEST_MP3_FILE)) {
            req->send(404, "application/json", "{\"ok\":false,\"error\":\"Keine Test-MP3 hochgeladen\"}");
            return;
        }
        _audio.play(String(TEST_MP3_FILE), "Test-MP3");
        req->send(200, "application/json", "{\"ok\":true}");
        broadcastStatus();
    });

    // ── GET /api/testmp3 – Status der hochgeladenen Test-Datei ──
    _server.on("/api/testmp3", HTTP_GET, [](AsyncWebServerRequest* req) {
        JsonDocument doc;
        bool exists = LittleFS.exists(TEST_MP3_FILE);
        doc["exists"]     = exists;
        doc["size"]       = exists ? LittleFS.open(TEST_MP3_FILE, "r").size() : 0;
        doc["freeBytes"]  = LittleFS.totalBytes() - LittleFS.usedBytes();
        doc["totalBytes"] = LittleFS.totalBytes();
        String out;
        serializeJson(doc, out);
        req->send(200, "application/json", out);
    });

    // ── POST /api/testmp3 – Test-MP3 hochladen (Expert-Tab, A/B-Vergleich) ──
    _server.on("/api/testmp3", HTTP_POST,
        [this](AsyncWebServerRequest* req) {
            bool ok = _testMp3UploadOk;
            _testMp3UploadOk = false;
            req->send(200, "application/json",
                ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"Upload fehlgeschlagen (zu gross oder Speicher voll)\"}");
        },
        [this](AsyncWebServerRequest* req, String filename,
               size_t index, uint8_t* data, size_t len, bool final) {
            if (index == 0) {
                size_t freeBytes  = LittleFS.totalBytes() - LittleFS.usedBytes();
                size_t contentLen = req->contentLength();
                if (_testMp3UploadFile) _testMp3UploadFile.close();
                if (contentLen == 0 || contentLen + TEST_MP3_FREE_MARGIN > freeBytes) {
                    Serial.printf("[TestMP3] Zu wenig Speicher: %u Bytes frei, %u Bytes benoetigt\n",
                                  (unsigned)freeBytes, (unsigned)contentLen);
                    return;   // _testMp3UploadFile bleibt ungeoeffnet -> Chunks werden verworfen
                }
                Serial.printf("[TestMP3] Upload-Start: %s (%u Bytes, %u frei)\n",
                              filename.c_str(), (unsigned)contentLen, (unsigned)freeBytes);
                _testMp3UploadFile = LittleFS.open(TEST_MP3_FILE, "w");
            }
            if (_testMp3UploadFile) _testMp3UploadFile.write(data, len);
            if (final && _testMp3UploadFile) {
                _testMp3UploadFile.close();
                _testMp3UploadOk = true;
                Serial.printf("[TestMP3] Upload fertig: %u Bytes\n", (unsigned)(index + len));
            }
        }
    );

    // ── DELETE /api/testmp3 – Test-MP3 löschen ──────────────
    _server.on("/api/testmp3", HTTP_DELETE, [this](AsyncWebServerRequest* req) {
        if (_audio.getStationName() == "Test-MP3") {
            _audio.stop();
            // stop() legt nur ein Kommando in die Queue - die Audio-Task
            // (Core 0) schliesst die Datei erst im naechsten loop()-Durchlauf.
            // Ohne kurze Wartezeit schlaegt LittleFS.remove() mit "Has open
            // FD" fehl, da der Dateihandle noch offen ist.
            delay(150);
        }
        LittleFS.remove(TEST_MP3_FILE);
        req->send(200, "application/json", "{\"ok\":true}");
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

    // ── Captive Portal (Android / iOS / Windows automatischer Browser-Popup) ──
    auto captiveRedirect = [this](AsyncWebServerRequest* req) {
        req->redirect("http://" + _wifi.getIP() + "/");
    };
    _server.on("/generate_204",          HTTP_GET, captiveRedirect); // Android
    _server.on("/hotspot-detect.html",   HTTP_GET, captiveRedirect); // iOS / macOS
    _server.on("/connecttest.txt",       HTTP_GET, captiveRedirect); // Windows
    _server.on("/redirect",              HTTP_GET, captiveRedirect); // Android alt
    _server.on("/canonical.html",        HTTP_GET, captiveRedirect); // Firefox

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
    doc["type"]      = "status";
    doc["version"]   = FW_VERSION;
    doc["amplifier"] = "TAS5805M";
    doc["playing"] = _audio.isPlaying();
    doc["volume"]  = _audio.getVolume();
    doc["volPct"]  = _volume.getPercent();
    doc["station"] = sanitizeUtf8(_audio.getStationName());
    doc["title"]   = sanitizeUtf8(_audio.getMetaTitle());
    doc["bitrate"] = _audio.getBitrate();   // kbps, 0 = kein Stream
    doc["bufferPct"] = _audio.getBufferPercent();  // 0..100, Füllstand Stream-Ringpuffer
    doc["wifiConnected"] = _wifi.isConnected();
    doc["apMode"]        = _wifi.isAPMode();
    doc["ip"]    = _wifi.getIP();
    doc["ssid"]  = _wifi.getSSID();
    doc["currentIdx"]   = _stations.getCurrentIndex();
    doc["debugEnabled"] = DebugLog::isEnabled();

    const Station* cur = _stations.getCurrent();
    if (cur) doc["currentId"] = cur->id;

    String out;
    serializeJson(doc, out);
    return out;
}

String WebMgr::buildExportJson() const {
    JsonDocument doc;
    doc["type"]    = "iradio-backup";
    doc["version"] = FW_VERSION;

    // Sender
    JsonDocument stDoc;
    deserializeJson(stDoc, _stations.toJson());
    doc["stations"] = stDoc["stations"];

    // EQ-Profile
    JsonDocument eqDoc;
    deserializeJson(eqDoc, _eqProfiles.toJson());
    doc["eqProfiles"] = eqDoc["profiles"];

    // Aktuelle 15-Band HW-EQ-Gains
    JsonArray eq15 = doc["eq15"].to<JsonArray>();
    for (uint8_t i = 0; i < 15; i++) eq15.add(_audio.getHWEQGain(i));

    doc["volume"]       = _audio.getVolume();
    doc["debugEnabled"] = DebugLog::isEnabled();
    doc["ssid"]         = _wifi.getSSID();   // Passwort wird NICHT exportiert (Sicherheit)

    // Kanal-LED-Farben
    JsonArray ledColors = doc["ledColors"].to<JsonArray>();
    for (uint8_t i = 0; i < LED_CHANNEL_COUNT; i++) {
        char buf[8];
        snprintf(buf, sizeof(buf), "#%06X", (unsigned)_leds.getChannelColor(i));
        ledColors.add(buf);
    }

    String out;
    serializeJson(doc, out);
    return out;
}

void WebMgr::handleNotFound(AsyncWebServerRequest* req) {
    if (_wifi.isAPMode()) {
        // Im AP-Modus: alle unbekannten Anfragen → Hauptseite (Captive Portal)
        req->redirect("http://" + _wifi.getIP() + "/");
        return;
    }
    req->send(404, "text/plain", "Nicht gefunden");
}

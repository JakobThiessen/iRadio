#pragma once
// ============================================================
//  WebMgr – Async Webserver + WebSocket + REST-API
// ============================================================
#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include <AsyncJson.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <Update.h>
#include "config.h"
#include "StationMgr.h"
#include "EQProfileMgr.h"
#include "AudioPlayer.h"
#include "WiFiMgr.h"
#include "VolumeMgr.h"
#include "LedMgr.h"

class WebMgr {
public:
    WebMgr(StationMgr& stations, AudioPlayer& audio,
           WiFiMgr& wifi, VolumeMgr& volume, EQProfileMgr& eqProfiles,
           LedMgr& leds)
        : _stations(stations), _audio(audio),
          _wifi(wifi), _volume(volume), _eqProfiles(eqProfiles),
          _leds(leds), _server(80), _ws("/ws") {}

    void begin();

    // WebSocket-Broadcast wenn sich Status ändert
    void broadcastStatus();
    void broadcastMeta(const String& station, const String& title);

private:
    StationMgr&     _stations;
    AudioPlayer&    _audio;
    WiFiMgr&        _wifi;
    VolumeMgr&      _volume;
    EQProfileMgr&   _eqProfiles;
    LedMgr&         _leds;

    AsyncWebServer  _server;
    AsyncWebSocket  _ws;

    // Upload-Zustand für POST /api/testmp3 (Test-MP3, Expert-Tab)
    File _testMp3UploadFile;
    bool _testMp3UploadOk = false;

    void setupRoutes();
    void setupWebSocket();
    void handleNotFound(AsyncWebServerRequest* req);

    String buildStatusJson() const;
    String buildExportJson() const;
};

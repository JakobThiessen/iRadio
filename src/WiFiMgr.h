#pragma once
// ============================================================
//  WiFiMgr – WLAN-Verwaltung (STA + AP-Fallback)
// ============================================================
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <DNSServer.h>
#include "config.h"

enum class WiFiStatus {
    DISCONNECTED,
    CONNECTING,
    CONNECTED,
    AP_MODE
};

class WiFiMgr {
public:
    void begin();
    void loop();

    WiFiStatus getStatus() const { return _status; }
    bool       isConnected() const { return _status == WiFiStatus::CONNECTED; }
    bool       isAPMode()    const { return _status == WiFiStatus::AP_MODE; }

    String     getIP() const;
    String     getSSID() const { return _ssid; }

    // Neue WLAN-Zugangsdaten speichern und verbinden
    bool saveCredentials(const String& ssid, const String& pass);
    void resetCredentials();

    // Callback wenn Status wechselt (für LED etc.)
    void onStatusChange(std::function<void(WiFiStatus)> cb) { _onStatusChange = cb; }

private:
    WiFiStatus   _status    = WiFiStatus::DISCONNECTED;
    String       _ssid;
    String       _pass;
    uint32_t     _connectStart  = 0;
    uint8_t      _reconnectTries = 0;
    uint32_t     _reconnectNext  = 0;
    bool         _keepAP    = false;   // AP nach STA-Verbindung kurz offen halten
    uint32_t     _apOffTime = 0;       // Zeitpunkt zum AP-Abschalten (ms)
    Preferences  _prefs;
    DNSServer    _dns;

    std::function<void(WiFiStatus)> _onStatusChange;

    void loadCredentials();
    void startSTA();
    void startAP();
    void setStatus(WiFiStatus s);
};

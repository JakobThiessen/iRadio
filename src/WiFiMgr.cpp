// ============================================================
//  WiFiMgr – Implementierung
// ============================================================
#include "WiFiMgr.h"

void WiFiMgr::begin() {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(false);  // Wir steuern Reconnect selbst

    loadCredentials();

    if (_ssid.isEmpty()) {
        Serial.println("[WiFi] Keine Zugangsdaten – starte AP-Modus");
        startAP();
    } else {
        startSTA();
    }
}

void WiFiMgr::loop() {
    uint32_t now = millis();

    switch (_status) {
        case WiFiStatus::CONNECTING:
            if (WiFi.status() == WL_CONNECTED) {
                setStatus(WiFiStatus::CONNECTED);
                _reconnectTries = 0;
                // WiFi-Modem-Sleep deaktivieren: Der Power-Save-Modus (Default:
                // WIFI_PS_MIN_MODEM) legt den Funkchip zwischen DTIM-Beacons
                // periodisch schlafen und erzeugt dabei Latenzspitzen von
                // 100-300 ms. Bei Audio-Streaming führt das nach kurzer Zeit
                // zu Buffer-Underruns → Stottern, das sich kaum noch fängt.
                WiFi.setSleep(false);
                Serial.printf("[WiFi] Verbunden mit '%s' – IP: %s\n",
                              _ssid.c_str(), getIP().c_str());
                MDNS.begin(MDNS_HOSTNAME);
                MDNS.addService("http", "tcp", 80);
                Serial.printf("[WiFi] mDNS: http://%s.local\n", MDNS_HOSTNAME);
                if (_keepAP) {
                    _apOffTime = now + 8000;  // AP nach 8 s abschalten
                    _keepAP = false;
                    Serial.println("[WiFi] AP-Brücke aktiv – schalte in 8 s ab");
                }
            } else if (now - _connectStart > WIFI_TIMEOUT_MS) {
                Serial.println("[WiFi] Verbindungs-Timeout");
                _keepAP = false;  // AP-Brücke aufgeben
                _reconnectTries++;
                if (_reconnectTries >= MAX_RECONNECT_TRIES) {
                    Serial.println("[WiFi] Max. Versuche erreicht – starte AP");
                    startAP();
                } else {
                    _reconnectNext = now + RECONNECT_DELAY_MS;
                    setStatus(WiFiStatus::DISCONNECTED);
                }
            }
            break;

        case WiFiStatus::CONNECTED:
            if (WiFi.status() != WL_CONNECTED) {
                Serial.println("[WiFi] Verbindung verloren");
                setStatus(WiFiStatus::DISCONNECTED);
                _reconnectNext = now + RECONNECT_DELAY_MS;
            } else if (_apOffTime && now >= _apOffTime) {
                WiFi.softAPdisconnect(true);
                _apOffTime = 0;
                Serial.println("[WiFi] AP-Brücke abgeschaltet");
            }
            break;

        case WiFiStatus::DISCONNECTED:
            if (now >= _reconnectNext && !_ssid.isEmpty()) {
                startSTA();
            }
            break;

        case WiFiStatus::AP_MODE:
            _dns.processNextRequest();
            break;
    }
}

bool WiFiMgr::saveCredentials(const String& ssid, const String& pass) {
    if (ssid.isEmpty()) return false;
    _prefs.begin(NVS_NAMESPACE, false);
    _prefs.putString(NVS_WIFI_SSID, ssid);
    _prefs.putString(NVS_WIFI_PASS, pass);
    _prefs.end();
    _ssid = ssid;
    _pass = pass;
    Serial.printf("[WiFi] Zugangsdaten gespeichert für '%s'\n", ssid.c_str());

    // Direkt verbinden; aus AP-Modus heraus → AP-Brücke aktiv lassen
    if (_status == WiFiStatus::AP_MODE) _keepAP = true;
    _reconnectTries = 0;
    startSTA();
    return true;
}

void WiFiMgr::resetCredentials() {
    _prefs.begin(NVS_NAMESPACE, false);
    _prefs.remove(NVS_WIFI_SSID);
    _prefs.remove(NVS_WIFI_PASS);
    _prefs.end();
    _ssid.clear();
    _pass.clear();
    startAP();
}

String WiFiMgr::getIP() const {
    if (_status == WiFiStatus::AP_MODE) return AP_IP;
    return WiFi.localIP().toString();
}

// ── Privat ───────────────────────────────────────────────────

void WiFiMgr::loadCredentials() {
    _prefs.begin(NVS_NAMESPACE, false);
    _ssid = _prefs.getString(NVS_WIFI_SSID, "");
    _pass = _prefs.getString(NVS_WIFI_PASS, "");
    _prefs.end();
}

void WiFiMgr::startSTA() {
    _dns.stop();
    if (_keepAP) {
        // AP-Brücke: beide Modi gleichzeitig – AP bleibt aktiv für IP-Übermittlung
        WiFi.mode(WIFI_AP_STA);
        Serial.println("[WiFi] Modus: AP+STA (Brücke)");
    } else {
        WiFi.disconnect(true);
        WiFi.mode(WIFI_STA);
    }
    WiFi.begin(_ssid.c_str(), _pass.c_str());
    _connectStart = millis();
    setStatus(WiFiStatus::CONNECTING);
    Serial.printf("[WiFi] Verbinde mit '%s'...\n", _ssid.c_str());
}

void WiFiMgr::startAP() {
    _keepAP    = false;
    _apOffTime = 0;
    WiFi.disconnect(true);
    WiFi.mode(WIFI_AP);
    IPAddress apIP, gw, subnet;
    apIP.fromString(AP_IP);
    gw.fromString(AP_IP);
    subnet.fromString("255.255.255.0");
    WiFi.softAPConfig(apIP, gw, subnet);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    _dns.start(53, "*", apIP);   // Alle DNS-Anfragen → AP-IP (Captive Portal)
    setStatus(WiFiStatus::AP_MODE);
    Serial.printf("[WiFi] AP gestartet: SSID='%s'  IP=%s\n", AP_SSID, AP_IP);
}

void WiFiMgr::setStatus(WiFiStatus s) {
    if (s == _status) return;
    _status = s;
    if (_onStatusChange) _onStatusChange(s);
}

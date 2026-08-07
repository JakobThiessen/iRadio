// ============================================================
//  DiscoveryMgr – Implementierung
// ============================================================
#include "DiscoveryMgr.h"
#include <WiFi.h>
#include "config.h"

void DiscoveryMgr::begin() {
    _udp.begin(DISCOVERY_PORT);
    Serial.printf("[Discovery] UDP-Broadcast-Listener auf Port %u\n", DISCOVERY_PORT);
}

void DiscoveryMgr::loop() {
    int len = _udp.parsePacket();
    if (len <= 0) return;

    char buf[64];
    int n = _udp.read(buf, sizeof(buf) - 1);
    if (n <= 0) return;
    buf[n] = '\0';

    // Nur auf den erwarteten Magic-String antworten, alles andere ignorieren
    if (strncmp(buf, DISCOVERY_MAGIC, strlen(DISCOVERY_MAGIC)) != 0) return;

    // localIP() ist im reinen AP-Modus 0.0.0.0 -> dann softAP-IP verwenden
    String ip = WiFi.localIP().toString();
    if (ip == "0.0.0.0") ip = WiFi.softAPIP().toString();

    String json = "{";
    json += "\"name\":\"" + String(DEVICE_NAME) + "\",";
    json += "\"host\":\"" + String(MDNS_HOSTNAME) + "\",";
    json += "\"ip\":\"" + ip + "\",";
    json += "\"mac\":\"" + WiFi.macAddress() + "\",";
    json += "\"version\":\"" + String(FW_VERSION) + "\"";
    json += "}";

    _udp.beginPacket(_udp.remoteIP(), _udp.remotePort());
    _udp.write((const uint8_t*)json.c_str(), json.length());
    _udp.endPacket();

    Serial.printf("[Discovery] Antwort an %s:%u gesendet\n",
                  _udp.remoteIP().toString().c_str(), _udp.remotePort());
}

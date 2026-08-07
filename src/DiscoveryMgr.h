#pragma once
// ============================================================
//  DiscoveryMgr – UDP-Broadcast-Discovery (à la Tasmota/Shelly)
//  Antwortet auf ein Broadcast-Paket mit Magic-String per Unicast
//  mit JSON-Gerätedaten – Fallback wenn mDNS (iradio.local) nicht
//  auflösbar ist (z. B. Android-Browser ohne Bonjour/mDNS-Support).
// ============================================================
#include <Arduino.h>
#include <WiFiUdp.h>

class DiscoveryMgr {
public:
    void begin();
    void loop();

private:
    WiFiUDP _udp;
};

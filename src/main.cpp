// ============================================================
//  iRadio – main.cpp
//  ESP32-S3 + TAS5805M + WS2812 + Potentiometer
// ============================================================
#include <Arduino.h>
#include <LittleFS.h>

#include "config.h"
#include "DebugLog.h"
#include "LedMgr.h"
#include "VolumeMgr.h"
#include "StationMgr.h"
#include "EQProfileMgr.h"
#include "AudioPlayer.h"
#include "WiFiMgr.h"
#include "WebMgr.h"
#include "DisplayMgr.h"
#include "DiscoveryMgr.h"

// ── Globale Objekte ─────────────────────────────────────────
LedMgr       ledMgr;
VolumeMgr    volumeMgr;
StationMgr   stationMgr;
EQProfileMgr eqProfileMgr;
AudioPlayer  audioPlayer;
WiFiMgr      wifiMgr;
DisplayMgr   displayMgr;
DiscoveryMgr discoveryMgr;

// WebMgr benötigt Referenzen auf andere Manager
WebMgr webMgr(stationMgr, audioPlayer, wifiMgr, volumeMgr, eqProfileMgr, ledMgr);

// ── Audio-Task (Core 0) ─────────────────────────────────────
void audioTask(void* pvParam) {
    for (;;) {
        audioPlayer.loop();
        volumeMgr.update();  // Callback übernimmt Volume-Weiterleitung
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

// ── Lautstärke-Taster (GPIO1 = leiser, GPIO2 = lauter) ──────
//   Nicht-blockierendes Debounce + Auto-Repeat solange gehalten.
void handleVolumeButtons() {
    static bool     lastUp = true, lastDown = true;   // HIGH = losgelassen (Pull-Up)
    static uint32_t lastUpChange = 0, lastDownChange = 0;
    static uint32_t lastUpRepeat = 0, lastDownRepeat = 0;

    bool     up   = digitalRead(BTN_VOLUP_PIN);
    bool     down = digitalRead(BTN_VOLDOWN_PIN);
    uint32_t now  = millis();

    if (up != lastUp)     { lastUpChange   = now; lastUp   = up; }
    if (down != lastDown) { lastDownChange = now; lastDown = down; }

    if (!up && (now - lastUpChange) > BTN_DEBOUNCE_MS && (now - lastUpRepeat) > BTN_REPEAT_MS) {
        lastUpRepeat = now;
        volumeMgr.setVolume(min((int)VOLUME_MAX, volumeMgr.getVolume() + 1));
    }
    if (!down && (now - lastDownChange) > BTN_DEBOUNCE_MS && (now - lastDownRepeat) > BTN_REPEAT_MS) {
        lastDownRepeat = now;
        volumeMgr.setVolume(max((int)VOLUME_MIN, volumeMgr.getVolume() - 1));
    }
}

// ── Kanal- und Play/Stop-Taster ──────────────────────────────
//   Einmalig auslösen pro Druck (kein Auto-Repeat).
//   CH1-CH3 liegen auf GPIO41/40/39 statt der ursprünglichen GPIO35/36/37
//   (Octal-PSRAM-Konflikt, siehe config.h).
void handleStationButtons() {
    static const uint8_t CH_PINS[5] = {
        BTN_CH1_PIN, BTN_CH2_PIN, BTN_CH3_PIN, BTN_CH4_PIN, BTN_CH5_PIN
    };
    static bool     lastPS       = true;
    static uint32_t lastPSChange = 0;
    static bool     psFired      = false;
    static bool     lastCH[5]       = {true, true, true, true, true};
    static uint32_t lastCHChange[5] = {};
    static bool     chFired[5]      = {};

    uint32_t now = millis();

    // Play/Stop
    bool ps = digitalRead(BTN_PLAYSTOP_PIN);
    if (ps != lastPS) { lastPSChange = now; lastPS = ps; psFired = false; }
    if (!ps && !psFired && (now - lastPSChange) > BTN_DEBOUNCE_MS) {
        psFired = true;
        if (audioPlayer.isPlaying()) {
            audioPlayer.stop();
        } else {
            const Station* s = stationMgr.getCurrent();
            if (s) audioPlayer.play(*s);
        }
    }

    // Kanal-Taster CH1..CH5 → Sender-Index 0..4
    for (uint8_t i = 0; i < 5; i++) {
        bool ch = digitalRead(CH_PINS[i]);
        if (ch != lastCH[i]) { lastCHChange[i] = now; lastCH[i] = ch; chFired[i] = false; }
        if (!ch && !chFired[i] && (now - lastCHChange[i]) > BTN_DEBOUNCE_MS) {
            chFired[i] = true;
            const auto& all = stationMgr.getAll();
            if ((size_t)i < all.size()) {
                stationMgr.setCurrent(i);
                audioPlayer.play(all[i]);
            }
        }
    }
}

// ── Setup ───────────────────────────────────────────────────
void setup() {
    Serial.begin(SERIAL_BAUD);
    // Nativer USB-CDC braucht nach jedem Reset Zeit zur Re-Enumeration,
    // sonst gehen die ersten Serial-Ausgaben verloren.
    uint32_t serialWaitStart = millis();
    while (!Serial && (millis() - serialWaitStart) < 3000) {
        delay(10);
    }
    delay(1500);
    Serial.printf("\n\n=== %s v%s ===\n", DEVICE_NAME, FW_VERSION);
    DebugLog::begin();   // persistierten Enable-Zustand aus NVS laden
    DebugLog::installLogHook();  // ESP-IDF log_e/log_w (auch aus Audio-Lib) mitschneiden
    DebugLog::addf("=== %s v%s ===", DEVICE_NAME, FW_VERSION);

    // LED zuerst – Sofort-Feedback
    ledMgr.begin();
    ledMgr.setState(LedState::BOOT);

    // Dateisystem mounten
    if (!LittleFS.begin(true)) {
        Serial.println("[FS] FEHLER: LittleFS konnte nicht gemountet werden!");
        ledMgr.setState(LedState::ERROR);
        return;
    }
    Serial.println("[FS] LittleFS OK");

    // Display initialisieren (Stub wenn DISPLAY_ENABLED=false)
    displayMgr.begin();

    // Lautstärke-Taster (extern, lauter/leiser)
    pinMode(BTN_VOLUP_PIN, INPUT_PULLUP);
    pinMode(BTN_VOLDOWN_PIN, INPUT_PULLUP);

    // Kanal- und Play/Stop-Taster
    pinMode(BTN_PLAYSTOP_PIN, INPUT_PULLUP);
    pinMode(BTN_CH1_PIN, INPUT_PULLUP);
    pinMode(BTN_CH2_PIN, INPUT_PULLUP);
    pinMode(BTN_CH3_PIN, INPUT_PULLUP);
    pinMode(BTN_CH4_PIN, INPUT_PULLUP);
    pinMode(BTN_CH5_PIN, INPUT_PULLUP);

    // Lautstärke-Poti
    volumeMgr.begin();

    // Sender laden
    stationMgr.begin();

    // Benutzerdefinierte EQ-Profile laden
    eqProfileMgr.begin();

    // Audio initialisieren
    audioPlayer.begin();
    audioPlayer.setVolume(volumeMgr.getVolume());

    // Volume-Callback: feuert bei Poti UND Web-Änderung
    volumeMgr.onVolumeChange([](uint8_t vol, uint8_t percent) {
        audioPlayer.setVolume(vol);
        displayMgr.showVolume(percent);
        webMgr.broadcastStatus();
        Serial.printf("[Vol] %d (%d%%)\n", vol, percent);
    });
    // Startup: gespeicherte Lautstärke sofort im Display anzeigen
    displayMgr.showVolume(volumeMgr.getPercent());

    // Callbacks verdrahten
    audioPlayer.onStateChange([](PlayState state) {
        switch (state) {
            case PlayState::PLAYING:
                ledMgr.setState(LedState::PLAYING);
                ledMgr.setActiveChannel(stationMgr.getCurrentIndex());
                displayMgr.setStreamReady(true);   // Renderfreigabe
                break;
            case PlayState::CONNECTING:
                ledMgr.setState(LedState::BUFFERING);
                ledMgr.setActiveChannel(stationMgr.getCurrentIndex());
                displayMgr.setBitrate(0);          // Balken zurücksetzen
                displayMgr.setStreamReady(false);  // Render sperren bis stabil
                break;
            case PlayState::STOPPED:
                ledMgr.setState(LedState::STOPPED);
                ledMgr.setActiveChannel(-1);
                displayMgr.setBitrate(0);
                displayMgr.setStreamReady(false);
                break;
            case PlayState::ERROR:
                ledMgr.setState(LedState::ERROR);
                ledMgr.setActiveChannel(-1);
                displayMgr.setBitrate(0);
                displayMgr.setStreamReady(false);
                DebugLog::addf("[Audio] Stream-Aussetzer - WLAN RSSI: %d dBm, freier Heap: %u Bytes",
                               WiFi.RSSI(), (unsigned)ESP.getFreeHeap());
                break;
        }
        webMgr.broadcastStatus();
    });

    audioPlayer.onStationName([](const String& name) {
        displayMgr.showStation(name);
        displayMgr.setChannel(stationMgr.getCurrentIndex());
        webMgr.broadcastMeta(name, "");
    });

    audioPlayer.onMetaTitle([](const String& title) {
        displayMgr.showMeta(title);
        const String& station = audioPlayer.getStationName();
        webMgr.broadcastMeta(station, title);
    });

    // Bitrate → Qualitätsbalken im Display + WebSocket-Update
    audioPlayer.onBitrateChange([](uint32_t kbps) {
        displayMgr.setBitrate(kbps);
        webMgr.broadcastStatus();
    });

    // WiFi starten
    wifiMgr.onStatusChange([](WiFiStatus s) {
        switch (s) {
            case WiFiStatus::CONNECTING:
                ledMgr.setState(LedState::CONNECTING);
                displayMgr.setWiFiConnected(false);
                displayMgr.showAPInfo("", "", "");  // AP-Screen verlassen
                break;
            case WiFiStatus::CONNECTED: {
                ledMgr.setState(LedState::STOPPED);
                displayMgr.setWiFiConnected(true);
                displayMgr.showAPInfo("", "", "");  // AP-Screen verlassen
                webMgr.broadcastStatus();  // IP sofort per WebSocket senden
                displayMgr.showIP(wifiMgr.getIP());
                break;
            }
            case WiFiStatus::AP_MODE:
                ledMgr.setState(LedState::AP_MODE);
                displayMgr.setWiFiConnected(false);
                displayMgr.showAPInfo(AP_SSID, AP_PASSWORD, AP_IP);
                break;
            case WiFiStatus::DISCONNECTED:
                ledMgr.setState(LedState::ERROR);
                displayMgr.setWiFiConnected(false);
                displayMgr.showAPInfo("", "", "");  // AP-Screen verlassen
                break;
        }
    });
    wifiMgr.begin();

    // UDP-Broadcast-Discovery (Fallback wenn iradio.local nicht auflösbar ist)
    discoveryMgr.begin();

    // Webserver starten
    webMgr.begin();

    // Audio-Task auf Core 0 starten
    xTaskCreatePinnedToCore(
        audioTask,
        "audioTask",
        AUDIO_TASK_STACK,
        nullptr,
        AUDIO_TASK_PRIO,
        nullptr,
        AUDIO_TASK_CORE
    );

    Serial.println("[Main] Setup abgeschlossen");
    DebugLog::add("[Main] Setup abgeschlossen");
}

// ── Main Loop (Core 1) ──────────────────────────────────────
void loop() {
    wifiMgr.loop();
    discoveryMgr.loop();
    ledMgr.loop();
    displayMgr.loop();   // debounced SSD1351 render
    handleVolumeButtons();
    handleStationButtons();

    // Reconnect wenn Audio-Error und WiFi verbunden
    static uint32_t lastReconnect = 0;
    if (wifiMgr.isConnected()
        && audioPlayer.getState() == PlayState::ERROR
        && millis() - lastReconnect > RECONNECT_DELAY_MS) {
        lastReconnect = millis();
        DebugLog::addf("[Main] Audio-Reconnect (WLAN RSSI: %d dBm)", WiFi.RSSI());
        const Station* s = stationMgr.getCurrent();
        if (s) audioPlayer.play(*s);
    }

    delay(10);
}

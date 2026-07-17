#pragma once
// ============================================================
//  iRadio – Zentrale Konfiguration & Pin-Definitionen
// ============================================================

// ── Firmware-Version ────────────────────────────────────────
#define FW_VERSION      "1.3.0"
#define DEVICE_NAME     "iRadio"

// ── I2S – MAX98357A Verstärker ──────────────────────────────
#define I2S_BCLK        14   // Bit-Clock
#define I2S_LRC         15   // Left/Right Clock (WS)
#define I2S_DOUT        16   // Daten an Verstärker
#define AMP_SD_PIN      17   // Shutdown-Pin: HIGH = aktiv

// ── WS2812 RGB-LED ──────────────────────────────────────────
//   GPIO 48 = onboard LED auf ESP32-S3-DevKitC-1
//   Bei externem WS2812 GPIO anpassen
#define LED_PIN         48
#define LED_COUNT       1

// ── Lautstärke-Potentiometer ────────────────────────────────
//   ADC1 (GPIO 1–10) verwenden – ADC2 funktioniert NICHT mit WiFi!
#define POT_ENABLED     false // true = Poti aktiv, false = nur Web-Steuerung
#define POT_PIN         4    // ADC1_CH3
#define POT_SAMPLES     16   // Moving-Average-Tiefe
#define POT_HYSTERESIS  15   // ADC-Ticks Totzone gegen Jitter
#define VOLUME_MIN      0
#define VOLUME_MAX      21   // ESP32-audioI2S Skalierung 0..21

// ── Display – 1.5" RGB OLED SSD1351 (SPI) ──────────────────
#define DISPLAY_ENABLED true
#define DISP_MOSI       11   // DIN
#define DISP_SCK        12   // CLK
#define DISP_CS         10   // Chip-Select
#define DISP_DC         13   // Data/Command
#define DISP_RST        18   // Reset
// Display-Auflösung SSD1351
#define DISP_WIDTH      128
#define DISP_HEIGHT     128

// ── Taster (BOOT-Taste als Konfigurations-Trigger) ──────────
#define BTN_PIN         0    // LOW = gedrückt (interner Pull-Up)

// ── WiFi AP-Modus ───────────────────────────────────────────
#define AP_SSID         "iRadio-Setup"
#define AP_PASSWORD     "iRadio123"   // mind. 8 Zeichen
#define AP_IP           "192.168.4.1"
#define WIFI_TIMEOUT_MS 15000         // 15 s Verbindungsversuch

// ── mDNS / Hostname ─────────────────────────────────────────
#define MDNS_HOSTNAME   "iradio"      // erreichbar als iradio.local

// ── NVS Preferences Namespace ───────────────────────────────
#define NVS_NAMESPACE   "iradio"
#define NVS_WIFI_SSID   "ssid"
#define NVS_WIFI_PASS   "pass"
#define NVS_STATION     "station"
#define NVS_VOLUME      "volume"

// ── Dateisystem ─────────────────────────────────────────────
#define STATIONS_FILE   "/stations.json"

// ── Serieller Monitor ───────────────────────────────────────
#define SERIAL_BAUD     115200

// ── Task-Konfiguration (FreeRTOS) ───────────────────────────
#define AUDIO_TASK_CORE 0
#define AUDIO_TASK_PRIO 10          // Höhere Priorität für stabiles Streaming
#define AUDIO_TASK_STACK 32768     // 32 KB – MP3/AAC+HTTPS braucht viel Stack

// ── Reconnect-Verhalten ─────────────────────────────────────
#define RECONNECT_DELAY_MS  3000   // Wartezeit vor erneutem Verbindungsversuch
#define MAX_RECONNECT_TRIES 5

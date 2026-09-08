#pragma once
// ============================================================
//  iRadio – Zentrale Konfiguration & Pin-Definitionen
// ============================================================

// ── Firmware-Version ────────────────────────────────────────
#define FW_VERSION      "4.5.0"
#define DEVICE_NAME     "iRadio"

// ── I²S-Bus ──────────────────────────────────────────────────
#define I2S_BCLK        14   // Bit-Clock
#define I2S_LRC         15   // Left/Right Clock (WS)
#define I2S_DOUT        16   // Daten an Verstärker

// ── TAS5805MPWPR – Class-D Stereo (eigene iRadio-Platine) ───
#define AMP_PDN_PIN          17   // Power-Down (LOW = aus, HIGH = aktiv)
#define AMP_FAULT_PIN        18   // Fault-Ausgang TAS5805M  (LOW = Fehler)
#define TAS5805_SDA_PIN       8   // I²C Daten  (ADC1 – WiFi-sicher)
#define TAS5805_SCL_PIN       9   // I²C Takt  (ADC1 – WiFi-sicher)
// ADR/FAULT-Pin wird beim Power-Up als mehrstufiger Adress-Wahlschalter
// (Spannungsteiler) gelesen, nicht als einfaches High/Low. Gemessen mit
// GPIO18 hart auf LOW während des Power-Up-Fensters: Gerät antwortet auf 0x2F.
#define TAS5805_I2C_ADDR   0x2F

// ── WS2812 RGB-LED ──────────────────────────────────────────
//   Externer WS2812-Streifen an GPIO 46 (J5), 6 Pixel:
//   Index 0..4 = Kanal-Anzeige (erste 5 Sender der Liste, Farbe im Web
//   unter Settings einstellbar), Index 5 (letzter Pixel) = Statusanzeige
//   (Play/Stop/Fehler/usw.), entspricht der bisherigen Einzel-LED-Funktion.
#define LED_PIN           46
#define LED_COUNT         6
#define LED_CHANNEL_COUNT 5              // Kanal-Anzeige-LEDs (Index 0..4)
#define LED_STATUS_IDX    (LED_COUNT - 1) // Status-LED (letzter Pixel)

// ── Lautstärke-Potentiometer ────────────────────────────────
//   ADC1 (GPIO 1–10) verwenden – ADC2 funktioniert NICHT mit WiFi!
#define POT_ENABLED     false // true = Poti aktiv, false = nur Web-Steuerung
#define POT_PIN         1    // ADC1_CH3
#define POT_SAMPLES     16   // Moving-Average-Tiefe
#define POT_HYSTERESIS  15   // ADC-Ticks Totzone gegen Jitter
#define VOLUME_MIN      0
#define VOLUME_MAX      100  // Lautstaerke in Prozent (0..100)

// ── TAS5805M Hardware-Lautstärkeregelung (DIG_VOL_CTL, Reg 0x4C) ─────
//   ESP32-audioI2S bietet nur 22 Software-Stufen (0..21, ~4,8 %-Schritte,
//   spürbar grob). Die eigentliche Lautstärke wird daher direkt im
//   Verstärker-Chip per I²C geregelt (0,5 dB pro LSB, Reg 0x30 = 0 dB)
//   → echte 1 %-Auflösung für Web-Slider, Taster und Poti.
#define VOLUME_MIN_DB   -60.0f   // Dämpfung bei 0 %
#define VOLUME_MAX_DB     0.0f   // 0 dBFS bei 100 %

// ── Display – 1.5" RGB OLED SSD1351 (SPI) ──────────────────
#define DISPLAY_ENABLED true
#define DISP_MOSI       11   // DIN (MOSI)
#define DISP_SCK        12   // CLK (SCK)
#define DISP_CS         10   // Chip-Select
// eigene iRadio-Platine (GPIO18 = FAULT, daher RST auf IO6)
#define DISP_DC          5   // Data/Command
#define DISP_RST         6   // Reset
#define DISP_BL          7   // Backlight (HIGH = an)
// Display-Auflösung SSD1351
#define DISP_WIDTH      128
#define DISP_HEIGHT     128

// ── Taster (BOOT-Taste als Konfigurations-Trigger) ──────────
#define BTN_PIN         0    // LOW = gedrückt (interner Pull-Up)

// ── Lautstärke-Taster (extern, lauter/leiser) ───────────────
//   Beide mit internem Pull-Up, LOW = gedrückt.
//   Hinweis: POT_PIN (oben) ist ebenfalls auf GPIO 1 dokumentiert, wird
//   aber nur bei POT_ENABLED=true als ADC-Eingang genutzt – bei aktivem
//   Potentiometer NICHT gleichzeitig BTN_VOLDOWN_PIN verwenden!
#define BTN_VOLDOWN_PIN 1    // Taster "leiser"
#define BTN_VOLUP_PIN   2    // Taster "lauter"
#define BTN_DEBOUNCE_MS 40   // Entprellzeit
#define BTN_REPEAT_MS   250  // Wiederholrate bei gehaltener Taste

// ── Taster-Board (Play/Stop + Kanal-Direktwahl) ──────────────
//   Alle mit internem Pull-Up, LOW = gedrückt, kein Auto-Repeat.
//   Hardware-Historie (J4 auf der Hauptplatine): CH1/CH2/CH3 waren
//   ursprünglich auf GPIO37/36/35 verdrahtet. Auf dem verbauten Modul
//   ESP32-S3-WROOM-1-N16R8 (Octal-PSRAM, memory_type=qio_opi) sind
//   GPIO33-37 intern für den PSRAM-SPI-Bus reserviert (SPIIO4-7/DQS) –
//   schon pinMode() auf diesen Pins (auch ohne angeschlossenen Taster!)
//   zerstörte die PSRAM-Anbindung und führte zu Bootloops/Abstürzen
//   (Display kam nicht hoch). Fix: CH1-CH3 auf GPIO41/40/39 (JTAG
//   MTDI/MTDO/MTCK, unkritisch da kein JTAG-Debugging genutzt wird)
//   umverdrahtet – auf bestehenden Platinen per Bodge-Wire an den
//   entsprechenden Modul-Pads, ab nächster PCB-Revision direkt auf J4.
#define BTN_PLAYSTOP_PIN  38
#define BTN_CH1_PIN       41   // Sender-Index 0 (Bodge-Wire, vorher GPIO35)
#define BTN_CH2_PIN       40   // Sender-Index 1 (Bodge-Wire, vorher GPIO36)
#define BTN_CH3_PIN       39   // Sender-Index 2 (Bodge-Wire, vorher GPIO37)
#define BTN_CH4_PIN       45   // Sender-Index 3
#define BTN_CH5_PIN       48   // Sender-Index 4

// ── WiFi AP-Modus ───────────────────────────────────────────
#define AP_SSID         "iRadio-Setup"
#define AP_PASSWORD     "iRadio123"   // mind. 8 Zeichen
#define AP_IP           "192.168.4.1"
#define WIFI_TIMEOUT_MS 15000         // 15 s Verbindungsversuch

// ── mDNS / Hostname ─────────────────────────────────────────
#define MDNS_HOSTNAME   "iradio"      // erreichbar als iradio.local

// ── UDP-Broadcast-Discovery (Fallback, falls mDNS nicht auflösbar) ──
//   Antwortet auf Broadcast mit DISCOVERY_MAGIC per Unicast mit JSON
//   {name, host, ip, mac, version} - siehe DiscoveryMgr, Client-Tools
//   unter tools/find_iradio.ps1 (Windows) bzw. tools/find_iradio.py
//   (Windows/Android via Termux/macOS/Linux).
#define DISCOVERY_PORT   4210
#define DISCOVERY_MAGIC  "IRADIO_DISCOVER"

// ── NVS Preferences Namespace ───────────────────────────────
#define NVS_NAMESPACE   "iradio"
#define NVS_WIFI_SSID   "ssid"
#define NVS_WIFI_PASS   "pass"
#define NVS_STATION     "station"
#define NVS_VOLUME      "volume"
#define NVS_DEBUG_EN    "debug_en"
// 15-Band Hardware-EQ (TAS5805M) – Schlüssel eq_b00..eq_b14 (je int8_t)
#define NVS_EQ_BAND_FMT "eq_b%02u"   // snprintf-Format → eq_b00..eq_b14
// Kanal-LED-Farben (je uint32_t, 0xRRGGBB) – Schlüssel led_c0..led_c4
#define NVS_LED_COLOR_FMT "led_c%u"  // snprintf-Format → led_c0..led_c4

// ── Dateisystem ─────────────────────────────────────────────
#define STATIONS_FILE     "/stations.json"
#define EQ_PROFILES_FILE  "/eq_profiles.json"

// ── Test-MP3 (Expert-Tab: eigene Datei hochladen & zum A/B-Vergleich
//   mit dem HW-EQ abspielen) – LittleFS-Partition ist mit ca. 3,4 MB
//   knapp bemessen, daher Upload-Größe zusätzlich per freiem Speicher
//   zur Laufzeit begrenzt (siehe WebMgr::setupRoutes()).
#define TEST_MP3_FILE           "/testaudio.mp3"
#define TEST_MP3_FREE_MARGIN    65536   // 64 KB Sicherheitsreserve auf dem FS

// ── Serieller Monitor ───────────────────────────────────────
#define SERIAL_BAUD     115200

// ── Task-Konfiguration (FreeRTOS) ───────────────────────────
#define AUDIO_TASK_CORE 0
#define AUDIO_TASK_PRIO 10          // Höhere Priorität für stabiles Streaming
#define AUDIO_TASK_STACK 32768     // 32 KB – MP3/AAC+HTTPS braucht viel Stack

// ── Reconnect-Verhalten ─────────────────────────────────────
#define RECONNECT_DELAY_MS  3000   // Wartezeit vor erneutem Verbindungsversuch
#define MAX_RECONNECT_TRIES 5

// ── Stream-URL-Aufloesung ────────────────────────────────────
// ESP32-audioI2S kann selbst keine HTTP-3xx-Redirects folgen - manche Sender
// (z.B. ERF Plus) leiten aber über mehrere CDN-Hops um. Wird in
// AudioPlayer::_resolveStreamUrl() per HTTPClient vorab aufgelöst.
#define STREAM_RESOLVE_TIMEOUT_MS 4000  // Timeout je HTTP-Request bei der Aufloesung
#define STREAM_RESOLVE_MAX_HOPS   4     // Max. verschachtelte Playlists/Redirect-Ketten

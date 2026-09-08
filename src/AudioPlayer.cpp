// ============================================================
//  AudioPlayer – Implementierung
// ============================================================
#include "AudioPlayer.h"
#include "DebugLog.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <LittleFS.h>

AudioPlayer* AudioPlayer::instance = nullptr;

// ============================================================
//  TAS5805M – I²C-Hilfsfunktionen
// ============================================================

void AudioPlayer::tas5805WriteReg(uint8_t reg, uint8_t val) {
    Wire.beginTransmission(TAS5805_I2C_ADDR);
    Wire.write(reg);
    Wire.write(val);
    uint8_t err = Wire.endTransmission();
    if (err != 0)
        DebugLog::addf("[TAS5805] I2C-Fehler Reg 0x%02X = 0x%02X  (err %u)", reg, val, err);
}

void AudioPlayer::tas5805Begin() {
    // ── 1. PDN-Sequenz (nach sonocotta / TI SLOA263A) ─────────────────────
    //    PDN LOW mind. 20 ms → HIGH → mind. 100 ms warten bis interner
    //    Oszillator stabil ist.  (Frühere Implementierung: nur 5-25 ms → Fehler!)
    //
    //    ADR/FAULT (=AMP_FAULT_PIN) dient beim Power-Up gleichzeitig als
    //    I²C-Adress-Strap. Der Chip liest diesen Pin kurz nach PDN-HIGH ein.
    //    Muss daher AKTIV auf GND gezogen werden (nicht als INPUT belassen,
    //    sonst ggf. durch externen Pull-up auf HIGH → Adresse 0x2D statt 0x2C).
    pinMode(AMP_FAULT_PIN, OUTPUT);
    digitalWrite(AMP_FAULT_PIN, LOW);   // ADR-Strap = GND erzwingen

    pinMode(AMP_PDN_PIN, OUTPUT);
    digitalWrite(AMP_PDN_PIN, LOW);
    delay(20);
    digitalWrite(AMP_PDN_PIN, HIGH);
    delay(20);                          // Strap-Fenster abwarten (Adresse gelatcht)

    pinMode(AMP_FAULT_PIN, INPUT);      // ab jetzt normaler Fault-Eingang

    delay(80);                          // restliche Wartezeit bis 100 ms gesamt

    // ── 2. I²C initialisieren ──────────────────────────────────────────────
    Wire.begin(TAS5805_SDA_PIN, TAS5805_SCL_PIN);
    Wire.setClock(400000);

    // ── 3. I²C-Scan: Gerät erreichbar? ────────────────────────────────────
    Wire.beginTransmission(TAS5805_I2C_ADDR);
    uint8_t scanErr = Wire.endTransmission();
    if (scanErr != 0) {
        DebugLog::addf("[TAS5805] FEHLER: kein Geraet an 0x%02X (err %u) - Verdrahtung/Adresse pruefen!",
                       TAS5805_I2C_ADDR, scanErr);
        DebugLog::add("[TAS5805] Vollstaendiger I2C-Scan (0x08-0x77):");
        bool found = false;
        for (uint8_t addr = 0x08; addr <= 0x77; addr++) {
            Wire.beginTransmission(addr);
            if (Wire.endTransmission() == 0) {
                DebugLog::addf("[TAS5805]   -> Geraet gefunden bei 0x%02X", addr);
                found = true;
            }
        }
        if (!found) DebugLog::add("[TAS5805]   -> kein einziges I2C-Geraet gefunden!");
        return;   // Kein Chip → kein weiteres Init
    }
    DebugLog::addf("[TAS5805] Geraet gefunden (0x%02X)", TAS5805_I2C_ADDR);

    // ── 4. Minimale Startup-Sequenz (Quelle: sonocotta/esp32-tas5805m-dac) ─
    //    Referenz: startup/tas5805m_2.0+minimal.h
    //    Unterschied zu vorher: Software-Reset (0x01=0x11) und
    //    Deep-Sleep-Übergang fehlten komplett!

    // RESET-Block
    tas5805WriteReg(0x00, 0x00);   // Page 0
    tas5805WriteReg(0x7F, 0x00);   // Book 0
    tas5805WriteReg(0x03, 0x02);   // Hi-Z
    tas5805WriteReg(0x01, 0x11);   // Software-Reset  ← vorher fehlend!
    tas5805WriteReg(0x03, 0x02);   // Hi-Z (nach Reset)
    delay(10);                     // 10 ms Settle nach Reset
    tas5805WriteReg(0x03, 0x00);   // Deep Sleep      ← vorher fehlend!
    tas5805WriteReg(0x46, 0x01);   // DSP-Misc-Config
    tas5805WriteReg(0x03, 0x02);   // Hi-Z
    tas5805WriteReg(0x61, 0x0B);   // Clk-Detect-Cfg
    tas5805WriteReg(0x60, 0x01);   // Clk-Err-Recovery
    tas5805WriteReg(0x7D, 0x11);   // Analog Ctrl 1
    tas5805WriteReg(0x7E, 0xFF);   // Analog Ctrl 2

    // Page 1 – Charge-Pump
    tas5805WriteReg(0x00, 0x01);   // Page 1
    tas5805WriteReg(0x51, 0x05);   // CP-Config

    // Register-Tuning (zurück auf Page 0 / Book 0)
    tas5805WriteReg(0x00, 0x00);   // Page 0
    tas5805WriteReg(0x7F, 0x00);   // Book 0
    tas5805WriteReg(0x02, 0x00);   // DEVICE_CTRL_1: FSCK-Modus, BTL-Stereo
    tas5805WriteReg(0x30, 0x00);   // AUTO_MUTE_TIME
    tas5805WriteReg(0x4C, 0x30);   // DIG_VOL_CTL: 0 dBFS (Default)
    tas5805WriteReg(0x53, 0x00);   // DIG_VOL_CTL2
    tas5805WriteReg(0x54, 0x00);   // AGAIN: 0 dB analog gain

    // KEIN Play hier – erst wenn I2S-Takt läuft (via setState/loop)
    tas5805WriteReg(0x03, 0x02);   // Hi-Z ← wartet auf I2S
    tas5805WriteReg(0x78, 0x80);   // Fault-Register löschen

    _tas5805Ready   = true;
    _tas5805LastAssert = 0;
    DebugLog::add("[TAS5805] Startup-Sequenz OK - Hi-Z, warte auf I2S");
}

void AudioPlayer::tas5805SetPlay(bool play) {
    if (!_tas5805Ready) return;
    // Hi-Z = 0x02  →  Ausgänge hochohmig (kein Rauschen)
    // Play = 0x03  →  Ausgänge aktiv
    tas5805WriteReg(0x03, play ? 0x03 : 0x02);
}

uint8_t AudioPlayer::tas5805ReadReg(uint8_t reg) {
    Wire.beginTransmission(TAS5805_I2C_ADDR);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return 0xFF;   // Fehler
    if (Wire.requestFrom((int)TAS5805_I2C_ADDR, 1) != 1) return 0xFF;
    return Wire.read();
}

// ── 15-Band Hardware-EQ ──────────────────────────────────────────────────
// Biquad-Adressen in Book 0xAA (abgeleitet aus sonocotta tas5805m_2.0+basic.h)
// Format: {page, startReg} – Koeffizient 0 (b0) beginnt dort.
// Jedes Biquad = 5 × 4 Byte = 20 Byte (Q4.27 Big-Endian).
// WRAP-Bänder (reg 0x7C): coef0 auf gegebener Seite, coefs 1-4 auf nächster Seite.
static const uint8_t TAS5805_BQ_L[15][2] = {
    {0x24,0x18},{0x24,0x2C},{0x24,0x40},{0x24,0x54},{0x24,0x68},
    {0x24,0x7C},  // Band 5  – WRAP
    {0x25,0x18},{0x25,0x2C},{0x25,0x40},{0x25,0x54},{0x25,0x68},
    {0x25,0x7C},  // Band 11 – WRAP
    {0x26,0x18},{0x26,0x2C},{0x26,0x40},
};
static const uint8_t TAS5805_BQ_R[15][2] = {
    {0x26,0x54},{0x26,0x68},
    {0x26,0x7C},  // Band 2  – WRAP
    {0x27,0x18},{0x27,0x2C},{0x27,0x40},{0x27,0x54},{0x27,0x68},
    {0x27,0x7C},  // Band 8  – WRAP
    {0x28,0x18},{0x28,0x2C},{0x28,0x40},{0x28,0x54},{0x28,0x68},
    {0x28,0x7C},  // Band 14 – WRAP
};

// 15 ISO-1/3-Oktave-Mittenfrequenzen und Q-Werte
static const float TAS5805_EQ_FREQ[15] = {
    20.f, 31.5f, 50.f,  80.f, 125.f,
   200.f, 315.f, 500.f, 800.f,1250.f,
  2000.f,3150.f,5000.f,8000.f,16000.f
};
static const float TAS5805_EQ_Q[15] = {
    2.0f, 2.0f, 1.5f, 1.5f, 1.0f,
    1.0f, 0.9f, 0.9f, 0.8f, 0.8f,
    0.7f, 0.7f, 0.6f, 0.6f, 0.5f
};

// Schreibt 4 Bytes eines Q4.27-Koeffizienten big-endian; behandelt Seitenwechsel.
// page und reg werden als Referenz übergeben und nachgeführt.
void AudioPlayer::tas5805WriteCoeffBytes(uint8_t &page, uint8_t &reg, int32_t val) {
    const uint8_t b[4] = {
        (uint8_t)((val >> 24) & 0xFF),
        (uint8_t)((val >> 16) & 0xFF),
        (uint8_t)((val >>  8) & 0xFF),
        (uint8_t)( val        & 0xFF)
    };
    for (int i = 0; i < 4; i++) {
        if (reg > 0x7F) {
            page++;
            reg = 0x08;  // Reg 0x00-0x07 reserviert; Koeffizient-RAM beginnt bei 0x08
            tas5805WriteReg(0x00, page);   // Seitenwechsel innerhalb Book 0xAA
        }
        tas5805WriteReg(reg, b[i]);
        reg++;
    }
}

// Schreibt ein Biquad (5 × 4 Byte) – Book 0xAA muss bereits aktiv sein!
void AudioPlayer::tas5805WriteBiquadInBook(uint8_t page, uint8_t startReg,
                                            float b0, float b1, float b2,
                                            float neg_a1, float neg_a2) {
    tas5805WriteReg(0x00, page);   // Seite setzen
    uint8_t reg = startReg;
    const float coeffs[5] = {b0, b1, b2, neg_a1, neg_a2};
    for (int c = 0; c < 5; c++)
        tas5805WriteCoeffBytes(page, reg, (int32_t)(coeffs[c] * 134217728.0f)); // ×2^27
}

// Berechnet Peaking-EQ Biquad-Koeffizienten (Audio EQ Cookbook).
// Bei 0 dB → direkt Bypass (b0=1, rest=0) ohne Floating-Point-Berechnung.
static void calcPeakingBiquad(float freq, float gainDB, float Q, float Fs,
                               float &b0, float &b1, float &b2,
                               float &neg_a1, float &neg_a2) {
    if (gainDB == 0.0f) {
        b0=1.0f; b1=0.0f; b2=0.0f; neg_a1=0.0f; neg_a2=0.0f;
        return;
    }
    const float A     = powf(10.0f, gainDB / 40.0f);
    const float w0    = 2.0f * (float)M_PI * freq / Fs;
    const float cosw0 = cosf(w0);
    const float alpha = sinf(w0) / (2.0f * Q);
    const float a0    = 1.0f + alpha / A;
    b0     = (1.0f + alpha * A) / a0;
    b1     = (-2.0f * cosw0)    / a0;
    b2     = (1.0f - alpha * A) / a0;
    neg_a1 =  (2.0f * cosw0)    / a0;   // = –a1/a0 (TAS5805M-Konvention)
    neg_a2 = -(1.0f - alpha / A) / a0;  // = –a2/a0
}

// Initialisiert alle 30 Biquad-Stufen als Bypass (b0=1, rest=0).
// Muss nach tas5805Begin() und vor EQ-Aktivierung aufgerufen werden.
void AudioPlayer::tas5805InitEQBypass() {
    tas5805WriteReg(0x00, 0x00);
    tas5805WriteReg(0x7F, 0xAA);   // Book 0xAA (Koeffizient-RAM)
    for (uint8_t band = 0; band < 15; band++) {
        tas5805WriteBiquadInBook(TAS5805_BQ_L[band][0], TAS5805_BQ_L[band][1],
                                 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        tas5805WriteBiquadInBook(TAS5805_BQ_R[band][0], TAS5805_BQ_R[band][1],
                                 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    tas5805WriteReg(0x00, 0x00);
    tas5805WriteReg(0x7F, 0x00);   // zurück Book 0
    tas5805WriteReg(0x00, 0x00);
}

// Schreibt aktuelle _hwEQGains als Biquad-Koeffizienten in den Chip.
// Wechselt kurz in Hi-Z falls gerade Playing, kehrt dann zurück.
void AudioPlayer::tas5805ApplyHWEQ(float sampleRate) {
    const bool wasPlaying = (_state == PlayState::PLAYING);
    if (wasPlaying) {
        tas5805WriteReg(0x03, 0x02);   // Hi-Z
        delay(5);
    }
    tas5805WriteReg(0x00, 0x00);
    tas5805WriteReg(0x7F, 0xAA);       // Book 0xAA

    for (uint8_t band = 0; band < 15; band++) {
        float b0, b1, b2, neg_a1, neg_a2;
        calcPeakingBiquad(TAS5805_EQ_FREQ[band], (float)_hwEQGains[band],
                          TAS5805_EQ_Q[band], sampleRate,
                          b0, b1, b2, neg_a1, neg_a2);
        tas5805WriteBiquadInBook(TAS5805_BQ_L[band][0], TAS5805_BQ_L[band][1],
                                 b0, b1, b2, neg_a1, neg_a2);
        tas5805WriteBiquadInBook(TAS5805_BQ_R[band][0], TAS5805_BQ_R[band][1],
                                 b0, b1, b2, neg_a1, neg_a2);
    }
    tas5805WriteReg(0x00, 0x00);
    tas5805WriteReg(0x7F, 0x00);
    tas5805WriteReg(0x00, 0x00);

    if (wasPlaying) tas5805WriteReg(0x03, 0x03);   // Play
}

// ============================================================
//  begin / loop / play / stop
// ============================================================

void AudioPlayer::begin() {
    instance = this;

    // Queue für play()/stop()-Kommandos aus dem Web-Task (siehe AudioPlayer.h).
    _cmdQueue = xQueueCreate(4, sizeof(AudioCommand));

    // Reales Modul: ESP32-S3-WROOM-1-N16R8 (laut Chip-Erkennung "Embedded
    // PSRAM 8MB"). Bis v3.0.2 meldete psramInit() auf dieser Platine trotz
    // korrekter Board-Konfiguration (board_build.arduino.memory_type =
    // qio_opi) "fehlgeschlagen". Seit v3.0.3 behoben durch die zusätzlichen
    // build_flags -DBOARD_HAS_PSRAM und -mfix-esp32-psram-cache-issue in
    // platformio.ini (auf echter Hardware verifiziert: psramFound()==true,
    // ~8 MB verfügbar). Die folgende Prüfung bleibt als Sicherheitsnetz
    // bestehen, falls PSRAM auf einer Platine doch einmal nicht gefunden
    // wird – dann greift der 64 KB RAM-Fallback-Puffer statt des winzigen
    // 8 KB-Default-Puffers von ESP32-audioI2S (freier Heap liegt im Betrieb
    // bei ~150-160 KB, 64 KB zusätzlich sind unkritisch).
    bool psramOk = psramFound();
    DebugLog::addf("[Audio] PSRAM gefunden: %s (%u Bytes)",
                   psramOk ? "ja" : "NEIN", ESP.getPsramSize());
    if (!psramOk) {
        _audio.setBufsize(65536, -1);
        DebugLog::add("[Audio] Kein PSRAM - RAM-Eingangspuffer auf 64 KB vergroessert");
    }

    tas5805Begin();
    _audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
    // Stereo – kein forceMono()

    // 15-Band Hardware-EQ initialisieren (nur wenn TAS5805M erreichbar)
    if (_tas5805Ready) {
        tas5805InitEQBypass();                // Alle Biquads → Bypass
        tas5805WriteReg(0x00, 0x00);
        tas5805WriteReg(0x7F, 0x00);
        tas5805WriteReg(0x00, 0x00);
        tas5805WriteReg(0x46, 0x06);          // DSP-Misc: EQ aktivieren (Bit 0 = 0)
        DebugLog::add("[TAS5805] 15-Band Hardware-EQ aktiviert");

        // 15-Band Gains aus NVS laden
        {
            Preferences prefs;
            prefs.begin(NVS_NAMESPACE, true);
            for (uint8_t i = 0; i < 15; i++) {
                char key[8];
                snprintf(key, sizeof(key), NVS_EQ_BAND_FMT, i);
                _hwEQGains[i] = prefs.getChar(key, 0);
            }
            prefs.end();
        }
        tas5805ApplyHWEQ(48000.0f);           // Startup-EQ (Sample-Rate noch unbekannt → 48 kHz)
    }
    DebugLog::addf("[HW-EQ] Boot-EQ angewendet: %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d dB",
        _hwEQGains[0], _hwEQGains[1], _hwEQGains[2],  _hwEQGains[3],  _hwEQGains[4],
        _hwEQGains[5], _hwEQGains[6], _hwEQGains[7],  _hwEQGains[8],  _hwEQGains[9],
        _hwEQGains[10],_hwEQGains[11],_hwEQGains[12], _hwEQGains[13], _hwEQGains[14]);

    setVolume(_volume);
    Serial.println("[Audio] I²S initialisiert");
}

void AudioPlayer::loop() {
    // Ausstehende play()/stop()-Kommandos zuerst abarbeiten (in dieser Task,
    // Core 0 – niemals aus dem Web-Task heraus, siehe AudioPlayer.h). Ein
    // STOP verdrängt dabei einen evtl. noch wartenden PLAY-Befehl nicht
    // gesondert, es wird einfach FIFO abgearbeitet (Queue-Tiefe 4 reicht,
    // da Nutzeraktionen nicht schneller als alle paar ms eintreffen).
    AudioCommand cmd;
    while (xQueueReceive(_cmdQueue, &cmd, 0) == pdTRUE) {
        if (cmd.type == AudioCommand::Type::STOP) {
            _doStop();
        } else {
            _doPlay(String(cmd.url), String(cmd.name));
        }
    }

    _audio.loop();

    // Füllstand des Stream-Ringpuffers (RAM oder PSRAM, siehe begin()) für
    // die Web-UI cachen. Nur hier berechnet (Audio-Task), da inBufferFilled()/
    // inBufferFree() nicht aus einem anderen Task heraus gelesen werden dürfen.
    if (_state == PlayState::PLAYING || _state == PlayState::CONNECTING) {
        uint32_t filled = _audio.inBufferFilled();
        uint32_t total  = filled + _audio.inBufferFree();
        _bufferPercent  = (total > 0) ? (uint8_t)((filled * 100UL) / total) : 0;
    } else {
        _bufferPercent = 0;
    }

    // Periodische Re-Assertion des Play-Modus:
    // Fällt der TAS5805M durch SAIF-Timeout in Hi-Z, wird er spätestens
    // alle 5 Sekunden wieder auf Play gesetzt (solange State == PLAYING).
    if (_tas5805Ready && _state == PlayState::PLAYING) {
        uint32_t now = millis();
        if (now - _tas5805LastAssert >= 5000) {
            tas5805WriteReg(0x03, 0x03);
            uint8_t ctrl2  = tas5805ReadReg(0x03);
            uint8_t faultR = tas5805ReadReg(0x78);
            DebugLog::addf("[TAS5805] Re-Assert Play -> CTRL2=0x%02X (soll 0x03) FAULT_REG=0x%02X",
                           ctrl2, faultR);
            _tas5805LastAssert = now;
        }
    }
}

void AudioPlayer::play(const Station& station) {
    AudioCommand cmd{};
    cmd.type = AudioCommand::Type::PLAY;
    strncpy(cmd.url, station.url.c_str(), sizeof(cmd.url) - 1);
    strncpy(cmd.name, station.name.c_str(), sizeof(cmd.name) - 1);
    if (xQueueSend(_cmdQueue, &cmd, 0) != pdTRUE) {
        DebugLog::add("[Audio] Kommando-Queue voll - play() verworfen");
    }
}

void AudioPlayer::play(const String& url, const String& name) {
    AudioCommand cmd{};
    cmd.type = AudioCommand::Type::PLAY;
    strncpy(cmd.url, url.c_str(), sizeof(cmd.url) - 1);
    strncpy(cmd.name, name.c_str(), sizeof(cmd.name) - 1);
    // Name leer -> _doPlay behält den aktuellen _stationName bei.
    if (xQueueSend(_cmdQueue, &cmd, 0) != pdTRUE) {
        DebugLog::add("[Audio] Kommando-Queue voll - play() verworfen");
    }
}

void AudioPlayer::stop() {
    AudioCommand cmd{};
    cmd.type = AudioCommand::Type::STOP;
    if (xQueueSend(_cmdQueue, &cmd, 0) != pdTRUE) {
        DebugLog::add("[Audio] Kommando-Queue voll - stop() verworfen");
    }
}

// Erste http(s)://-URL aus einer .m3u/.pls-Playlist-Antwort extrahieren
// (Kommentar-/Metadatenzeilen wie #EXTM3U, #EXTINF, File1= etc. überspringen).
String AudioPlayer::_firstUriFromPlaylist(const String& body) {
    int start = 0;
    while (start < (int)body.length()) {
        int nl = body.indexOf('\n', start);
        String line = (nl >= 0) ? body.substring(start, nl) : body.substring(start);
        line.trim();
        int httpPos = line.indexOf("http://");
        int httpsPos = line.indexOf("https://");
        int pos = (httpPos >= 0) ? httpPos : httpsPos;
        if (pos >= 0) return line.substring(pos);
        start = (nl >= 0) ? nl + 1 : body.length();
    }
    return String();
}

// ESP32-audioI2S folgt selbst keinen HTTP-3xx-Redirects (im Lib-Quelltext
// verifiziert: kein Location-Header-Handling). Etliche Sender-URLs leiten
// aber über mehrere CDN-Hops um (z.B. ERF Plus: eigene Domain -> addradio.de
// -> radiohost.de) und liefern dabei "Content-Type: text/html" statt Audio -
// die Lib bricht dann die Wiedergabe ab bzw. verbindet gar nicht erst
// erfolgreich. HTTPClient kann Redirects folgen (HTTPC_FORCE_FOLLOW_REDIRECTS)
// und liefert per getLocation() die zuletzt aufgelöste URL. Zusätzlich werden
// .m3u/.pls-Playlist-Antworten (kein Redirect, sondern 200 OK mit Text-Body)
// selbst geparst. Bei jedem Fehler/Timeout wird die Original-URL unverändert
// zurückgegeben, damit bereits funktionierende Direkt-Streams nicht kaputtgehen.
String AudioPlayer::_resolveStreamUrl(const String& startUrl) {
    DebugLog::addf("[Audio] Loese Stream-URL auf: %s", startUrl.c_str());
    String current = startUrl;
    for (uint8_t hop = 0; hop < STREAM_RESOLVE_MAX_HOPS; hop++) {
        bool isHttps = current.startsWith("https://");
        if (!isHttps && !current.startsWith("http://")) return current;

        WiFiClientSecure secureClient;
        WiFiClient       plainClient;
        if (isHttps) secureClient.setInsecure();   // wie clientsecure der Audio-Lib selbst

        HTTPClient http;
        http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
        http.setRedirectLimit(5);
        http.setConnectTimeout(STREAM_RESOLVE_TIMEOUT_MS);
        http.setTimeout(STREAM_RESOLVE_TIMEOUT_MS);

        bool began = isHttps ? http.begin(secureClient, current) : http.begin(plainClient, current);
        if (!began) {
            DebugLog::addf("[Audio] FEHLER: URL ungueltig oder http.begin() fehlgeschlagen bei %s - nutze Original-URL", current.c_str());
            return current;
        }

        uint32_t t0 = millis();
        int code = http.GET();
        uint32_t dt = millis() - t0;

        if (code < 0) {
            // Negativer Code = Verbindungsebene (kein HTTP-Response erhalten):
            // Host nicht erreichbar, DNS-Fehler, TLS-Handshake fehlgeschlagen, Timeout, ...
            DebugLog::addf("[Audio] FEHLER: %s ist nicht erreichbar (%s, %ums) - nutze Original-URL",
                           current.c_str(), HTTPClient::errorToString(code).c_str(), dt);
            http.end();
            return current;
        }
        if (code != HTTP_CODE_OK) {
            // Server hat geantwortet, aber kein 200 OK (z.B. 404/403/500 oder
            // Redirect-Limit ueberschritten -> letzte Antwort war noch 3xx)
            DebugLog::addf("[Audio] FEHLER: %s antwortet mit HTTP %d statt 200 OK (%ums) - nutze Original-URL",
                           current.c_str(), code, dt);
            http.end();
            return current;
        }

        String location = http.getLocation();
        String ct = http.header("Content-Type");
        ct.toLowerCase();
        bool isPlaylist = ct.indexOf("mpegurl") >= 0 || ct.indexOf("scpls") >= 0 || ct.indexOf("pls+xml") >= 0;

        if (isPlaylist) {
            String body = http.getString();   // Playlist-Dateien sind winzig (wenige hundert Bytes)
            http.end();
            String next = _firstUriFromPlaylist(body);
            if (next.isEmpty()) {
                DebugLog::addf("[Audio] FEHLER: Playlist bei %s (Content-Type %s) enthaelt keine http(s)-URL - nutze Original-URL",
                               current.c_str(), ct.c_str());
                return current;
            }
            DebugLog::addf("[Audio] Playlist (%s) aufgeloest zu: %s", ct.c_str(), next.c_str());
            current = next;
            continue;   // ggf. verschachtelte Redirects/Playlists weiter aufloesen
        }

        http.end();
        String finalUrl = (location.length() > 0) ? location : current;
        if (finalUrl != startUrl) {
            DebugLog::addf("[Audio] Stream-URL aufgeloest: %s (Content-Type %s, %ums)", finalUrl.c_str(), ct.c_str(), dt);
        } else {
            DebugLog::addf("[Audio] %s ist bereits eine direkte Stream-URL, kein Redirect noetig (%ums)", finalUrl.c_str(), dt);
        }
        return finalUrl;
    }
    DebugLog::addf("[Audio] WARN: Aufloesung nach %u Hops abgebrochen (Redirect-/Playlist-Kette zu lang?) - nutze letzten Stand %s",
                   STREAM_RESOLVE_MAX_HOPS, current.c_str());
    return current;   // Hop-Limit erreicht - letzten Stand verwenden
}

void AudioPlayer::_doPlay(const String& url, const String& name) {
    DebugLog::addf("[Audio] Starte Stream: %s%s%s", url.c_str(),
                   name.length() > 0 ? " - " : "", name.c_str());
    if (name.length() > 0) _stationName = name;
    _metaTitle.clear();
    if (_bitrate != 0) {
        _bitrate = 0;
        if (_onBitrate) _onBitrate(0);
    }
    setState(PlayState::CONNECTING);

    bool ok;
    if (url.startsWith("/")) {
        // Lokale Datei aus LittleFS (z.B. hochgeladene Test-MP3) - keine
        // Redirect-/Playlist-Aufloesung noetig, direkt per Dateisystem-API.
        ok = _audio.connecttoFS(LittleFS, url.c_str());
        if (ok) {
            // Anders als bei Netzwerk-Streams gibt es hier kein ICY-/HTTP-
            // Callback (audio_info/audio_showstation), das PLAYING setzt ->
            // ohne diesen expliziten Aufruf bliebe der Verstaerker (TAS5805
            // wird erst bei PLAYING aus Hi-Z geholt, siehe setState()) stumm,
            // obwohl der Decoder bereits Samples liefert.
            setState(PlayState::PLAYING);
        } else {
            DebugLog::addf("[Audio] FEHLER: connecttoFS() fehlgeschlagen fuer %s", url.c_str());
        }
    } else {
        String resolvedUrl = _resolveStreamUrl(url);
        ok = _audio.connecttohost(resolvedUrl.c_str());
        if (!ok) DebugLog::addf("[Audio] FEHLER: connecttohost() fehlgeschlagen fuer %s", resolvedUrl.c_str());
    }
    if (!ok) setState(PlayState::ERROR);
}

void AudioPlayer::_doStop() {
    _audio.stopSong();
    tas5805SetPlay(false);
    if (_bitrate != 0) {
        _bitrate = 0;
        if (_onBitrate) _onBitrate(0);
    }
    _bufferPercent = 0;
    setState(PlayState::STOPPED);
    Serial.println("[Audio] Gestoppt");
}

void AudioPlayer::setVolume(uint8_t vol) {
    _volume = constrain(vol, 0, 100);

    // ESP32-audioI2S bleibt immer auf vollem Software-Pegel - die eigentliche
    // Lautstärkeregelung übernimmt der TAS5805M per Hardware-DVC (0,5 dB
    // Schritte -> echte 1 %-Auflösung statt der 22 groben Software-Stufen).
    _audio.setVolume(21);

    if (!_tas5805Ready) return;
    float dB  = VOLUME_MIN_DB + (_volume / 100.0f) * (VOLUME_MAX_DB - VOLUME_MIN_DB);
    int   reg = (_volume == 0) ? 0xFF                       // echte Stille
                                : (int)roundf(48.0f - dB * 2.0f);  // 0x30=0dB, 0.5dB/LSB
    tas5805WriteReg(0x4C, (uint8_t)constrain(reg, 0, 254));
}

void AudioPlayer::setHWEQ(const int8_t gains[15]) {
    memcpy(_hwEQGains, gains, 15);

    // NVS speichern
    Preferences prefs;
    prefs.begin(NVS_NAMESPACE, false);
    for (uint8_t i = 0; i < 15; i++) {
        char key[8];
        snprintf(key, sizeof(key), NVS_EQ_BAND_FMT, i);
        prefs.putChar(key, gains[i]);
    }
    prefs.end();

    if (!_tas5805Ready) return;

    uint32_t sr = _audio.getSampleRate();
    if (sr < 8000 || sr > 192000) sr = 48000;
    tas5805ApplyHWEQ((float)sr);
    DebugLog::addf("[HW-EQ] 15 Bänder gesetzt (Fs=%u Hz)", sr);
}

void AudioPlayer::setState(PlayState s) {
    // TAS5805M Play-Modus VOR dem State-Guard schreiben:
    // Auch bei unverändertem State wird Play re-assertiert (z. B. aus
    // audio_showstreamtitle), da der Chip nach 150 ms ohne I2S-Takt
    // automatisch in Hi-Z wechselt (SAIF-Timeout).
    if (_tas5805Ready)
        tas5805SetPlay(s == PlayState::PLAYING);

    if (s == _state) return;
    _state = s;
    if (_onState) _onState(s);
}

// ── Audio-Library Callbacks (global) ─────────────────────────

void audio_info(const char* info) {
    if (AudioPlayer::instance) {
        // ALLE AUDIO_INFO()-Meldungen der Lib (Verbindungsstatus, Header,
        // Decoder-/Content-Type-Fehler wie "Request ... failed!",
        // "ContentType ... not supported", "Stream lost", ...) bisher nur auf
        // Serial sichtbar - jetzt zusaetzlich ins persistente /debug-Log
        // gespiegelt. Zeilen mit Problem-Schluesselwoertern werden mit
        // "FEHLER:" markiert (faerbt die /debug-Seite rot ein).
        String lower(info);
        lower.toLowerCase();
        bool looksLikeError = lower.indexOf("fail") >= 0   || lower.indexOf("error") >= 0 ||
                              lower.indexOf("lost") >= 0    || lower.indexOf("refused") >= 0 ||
                              lower.indexOf("not supported") >= 0 || lower.indexOf("not found") >= 0 ||
                              lower.indexOf("wrong credentials") >= 0 || lower.indexOf("timeout") >= 0;
        DebugLog::addf("[Audio-Info] %s%s", looksLikeError ? "FEHLER: " : "", info);

        // Stream-Start erkennen (HTTP/1.x, ICY 200, "connect to server")
        if (strstr(info, "HTTP/1") || strstr(info, "ICY 200") ||
            strstr(info, "200 OK")  ||
            strstr(info, "connect to server") || strstr(info, "Connected to server")) {
            AudioPlayer::instance->setState(PlayState::PLAYING);
        }

        auto reportKbps = [](uint32_t kbps) {
            if (kbps > 0 && kbps != AudioPlayer::instance->_bitrate) {
                AudioPlayer::instance->_bitrate = kbps;
                if (AudioPlayer::instance->_onBitrate)
                    AudioPlayer::instance->_onBitrate(kbps);
            }
        };

        // ICY-Header: icy-br:128  (Wert direkt in kbps)
        const char* icy = strstr(info, "icy-br:");
        if (icy) {
            icy += 7;
            while (*icy == ' ') icy++;
            if (*icy >= '0' && *icy <= '9')
                reportKbps(strtoul(icy, nullptr, 10));
        }

        // Codec-Info: bitrate:128000 (bps) oder bitrate:128 (kbps)
        const char* br = strstr(info, "bitrate:");
        if (!br) br = strstr(info, "Bitrate:");
        if (br) {
            br += 8;
            while (*br == ' ') br++;
            if (*br >= '0' && *br <= '9') {
                uint32_t val = strtoul(br, nullptr, 10);
                if (val > 1000)         reportKbps(val / 1000);  // bps
                else if (val >= 8)      reportKbps(val);          // kbps
            }
        }
    }
}

void audio_showstation(const char* info) {
    DebugLog::addf("[Audio] Station: %s", info);
    if (AudioPlayer::instance) {
        AudioPlayer::instance->_stationName = String(info);
        AudioPlayer::instance->setState(PlayState::PLAYING);
        if (AudioPlayer::instance->_onStation)
            AudioPlayer::instance->_onStation(String(info));
    }
}

void audio_showstreamtitle(const char* info) {
    Serial.printf("[Audio] Titel: %s\n", info);
    if (AudioPlayer::instance) {
        // Titel erhalten = I2S läuft definitiv → Play-Modus sicherstellen
        AudioPlayer::instance->setState(PlayState::PLAYING);
        AudioPlayer::instance->_metaTitle = String(info);
        if (AudioPlayer::instance->_onMeta)
            AudioPlayer::instance->_onMeta(String(info));
    }
}

void audio_eof_stream(const char* info) {
    Serial.printf("[Audio] Stream-Ende: %s\n", info);
    DebugLog::addf("[Audio] Stream-Ende/Aussetzer: %s", info);
    if (AudioPlayer::instance)
        AudioPlayer::instance->setState(PlayState::ERROR);
}

void audio_error_on_id3(const char* info) {
    Serial.printf("[Audio] ID3-Fehler: %s\n", info);
    DebugLog::addf("[Audio] ID3-Fehler: %s", info);
}

// Direkter Bitrate-Callback der Audio-Library (manche Versionen)
void audio_bitrate(const char* info) {
    Serial.printf("[Audio] Bitrate-CB: %s\n", info);
    if (AudioPlayer::instance) {
        uint32_t val = strtoul(info, nullptr, 10);
        uint32_t kbps = (val > 1000) ? val / 1000 : val;
        if (kbps >= 8 && kbps != AudioPlayer::instance->_bitrate) {
            AudioPlayer::instance->_bitrate = kbps;
            if (AudioPlayer::instance->_onBitrate)
                AudioPlayer::instance->_onBitrate(kbps);
        }
    }
}

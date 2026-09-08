#pragma once
// ============================================================
//  AudioPlayer – ESP32-audioI2S Internet-Radio-Streaming
//  Verstärker: TAS5805M (eigene iRadio-Platine, I²S + I²C)
// ============================================================
#include <Arduino.h>
#include <Audio.h>
#include <Preferences.h>
#include <Wire.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "config.h"
#include "StationMgr.h"

enum class PlayState { STOPPED, CONNECTING, PLAYING, ERROR };

// ESP32-audioI2S ist NICHT thread-safe: connecttohost()/stopSong() dürfen
// nur aus derselben Task aufgerufen werden, die auch loop() pumpt (hier:
// audioTask auf Core 0). play()/stop() werden aber aus dem Web-/AsyncTCP-
// Task-Kontext aufgerufen -> daher über eine Queue in die Audio-Task
// entkoppeln (verhindert Race-Conditions, die u.a. für Stottern bei hohen
// Bitraten und ein verzögertes Stop-Verhalten verantwortlich waren).
struct AudioCommand {
    enum class Type : uint8_t { PLAY, STOP } type;
    char url[256];
    char name[64];
};

class AudioPlayer {
public:
    void begin();

    // Aufrufen in der Audio-Task (Core 0)
    void loop();

    void play(const Station& station);
    // name optional: bleibt leer -> _stationName bleibt unverändert (Sender-Play);
    // gesetzt -> überschreibt _stationName (z.B. "Test-MP3" für lokale Testdatei).
    // url mit führendem "/" -> lokale Datei aus LittleFS statt Stream-URL.
    void play(const String& url, const String& name = "");
    void stop();
    bool isPlaying() const { return _state == PlayState::PLAYING || _state == PlayState::CONNECTING; }

    PlayState   getState()       const { return _state; }
    String      getStationName()   const { return _stationName; }
    String      getMetaTitle()     const { return _metaTitle; }
    uint32_t    getBitrate()       const { return _bitrate; }  // kbps, 0 = unbekannt
    uint8_t     getBufferPercent()  const { return _bufferPercent; }  // 0..100, Füllstand Stream-Ringpuffer

    void setVolume(uint8_t vol);    // 0..100 % (siehe VOLUME_MIN_DB/VOLUME_MAX_DB in config.h)
    uint8_t getVolume() const { return _volume; }

    // 15-Band Hardware-EQ (TAS5805M Biquad-Filter in Book 0xAA)
    void   setHWEQ(const int8_t gains[15]);   // -15..+15 dB pro Band
    int8_t getHWEQGain(uint8_t band) const    // 0..14
        { return (band < 15) ? _hwEQGains[band] : 0; }

    // Callbacks → werden aus Audio-Callbacks aufgerufen
    void onStationName  (std::function<void(const String&)> cb) { _onStation = cb; }
    void onMetaTitle    (std::function<void(const String&)> cb) { _onMeta    = cb; }
    void onStateChange  (std::function<void(PlayState)>     cb) { _onState   = cb; }
    void onBitrateChange(std::function<void(uint32_t)>      cb) { _onBitrate = cb; }

    // Interne Callbacks von der Audio-Library (global, müssen Audio-Objekt kennen)
    static AudioPlayer* instance;

    void setState(PlayState s);  // auch aus globalen Callbacks aufrufbar

private:
    Audio     _audio;
    PlayState _state        = PlayState::STOPPED;
    uint8_t   _volume       = 10;
    uint32_t  _bitrate      = 0;  // kbps
    uint8_t   _bufferPercent = 0; // Füllstand des Stream-Ringpuffers (0..100), nur in loop() aktualisiert

    // Command-Queue: play()/stop() (aufgerufen aus dem Web-Task) legen hier
    // nur ein Kommando ab; die tatsächliche Ausführung (_audio.connecttohost()/
    // stopSong()) passiert ausschließlich in loop() (Audio-Task, Core 0).
    QueueHandle_t _cmdQueue = nullptr;
    void _doPlay(const String& url, const String& name);
    void _doStop();

    // ESP32-audioI2S folgt selbst KEINEN HTTP-3xx-Redirects (viele Sender-URLs
    // leiten aber über mehrere Hops auf CDN-Domains um, z.B. ERF Plus). Löst
    // Redirects sowie .m3u/.pls-Playlist-Inhalte per HTTPClient auf, bevor
    // connecttohost() die eigentliche Stream-Verbindung aufbaut.
    String _resolveStreamUrl(const String& url);
    String _firstUriFromPlaylist(const String& body);

    // ── TAS5805M I²C-Hilfsfunktionen ────────────────────────
    void     tas5805Begin();                           // Startup-Sequenz
    void     tas5805WriteReg(uint8_t reg, uint8_t val);
    uint8_t  tas5805ReadReg(uint8_t reg);               // Register-Readback (Diagnose)
    void     tas5805SetPlay(bool play);                // Hi-Z ↔ Play

    // 15-Band HW-EQ (Book 0xAA Biquad-RAM)
    void     tas5805InitEQBypass();                    // Alle 30 Biquads → Bypass bei Startup
    void     tas5805WriteCoeffBytes(uint8_t &page, uint8_t &reg, int32_t val); // 4 Bytes big-endian
    void     tas5805WriteBiquadInBook(uint8_t page, uint8_t startReg,
                                      float b0, float b1, float b2,
                                      float neg_a1, float neg_a2);
    void     tas5805ApplyHWEQ(float sampleRate);       // Biquads schreiben (Book-Switch intern)

    bool     _tas5805Ready    = false;
    uint32_t _tas5805LastAssert = 0;                   // für periodische Re-Assertion

    // 15-Band EQ Gains (±15 dB pro Band)
    int8_t   _hwEQGains[15]  = {};                     // zero-initialisiert = Flat

    std::function<void(const String&)> _onStation;
    std::function<void(const String&)> _onMeta;
    std::function<void(PlayState)>     _onState;
    std::function<void(uint32_t)>      _onBitrate;

    // Globale Audio-Library-Callbacks benötigen Zugriff auf private Members
    friend void audio_info(const char*);
    friend void audio_showstation(const char*);
    friend void audio_showstreamtitle(const char*);
    friend void audio_eof_stream(const char*);
    friend void audio_bitrate(const char*);

    String    _stationName;
    String    _metaTitle;
};

// ── Audio-Library Callbacks (müssen global sein) ─────────────
void audio_info(const char* info);
void audio_showstation(const char* info);
void audio_showstreamtitle(const char* info);
void audio_eof_stream(const char* info);
void audio_error_on_id3(const char* info);
void audio_bitrate(const char* info);

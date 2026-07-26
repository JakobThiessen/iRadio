#pragma once
// ============================================================
//  AudioPlayer – ESP32-audioI2S Internet-Radio-Streaming
//  Unterstützt:  MAX98357A  (DevKit,  #ifndef AMPLIFIER_TAS5805)
//                TAS5805M   (Platine, #ifdef  AMPLIFIER_TAS5805)
// ============================================================
#include <Arduino.h>
#include <Audio.h>
#include <Preferences.h>
#ifdef AMPLIFIER_TAS5805
#include <Wire.h>
#endif
#include "config.h"
#include "StationMgr.h"

enum class PlayState { STOPPED, CONNECTING, PLAYING, ERROR };

class AudioPlayer {
public:
    void begin();

    // Aufrufen in der Audio-Task (Core 0)
    void loop();

    void play(const Station& station);
    void play(const String& url);
    void stop();
    bool isPlaying() const { return _state == PlayState::PLAYING || _state == PlayState::CONNECTING; }

    PlayState   getState()       const { return _state; }
    String      getStationName()   const { return _stationName; }
    String      getMetaTitle()     const { return _metaTitle; }
    uint32_t    getBitrate()       const { return _bitrate; }  // kbps, 0 = unbekannt

    void setVolume(uint8_t vol);    // 0..21
    uint8_t getVolume() const { return _volume; }

    void    setEQ(int8_t bass, int8_t mid, int8_t treble);  // -10..+10 dB (MAX98357A SW-EQ)
    int8_t  getEQBass()   const { return _eqBass;   }
    int8_t  getEQMid()    const { return _eqMid;    }
    int8_t  getEQTreble() const { return _eqTreble; }

#ifdef AMPLIFIER_TAS5805
    // 15-Band Hardware-EQ (TAS5805M Biquad-Filter in Book 0xAA)
    void   setHWEQ(const int8_t gains[15]);   // -15..+15 dB pro Band
    int8_t getHWEQGain(uint8_t band) const    // 0..14
        { return (band < 15) ? _hwEQGains[band] : 0; }
#endif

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
    int8_t    _eqBass       = 0;
    int8_t    _eqMid        = 0;
    int8_t    _eqTreble     = 0;

#ifdef AMPLIFIER_TAS5805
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
#endif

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

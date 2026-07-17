#pragma once
// ============================================================
//  AudioPlayer – ESP32-audioI2S Internet-Radio-Streaming
// ============================================================
#include <Arduino.h>
#include <Audio.h>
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

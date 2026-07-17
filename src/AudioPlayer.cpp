// ============================================================
//  AudioPlayer – Implementierung
// ============================================================
#include "AudioPlayer.h"

AudioPlayer* AudioPlayer::instance = nullptr;

void AudioPlayer::begin() {
    instance = this;

    // Verstärker deaktiviert bis Stream läuft
    pinMode(AMP_SD_PIN, OUTPUT);
    digitalWrite(AMP_SD_PIN, LOW);

    _audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
    _audio.forceMono(true);   // Stereo-Stream auf Mono mischen (MAX98357A ist Mono)
    _audio.setTone(-3, 0, 0); // Bass leicht kürzen → weniger Verzerrung bei kleinen Speakern
    _audio.setVolume(_volume);
    Serial.println("[Audio] I2S initialisiert");
}

void AudioPlayer::loop() {
    _audio.loop();
}

void AudioPlayer::play(const Station& station) {
    _stationName = station.name;
    play(station.url);
}

void AudioPlayer::play(const String& url) {
    Serial.printf("[Audio] Starte Stream: %s\n", url.c_str());
    _metaTitle.clear();
    if (_bitrate != 0) {
        _bitrate = 0;
        if (_onBitrate) _onBitrate(0);
    }
    setState(PlayState::CONNECTING);
    _audio.connecttohost(url.c_str());
}

void AudioPlayer::stop() {
    _audio.stopSong();
    // Verstärker deaktivieren um Rauschen zu vermeiden
    digitalWrite(AMP_SD_PIN, LOW);
    if (_bitrate != 0) {
        _bitrate = 0;
        if (_onBitrate) _onBitrate(0);
    }
    setState(PlayState::STOPPED);
    Serial.println("[Audio] Gestoppt");
}

void AudioPlayer::setVolume(uint8_t vol) {
    _volume = constrain(vol, 0, 21);
    _audio.setVolume(_volume);
}

void AudioPlayer::setState(PlayState s) {
    if (s == _state) return;
    _state = s;
    if (_onState) _onState(s);
    // Verstärker nur beim aktiven Abspielen einschalten – bei CONNECTING muten
    if (s == PlayState::PLAYING)
        digitalWrite(AMP_SD_PIN, HIGH);
    else
        digitalWrite(AMP_SD_PIN, LOW);
}

// ── Audio-Library Callbacks (global) ─────────────────────────

void audio_info(const char* info) {
    Serial.printf("[Audio] %s\n", info);
    if (AudioPlayer::instance) {
        // Stream-Start erkennen
        if (strstr(info, "HTTP/1") || strstr(info, "Connected to server")) {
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
    Serial.printf("[Audio] Station: %s\n", info);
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
        AudioPlayer::instance->_metaTitle = String(info);
        if (AudioPlayer::instance->_onMeta)
            AudioPlayer::instance->_onMeta(String(info));
    }
}

void audio_eof_stream(const char* info) {
    Serial.printf("[Audio] Stream-Ende: %s\n", info);
    if (AudioPlayer::instance)
        AudioPlayer::instance->setState(PlayState::ERROR);
}

void audio_error_on_id3(const char* info) {
    Serial.printf("[Audio] ID3-Fehler: %s\n", info);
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

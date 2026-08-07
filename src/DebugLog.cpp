// ============================================================
//  DebugLog – Implementierung
// ============================================================
#include "DebugLog.h"
#include "config.h"
#include <Preferences.h>
#include <stdarg.h>
#include <esp_log.h>

String DebugLog::_lines[DebugLog::CAPACITY];
size_t DebugLog::_head    = 0;
size_t DebugLog::_count   = 0;
bool   DebugLog::_enabled = true;
vprintf_like_t DebugLog::_origVprintf = nullptr;

void DebugLog::begin() {
    Preferences prefs;
    prefs.begin(NVS_NAMESPACE, true);
    _enabled = prefs.getBool(NVS_DEBUG_EN, true);
    prefs.end();
}

void DebugLog::setEnabled(bool en) {
    _enabled = en;
    Preferences prefs;
    prefs.begin(NVS_NAMESPACE, false);
    prefs.putBool(NVS_DEBUG_EN, en);
    prefs.end();
}

void DebugLog::add(const String& line) {
    Serial.println(line);
    if (!_enabled) return;

    // Zeitstempel (ms seit Boot) voranstellen
    char ts[16];
    snprintf(ts, sizeof(ts), "[%8lu] ", (unsigned long)millis());

    _lines[_head] = String(ts) + line;
    _head = (_head + 1) % CAPACITY;
    if (_count < CAPACITY) _count++;
}

void DebugLog::addf(const char* fmt, ...) {
    char buf[320];   // Stream-URLs (bis 256 Zeichen) + Praefix duerfen nicht abgeschnitten werden
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    add(String(buf));
}

String DebugLog::getAll() {
    String out;
    out.reserve(_count * 80);
    size_t start = (_count < CAPACITY) ? 0 : _head;
    for (size_t i = 0; i < _count; i++) {
        size_t idx = (start + i) % CAPACITY;
        out += _lines[idx];
        out += "\n";
    }
    return out;
}

void DebugLog::clear() {
    for (size_t i = 0; i < CAPACITY; i++) _lines[i] = String();
    _head  = 0;
    _count = 0;
}

int DebugLog::logHook(const char* fmt, va_list args) {
    // Rekursionsschutz: Serial.println() / USB-CDC kann intern wieder log_w auslösen
    static volatile bool inHook = false;
    if (inHook) return _origVprintf ? _origVprintf(fmt, args) : 0;
    inHook = true;

    char buf[256];
    va_list copy;
    va_copy(copy, args);
    vsnprintf(buf, sizeof(buf), fmt, copy);
    va_end(copy);

    // Nur Zeilen im ESP-IDF-Log-Format "E (12345) tag: message" bzw.
    // "W (...)" persistieren (Fehler/Warnungen), Rest bleibt nur auf Serial.
    if (_enabled) {
        for (const char* p = buf; *p; p++) {
            if ((p[0] == 'E' || p[0] == 'W') && p[1] == ' ' && p[2] == '(') {
                const char* end = p;
                while (*end && *end != '\r' && *end != '\n' && *end != '\033') end++;
                char line[160];
                size_t len = (size_t)(end - p);
                if (len >= sizeof(line)) len = sizeof(line) - 1;
                memcpy(line, p, len);
                line[len] = '\0';
                // Direkt in Ringpuffer schreiben – kein add() um Serial-Rekursion zu vermeiden
                char ts[16];
                snprintf(ts, sizeof(ts), "[%8lu] ", (unsigned long)millis());
                String entry = String(ts) + "[ESP-" + (char)p[0] + "] " + line;
                _lines[_head] = entry;
                _head = (_head + 1) % CAPACITY;
                if (_count < CAPACITY) _count++;
                break;
            }
        }
    }

    int ret = _origVprintf ? _origVprintf(fmt, args) : 0;
    inHook = false;
    return ret;
}

void DebugLog::installLogHook() {
    _origVprintf = esp_log_set_vprintf(logHook);
}

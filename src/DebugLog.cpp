// ============================================================
//  DebugLog – Implementierung
// ============================================================
#include "DebugLog.h"
#include "config.h"
#include <Preferences.h>
#include <stdarg.h>

String DebugLog::_lines[DebugLog::CAPACITY];
size_t DebugLog::_head    = 0;
size_t DebugLog::_count   = 0;
bool   DebugLog::_enabled = true;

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
    char buf[192];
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

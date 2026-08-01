#pragma once
// ============================================================
//  DebugLog – Ringpuffer für Debug-Meldungen, abrufbar über
//  die Web-Oberfläche (/debug), unabhängig vom USB-Serial-Monitor.
// ============================================================
#include <Arduino.h>

class DebugLog {
public:
    // Persistierten Enable-Zustand aus NVS laden (in setup() aufrufen)
    static void begin();

    // Fügt eine Zeile hinzu (wird zusätzlich per Serial.println ausgegeben)
    // Wird ignoriert (nur Serial-Ausgabe), wenn Debug-Logging deaktiviert ist.
    static void add(const String& line);

    // printf-Style Variante
    static void addf(const char* fmt, ...);

    // Kompletten Pufferinhalt als String zurückgeben (älteste zuerst)
    static String getAll();

    // Puffer leeren
    static void clear();

    // Debug-Logging zur Laufzeit an/aus schalten (persistiert in NVS)
    static void setEnabled(bool en);
    static bool isEnabled() { return _enabled; }

    // Leitet ESP-IDF-Log-Ausgaben (log_e/log_w, auch aus Bibliotheken wie
    // ESP32-audioI2S) zusätzlich in den Ringpuffer um (z. B. "Can't stuff
    // any more in I2S" bei Stream-Aussetzern) - in setup() nach begin() aufrufen.
    static void installLogHook();

private:
    static const size_t CAPACITY = 60;   // Anzahl gespeicherter Zeilen
    static String _lines[CAPACITY];
    static size_t _head;                 // Index der nächsten Schreibposition
    static size_t _count;                // Anzahl gültiger Zeilen (<= CAPACITY)
    static bool   _enabled;

    static int  logHook(const char* fmt, va_list args);
    static vprintf_like_t _origVprintf;
};

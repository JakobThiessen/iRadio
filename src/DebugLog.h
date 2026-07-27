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

    // Debug-Logging zur Laufzeit an/aus schalten (persistiert in NVS)
    static void setEnabled(bool en);
    static bool isEnabled() { return _enabled; }

private:
    static const size_t CAPACITY = 60;   // Anzahl gespeicherter Zeilen
    static String _lines[CAPACITY];
    static size_t _head;                 // Index der nächsten Schreibposition
    static size_t _count;                // Anzahl gültiger Zeilen (<= CAPACITY)
    static bool   _enabled;
};

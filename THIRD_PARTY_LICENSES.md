# Third-Party Licenses

Dieses Projekt nutzt folgende Open-Source-Bibliotheken. Alle Lizenztexte
befinden sich in den jeweiligen Paket-Verzeichnissen unter `.pio/libdeps/`.

---

## Verwendete Bibliotheken

| Bibliothek | Autor / Maintainer | Version | Lizenz | Repository |
|---|---|---|---|---|
| ESP32-audioI2S | schreiber-ian | ≥ 2.0 | **MIT** | [GitHub](https://github.com/schreibfaul1/ESP32-audioI2S) |
| FastLED | FastLED | ≥ 3.6 | **MIT** | [GitHub](https://github.com/FastLED/FastLED) |
| ArduinoJson | Benoit Blanchon | ≥ 7.1 | **MIT** | [GitHub](https://github.com/bblanchon/ArduinoJson) |
| ESPAsyncWebServer | mathieucarbou (Fork) | ≥ 3.1 | **LGPL-2.1** | [GitHub](https://github.com/mathieucarbou/ESPAsyncWebServer) |
| AsyncTCP | mathieucarbou (Fork) | ≥ 3.1 | **LGPL-2.1** | [GitHub](https://github.com/mathieucarbou/AsyncTCP) |
| Adafruit SSD1351 | Adafruit Industries | ≥ 1.2 | **BSD-2-Clause** | [GitHub](https://github.com/adafruit/Adafruit-SSD1351-library) |
| Adafruit GFX Library | Adafruit Industries | ≥ 1.11 | **BSD-2-Clause** | [GitHub](https://github.com/adafruit/Adafruit-GFX-Library) |
| Adafruit BusIO | Adafruit Industries | ≥ 1.16 | **MIT** | [GitHub](https://github.com/adafruit/Adafruit_BusIO) |
| Arduino ESP32 (Core) | Espressif Systems | ≥ 3.x | **Apache-2.0** | [GitHub](https://github.com/espressif/arduino-esp32) |
| LittleFS | Espressif / Ivan Grokhotkov | Built-in | **Apache-2.0** | (Teil von Arduino ESP32) |
| Preferences | Espressif Systems | Built-in | **Apache-2.0** | (Teil von Arduino ESP32) |

---

## Lizenzübersicht

| Lizenz | Bibliotheken | Wichtigste Bedingung |
|---|---|---|
| **MIT** | ESP32-audioI2S, FastLED, ArduinoJson, Adafruit BusIO | Copyright-Hinweis beibehalten |
| **BSD-2-Clause** | Adafruit SSD1351, Adafruit GFX | Copyright-Hinweis + Disclaimer beibehalten |
| **LGPL-2.1** | ESPAsyncWebServer, AsyncTCP | Eigene Änderungen *an der Lib selbst* müssen offengelegt werden; eigener Code bleibt privat |
| **Apache-2.0** | Arduino ESP32 Core, LittleFS, Preferences | Copyright-Hinweis + NOTICE-Datei beibehalten; Patentklausel beachten |

---

## Hinweise zur LGPL-2.1 (ESPAsyncWebServer / AsyncTCP)

Die LGPL-2.1-Lizenz erlaubt die **uneingeschränkte Nutzung** dieser Bibliotheken
in eigenen (auch proprietären) Projekten, solange:

- die Bibliothek selbst **unverändert** verwendet wird, **oder**
- eigene Änderungen **an der Bibliothek** als LGPL veröffentlicht werden.

Der eigene Anwendungscode (z. B. `WebMgr.cpp`, `main.cpp`) unterliegt
**keiner Offenlegungspflicht**.

---

## Hinweise zur Apache-2.0 (ESP32 Arduino Core)

Die Apache-2.0-Lizenz ist mit MIT kompatibel. Bei Binär-Distributionen muss
ein Hinweis auf die verwendeten Apache-2.0-Komponenten beigefügt werden
(z. B. in einer NOTICE-Datei oder im Gerätemenü/About-Seite).

---

*Alle Lizenzaussagen sind informell und ohne Gewähr. Für rechtlich bindende
Informationen bitte die Original-Lizenztexte der jeweiligen Repositories konsultieren.*

# Miniauto: technische Projektgrundlagen

## System

Miniauto verbindet einen JUNCTEK KG140F mit einer Waveshare-ESP32-S3-Platine,
einem Android-Autoradio und Home Assistant. Das Fahrzeug besitzt sechs
12-V-/100-Ah-Bleiakkus in Reihe, nominal 72 V / 100 Ah / 7,2 kWh.
Die Gesamtbatterie ist die Messgrundlage. Der KG140F verwendet einen 400-A-Shunt.

Zwei Firmwareprofile verwenden denselben Komponentenquellcode:

| Profil | Platine | TX / RX / Enable |
| --- | --- | --- |
| `relay-1ch-u` | ESP32-S3-Relay-1CH-U | GPIO17 / GPIO18 / GPIO21 |
| `rs485-can-u` | ESP32-S3-RS485-CAN-U | GPIO17 / GPIO18 / GPIO21 |

Der UART arbeitet mit 115200 Baud, 8N1. Der Treiber liest R50 und R51 mit
JUNCTEK-Prüfsumme und CR/LF-Abschluss. Alle Fahrzeugwerte sind reine Mess- und
Anzeigedaten. Relais und CAN sind in den Profilen ungenutzte Hardwarefunktionen.
Der Zündungswert in der Telemetrie ist `null`.

## Laufzeit und Datenfluss

- ESPHome 2026.11.2 mit ESP-IDF 5.5.6 und lokaler externer Komponente.
- Fahrzeug-AP `MiniAuto`, Adresse `192.168.50.1`, parallel zu Heimnetz-STA.
- Ein HTTP-Server für Telemetrie, angemeldete Fahrtmeldungen, Wartung und OTA.
- App-Polling und GPS-Rückübertragung etwa 1 Hz.
- MQTT Discovery für Home Assistant, TCP-Port konfigurierbar, Standard 1883.
- Native ESPHome-API mit konfiguriertem Verschlüsselungsschlüssel.
- Android-App in Kotlin, native Views, LocationManager, SQLite; minSdk 26,
  compileSdk/targetSdk 36, Paket `de.xoquox.miniauto`.

Der Firmware-Hauptloop besitzt den UART und die Berechnungsmodelle.
HTTP-Aufträge gelangen über begrenzte Warteschlangen in diesen Loop.
Leser erhalten unter Mutex kopierte JSON-Momentaufnahmen.
Sieben HTTP-Clients sind beim ESPHome-Webserver angemeldet; der lwIP-Pool
enthält 18 Sockets. Android schließt die einzelnen HTTP-Verbindungen.

## Datenkonventionen

Positiver Strom bedeutet Entladung, negativer Strom Laden. Leistung ist
Spannung mal normalisiertem Strom. Fehlende Werte sind `null` bzw. `NaN`
in ESPHome-Sensorzuständen. Bei 1-s-Abfrage ist die Batterie ab 5 s veraltet,
ab 15 s getrennt. KG-Messsequenz und HTTP-Abfragezahl sind getrennte Größen.
Zeitdifferenzen verwenden die jeweilige monotone Gerätezeit.

`range` liefert Schätzung, Referenz, Reserve, Quelle und Lernumfang.
`radio` liefert Frische und GPS-Gültigkeit. `computer` enthält aktuelle und
vorherige Fahrt, zugeordnete Zeit/Strecke, Energie, Summen und Teilmessungsstatus.
GPS-Koordinaten werden in der App zur Streckenbildung verarbeitet; der ESP
empfängt Fahrt-ID, Sequenz, kumulierte Strecke und Fixqualität.

Fahrtmeldungen verwenden HTTP Digest, Boot-CSRF und eine zufällige Sitzung.
Duplikate erfrischen weder GPS noch Strecke. Die App speichert das Web-Kennwort
mit AES-GCM und einem Android-Keystore-Schlüssel. HTTP und MQTT transportieren
Nutzdaten im lokalen Netz im Klartext.

## Berechnungen und Speicherung

Der Waveshare integriert frische Leistung mit getrennten Entlade-/Ladeflächen.
Zuordnung und Integration setzen Messabstände bis 2,5 s voraus. Standverbrauch
bei gültiger Zuordnung gehört zur Fahrt. Parkenergie wird separat erfasst.
Verbrauchsdurchschnitte sind ab 500 m zugeordneter Strecke verfügbar.
Der Gesamtdurchschnitt verwendet Energiesumme geteilt durch Streckensumme.

Der Reichweitenkern nutzt KG-SoC, volle Referenz und feste Kilometerreserve.
Lernfenster benötigen mindestens 2 km, 120 s, 50 Wh und drei Prozentpunkte
SoC-Abnahme. Anpassungen sind geglättet und auf höchstens 10 % je Fenster begrenzt.

Versionierte NVS-Datensätze besitzen eigene stabile Speicherkennungen:

| Datensatz | Kennung |
| --- | --- |
| KG und Heimnetz | `0x4d410201` |
| Zugangsdaten | `0x4d410301` |
| MQTT | `0x4d410401` |
| Reichweitenmodell | `0x4d410501` |
| Bordcomputer | `0x4d410601` |

Bordcomputerwerte werden bei Änderungen höchstens alle zwei Minuten und beim
geregelten Herunterfahren gespeichert; Lernwerte höchstens alle zehn Minuten.
Der Bordcomputer bewahrt aktuelle und vorherige Fahrt sowie acht abgeschlossene
IDs. Android speichert GPS-Zwischenstände alle fünf Sekunden.

## Quellcode

| Pfad | Aufgabe |
| --- | --- |
| `firmware/mini-auto.yaml`, `firmware/boards/` | ESPHome-Basis, Sensoren und Platinenprofile |
| `firmware/components/mini_auto/mini_auto.cpp` | UART, KG-Abfragen, Hauptloop, Momentaufnahmen |
| `kg_protocol.h` | Begrenzter Framer, Prüfsumme, Dekodierung |
| `range_model.h`, `range_runtime.cpp` | Reichweitenmodell und Fahrtanmeldung |
| `trip_computer.h`, `computer_runtime.cpp` | Energie, Zeit-/Streckenzuordnung, Persistenz und Ausgabe |
| `maintenance.cpp`, `settings_json.cpp` | Wartungs-HTTP und Konfigurationsprüfung |
| `wifi_scan.cpp` | ESPHome-Suchauftrag, Ergebnisliste und WLAN-Lifecycle |
| `firmware/web/` | Eingebettete Wartungsoberfläche |
| `android/app/src/main/java/de/xoquox/miniauto/` | Dashboard, GPS, HTTP, Anmeldung und Speicherung |
| `protocol/` | JSON-Schema und Schnittstellenbeschreibung |
| `home_assistant/` | Dashboard-Konfiguration |
| `tests/`, `tools/` | Fachtests, Simulator, Builds und Paketierung |

Buildbefehle und Werkzeugstände stehen in [docs/BUILD.md](docs/BUILD.md),
Datenformate in [protocol/README.md](protocol/README.md),
die Systembeschreibung in [docs/SYSTEM.md](docs/SYSTEM.md).

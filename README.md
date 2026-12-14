# Miniauto

Miniauto ist ein Batteriemonitor und Bordcomputer für ein elektrisches
Leichtfahrzeug. Ein Waveshare ESP32-S3 liest den JUNCTEK KG140F aus, berechnet
Verbrauch und Restreichweite und überträgt die Werte an eine Android-App und
Home Assistant.

Die Android-App zeigt die Fahrdaten auf einem fest eingebauten Autoradio.
Beim Parken und Laden arbeitet der Waveshare weiter und liefert die
Batterie- und gespeicherten Fahrtwerte über das Heimnetz an Home Assistant.

## Funktionen

| Bereich | Funktionen |
| --- | --- |
| Batterie | Spannung, Strom, Leistung, Ladezustand, Temperatur und Datenalter |
| Bordcomputer | Momentanverbrauch, Fahrt- und Gesamtdurchschnitt, Fahrtenergie, Strecke und erfasste Fahrtdauer |
| Reichweite | Einstellbare Referenz und Reserve, Anpassung anhand zugeordneter GPS- und Batteriewerte |
| Android | Vier oder fünf belegbare Kacheln, GPS-Erfassung, Fahrtarchiv und JSON-Export |
| Waveshare | Fahrzeug-Hotspot, Heimnetz, WLAN-Netzauswahl, Messwertanzeige, Einstellungen und Web-OTA |
| Home Assistant | MQTT Discovery mit 28 Mess- und Statuseinträgen |

## Zielkonfiguration

| Komponente | Ausführung |
| --- | --- |
| Fahrzeug | Elektrisches Leichtfahrzeug, etwa 45 km/h, rund 3-kW-Antrieb |
| Batterie | Sechs 12-V-Bleiakkus in Reihe, 72 V und 100 Ah, nominal 7,2 kWh |
| Batteriemonitor | JUNCTEK KG140F, 400 A, passender Shunt |
| Mikrocontroller | Waveshare ESP32-S3-Relay-1CH-U oder ESP32-S3-RS485-CAN-U, jeweils mit eigenem Buildprofil |
| Fahrzeuganzeige | TS7-Android-Radio, Querformat 1600 × 720, GPS |
| Hausanbindung | Home Assistant Green mit MQTT-Broker |

Die Software ist auf diese Zusammenstellung ausgelegt. Andere Messgeräte,
Platinen, Akkusysteme und Radios erfordern einen Abgleich von Protokoll,
Pinbelegung, Versorgung, GPS-Verhalten und Reichweitenparametern.
Android-Mindestversion ist Android 8 / API 26.

## Einrichtung

1. Das passende [Waveshare-Profil bauen und installieren](docs/USB_OTA_ERSTINSTALLATION.md).
2. Messgerät und Versorgung nach der [Anschlussanleitung](docs/ANSCHLUESSE.md) verbinden.
3. Im Fahrzeug-WLAN **MiniAuto** die Webseite **http://192.168.50.1/** öffnen,
   KG-Abfrage einschalten und Heimnetz einrichten.
4. Die [Android-App installieren](docs/BEDIENUNG.md), Standort erlauben und
   GPS-Fahrtübertragung mit der Web-Anmeldung aktivieren.
5. Für die Hausanbindung den [MQTT-Broker eintragen](docs/HOME_ASSISTANT.md).

App und Waveshare kommunizieren über lokales HTTP/JSON. Das Messgerät ist
über RS485 mit dem JUNCTEK-Textprotokoll angebunden. Home Assistant erhält
die Daten über MQTT. Für den Fahrbetrieb genügt das Fahrzeug-WLAN.

## Dokumentation

- [System und Hardware](docs/SYSTEM.md)
- [Android-App: Installation und Bedienung](docs/BEDIENUNG.md)
- [Waveshare: USB, WLAN, Einstellungen und OTA](docs/USB_OTA_ERSTINSTALLATION.md)
- [Anschlüsse und Stromversorgung](docs/ANSCHLUESSE.md)
- [Home Assistant und Dashboard](docs/HOME_ASSISTANT.md)
- [Verbrauch, Fahrten und Reichweitenmodell](docs/REICHWEITE_UND_LERNEN.md)
- [Kommunikation und Architektur](docs/ARCHITEKTUR.md)
- [JSON-Schnittstelle](protocol/README.md)
- [Build und Prüfungen](docs/BUILD.md)
- [Diagnose](docs/FEHLERSUCHE.md)

Firmwareversion: **0.5.0**. Android-App: **0.4.0**.

## Lizenz

Der eigene Quellcode steht unter der [MIT-Lizenz](LICENSE).
Für Fremdkomponenten gelten die in [NOTICE](NOTICE) und
[Quellen und Lizenzen](docs/THIRD_PARTY.md) aufgeführten Bedingungen.
Die ESPHome-Laufzeit der Firmware steht unter GPLv3.

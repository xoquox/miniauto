# System und Hardware

Miniauto überwacht den gesamten Batteriesatz eines elektrischen Leichtfahrzeugs.
Der KG140F misst Spannung, Strom und Temperatur. Der Waveshare verbindet die
Messung mit der Fahrzeuganzeige und dem Heimnetz.

## Fahrzeug

| Merkmal | Wert |
| --- | --- |
| Antrieb | Etwa 3 kW |
| Höchstgeschwindigkeit | Etwa 45 km/h |
| Batteriesatz | Sechs Bleiakkus zu je 12 V / 100 Ah in Reihenschaltung |
| Nennspannung | 72 V |
| Kapazität des Satzes | 100 Ah |
| Nennenergie | 7,2 kWh |
| Hersteller-Reichweitenangabe | Etwa 80 km |

Die nutzbare Energie hängt von Akkuzustand, Last, Temperatur und Entladeschluss ab.
Das Reichweitenmodell verwendet eine einstellbare Referenz und Fahrterfahrung.

## Messgerät und Mikrocontroller

- **JUNCTEK KG140F:** 400-A-Ausführung mit passendem Shunt, Messmodul,
  Display und Temperaturfühler. Kommunikationsschnittstelle ist RS485 mit
  dem textbasierten KG-F-Protokoll.
- **Waveshare ESP32-S3-Relay-1CH-U:** Platinenprofil `relay-1ch-u`.
- **Waveshare ESP32-S3-RS485-CAN-U:** Platinenprofil `rs485-can-u`.

Beide Profile verwenden den RS485-UART über GPIO17/18/21 und einen
4-MiB-Flashaufbau mit OTA-Partitionen. Die Anwendung benötigt ESP32-S3
und mindestens 4 MiB Flash. Die Versorgung richtet sich nach Platine und
Revision; [Anschlüsse](ANSCHLUESSE.md) beschreibt die verwendeten Schnittstellen.

## Android-Radio

Die Fahrzeuganzeige ist für ein TS7-Radio im Querformat ausgelegt:

| Merkmal | Geräteangabe |
| --- | --- |
| Modellkennung | `sp7731e_1h10_native` |
| Prozessortyp | Quad-SL8141E |
| Architekturangabe | ARMv7 |
| Android-Anzeige | 10.0 |
| Bildschirm | 1600 × 720, 10 Zoll |
| Positionierung | GPS und AGPS |

Die App nutzt Androids LocationManager und native Bedienelemente.
Sie läuft ab API 26 und verarbeitet GPS bei sichtbarem Dashboard.
Die Installation erfolgt per APK über den Dateimanager oder per ADB.

## Home Assistant

Die Hausanbindung verwendet einen Home Assistant Green und einen MQTT-Broker
mit Discovery. Der Waveshare bleibt während Parken und Laden versorgt.
Im Heimnetz veröffentlicht er Batteriewerte und gespeicherte Fahrtwerte.
Die Android-App ist für diese Übertragung entbehrlich.

## Übertragung auf andere Hardware

Eine andere Konfiguration erfordert Anpassung und Prüfung von:

- KG-Protokoll, Adresse, Skalierung, Richtung und Kapazitätssemantik;
- ESP32-Variante, Flashaufbau, UART und RS485-Richtungssteuerung;
- Spannungsversorgung, Isolation und Anschlussbelegung;
- Android-Version, GPS-Zugriff, Bildschirm und WLAN-Verhalten;
- Batterietyp, voller Reichweitenreferenz und Reserve.

Die bereitgestellten Boardprofile gehören zu den beiden genannten Waveshare-
Modellen. Die Messdatenformate entsprechen dem KG140F.

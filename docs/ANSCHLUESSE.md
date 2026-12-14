# Anschlüsse und Versorgung

## Übersicht

```text
Batteriesatz ── KG140F mit Shunt
                   │ RS485 Link, A/B
                   ▼
              Waveshare ESP32-S3
                   ├── Fahrzeug-WLAN ── Android-Radio
                   └── Heimnetz ── MQTT-Broker ── Home Assistant

Geeignete abgesicherte Niedervoltversorgung ── Waveshare
```

Das Messgerät und die Platine besitzen getrennte Spannungsanforderungen.
Die 72-V-Batteriespannung gehört ausschließlich an die dafür ausgelegten
Messgeräteanschlüsse. Der Waveshare benötigt seine eigene Niedervoltversorgung.

## Waveshare

| Funktion | Relay-1CH-U | RS485-CAN-U |
| --- | --- | --- |
| UART TX | GPIO17 | GPIO17 |
| UART RX | GPIO18 | GPIO18 |
| Senderfreigabe | GPIO21 | GPIO21 |
| RS485 | A / B an den gekennzeichneten Klemmen | A / B an den gekennzeichneten Klemmen |
| USB | USB-C für Versorgung und Installation | USB-C für Versorgung und Installation |

Das Relay-1CH-Modell besitzt laut [Herstellerangabe](https://www.waveshare.com/esp32-s3-relay-1ch.htm)
eine **5-V-Versorgung**. Die USB-Versorgung beträgt ebenfalls 5 V.
Beim RS485-CAN-Modell bestimmen Typaufdruck und Schaltplan der jeweiligen
Revision die zulässige Spannung an der Versorgungsklemme. USB-C bleibt ein
5-V-Anschluss. Klemme und USB-Anschluss sind getrennt zuzuordnen.

Im Fahrzeug ist eine abgesicherte Versorgung erforderlich, die auch bei
abgeschaltetem Radio verfügbar bleibt. Spannungswandlung, Stromreserve,
Masseführung und Leitungsabsicherung gehören zur Fahrzeugelektrik.
USB-Datenleitungen liegen auf GPIO19/20. Relaiskontakte und CAN-Klemmen
bleiben bei dieser Messkonfiguration unbeschaltet.

Herstellerunterlagen:

- [Relay-1CH Wiki](https://www.waveshare.com/wiki/ESP32-S3-Relay-1CH)
- [Relay-1CH Schaltplan](https://files.waveshare.com/wiki/ESP32-S3-Relay-1CH/ESP32-S3-Relay-1CH-schematic.pdf)
- [RS485-CAN Wiki](https://www.waveshare.com/wiki/ESP32-S3-RS485-CAN)
- [RS485-CAN Schaltplan](https://files.waveshare.com/wiki/ESP32-S3-RS485-CAN/ESP32-S3-RS485-CAN-Schematic.pdf)

## KG140F

Das KG140F-Messmodul verwendet den passenden 400-A-Shunt. Hochstromleitungen,
Messleitungen und Versorgung werden nach dem
[KG-F-Handbuch](https://device.report/m/7d5fae920f5a9c4dc31a59ee0a7186cd54beb6546389c78f86b8f40defe5af67)
angeschlossen. Nennkapazität im Messgerät: 100 Ah für den gesamten Reihensatz.

Für die Datenverbindung den Anschluss **RS-485 Link** am Messmodul verwenden.
A und B gemäß der Gerätebelegung mit A und B am Waveshare verbinden.
Die Belegung des verwendeten Link-Kabels ist vor Anschluss durchzumessen;
die Steckerform allein legt die Kontaktbelegung nicht fest.
Der Anschluss **RS-485 Display** gehört zur Displayverbindung.

Kommunikationsparameter: **115200 Baud, 8 Datenbits, keine Parität,
ein Stoppbit**. Die Firmware fragt R50 und R51 mit Prüfsumme und CR/LF ab.
Der Monitormodus wird am KG eingestellt. Sein Verhalten bestimmt auch die
Aktualisierung des separaten Displays.

## Inbetriebnahme

1. Versorgung und Platinenmodell anhand Aufdruck und Schaltplan zuordnen.
2. Passendes Firmwareprofil per USB installieren.
3. Link-Verbindung und Messgerät einschalten.
4. Unter **Einstellungen** der Weboberfläche KG-Abfrage aktivieren,
   Adresse und Stromrichtung einstellen; Intervall für den Bordcomputer 1000 ms.
5. Spannung, Ladezustand und Temperatur mit der KG-Anzeige vergleichen.
6. Entladung muss in Miniauto positiv, Laden negativ erscheinen.

Der SoC in Miniauto ist der aus KG-Restkapazität und KG-Nennkapazität
abgeleitete Ladezustand. Seine Grundlage sind die Kapazitäts- und
Kalibrierungseinstellungen des Messgeräts.

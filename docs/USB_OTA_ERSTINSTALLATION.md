# Waveshare-Firmware

## Platinenprofile

| Profil | Platine | Ausgabeverzeichnis |
| --- | --- | --- |
| `relay-1ch-u` | Waveshare ESP32-S3-Relay-1CH-U | `artifacts/mini-auto-relay-1ch-u-0.5.0/` |
| `rs485-can-u` | Waveshare ESP32-S3-RS485-CAN-U | `artifacts/mini-auto-rs485-can-u-0.5.0/` |

Jedes Verzeichnis enthält `.factory.bin` für USB, `.ota.bin` für Web-Updates,
Buildinformationen und Prüfsummen. [Build](BUILD.md#firmware) beschreibt die
Erzeugung mit individuellen Zugangsdaten.

## Zugangsdaten

Der Build-Helfer erzeugt je Profil eine lokale Datei:
`.build/devices/PROFIL/secrets.yaml`.

| Feld | Verwendung |
| --- | --- |
| `ap_password` | Kennwort des WLANs MiniAuto |
| `web_username`, `web_password` | Web-Anmeldung und Fahrtübertragung |
| `api_encryption_key` | Verschlüsselung der nativen ESPHome-API |
| `ota_password` | Native ESPHome-OTA-Anmeldung |
| `home_ssid`, `home_password` | WLAN-Startkonfiguration |

Web-Benutzer ist `wartung`. Die erzeugte Datei bleibt bei erneuter Vorbereitung
desselben Profils erhalten. Änderungen über die Weboberfläche liegen im
nichtflüchtigen Gerätespeicher und haben Vorrang vor den Build-Startwerten.

## USB-Installation

Das Platinenprofil muss zum angeschlossenen Modell passen.
Ein USB-Datenkabel verbindet Platine und Rechner. Unter Linux lässt sich der
Port anhand `/dev/serial/by-id/` zuordnen.

Die ESPHome-Pythonumgebung aus [BUILD.md](BUILD.md#firmware) stellt esptool bereit:

```sh
.tools/firmware-venv/bin/python -m esptool --chip esp32s3 --port PORT chip-id
.tools/firmware-venv/bin/python -m esptool --chip esp32s3 --port PORT flash-id
.tools/firmware-venv/bin/python -m esptool --chip esp32s3 --port PORT write-flash 0x0 \
  artifacts/mini-auto-relay-1ch-u-0.5.0/mini-auto-relay-1ch-u-0.5.0.factory.bin
```

`PORT` bezeichnet den zugeordneten Gerätepfad. Die Factory-Gesamtdatei wird an
Adresse **0x0** geschrieben. Bei manueller Bootloader-Aktivierung gelten die
BOOT-/RESET-Bedienelemente der jeweiligen Waveshare-Platine.

## Weboberfläche

1. WLAN **MiniAuto** auswählen und mit `ap_password` verbinden.
2. **http://192.168.50.1/** öffnen.
3. Mit `wartung` und `web_password` anmelden.

Die Oberfläche enthält Batteriewerte, Bordcomputer, Messdatenalter und Diagnose.
**Einstellungen** steuert die KG-Abfrage: Freigabe, Adresse 1–99,
Intervall 1000–10000 ms und Zuordnung der Stromrichtung. Für Verbrauchsberechnung
und Lernen beträgt das Intervall **1000 ms**. Der KG-Treiber wird bei einer
frischen Installation über diese Freigabe eingeschaltet.

Nach einem Speichervorgang bestätigt die Statuszeile das Ergebnis.
Bei fehlerhaften Eingaben bleiben die gespeicherten Werte erhalten.

## Heimnetz

1. **Heimnetz einrichten** öffnen.
2. **Netze suchen** wählen.
3. Ein Netz anhand Name und Signalstärke auswählen oder die SSID eingeben.
4. WLAN-Kennwort eingeben und **Verbinden** wählen.
5. Verbindungszustand und Heimnetz-IP auf der Seite prüfen.

Die Firmware verwendet WLAN-Personal mit Kennwort. Das Kennwort lässt sich
während der Eingabe einblenden. Bei mehreren Zugangspunkten derselben SSID
übernimmt ESPHome die Auswahl.

Die Suche ist bei aktiver Radio-Fahrtübertragung gesperrt. Zum Einrichten die
Fahrtübertragung in der App pausieren. Zwischen Suchen liegen mindestens 30 s.
Ein Funkwechsel kann die Verbindung vorübergehend unterbrechen; die Seite
fragt Suchergebnisse bis zu 45 s nach. Der Fahrzeug-AP bleibt unter derselben
Adresse erreichbar, während die Heimnetzadresse per DHCP vergeben wird.

## Reichweite und MQTT

**Reichweitenmodell im Waveshare** enthält Freigabe, volle Referenz, feste
Reserve, Quelle und Lernfreigabe. [Berechnung](REICHWEITE_UND_LERNEN.md).

**Home Assistant · MQTT** enthält Broker-Adresse, Port, Benutzername und
Kennwort. Nach Speichern startet das Gerät mit diesen Einstellungen.
[Home-Assistant-Einbindung](HOME_ASSISTANT.md).

## Kennwörter ändern

**Zugangsdaten ändern** bietet getrennte Felder für Hotspot und Web-Anmeldung.
Leere Felder erhalten den gespeicherten Wert. Hotspot-Kennwörter umfassen
8–63 UTF-8-Byte, Web-Kennwörter 8–64 Byte, jeweils ohne Steuerzeichen.
Nach dem Speichern startet der Waveshare neu. Android benötigt anschließend
das geänderte WLAN-Kennwort bzw. die geänderte Web-Anmeldung.

## OTA-Update

1. Über Fahrzeug-Hotspot oder Heimnetz an der Weboberfläche anmelden.
2. Unter **Firmware-Update über WLAN** die zum Profil passende `.ota.bin` wählen.
3. Prüfung und Upload bestätigen; Versorgung und Verbindung beibehalten.
4. Nach dem Neustart Firmwareversion und Messwertanzeige prüfen.

Die Oberfläche prüft Dateityp, Größe, ESP-Abbildkennung und OTA-Projektkennung.
Während des Updates pausiert die KG-Abfrage. Einstellungen und gespeicherte
Fahrtdaten liegen außerhalb der App-Partitionen. Die USB-Installation mit dem
passenden Factory-Abbild stellt den Installationsweg über Kabel bereit.

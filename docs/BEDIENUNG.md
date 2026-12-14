# Android-App

## Installation

Voraussetzungen sind Android ab API 26, WLAN und GPS. Das Dashboard verwendet
Querformat. Die Referenzanzeige ist ein TS7-Radio mit 1600 × 720 Pixeln.

Die APK wird mit dem [Android-Build](BUILD.md#android) erzeugt:
`android/app/build/outputs/apk/debug/app-debug.apk`.

1. APK auf einen USB-Stick oder in den Gerätespeicher kopieren.
2. Datei im Android-Dateimanager öffnen.
3. Für diesen Dateimanager die Installation unbekannter Apps erlauben.
4. Installation bestätigen.

Ein Update mit derselben Signatur und höherem `versionCode` erhält
Einstellungen und Fahrten. Die Release-Ausgabe wird vor Installation mit
einem eigenen Schlüssel signiert; [Build und Signierung](BUILD.md#signierung).

## Verbindung und GPS

1. Über Androids WLAN-Einstellungen mit **MiniAuto** verbinden.
2. Die Verbindung bei Androids Hinweis auf fehlenden Internetzugang beibehalten.
3. Unten rechts **Einstellungen** öffnen.
4. Waveshare-Adresse **192.168.50.1** eintragen.
5. **GPS erlauben** wählen und die Standortberechtigung erteilen.
6. **GPS-Fahrtstrecke an den Waveshare übertragen** einschalten.
7. Web-Benutzer `wartung` und das Web-Kennwort des Waveshare eintragen und speichern.

Das leere Kennwortfeld erhält ein bereits gespeichertes Kennwort. Die App
verschlüsselt das Kennwort mit einem Schlüssel aus dem Android-Keystore.
Die Debug-App akzeptiert auch private Heimnetz-IPv4-Adressen.
Die Release-Konfiguration verwendet die Fahrzeugadresse `192.168.50.1`.

Während des sichtbaren Dashboards bleiben Anzeige, GPS-Verarbeitung und
Datenübertragung aktiv. Beim Verlassen pausiert die GPS-Erfassung.

## Kacheln

In den Einstellungen sind **4 Kacheln** oder **5 Kacheln** wählbar.
Für jede Position steht eine Auswahl mit folgenden Werten zur Verfügung:

| Anzeige | Einheit / Bedeutung |
| --- | --- |
| Ladezustand | Prozent, KG-Schätzung |
| Restreichweite | km, mit Startwert-/Lernhinweis |
| Verbrauch aktuell | Wh/km; Leistung in W bei bestätigtem Stillstand |
| Fahrtstrecke | km, gespeicherter Waveshare-Fahrtstand |
| Ø seit Fahrtbeginn | Wh/km, zeitlich zugeordnete Messabschnitte |
| Ø gesamt | Wh/km, Energie- und Streckensummen |
| Fahrtdauer | Erfasste Zeit mit frischem Radio und KG |
| Ø Geschwindigkeit | km/h, aus zugeordnetem Weg und derselben Zeit |
| Fahrtenergie | Wh Entladung |
| Leistung | kW, Laden ausdrücklich beschriftet |
| Batteriespannung / Batteriestrom / Temperatur | V / A / °C |

Die Positionen sind von links nach rechts geordnet. Die Auswahl bleibt nach
App-Neustart erhalten. **Verbrauch in kWh/100 km statt Wh/km** schaltet die
Einheit um; 90 Wh/km entsprechen 9 kWh/100 km.

„—“ bedeutet fehlende oder unzureichende Messgrundlage.
Fahrt- und Gesamtdurchschnitt erscheinen ab 500 m zugeordneter Strecke.
Die Statuszeile zeigt Verbindung, GPS-Qualität, Reichweitengrundlage und Uhrzeit.
Ein unvollständiger Fahrtstand ist zusätzlich beschriftet.

## Fahrt abschließen

**Taste Fahrt zurücksetzen anzeigen** blendet die Funktion ein.
Nach mindestens drei Sekunden gültigem GPS-Stillstand ist sie bedienbar.
Die Bestätigung archiviert die GPS-Fahrt in der App und erzeugt eine neue
Fahrt-ID. Der Waveshare übernimmt diese ID mit der nächsten Fahrtmeldung.
Reichweiten-Lernwerte und Gesamtsummen bleiben erhalten.

GPS-Zwischenstände werden alle fünf Sekunden und beim Verlassen gespeichert.
Bei abruptem Stromausfall können bis zu fünf Sekunden GPS-Zwischenstand fehlen.
Das App-Archiv umfasst bis zu 1000 abgeschlossene Fahrten.

## Export und Diagnose

**Fahrten als JSON exportieren** öffnet Androids Dateiauswahl. Der Export enthält
das lokale Fahrtarchiv und den zuletzt empfangenen zentralen Bordcomputerstand.
Die GPS-Verarbeitung speichert die Fahrtstrecke, nicht eine Positionshistorie.

**Diagnose anzeigen** zeigt SDK, Modell, ABI, Display, GPS-Provider,
Waveshare-Adresse, Messsequenz, Netzwerkfehler und Fahrtübertragungsstatus.
**Reichweitenmodell im Waveshare öffnen** führt zur Wartungsseite.

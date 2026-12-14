# Diagnose

| Beobachtung | Prüfung |
| --- | --- |
| App meldet Verbindungsunterbrechung | Android-WLAN MiniAuto, Geräteadresse 192.168.50.1 und Erreichbarkeit der Weboberfläche prüfen |
| Android wechselt das WLAN | Verbindung ohne Internet in Android beibehalten; WLAN-Einstellungen des Radios prüfen |
| KG-Werte stehen auf „—“ | KG-Abfrage aktivieren; Versorgung, Link-Port, A/B, Adresse und Monitormodus prüfen |
| Stromrichtung ist vertauscht | Bei bekannter Entladung die Richtungseinstellung im Webformular abgleichen |
| Messung wird veraltet | RS485-Empfangszähler, Prüfsummenfehler, Antwort-Timeouts und letzte KG-Antwort ansehen |
| GPS-Fahrtübertragung ist ausgeschaltet | App-Einstellung aktivieren und Web-Benutzer/Kennwort hinterlegen |
| GPS-Berechtigung fehlt | Standortberechtigung unter GPS erlauben erteilen |
| GPS hat keinen gültigen Fix | GPS am Radio einschalten, Empfang und Diagnoseansicht prüfen |
| Verbrauchsdurchschnitt fehlt | 500 m gültig zugeordnete Strecke und aktuelle KG-/GPS-Werte erforderlich |
| Reichweite fehlt | Modellfreigabe, volle Referenz, kleinere Reserve und frischen KG-SoC prüfen |
| Heimnetz nicht verbunden | SSID, Kennwort, 2,4-GHz-Erreichbarkeit und Verbindungszustand im Webinterface prüfen |
| WLAN-Suche wird abgewiesen | Fahrtübertragung pausieren, laufendes Update beenden und 30 s Suchabstand einhalten |
| MQTT nicht verbunden | Broker-Adresse ohne URL, TCP-Port, Anmeldung und Heimnetzverbindung prüfen |
| HA-Entitäten fehlen | MQTT-Integration und Broker-Zuordnung in HA sowie Discovery prüfen |
| Web-Update wird abgelehnt | OTA-Datei und Projektkennung zum Boardprofil zuordnen; Dateigröße prüfen |
| App-Update hat Signaturkonflikt | APK mit dem bisherigen Schlüssel signieren; Fahrtarchiv vor einer Neuinstallation exportieren |

## Webdiagnose

Die Wartungsseite zeigt Firmware, Boardprofil, Heimnetz-IP, WLAN-Empfang,
KG-Empfangsbytes, ungültige Frames, Antwort-Timeouts, letzte Antwort,
KG-Kapazität, freien Heap und OTA-Zustand.

## Android-Diagnose

**Einstellungen → Diagnose anzeigen** enthält Modell, SDK, ABI, Bildschirm,
GPS-Provider, Zieladresse und die letzte konkrete Netzwerkmeldung.
Standortgenauigkeit und Fixalter bestimmen die Verwendbarkeit einer GPS-Meldung.

## Datenalter

Bei 1000 ms KG-Abfrage ist die Messung ab 5 s veraltet und ab 15 s getrennt.
Abgelaufene Daten erscheinen als unbekannt. Gespeicherte Fahrtdaten besitzen
einen eigenen Fahrtstatus und eine Kennzeichnung für unvollständige Abschnitte.

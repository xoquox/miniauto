# Verbrauch, Fahrten und Reichweite

Der Waveshare berechnet die Bordcomputerwerte für App und Home Assistant.
Grundlage sind frische KG-Leistungswerte und die zeitlich zugeordnete
GPS-Strecke der Android-App.

## Energie und Verbrauch

Die Firmware integriert neue gültige Leistung per Trapezregel in Wh.
Bei einem Vorzeichenwechsel werden Entlade- und Ladeanteil getrennt als
Dreiecksflächen erfasst. Die Leistungsrichtung entspricht der Stromrichtung:
Entladung positiv, Laden negativ.

Messabstände bis 2,5 s werden zugeordnet. Größere Lücken unterbrechen die
Integration. Deshalb beträgt die KG-Abfrage für den Bordcomputer 1000 ms.

| Wert | Berechnung |
| --- | --- |
| Aktueller Verbrauch | Entladeleistung in W / Geschwindigkeit in km/h, ab 1,4 m/s |
| Fahrtdurchschnitt | Zugeordnete Entladeenergie in Wh / zugeordnete Strecke in km |
| Gesamtdurchschnitt | Summe zugeordneter Entladeenergie / Summe zugeordneter Strecke |
| Durchschnittsgeschwindigkeit | Zugeordnete GPS-Strecke / dieselbe erfasste Zeit |

Der Momentanverbrauch wird mit 25 % Gewicht je neuer KG-Messung geglättet.
Die Durchschnitte erscheinen ab 500 m zugeordneter Strecke.
Im bestätigten Stillstand zeigt die Verbrauchskachel die Leistung in W.

Kurze Stopps mit gültiger Zuordnung gehören einschließlich ihres Verbrauchs
zur Fahrt. Bei fehlendem Radio erfasst die Firmware Entladung separat als
Parkenergie. Geladene Energie ist ein eigener Zähler. Die Entladeenergie
wird durch Laden nicht vermindert.

## Fahrtdaten und Unterbrechungen

Die App meldet Fahrt-ID, Sequenz und kumulierte GPS-Strecke. Der Waveshare
übernimmt neue plausible Abschnitte. Wiederholte Meldungen addieren dieselbe
Strecke nicht erneut.

Eine Fahrt besitzt GPS-Strecke, Entlade-/Ladeenergie, erfasste Zeit und die
jeweils zugeordneten Abschnitte. Fehlende GPS- oder KG-Daten markieren sie als
unvollständig. Die Datenabdeckung beschreibt den GPS-zugeordneten Anteil der
erfassten Fahrtzeit. Sie beschreibt die erhaltenen Messabschnitte, nicht die
Dauer einer über Stromausfälle hinweg angenommenen Gesamtfahrt.

| Zustand | Bedeutung |
| --- | --- |
| `no_trip` | Im Waveshare liegt keine Fahrt-ID vor |
| `active` | Radiomeldung jünger als drei Sekunden |
| `interrupted` | Radio-Frische abgelaufen oder gespeicherter Stand nach Neustart |
| `provisional_end` | Seit mindestens 30 Sekunden keine aktuelle Radiomeldung |

Die gleiche Fahrt-ID kann nach einer Unterbrechung weitergeführt werden.
Eine neue Fahrt-ID verschiebt die vorherige Fahrt in den separaten gespeicherten
Datensatz. Die App erzeugt neue IDs durch den bestätigten Fahrtabschluss.

## Reichweite

Die Herstellerreferenz des Fahrzeugs beträgt etwa 80 km. Im Modell sind volle
Referenz, feste Kilometerreserve und Quelle einstellbar. Für das Referenzfahrzeug
werden 80 km und 8 km Reserve verwendet.

```text
Restreichweite = max(0, volle Referenz × KG-Ladezustand / 100 − Reserve)
```

80 % ergeben mit diesen Werten 56 km. Beim Laden verändert der KG-Ladezustand
die Reichweite auch bei ausgeschaltetem Radio. Die 7,2 kWh sind die Nennenergie
des Batteriesatzes; die Reichweitenrechnung setzt eine eigene nutzbare
Kapazität nicht pauschal daraus an.

Die Quelle ist als **Herstellerangabe**, **Eigener Startwert**, **Anlernphase**
oder **Angelernt** gekennzeichnet. Die Anzeige bleibt eine Schätzung.
Bleiakkus reagieren unter anderem auf Last, Temperatur, Alter und Abschaltspannung.

## Lernen

Ein Lernabschnitt benötigt mindestens:

- 2 km gültig zugeordnete GPS-Strecke;
- 120 s Zeit;
- 50 Wh Entladung;
- drei Prozentpunkte SoC-Abnahme.

Aus dem Abschnitt entstehen Verbrauch in Wh/km und eine volle
Reichweitenreferenz aus `100 × Strecke_km / SoC-Abnahme_in_Prozentpunkten`.
Plausibilitätsgrenzen sind 5–2000 Wh/km und eine Reichweitenreferenz zwischen
0,1- und 3-fachem konfiguriertem Startwert, höchstens 1000 km.

Kürzere Reichweitenkandidaten erhalten 20 % Gewicht, längere 5 %.
Eine Anpassung verändert die Referenz höchstens um 10 %. Der Lernverbrauch
wird mit 20 % Gewicht geglättet. Bis zwei Lernabschnitte ist die Quelle
**Anlernphase**, ab drei Abschnitten **Angelernt**.

GPS-/KG-Lücken, Fahrt-/Sitzungswechsel, deutliche SoC-Sprünge und Laden beenden
das offene Lernfenster. Kleine negative Leistungen bis 20 W werden im Lernmodell
als Rauschen behandelt. Der geglättete Lernverbrauch und der Gesamtdurchschnitt
sind getrennte Werte mit unterschiedlicher Berechnungsgrundlage.

## Einstellungen und Speicherung

Das Webformular enthält volle Referenz, Reserve, Quelle, Lernfreigabe und
Rücksetzen der Lernwerte. Eine neue Referenz oder Quelle setzt die Lernwerte
zurück. Eine geänderte Reserve erhält sie. Ausgeschaltetes Lernen verwendet
vorhandene Lernwerte weiter.

| Datensatz | Speicherintervall bei Änderung |
| --- | --- |
| Android-GPS-Zwischenstand | Fünf Sekunden und beim Verlassen |
| Waveshare-Bordcomputer | Zwei Minuten und geregelter Neustart/OTA |
| Waveshare-Reichweiten-Lernwerte | Zehn Minuten und geregelter Neustart/OTA |

Bei abruptem Versorgungsausfall können Änderungen seit der letzten Speicherung
fehlen. Nach Neustart beginnen zeitliche Zuordnung und offene Lernfenster neu.
Der Waveshare speichert aktuelle und vorherige Fahrt sowie acht abgeschlossene
Fahrt-IDs. Die Android-App führt zusätzlich das lokale Fahrtarchiv.

# Home Assistant

Der Waveshare veröffentlicht Batteriedaten, Reichweite und Bordcomputerwerte
über MQTT Discovery. Home Assistant und Waveshare verwenden denselben Broker.
Die Referenzinstallation besteht aus Home Assistant Green und Mosquitto.

## Einrichtung

1. In Home Assistant einen MQTT-Broker bereitstellen und die MQTT-Integration
   mit diesem Broker verbinden.
2. Auf der Waveshare-Webseite **Heimnetz einrichten** ausführen.
3. Unter **Home Assistant · MQTT** die Weiterleitung einschalten.
4. Broker-IP oder Hostname, TCP-Port, Benutzername und Kennwort eintragen.
   Standardport ist **1883**.
5. Speichern und den Neustart abwarten.
6. Den Zustand **MQTT verbunden** prüfen. In Home Assistant erscheint das
   Gerät über MQTT Discovery.

Die Broker-Adresse wird ohne `http://` und ohne angehängten Port eingegeben.
Ein leeres Kennwortfeld erhält das gespeicherte Kennwort. Die Option
**Gespeichertes MQTT-Kennwort löschen** entfernt es.

Die MQTT-Verbindung verwendet TCP im lokalen Netz. Discovery ist aktiviert;
der Discovery-Präfix ist `homeassistant`. Gerätemeldungen verwenden den
ESPHome-Namen des gewählten Profils, beispielsweise `mini-auto-relay`.

## Entitäten

Für die Gerätekennung der Referenzinstallation ergeben sich folgende
Entitätsnamen. Home Assistant kann Anzeigenamen und Entitätskennungen ändern.

| Entität | Einheit / Inhalt |
| --- | --- |
| `sensor.mini_auto_batteriespannung` | V |
| `sensor.mini_auto_batteriestrom_entladung_positiv` | A, Entladung positiv |
| `sensor.mini_auto_batterieleistung` | W |
| `sensor.mini_auto_batterietemperatur` | °C |
| `sensor.mini_auto_ladezustand_schatzung` | % |
| `sensor.mini_auto_batteriedaten_alter` | s |
| `binary_sensor.mini_auto_batteriedaten_aktuell` | Datenfrische |
| `binary_sensor.mini_auto_laden_aktiv` | Strombasierter Ladezustand |
| `sensor.mini_auto_restreichweite_schatzung` | km |
| `sensor.mini_auto_verbrauch_erfahrungswert` | Wh/km, geglätteter Lernwert |
| `sensor.mini_auto_reichweite_lernabschnitte` | Anzahl |
| `sensor.mini_auto_fahrtstrecke_radio` | km, frischer GPS-Fahrtstand |
| `binary_sensor.mini_auto_reichweite_gultig` | Gültigkeit |
| `binary_sensor.mini_auto_radio_fahrtubertragung` | Radioverbindung |
| `sensor.mini_auto_reichweite_grundlage` | Quelle der Reichweitenschätzung |
| `sensor.mini_auto_verbrauch_aktuell` | Wh/km |
| `sensor.mini_auto_verbrauch_fahrt_durchschnitt` | Wh/km |
| `sensor.mini_auto_verbrauch_gesamt_durchschnitt` | Wh/km |
| `sensor.mini_auto_fahrtstrecke_gespeichert` | km |
| `sensor.mini_auto_fahrtenergie_entladung` | Wh |
| `sensor.mini_auto_fahrtdauer_erfasst` | s |
| `sensor.mini_auto_gesamtstrecke_zugeordnet` | km |
| `sensor.mini_auto_parkenergie_entladung` | Wh |
| `sensor.mini_auto_ladeenergie_erfasst` | Wh |
| `sensor.mini_auto_fahrt_datenabdeckung` | % der erfassten Zeit mit GPS-Zuordnung |
| `sensor.mini_auto_fahrt_status` | Aktuelle, unterbrochene oder vorläufig beendete Fahrt |
| `sensor.mini_auto_vorherige_fahrtstrecke` | km |
| `sensor.mini_auto_vorheriger_fahrtdurchschnitt` | Wh/km |

## Parken, Laden und Heimkehr

KG-Abfrage und Reichweitenberechnung laufen im Waveshare bei ausgeschaltetem
Radio weiter. Der Ladezustand des KG aktualisiert die Reichweitenschätzung.
Fahrtstand, Durchschnitte und Summen bleiben im Gerätespeicher erhalten.

Ohne frisches GPS wird aktueller Streckenverbrauch unbekannt. Gespeicherte
Fahrtwerte bleiben als gespeicherte Messung verfügbar. Der Fahrtstatus und die
Datenabdeckung kennzeichnen Unterbrechungen. Mit der nächsten Verbindung zum
Broker werden die gespeicherten Zustände veröffentlicht. Home Assistant
zeichnet die empfangenen Zustände ab dem Empfangszeitpunkt auf.

**Laden aktiv** folgt dem gemessenen Strom mit Hysterese. Es beschreibt den
Stromfluss; ein angestecktes Ladekabel ist ein eigener physischer Zustand.

## Dashboard

[home_assistant/dashboard.yaml](../home_assistant/dashboard.yaml) enthält eine
Lovelace-Ansicht mit Batterie, Reichweite und Fahrtwerten. Sie kann als eigene
Dashboard-Konfiguration oder als Vorlage für eine vorhandene Ansicht dienen.
Die Entitätskennungen entsprechen der Tabelle.

```yaml
type: entities
title: Miniauto
entities:
  - sensor.mini_auto_ladezustand_schatzung
  - sensor.mini_auto_restreichweite_schatzung
  - sensor.mini_auto_reichweite_grundlage
  - sensor.mini_auto_verbrauch_gesamt_durchschnitt
  - sensor.mini_auto_fahrt_status
```

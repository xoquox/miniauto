# JSON-Schnittstelle

Miniauto verwendet UTF-8-JSON über lokales HTTP. Die API-Major-Version ist 1.
[api.schema.json](api.schema.json) definiert Telemetrie und Fahrtmeldungen,
[maintenance.schema.json](maintenance.schema.json) die Konfiguration.

## Endpunkte

| Methode / Pfad | Inhalt | Zugriff |
| --- | --- | --- |
| `GET /api/v1/info` | Geräte-/Boot-ID, Firmware und Fähigkeiten | Lesend im lokalen Netz |
| `GET /api/v1/telemetry` | Batterie, Reichweite, Radio und Bordcomputer | Lesend im lokalen Netz |
| `POST /api/v1/radio-session` | Fahrtsitzung anfordern | Digest und Boot-CSRF |
| `POST /api/v1/radio-telemetry` | Kumulierte GPS-Strecke und Fixqualität | Digest, Boot-CSRF und Fahrtsitzung |
| `GET /maintenance/v1/status` | Einstellungen, Diagnostik und CSRF | Digest |
| `POST /maintenance/v1/settings` | KG-/Heimnetzkonfiguration | Digest und Boot-CSRF |
| `POST /maintenance/v1/wifi` | SSID/Kennwort als Teiländerung | Digest und Boot-CSRF |
| `GET /maintenance/v1/wifi-scan` | Suchzustand und Ergebnisliste | Digest |
| `POST /maintenance/v1/wifi-scan` | Suche anfordern, leerer Body | Digest und Boot-CSRF |
| `POST /maintenance/v1/range` | Referenz, Reserve, Lernfreigabe, Rücksetzen | Digest und Boot-CSRF |
| `POST /maintenance/v1/mqtt` | Broker und Anmeldung | Digest und Boot-CSRF |
| `POST /maintenance/v1/access` | AP-/Web-Kennwortänderung | Digest und Boot-CSRF |
| `POST /update` | Multipart-Firmwareupload | Web-Anmeldung und Origin-Prüfung |

## Telemetrie

Info und Telemetrie enthalten `schema_version`, `device_id`, `boot_id`,
`sequence`, `uptime_ms` und `demo`. Firmware-Telemetrie hat `demo:false`
und `battery.source:"kg140f"`.

`sequence` zählt KG-Messungen. GPS-/Bordcomputerwerte können sich auch zwischen
zwei KG-Messsequenzen ändern. `uptime_ms` ist monotone ESP-Zeit und keine
UTC-Zeit. Android besitzt eine eigene monotone Zeitbasis.

| Struktur | Inhalt |
| --- | --- |
| `battery` | Spannung V, Strom A, Leistung W, SoC %, Temperatur °C, Alter und Zustand |
| `range` | Modellversion, Schätzung km, Gültigkeit, Grundlage, Referenz, Reserve und Lernumfang |
| `radio` | Verbindung, GPS-Gültigkeit, kumulierter Weg und Meldungsalter |
| `computer` | Aktuelle/vorherige Fahrt, Momentanverbrauch, Gesamtsummen und Speicherstatus |

Fehlende Zahlen sind `null`; JSON enthält weder NaN noch Infinity.
Entladung ist positiv, Laden negativ. Leistung ist Spannung mal normalisiertem
Strom. Der SoC wird aus den KG-Kapazitätswerten abgeleitet.

Bei 1-s-Abfrage ist die Batterie ab 5000 ms `stale`, ab 15000 ms
`disconnected`. Vor erster gültiger Messung ist sie `unavailable`.
Clients ergänzen das gemeldete Alter um die seit Empfang vergangene Zeit.

Bordcomputerzustände sind `no_trip`, `active`, `interrupted` und
`provisional_end`. `incomplete`, `matched_m` und `matched_s` kennzeichnen die
Zuordnung. Eine vorläufig beendete Fahrt bleibt unter `computer.trip` erhalten;
eine neue Fahrt-ID verschiebt sie nach `computer.last_trip`.

## Fahrtanmeldung

1. Geschützten Status lesen und `boot_id` sowie `csrf_token` übernehmen.
2. `POST /api/v1/radio-session` mit `schema_version:1`, einer zufälligen
   `request_id` und Header `X-MiniAuto-CSRF` senden.
3. Antwort `session_id` und `boot_id` prüfen.
4. Fahrtmeldungen mit `X-MiniAuto-CSRF` und `X-MiniAuto-Radio-Session` senden.

Gleiche Sitzungsanfragen sind idempotent. Eine neue Sitzung ersetzt die
vorherige. Innerhalb der Sitzung steigen die Sequenzen. Gleiche oder ältere
Sequenzen erneuern weder GPS-Frische noch Strecke.

```json
{
  "schema_version": 1,
  "server_boot_id": "0123456789abcdef",
  "trip_id": "fahrt-1",
  "sequence": 1,
  "distance_m": 0,
  "gps_valid": true,
  "gps_age_ms": 100,
  "speed_mps": 0,
  "accuracy_m": 3
}
```

Die Fahrtstrecke ist kumuliert. GPS-Alter bis 3000 ms, Geschwindigkeit bis
30 m/s und Genauigkeit bis 25 m sind zulässig. Bei ungültigem GPS können Alter,
Geschwindigkeit und Genauigkeit `null` sein. GPS-Koordinaten gehören nicht zum
Schreibformat. Die Fahrtmeldung ist auf 1024 Byte begrenzt.

HTTP 202 bestätigt die Warteschlange. Die endgültige Übernahme erfolgt mit
Plausibilitätsprüfung im Hauptloop. Eine einzelne wartende Meldung begrenzt
Speicher und Verzögerung; Mindestabstand der Annahme ist 300 ms.

## Konfiguration

Schreibformate prüfen Typen, Grenzen, unbekannte und doppelte Felder.
Die Obergrenze ist 1024 Byte. Schreibanfragen verwenden JSON und den
Boot-CSRF-Header. Der WLAN-Suchauftrag verwendet einen leeren Body.
Leser tolerieren zusätzliche Felder innerhalb derselben API-Major-Version.

`/wifi` übernimmt ausschließlich `home_ssid` und `home_password` und erhält
KG-Einstellungen. `/wifi-scan` liefert `idle`, `scanning`, `complete` oder
`failed` und höchstens 32 SSIDs mit `rssi_dbm` und `secured`.

Annahme und dauerhafte Speicherung sind getrennt. Der geschützte Status
liefert die Speicherbestätigung. MQTT- und Zugangsdatenänderungen führen
nach erfolgreicher Speicherung zum Neustart.

## Fehler und Transport

Fehlerantworten verwenden ein JSON-Objekt mit `error` und gegebenenfalls
`message`. HTTP-Zustände umfassen 400 für ungültige Eingaben, 401 für
Anmeldung, 403 für ungültige Berechtigung/Sitzung, 409 für Konflikte,
413 für Übergröße, 415 für Inhaltstyp und 429 für Begrenzungen.

Die Android-Telemetrieabfrage liest höchstens 4096 Byte; angemeldete
Statusabfragen höchstens 16384 Byte. HTTP Digest authentisiert die Anmeldung.
HTTP-Nutzdaten und MQTT-TCP-Inhalte liegen im lokalen Netz im Klartext vor.

## Simulator

Der separate Simulator setzt `demo:true`, `battery.source:"simulator"` und
verwendet zusätzliche Entwicklungsformate für Fahrtzusammenfassungen.
Diese Formate stehen ebenfalls im Schema. Die Firmware beantwortet die
reservierten Fahrzeugbefehle mit gesperrtem Featurestatus.

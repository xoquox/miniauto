# Architektur und Kommunikation

```mermaid
flowchart LR
    KG[KG140F und Shunt] -->|RS485 · R50/R51| ESP[Waveshare ESP32-S3]
    ESP -->|HTTP/JSON · Messwerte| APP[Android-Radio]
    APP -->|HTTP/JSON · GPS-Fahrtmeldung| ESP
    ESP -->|MQTT Discovery und Zustände| HA[Home Assistant]
    WEB[Browser] <-->|HTTP · Anmeldung und OTA| ESP
```

## Firmware

ESPHome 2026.11.2 mit ESP-IDF 5.5.6 bildet die Firmwarebasis.
Die lokale externe Komponente besitzt den UART, den KG-Framer,
Berechnungsmodelle und persistente Einstellungen. Im Hauptloop werden
serielle Daten begrenzt verarbeitet, Abfragen gestartet und Momentaufnahmen
erzeugt. R50 liefert Messwerte; R51 liefert unter anderem die eingestellte
Nennkapazität für die SoC-Ableitung.

Der HTTP-Task liest kopierte JSON-Momentaufnahmen. Schreibanfragen gelangen
über begrenzte Warteschlangen in den Hauptloop. Eine Fahrtsitzung, eine
fortlaufende Sequenz und kumulierte Streckenwerte sichern die Zuordnung.

Der Webserver bedient sieben HTTP-Clients bei 18 lwIP-Sockets insgesamt.
MQTT, native ESPHome-API und OTA verwenden denselben Netzstack.
App-Verbindungen werden nach der einzelnen Anfrage geschlossen.

## WLAN

Der Fahrzeug-AP läuft parallel zur Heimnetz-Station. Beide teilen sich den
Funkkanal. AP-Adresse ist `192.168.50.1`; die Station verwendet DHCP.
Heimnetz- und MQTT-Ausfälle werden mit Wiederverbindungsversuchen behandelt.
Die entsprechenden ESPHome-Reboot-Timeouts sind auf 0 gesetzt.

WLAN-Suchen werden ausdrücklich über die Wartungsseite angefordert.
Bei vorhandener Heimnetzkonfiguration liefert der normale öffentliche
ESPHome-Wiederverbindungszyklus die Suchergebnisse. Im AP-Betrieb startet
ESPHome die Suche über seine Scan-Schnittstelle. Ein Listener übernimmt
höchstens 32 SSIDs mit Signalstärke und Schutzkennzeichnung.
Der Funkwechsel beginnt eine Sekunde nach Annahme der HTTP-Anfrage.

## Android

Die App verwendet Kotlin und native Views. LocationManager liefert GPS-Fixes.
Streckenbildung verwirft veraltete, ungenaue und unplausible Fixes und
unterbindet Positionsdrift im Stand. SQLite speichert Fahrt-ID und Strecke.
Ein einzelner Netzwerk-Worker fragt JSON ab und überträgt den Fahrtstand.
Wiederholungen verwenden begrenzten Backoff.

Die App bindet den HTTP-Zugriff an WLAN oder Ethernet und erlaubt private
IPv4-Ziele in der Debug-Konfiguration. Die Release-Netzwerkfreigabe enthält
die Fahrzeugadresse. Die API-Verträge stehen unter [protocol/](../protocol/README.md).

## Anmeldung und Daten

Lesende App-Telemetrie ist im lokalen Netz abrufbar.
Wartung, Einstellungen und Fahrtübertragung verwenden HTTP Digest.
Schreibanfragen prüfen zusätzlich Origin und Boot-CSRF. Fahrtmeldungen tragen
eine serverseitig zufällige Sitzung. Neue Sitzungen ersetzen vorherige;
gleiche Anfragen mit derselben Request-ID erhalten dieselbe Sitzung.

HTTP und die konfigurierte MQTT-TCP-Verbindung übertragen Nutzdaten im lokalen
Netz im Klartext. Digest schützt die Kennwortprüfung, nicht den HTTP-Inhalt.
Der Fahrzeug-Hotspot verwendet ein WPA-Kennwort. Die native ESPHome-API
verwendet den eigenen konfigurierten Verschlüsselungsschlüssel.

In der App wird das Web-Kennwort mit AES-GCM und Android-Keystore gespeichert.
Kennwörter werden in lesenden Antworten durch Setz-/Statusangaben ersetzt.
GPS-Koordinaten dienen der lokalen Streckenbildung; übertragen werden
Fahrt-ID, kumulierte Strecke, Geschwindigkeit, Genauigkeit und Alter.

## Home Assistant

Sensoren und Statuswerte werden über ESPHomes MQTT-Komponente veröffentlicht.
Discovery beschreibt Einheiten und Kennungen. Gespeicherte Fahrtwerte und
Reichweite bleiben unabhängig von der Radioanzeige verfügbar.
Das Dashboard verwendet die empfangenen Entitäten.

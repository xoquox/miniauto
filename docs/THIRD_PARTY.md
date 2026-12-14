# Quellen und Lizenzen

Der eigene Miniauto-Quellcode und die eigene Dokumentation stehen unter
[MIT](../LICENSE). Mitgelieferte Fremdtexte und Build-Abhängigkeiten besitzen
ihre jeweiligen Lizenzen.

| Komponente | Version / Quelle | Lizenz und Verwendung |
| --- | --- | --- |
| ESPHome | [2026.11.2](https://github.com/esphome/esphome/tree/2026.11.2) | C++-Laufzeit GPLv3, Python und übrige Teile MIT; Firmwarebasis |
| ESP-IDF | [5.5.6](https://github.com/espressif/esp-idf/tree/v5.5.6) | Apache-2.0 und komponentenbezogene Lizenzen; ESP32-Laufzeit und Werkzeugkette |
| cJSON | Aus dem ESP-IDF-Quellbaum | MIT; JSON-Verarbeitung und Hosttests |
| multipart-parser | `zorxx/multipart-parser` 1.0.1 | MIT; ESPHome-Web-OTA |
| Kotlin | [2.2.21](https://github.com/JetBrains/kotlin/tree/v2.2.21) | Apache-2.0 und beigefügte Drittanbieterhinweise; Android-Laufzeit |
| Gradle Wrapper | [8.14.4](https://github.com/gradle/gradle/tree/v8.14.4) | Apache-2.0; Buildstart und Distributionsprüfung |
| Android Gradle Plugin | 8.13.2 | Apache-2.0; Android-Build |
| R8/D8 | 8.13.19 in der alternativen SDK-Pipeline | BSD-3-Clause; DEX-Erzeugung |
| JUNCTEK-Protokollreferenz | [tfyoung/esphome-junctek_kgf](https://github.com/tfyoung/esphome-junctek_kgf), Revision `6e88cd72a605ee880de57570c593fbbdf3fa8900` | MIT; Protokollvergleich |

Die eigene externe Komponente ist MIT-lizenziert. Beim Zusammenbau mit der
GPLv3-Laufzeit von ESPHome gelten für die kombinierte Firmware die GPLv3-
Bedingungen. Der [ESPHome-Lizenztext](../LICENSES/ESPHome.txt) enthält beide
Lizenzteile. Zu verteilten Firmwareabbildern gehören der passende Quellstand,
Buildkonfiguration und die Lizenzhinweise der eingebundenen Komponenten.

Kotlin-Lizenz, Copyright- und NOTICE-Hinweise liegen unter
`android/app/src/main/assets/licenses/` und werden in die APK eingebunden.
Die Gradle-Startskripte enthalten ihren ursprünglichen Apache-Lizenzkopf.
[NOTICE](../NOTICE) ordnet die mitgelieferten Texte zu.

## Versionsbindung

- `firmware/requirements.lock.txt` hält die Python-Abhängigkeiten fest.
- `android/build.gradle.kts` bindet Kotlin und Android Gradle Plugin.
- `android/gradle/wrapper/gradle-wrapper.properties` bindet Gradle und dessen SHA-256.
- Die Firmwareprofile verwenden ESPHome 2026.11.2 und ESP-IDF 5.5.6.
- Der Nixpkgs-Referenzstand ist `fea3b367d61c1a6592bc47c72f40a9f3e6a53e96`.

## Geräteunterlagen

- [Waveshare Relay-1CH](https://www.waveshare.com/wiki/ESP32-S3-Relay-1CH)
- [Waveshare RS485-CAN](https://www.waveshare.com/wiki/ESP32-S3-RS485-CAN)
- [KG-F-Handbuch](https://device.report/m/7d5fae920f5a9c4dc31a59ee0a7186cd54beb6546389c78f86b8f40defe5af67)

Die Geräteunterlagen sind Quellen für Anschluss- und Protokollangaben.
Die Dokumentation verlinkt auf die jeweiligen Herausgeber.

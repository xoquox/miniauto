# Build und Prüfungen

## Werkzeugstände

| Werkzeug | Version |
| --- | --- |
| Kotlin | 2.2.21 |
| Android Gradle Plugin | 8.13.2 |
| Gradle Wrapper | 8.14.4, Distributions-SHA-256 in der Wrapperdatei |
| Android SDK | compileSdk / targetSdk 36, minSdk 26 |
| Android Build Tools | 35.0.0 |
| Java | JDK 17 oder neuer; Referenzbuild mit OpenJDK 21.0.10 |
| ESPHome | 2026.11.2 |
| ESP-IDF | 5.5.6 |
| Python | 3.13 |
| jsonschema | 4.25.0 für Protokolltests |
| C++-Hosttests | C++17, GCC 14.3.0 |

Die Android-Version steht in `android/app/build.gradle.kts`.
Die Firmwareversion steht in `firmware/mini-auto.yaml` und den
API-Versionsangaben der Komponente. Pakethelfer verwenden die jeweiligen
Ausgabebezeichnungen. Der Erstbuild lädt die festgelegten Abhängigkeiten.

## Android

SDK 36 und Build Tools 35.0.0 bereitstellen. `ANDROID_HOME` bezeichnet das
SDK-Verzeichnis; `JAVA_HOME` das JDK.

```sh
cd android
./gradlew :app:assembleDebug :app:lintDebug :app:assembleRelease
```

| Ausgabe | Pfad |
| --- | --- |
| Signierte Debug-APK | `android/app/build/outputs/apk/debug/app-debug.apk` |
| Unsignierte Release-APK | `android/app/build/outputs/apk/release/app-release-unsigned.apk` |
| Lintbericht | `android/app/build/reports/lint-results-debug.html` |

Die App enthält Kotlin-Laufzeit und native Android-Views. Ihre Java-/Kotlin-
Ausgabe ist unabhängig von nativen ARM-/x86-ABI-Bibliotheken.

## Signierung

Updates benötigen dieselbe Signatur und einen höheren `versionCode`.
Ein eigener Release-Schlüssel wird außerhalb des Repositorys verwahrt.
Die Kennwörter werden von den Werkzeugen interaktiv abgefragt.

```sh
keytool -genkeypair -keystore /sicherer/pfad/miniauto-release.jks \
  -alias miniauto -keyalg RSA -keysize 3072 -validity 10000
apksigner sign --ks /sicherer/pfad/miniauto-release.jks \
  --out miniauto-release.apk android/app/build/outputs/apk/release/app-release-unsigned.apk
apksigner verify --verbose miniauto-release.apk
```

Debug-Builds desselben Arbeitsplatzes verwenden den dortigen Debug-Schlüssel.
Die alternative SDK-Pipeline `tools/build-apk.py` verwendet einen eigenen
Schlüssel unter `.tools/`; ihre Signatur ist getrennt vom Gradle-Build.

## Firmware

Im Repository-Verzeichnis:

```sh
python3 -m venv .tools/firmware-venv
.tools/firmware-venv/bin/pip install -r firmware/requirements.lock.txt
python3 tools/prepare-device-build.py --board relay-1ch-u
.tools/firmware-venv/bin/python -m esphome compile .build/devices/relay-1ch-u/device.yaml
python3 tools/package-firmware.py --board relay-1ch-u
```

Für das RS485-CAN-U-Modell wird in diesen Aufrufen `rs485-can-u` verwendet.
Die Profile definieren UART und Senderfreigabe. Die Basis-YAML enthält an
Stelle eines Platinenprofils ungültige Platzhalterpins und wird über das
jeweilige Profil eingebunden.

Die Vorbereitung erzeugt `.build/devices/PROFIL/device.yaml`,
`mini-auto.yaml` und individuelle `secrets.yaml`.
Erneute Vorbereitung erhält vorhandene Zugangsdaten. Die Firmware enthält
Startwerte aus dieser Datei; über die Weboberfläche gespeicherte Einstellungen
liegen in separaten NVS-Datensätzen.

Der Pakethelfer vergleicht Komponentenquellen mit dem verwendeten Build und
liefert Factory-/OTA-Datei, Manifest, Lizenzen und Prüfsummen.
[Installation](USB_OTA_ERSTINSTALLATION.md).

## NixOS

Die Helfer `tools/android-env.nix` und `tools/firmware-env.nix` stellen das
SDK bzw. eine FHS-Umgebung für die ESP-IDF-Toolchain bereit. Der Referenzstand
von Nixpkgs ist `fea3b367d61c1a6592bc47c72f40a9f3e6a53e96`.

```sh
nix-build tools/android-env.nix --no-out-link
nix-build tools/firmware-env.nix --no-out-link
```

Das Android-SDK liegt im ausgegebenen Store-Pfad unter `libexec/android-sdk`.
Für den Gradle-Build wird dessen aapt2 explizit verwendet:

```sh
cd android
./gradlew :app:assembleDebug :app:lintDebug :app:assembleRelease \
  -Pandroid.aapt2FromMavenOverride="$ANDROID_HOME/build-tools/35.0.0/aapt2"
```

Die Firmware-FHS-Shell wird über `bin/mini-auto-firmware-env` im ausgegebenen
Store-Pfad gestartet. Darin gelten die Firmwarebefehle von oben.

## Fachtests

```sh
bash tools/check.sh
IDF_PATH=/pfad/zu/esp-idf-5.5.6 bash tools/check-settings.sh
ANDROID_HOME=/pfad/zum/android-sdk bash tools/check-vehicle-api.sh
python3 tools/check-web.py
```

`check.sh` benötigt Python mit jsonschema, GCC, Kotlin und Java. Es prüft
KG-Framer, Stromrichtung, ACC-Policy, Reichweitenmodell, Bordcomputer,
GPS-Verarbeitung und den separaten Simulator.
`check-settings.sh` verwendet cJSON aus dem angegebenen ESP-IDF-Quellbaum.
`check-vehicle-api.sh` prüft Zieladressen und Digest-Referenzantworten.
Die Browserprüfung verwendet Node 24, Chromium und ein eigenes Testprofil.

```sh
nix-shell -p gcc kotlin jdk21 python3Packages.jsonschema --run 'bash tools/check.sh'
```

## Entwickler-Simulator

```sh
python3 -m tools.simulator --scenario fahrt
```

Die markierte Test-API liegt unter `http://127.0.0.1:8080/api/v1/telemetry`.
Szenarien sind `fahrt`, `stand`, `laden`, `niedrig`, `ungueltig`,
`gps-ausfall`, `netzabbruch` und `heimkehr`. Der Simulator ist ein separates
Werkzeug für API- und Berechnungsprüfungen. Die Android-App liest KG-Telemetrie
vom Waveshare.

## Quellarchiv

```sh
python3 tools/package-source.py
```

Das Archiv enthält Quellcode, Dokumentation, Lizenzen und Builddateien aus
einer Positivliste. Versionsnummern sind unabhängig von Buildzeitstempeln
und individuellen Signaturen.

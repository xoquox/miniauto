# Buildausgaben

| Datei | Verwendung |
| --- | --- |
| `mini-auto-0.4.0-debug.apk` | Signierte Android-Debug-App |
| `mini-auto-0.4.0-release-unsigned.apk` | Android-Release-Ausgabe vor Signierung |
| `mini-auto-relay-1ch-u-0.5.0/*.factory.bin` | USB-Installation, Relay-Profil, Adresse 0x0 |
| `mini-auto-relay-1ch-u-0.5.0/*.ota.bin` | Web-Update, Relay-Profil |
| `mini-auto-rs485-can-u-0.5.0/*.factory.bin` | USB-Installation, CAN-Platinenprofil, Adresse 0x0 |
| `mini-auto-rs485-can-u-0.5.0/*.ota.bin` | Web-Update, CAN-Platinenprofil |
| `mini-auto-0.5.0-source.zip` | Quellarchiv |

Die Dateien entstehen durch die in [BUILD.md](../docs/BUILD.md) beschriebenen
Werkzeuge. Firmwarebuilds enthalten individuelle Startzugangsdaten des
jeweiligen Profils. Android-Updates benötigen dieselbe Signatur wie die
installierte App.

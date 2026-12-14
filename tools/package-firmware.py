#!/usr/bin/env python3
"""Erfolgreich gebaute Board-Artefakte samt Prüfsummen bereitstellen, ohne zu flashen."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import struct
import zipfile

root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--board',required=True,choices=['relay-1ch-u','rs485-can-u'])
a=p.parse_args()
name='mini-auto-relay' if a.board=='relay-1ch-u' else 'mini-auto-can'
base=root/'.build/devices'/a.board
build=base/'.esphome/build'/name/'build'
# Verhindert die Auslieferung veralteter Komponenten nach einem Zwischenbuild.
for src in (root/'firmware/components/mini_auto').iterdir():
 if src.suffix in ('.h','.cpp'):
  copied=build.parent/'src/esphome/components/mini_auto'/src.name
  if not copied.exists() or copied.read_bytes()!=src.read_bytes():raise SystemExit(f'Build nicht aktuell: {src.name}; vor Paketierung neu kompilieren.')
image=(build/'firmware.ota.bin').read_bytes()
assert image[0]==0xe9 and struct.unpack_from('<I',image,32)[0]==0xabcd5432
project=image[80:112].split(b'\0')[0].decode()
assert project==name, (project,name)
version='0.5.0'
target=root/'artifacts'/f'mini-auto-{a.board}-{version}'
target.mkdir(exist_ok=True)
factory=f'mini-auto-{a.board}-{version}.factory.bin'
ota=f'mini-auto-{a.board}-{version}.ota.bin'
shutil.copyfile(build/'firmware.factory.bin',target/factory)
shutil.copyfile(build/'firmware.ota.bin',target/ota)
flasher=json.loads((build/'flasher_args.json').read_text())
manifest=dict(version=version,board_profile=a.board,ota_project=project,esphome='2026.11.2',esp_idf='5.5.6',
 rs485=dict(tx=17,rx=18,direction=21,baud=115200),
 meter_enabled_on_first_boot=False,relay_enabled=False,can_enabled=False,
 flash_settings=flasher['flash_settings'],factory_offset='0x0',ota_file=ota,
 source_sha256={src.name:hashlib.sha256(src.read_bytes()).hexdigest() for src in (root/'firmware/components/mini_auto').iterdir() if src.suffix in ('.h','.cpp','.py')})
(target/'BUILD_INFO.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n')
(target/'README.txt').write_text(f'''Miniauto {version} · {a.board}

USB-Installation: {factory}, Startadresse 0x0.
Weboberfläche: http://192.168.50.1/
Web-Update: {ota}.
Startzugangsdaten des Profils: .build/devices/{a.board}/secrets.yaml.
Die Binärdateien enthalten die individuellen Startzugangsdaten dieses Profils.

KG-Abfrage im Webinterface aktivieren; Bordcomputer-Abfrageintervall 1000 ms.
Anleitung: docs/USB_OTA_ERSTINSTALLATION.md.
Eigener Quellcode MIT; kombinierte ESPHome-Firmware GPLv3, siehe NOTICE.
''')
for name in ('LICENSE','NOTICE'):shutil.copyfile(root/name,target/name)
for path in (root/'LICENSES').iterdir():
 if path.is_file():shutil.copyfile(path,target/path.name)
files=sorted(path for path in target.rglob('*') if path.is_file() and path.name!='SHA256SUMS')
(target/'SHA256SUMS').write_text(''.join(f'{hashlib.sha256(path.read_bytes()).hexdigest()}  {path.relative_to(target)}\n' for path in files))
archive=root/'artifacts'/f'mini-auto-{a.board}-{version}.zip'
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
 for path in sorted(target.iterdir()):z.write(path,path.name)
print(f'Firmwarepaket erstellt: {archive}')

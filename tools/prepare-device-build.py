#!/usr/bin/env python3
"""USB-Erstinstallation: Boardprofil und individuelle lokale Zugangsdaten vorbereiten."""
import argparse
import base64
from pathlib import Path
import secrets
import subprocess
import os

root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument("--board",required=True,choices=["relay-1ch-u","rs485-can-u"])
args=p.parse_args()
subprocess.run(["python3",str(root/"tools/embed-web.py")],check=True)
target=root/".build/devices"/args.board
target.mkdir(parents=True,exist_ok=True)
os.chmod(target,0o700)
(target/"mini-auto.yaml").write_text((root/"firmware/mini-auto.yaml").read_text().replace("path: components",f"path: {root}/firmware/components"))
(target/"device.yaml").write_text((root/"firmware/boards"/f"{args.board}.yaml").read_text().replace("../mini-auto.yaml","mini-auto.yaml"))
secret_path=target/"secrets.yaml"
if not secret_path.exists():
    values=dict(home_ssid="NICHT_EINGERICHTET",home_password=secrets.token_urlsafe(24),
                ap_password=secrets.token_urlsafe(18),api_encryption_key=base64.b64encode(secrets.token_bytes(32)).decode(),
                ota_password=secrets.token_urlsafe(24),web_username="wartung",web_password=secrets.token_urlsafe(24))
    secret_path.write_text(''.join(f"{key}: '{value}'\n" for key,value in values.items()))
    secret_path.chmod(0o600)
# Zugangsdaten bleiben lokal und unverändert über erneute Builds desselben Profils.
print(f"Profil vorbereitet: {args.board}; Konfiguration: {target}/device.yaml")
print(f"Zugangsdaten lokal geschützt: {secret_path} (nicht in Buildberichte kopieren)")

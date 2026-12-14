#!/usr/bin/env python3
"""Quellarchiv über Positivliste erzeugen; keine Caches, Schlüssel oder lokalen Secrets."""
from pathlib import Path
import zipfile
import argparse

root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument("--version",default="0.5.0")
args=p.parse_args()
if not all(c.isdigit() or c=='.' for c in args.version):p.error("Versionsnummer ungültig")
files=[]
for directory in ("LICENSES", "home_assistant", "protocol", "android/app/src", "android/gradle", "firmware/components", "firmware/boards", "firmware/web", "docs", "tests", "tools"):
    files.extend(p for p in (root/directory).rglob("*") if p.is_file())
for name in ("LICENSE", "NOTICE", "AGENTS.md", "README.md", "CHANGELOG.md", ".gitignore", "artifacts/README.md",
             "android/gradlew", "android/gradlew.bat", "android/settings.gradle.kts", "android/build.gradle.kts",
             "android/gradle.properties", "android/app/build.gradle.kts", "firmware/mini-auto.yaml",
             "firmware/requirements.lock.txt"):
    files.append(root/name)
target=root/f"artifacts/mini-auto-{args.version}-source.zip"
with zipfile.ZipFile(target,"w",compression=zipfile.ZIP_DEFLATED) as archive:
    for path in sorted(set(files)):
        if path.is_symlink() or "__pycache__" in path.parts or path.suffix in (".pyc", ".jks", ".keystore", ".key", ".pem"):
            continue
        if "secret" in path.name.lower() or path.name.endswith(".local.yaml"):
            continue
        archive.write(path,path.relative_to(root))
print(f"Quellarchiv erstellt: {target}")

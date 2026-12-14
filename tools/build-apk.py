#!/usr/bin/env python3
"""Kleine SDK-Referenzpipeline für Debug-APKs ohne Maven/Gradle-Downloads."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import xml.etree.ElementTree as ET
import zipfile

ROOT = Path(__file__).resolve().parents[1]


def run(*args):
    subprocess.run([str(x) for x in args], check=True, cwd=ROOT)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--sdk", default=os.environ.get("ANDROID_HOME"), required=not bool(os.environ.get("ANDROID_HOME")))
    p.add_argument("--kotlinc", default="kotlinc")
    p.add_argument("--d8-jar", required=True, help="R8/D8 8.13.19, passend zu Kotlin 2.2")
    p.add_argument("--jdk", default=os.environ.get("JAVA_HOME"), required=not bool(os.environ.get("JAVA_HOME")))
    args = p.parse_args()
    sdk = Path(args.sdk)
    jdk = Path(args.jdk)
    bt = sdk / "build-tools/35.0.0"
    android = sdk / "platforms/android-36/android.jar"
    build = ROOT / ".build/apk"
    build.mkdir(parents=True, exist_ok=True)
    res = build / "res"
    shutil.copytree(ROOT / "android/app/src/main/res", res, dirs_exist_ok=True)
    shutil.copytree(ROOT / "android/app/src/debug/res", res, dirs_exist_ok=True)
    manifest = ET.parse(ROOT / "android/app/src/main/AndroidManifest.xml")
    ns = "http://schemas.android.com/apk/res/android"
    ET.register_namespace("android", ns)
    manifest.getroot().set("package", "de.xoquox.miniauto")
    manifest.getroot().set(f"{{{ns}}}versionCode", "5")
    manifest.getroot().set(f"{{{ns}}}versionName", "0.4.0")
    manifest.find("application").set(f"{{{ns}}}debuggable", "true")
    manifest.write(build/"AndroidManifest.xml", encoding="utf-8", xml_declaration=True)
    run(bt/"aapt2", "compile", "--dir", res, "-o", build/"resources.zip")
    run(bt/"aapt2", "link", "-I", android, "--manifest", build/"AndroidManifest.xml",
        "--min-sdk-version", "26", "--target-sdk-version", "36", "-o", build/"base.apk", build/"resources.zip")
    sources = sorted((ROOT/"android/app/src/main/java").rglob("*.kt"))
    run(args.kotlinc, *sources, "-classpath", android, "-jvm-target", "1.8", "-include-runtime", "-d", build/"classes.jar")
    dex = build/"dex"
    dex.mkdir(exist_ok=True)
    run(jdk/"bin/java", "-cp", args.d8_jar, "com.android.tools.r8.D8", "--min-api", "26", "--lib", android,
        "--output", dex, build/"classes.jar")
    shutil.copyfile(build/"base.apk", build/"unsigned.apk")
    with zipfile.ZipFile(build/"unsigned.apk", "a") as apk:
        for path in sorted(dex.glob("*.dex")):
            apk.write(path, path.name)
        asset_root=ROOT/"android/app/src/main/assets"
        if asset_root.exists():
            for path in sorted(asset_root.rglob("*")):
                if path.is_file(): apk.write(path, "assets/"+str(path.relative_to(asset_root)))
    run(bt/"zipalign", "-f", "4", build/"unsigned.apk", build/"aligned.apk")
    key = ROOT/".tools/debug.keystore"
    key.parent.mkdir(exist_ok=True)
    if not key.exists():
        run(jdk/"bin/keytool", "-genkeypair", "-keystore", key, "-storepass", "android", "-keypass", "android",
            "-alias", "androiddebugkey", "-keyalg", "RSA", "-keysize", "2048", "-validity", "10000",
            "-dname", "CN=Mini Auto Debug,O=Entwicklung,C=DE")
    target = ROOT/"artifacts/mini-auto-0.4.0-debug.apk"
    run(jdk/"bin/java", "-jar", bt/"lib/apksigner.jar", "sign", "--ks", key,
        "--ks-pass", "pass:android", "--key-pass", "pass:android", "--out", target, build/"aligned.apk")
    run(jdk/"bin/java", "-jar", bt/"lib/apksigner.jar", "verify", "--verbose", target)
    print(f"Debug-APK erstellt: {target}")


if __name__ == "__main__":
    main()

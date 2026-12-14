#!/usr/bin/env python3
"""Startprüfung ausschließlich auf einem ausdrücklich angegebenen Android-Emulator."""
import argparse
from pathlib import Path
import subprocess
import time

p=argparse.ArgumentParser(description=__doc__)
p.add_argument("--serial", required=True, help="Explizite Emulator-Seriennummer; nie automatisch ein Gerät wählen")
p.add_argument("--timeout",type=int,default=300)
args=p.parse_args()
root=Path(__file__).resolve().parents[1]


def adb(*cmd, timeout=30):
    return subprocess.run(["adb","-s",args.serial,*cmd],check=True,capture_output=True,timeout=timeout)


deadline=time.monotonic()+args.timeout
while time.monotonic()<deadline:
    try:
        if adb("shell","getprop","sys.boot_completed",timeout=10).stdout.strip()==b"1": break
    except (subprocess.CalledProcessError,subprocess.TimeoutExpired): pass
    time.sleep(5)
else:
    raise SystemExit("Emulator nicht rechtzeitig vollständig gestartet; keine erfolgreiche App-Laufzeitprüfung behaupten.")

print("Emulator vollständig gestartet",flush=True)
adb("install","--no-incremental","-r",str(root/"android/app/build/outputs/apk/debug/app-debug.apk"),timeout=120)
adb("logcat","-c")
adb("shell","am","start","-W","-n","de.xoquox.miniauto/.MainActivity",timeout=120)
deadline=time.monotonic()+60
while time.monotonic()<deadline:
    state=adb("shell","dumpsys","activity","activities").stdout.decode(errors="replace")
    if any("de.xoquox.miniauto/.MainActivity" in line and ("mResumedActivity" in line or "topResumedActivity" in line) for line in state.splitlines()): break
    time.sleep(2)
else: raise SystemExit("Dashboard nicht als aktive Activity bestätigt")
time.sleep(3)
logs=adb("logcat","-d","-s","AndroidRuntime:E").stdout.decode(errors="replace")
if "FATAL EXCEPTION" in logs: raise SystemExit("Android-Laufzeitfehler; Log prüfen")
image=adb("exec-out","screencap","-p").stdout
if not image.startswith(b"\x89PNG\r\n\x1a\n"): raise SystemExit("Kein gültiger Screenshot")
(root/"artifacts/dashboard-start.png").write_bytes(image)
print("App im Emulator aktiv, kein AndroidRuntime-Absturz; Screenshot dashboard-start.png erstellt",flush=True)

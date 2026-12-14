#!/usr/bin/env python3
"""KG-F-Diagnose über einen ausdrücklich gewählten USB-RS485-Port, nur lesende Befehle."""
import argparse
import json
import re
import time


def read_request(command, address):
    if command not in (50, 51) or not 1 <= address <= 99:
        raise ValueError("Nur R50/R51 an Geräteadresse 1–99 erlaubt")
    return f":R{command}={address},2,1,\r\n".encode("ascii")


class Framer:
    def __init__(self):
        self.buffer = bytearray()

    def feed(self, data):
        lines = []
        for byte in data:
            if byte == 58:
                self.buffer = bytearray(b":")
            elif self.buffer:
                self.buffer.append(byte)
                if self.buffer.endswith(b"\r\n"):
                    lines.append(bytes(self.buffer[:-2]))
                    self.buffer.clear()
                elif len(self.buffer) > 258 or byte not in (13, 10) and not 32 <= byte <= 126:
                    self.buffer.clear()
        return lines


def parse_frame(line, address):
    match = re.fullmatch(rb":r(50|51)=([0-9]+(?:,[0-9]+)*),", line)
    if len(line) > 256 or not match:
        raise ValueError("Unbekanntes Antwortformat")
    command = int(match[1])
    fields = [int(x) for x in match[2].split(b",")]
    if len(fields) not in ((14,) if command == 50 else (17, 19)):
        raise ValueError("Unerwartete Feldanzahl")
    if any(v > 0xffffffff for v in fields) or fields[0] != address:
        raise ValueError("Falsche Adresse oder Zahlenüberlauf")
    values = fields[2:]
    if fields[1] != sum(values) % 255 + 1:
        raise ValueError("Prüfsumme ungültig")
    return command, values


def collect(port, seconds, address):
    deadline = time.monotonic() + seconds
    framer = Framer()
    received = valid = 0
    while time.monotonic() < deadline and received < 16384:
        data = port.read(min(512, 16384-received))
        if not data:
            continue
        received += len(data)
        print("RX hex:", data.hex(" "), flush=True)
        for line in framer.feed(data):
            print("RX Text:", repr(line.decode("ascii", errors="replace")), flush=True)
            try:
                command, values = parse_frame(line, address)
                valid += 1
                result = dict(command=f"r{command}", checksum_valid=True, raw_values=values)
                if command == 50:
                    result.update(voltage_v=values[0]/100, current_magnitude_a=values[1]/100,
                                  current_direction_raw=values[9], temperature_c=values[6]-100)
                print(json.dumps(result, ensure_ascii=False), flush=True)
            except ValueError as exc:
                print(f"Antwort nicht übernommen: {exc}", flush=True)
    print(f"Empfangen: {received} Byte, {valid} gültige KG-Antwort(en)", flush=True)
    return valid


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--port", required=True, help="Geprüfter Adapterpfad, vorzugsweise /dev/serial/by-id/…")
    p.add_argument("--address", type=int, default=1, choices=range(1,100), metavar="1–99")
    p.add_argument("--query", action="store_true", help="R50 und R51 abfragen; sonst ausschließlich empfangen")
    args = p.parse_args()
    try:
        import serial
        from serial.tools import list_ports
    except ImportError:
        p.exit(2, "pyserial 3.5 fehlt. Auf NixOS: nix-shell -p python3Packages.pyserial\n")
    import os
    for device in list_ports.comports():
        if os.path.realpath(device.device) == os.path.realpath(args.port) and (device.vid, device.pid) == (0x1199, 0x9079):
            p.exit(2, "Dieser Port gehört zum Sierra-LTE-Modem, nicht zum RS485-Adapter. Abbruch.\n")
    try:
        # Keine automatische Gerätewahl, keine Modbus- oder Schreibbefehle.
        with serial.Serial(args.port, baudrate=115200, bytesize=8, parity="N", stopbits=1,
                           timeout=0.1, write_timeout=1, exclusive=True,
                           xonxoff=False, rtscts=False, dsrdtr=False) as port:
            print("115200 Baud, 8N1; Stromrichtung zunächst nur als Rohwert, nicht kalibriert.", flush=True)
            valid = collect(port, 3, args.address)
            if args.query:
                for command in (50, 51):
                    request = read_request(command, args.address)
                    print("TX:", repr(request.decode("ascii")), flush=True)
                    if port.write(request) != len(request):
                        raise OSError("Leseabfrage nicht vollständig übertragen")
                    valid += collect(port, 2, args.address)
            if not valid:
                print("Keine gültige Antwort. Port, Versorgung, Link-Anschluss, Adresse und Monitor-Modus prüfen.")
            return 0 if valid else 1
    except (OSError, serial.SerialException) as exc:
        print(f"Serieller Test fehlgeschlagen: {exc}")
        return 2


if __name__ == "__main__":
    raise SystemExit(main())

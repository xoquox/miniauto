#!/usr/bin/env python3
"""Reproduzierbare DEMO-API; kein Zugriff auf serielle Ports oder Relais."""
import argparse
import json
import math
import sqlite3
import threading
import time
import uuid
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlsplit

SCENARIOS = ("fahrt", "stand", "laden", "niedrig", "ungueltig", "gps-ausfall", "netzabbruch", "heimkehr")
MAX_BYTES = 4096


class Rejected(ValueError):
    def __init__(self, status, code, message):
        super().__init__(message)
        self.status, self.code = status, code


def finite(value, low=0, high=1e9):
    return type(value) in (float, int) and math.isfinite(value) and low <= value <= high


def validate_post(kind, obj):
    if not isinstance(obj, dict):
        raise Rejected(400, "invalid_request", "JSON-Objekt erforderlich")
    if type(obj.get("schema_version")) is not int or obj["schema_version"] != 1:
        raise Rejected(426, "schema_version", "API-Version 1 erforderlich")
    for key in ("trip_id", "session_id"):
        if not isinstance(obj.get(key), str) or not 1 <= len(obj[key]) <= 64:
            raise Rejected(400, "invalid_request", "Trip und Sitzung erforderlich")
    if not finite(obj.get("distance_m")):
        raise Rejected(400, "invalid_request", "Ungültige kumulative Strecke")
    if kind == "radio-telemetry":
        if type(obj.get("sequence")) is not int or not 0 <= obj["sequence"] <= 2**53-1:
            raise Rejected(400, "invalid_request", "Ungültige Sequenz")
        if type(obj.get("gps_valid")) is not bool:
            raise Rejected(400, "invalid_request", "GPS-Gültigkeit erforderlich")
        for field in ("speed_mps", "accuracy_m"):
            if obj.get(field) is not None and not finite(obj[field], 0, 1000):
                raise Rejected(400, "invalid_request", "Ungültiger GPS-Wert")
        if obj["gps_valid"] and (obj.get("speed_mps") is None or obj.get("accuracy_m") is None):
            raise Rejected(400, "invalid_request", "Gültiges GPS benötigt Geschwindigkeit und Genauigkeit")
    else:
        if not finite(obj.get("discharge_wh")) or not finite(obj.get("charge_wh")) or type(obj.get("complete")) is not bool:
            raise Rejected(400, "invalid_request", "Ungültige Fahrtzusammenfassung")
    return obj


class Simulation:
    def __init__(self, scenario="fahrt", clock=time.monotonic, db=":memory:"):
        self.scenario, self.clock = scenario, clock
        self.started, self.boot = clock(), str(uuid.uuid4())
        self.lock = threading.RLock()
        self.db = sqlite3.connect(db, check_same_thread=False)
        self.db.execute("CREATE TABLE IF NOT EXISTS trips(id TEXT PRIMARY KEY, payload TEXT NOT NULL)")
        self.radio = None
        self.radio_received = None

    def envelope(self):
        elapsed = max(0, self.clock() - self.started)
        return dict(schema_version=1, device_id="mini_auto_simulator", boot_id=self.boot,
                    sequence=int(elapsed), uptime_ms=int(elapsed*1000), demo=True)

    def info(self):
        return dict(self.envelope(), firmware="0.1.0-simulator", capabilities=["telemetry", "simulated_trips"], tailgate_enabled=False)

    def telemetry(self):
        result = self.envelope()
        tick = result["sequence"]
        scenario = self.scenario
        # Netzunterbrechung wird vom HTTP-Handler als 503 geliefert.
        invalid = scenario == "ungueltig"
        v = 74.2
        amps = -8.0 if scenario == "laden" else (0.15 if scenario in ("stand", "heimkehr") else 18.0 + tick % 5)
        age = 16000 if invalid else result["uptime_ms"] % 1000
        battery = dict(voltage_v=None if invalid else v, current_a=None if invalid else amps,
                       power_w=None if invalid else round(v*amps, 2),
                       soc_percent=None if invalid else (12.0 if scenario == "niedrig" else 67.0),
                       temperature_c=None if invalid else 21.0,
                       age_ms=age, state="disconnected" if invalid else "fresh", source="simulator")
        result.update(battery=battery, ignition=None, scenario=scenario,
                      gps_replay=dict(valid=scenario not in ("gps-ausfall", "ungueltig"),
                                      speed_mps=0.0 if scenario in ("stand", "laden", "heimkehr") else 8.0))
        return result

    def post(self, kind, obj):
        if kind == "commands/tailgate":
            raise Rejected(403, "feature_disabled", "Heckklappe bleibt im Simulator gesperrt")
        if kind not in ("trips", "radio-telemetry"):
            raise Rejected(404, "not_found", "Unbekannter Endpunkt")
        validate_post(kind, obj)
        with self.lock:
            if kind == "trips":
                payload = json.dumps({k: obj[k] for k in ("schema_version", "trip_id", "session_id", "distance_m", "discharge_wh", "charge_wh", "complete")}, sort_keys=True)
                old = self.db.execute("SELECT payload FROM trips WHERE id=?", (obj["trip_id"],)).fetchone()
                if old and old[0] != payload:
                    raise Rejected(409, "conflict", "Trip-ID bereits mit anderem Inhalt vorhanden")
                if not old:
                    if self.db.execute("SELECT count(*) FROM trips").fetchone()[0] >= 128:
                        raise Rejected(409, "conflict", "Fahrtpuffer voll; Export erforderlich")
                    with self.db:
                        self.db.execute("INSERT INTO trips VALUES(?, ?)", (obj["trip_id"], payload))
                return dict(self.envelope(), accepted=True, duplicate=bool(old))
            if self.radio:
                old = self.radio
                if old["session_id"] != obj["session_id"]:
                    if self.clock() - self.radio_received < 30:
                        raise Rejected(409, "conflict", "Andere Radiositzung noch aktiv")
                else:
                    if obj["sequence"] <= old["sequence"]:
                        raise Rejected(409, "conflict", "Veraltete oder doppelte Sequenz")
                    if obj["trip_id"] == old["trip_id"] and obj["distance_m"] < old["distance_m"]:
                        raise Rejected(409, "conflict", "Kumulative Strecke darf nicht sinken")
            self.radio, self.radio_received = obj.copy(), self.clock()
            return dict(self.envelope(), accepted=True)


def handler_for(sim):
    class Handler(BaseHTTPRequestHandler):
        protocol_version = "HTTP/1.1"

        def log_message(self, *_):
            pass  # Keine Request-Inhalte oder Geheimnisse protokollieren.

        def setup(self):
            super().setup()
            self.connection.settimeout(3)

        def reply(self, status, obj):
            data = json.dumps(obj, allow_nan=False, ensure_ascii=False).encode()
            self.send_response(status)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.send_header("Content-Length", str(len(data)))
            self.send_header("Cache-Control", "no-store")
            self.send_header("Connection", "close")
            self.end_headers()
            self.wfile.write(data)
            self.close_connection = True

        def do_GET(self):
            path = urlsplit(self.path).path
            if sim.scenario == "netzabbruch" and path == "/api/v1/telemetry":
                self.reply(503, dict(error="simulated_offline", message="DEMO: Netzabbruch"))
            elif path == "/api/v1/info":
                self.reply(200, sim.info())
            elif path == "/api/v1/telemetry":
                self.reply(200, sim.telemetry())
            else:
                self.reply(404, dict(error="not_found", message="Unbekannter Endpunkt"))

        def do_POST(self):
            try:
                if self.headers.get("Transfer-Encoding"):
                    raise Rejected(400, "invalid_request", "Chunked-Requests werden nicht unterstützt")
                if self.headers.get_content_type() != "application/json":
                    raise Rejected(415, "content_type", "application/json erforderlich")
                try:
                    size = int(self.headers.get("Content-Length", "-1"))
                except ValueError:
                    size = -1
                if size < 0 or size > MAX_BYTES:
                    raise Rejected(413, "too_large", "Maximal 4096 Byte erlaubt")
                def unique(pairs):
                    result = {}
                    for key, value in pairs:
                        if key in result:
                            raise ValueError("Doppelter JSON-Schlüssel")
                        result[key] = value
                    return result
                def bad_constant(_):
                    raise ValueError("Keine NaN/Infinity erlaubt")
                data = self.rfile.read(size)
                if len(data) != size:
                    raise ValueError("Unvollständiges JSON")
                obj = json.loads(data, parse_constant=bad_constant, object_pairs_hook=unique)
                prefix = "/api/v1/"
                path = urlsplit(self.path).path
                if not path.startswith(prefix):
                    raise Rejected(404, "not_found", "Unbekannter Endpunkt")
                self.reply(200, sim.post(path[len(prefix):], obj))
            except Rejected as exc:
                self.reply(exc.status, dict(error=exc.code, message=str(exc), demo=True))
            except (ValueError, UnicodeError, RecursionError):
                self.reply(400, dict(error="invalid_request", message="Ungültiges JSON", demo=True))
    return Handler


class BoundedServer(ThreadingHTTPServer):
    daemon_threads = True
    request_queue_size = 8

    def __init__(self, *args, **kwargs):
        self.slots = threading.BoundedSemaphore(8)
        super().__init__(*args, **kwargs)

    def process_request(self, request, client_address):
        if not self.slots.acquire(blocking=False):
            self.shutdown_request(request)
            return
        try:
            super().process_request(request, client_address)
        except Exception:
            self.slots.release()
            raise

    def process_request_thread(self, request, client_address):
        try:
            super().process_request_thread(request, client_address)
        finally:
            self.slots.release()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", default="127.0.0.1", help="Bind-Adresse; Standard nur lokal")
    parser.add_argument("--port", type=int, default=8080)
    parser.add_argument("--scenario", choices=SCENARIOS, default="fahrt")
    parser.add_argument("--db", default=":memory:", help="Optionale SQLite-Datei für Fahrtpuffer")
    args = parser.parse_args()
    sim = Simulation(args.scenario, db=args.db)
    server = BoundedServer((args.host, args.port), handler_for(sim))
    server.daemon_threads = True
    print(f"DEMO – Mini Auto: http://{args.host}:{args.port}/api/v1/telemetry ({args.scenario})", flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
        sim.db.close()


if __name__ == "__main__":
    main()

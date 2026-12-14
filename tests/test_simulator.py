import json
from pathlib import Path
import tempfile
import threading
import unittest
from http.client import HTTPConnection

import jsonschema

from tools.simulator import Simulation, SCENARIOS, Rejected, handler_for, BoundedServer

ROOT = Path(__file__).resolve().parents[1]
SCHEMA = json.loads((ROOT/"protocol/api.schema.json").read_text())


class SimulationTest(unittest.TestCase):
    def setUp(self):
        self.now = 0
        self.sim = Simulation(clock=lambda: self.now)

    def tearDown(self):
        self.sim.db.close()

    def test_scenarios_follow_schema(self):
        for scenario in SCENARIOS:
            self.sim.scenario = scenario
            data = self.sim.telemetry()
            jsonschema.validate(data, SCHEMA["$defs"]["telemetry"])
            self.assertTrue(data["demo"])
            self.assertIsNone(data["ignition"])
        jsonschema.validate(self.sim.info(), SCHEMA["$defs"]["info"])
        jsonschema.validate(json.loads((ROOT/"protocol/examples/telemetry-demo.json").read_text()),SCHEMA["$defs"]["telemetry"])

    def trip(self, distance=1000):
        return dict(schema_version=1, session_id="s1",trip_id="t1",distance_m=distance,discharge_wh=90,charge_wh=0,complete=False)

    def test_duplicate_trip_and_conflict(self):
        self.assertFalse(self.sim.post("trips", self.trip())["duplicate"])
        self.assertTrue(self.sim.post("trips", self.trip())["duplicate"])
        with self.assertRaises(Rejected) as caught:
            self.sim.post("trips", self.trip(1100))
        self.assertEqual(caught.exception.status,409)
        self.assertEqual(self.sim.db.execute("SELECT count(*) FROM trips").fetchone()[0],1)

    def test_trip_persists_across_restart(self):
        with tempfile.TemporaryDirectory() as tmp:
            path=str(Path(tmp)/"trips.sqlite")
            first=Simulation(db=path)
            first.post("trips", self.trip()); first.db.close()
            second=Simulation(db=path)
            self.assertTrue(second.post("trips", self.trip())["duplicate"])
            second.db.close()

    def test_reject_bad_version_nan_and_false_numbers(self):
        for field,value in [("schema_version",2),("schema_version",True),("distance_m",float("nan")),("distance_m",True),("trip_id","")]:
            request=self.trip(); request[field]=value
            with self.assertRaises(Rejected): self.sim.post("trips",request)
        request=self.trip(); request["future_field"]="ignorieren"
        self.assertTrue(self.sim.post("trips",request)["accepted"])

    def test_radio_monotonic_and_session_timeout(self):
        r=dict(schema_version=1,session_id="s1",trip_id="t1",distance_m=100,sequence=1,gps_valid=True,speed_mps=2,accuracy_m=3)
        self.sim.post("radio-telemetry",r)
        for bad in [r,dict(r,sequence=2,distance_m=99),dict(r,session_id="s2")]:
            with self.assertRaises(Rejected): self.sim.post("radio-telemetry",bad)
        self.now=31
        self.sim.post("radio-telemetry",dict(r,session_id="s2"))

    def test_tailgate_is_always_disabled(self):
        for obj in ({}, self.trip()):
            with self.assertRaises(Rejected) as caught: self.sim.post("commands/tailgate",obj)
            self.assertEqual(caught.exception.status,403)

    def test_queue_is_bounded(self):
        for i in range(128): self.sim.post("trips",dict(self.trip(),trip_id=str(i)))
        with self.assertRaises(Rejected): self.sim.post("trips",dict(self.trip(),trip_id="overflow"))
        self.assertTrue(self.sim.post("trips",dict(self.trip(),trip_id="0"))["duplicate"])


class HttpTest(unittest.TestCase):
    def setUp(self):
        self.sim=Simulation()
        self.server=BoundedServer(("127.0.0.1",0),handler_for(self.sim))
        self.thread=threading.Thread(target=self.server.serve_forever,daemon=True)
        self.thread.start()

    def tearDown(self):
        self.server.shutdown(); self.server.server_close(); self.thread.join(); self.sim.db.close()

    def request(self,method,path,body=None,headers=None):
        c=HTTPConnection("127.0.0.1",self.server.server_port,timeout=3)
        try:
            c.request(method,path,body=body,headers=headers or {})
            r=c.getresponse()
            return r.status,json.loads(r.read())
        finally: c.close()

    def test_real_http_and_network_failure(self):
        status,data=self.request("GET","/api/v1/telemetry")
        self.assertEqual(status,200); self.assertTrue(data["demo"])
        self.sim.scenario="netzabbruch"
        self.assertEqual(self.request("GET","/api/v1/telemetry")[0],503)
        self.sim.scenario="heimkehr"
        self.assertEqual(self.request("GET","/api/v1/telemetry")[0],200)
        self.assertEqual(self.request("GET","/api/v1/commands/tailgate")[0],404)

    def test_limits_and_malformed_json(self):
        h={"Content-Type":"application/json"}
        for body in ["{",'{"schema_version":1,"schema_version":2}', '{"x":NaN}', '[1,2]', '[['*1200]:
            self.assertEqual(self.request("POST","/api/v1/trips",body,h)[0],400)
        self.assertEqual(self.request("POST","/api/v1/trips","x"*4097,h)[0],413)
        self.assertEqual(self.request("POST","/api/v1/trips","{}",{"Content-Type":"text/plain"})[0],415)
        self.assertEqual(self.request("POST","/api/v1/commands/tailgate","{}",h)[0],403)


if __name__ == "__main__": unittest.main()

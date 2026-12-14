#!/usr/bin/env python3
"""Echte Wartungsoberfläche im Browser mit eindeutig markiertem Testbackend prüfen."""
from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
from pathlib import Path
import json,shutil,subprocess,tempfile,threading,time,urllib.request

root=Path(__file__).resolve().parents[1]
state=dict(schema_version=1,device_id='browser_test',boot_id='test',sequence=1,uptime_ms=1000,demo=True,
 firmware='0.2.0',board_profile='relay_1ch_u',ota_project='mini-auto-relay',max_ota_bytes=1835008,csrf_token='test-csrf-only',
 battery=dict(voltage_v=74.2,current_a=18.0,power_w=1335.6,soc_percent=67,temperature_c=21,age_ms=0,state='fresh',source='simulator'),
 settings=dict(address=1,poll_interval_ms=1000,meter_enabled=True,forward_is_discharge=True,home_configured=False,home_ssid=''),
 diagnostics=dict(rx_bytes=100,invalid_frames=0,timeouts=0,free_heap_bytes=120000,kg_capacity_ah=100,last_frame='',home_connected=False,rssi_dbm=None,ap_active=True,ap_ip='192.168.50.1'),
 updating=False,ota_state=4,ota_progress=0,ota_error=0,apply_status='Keine Änderungen')
state['range']=dict(model_version=1,estimated_km=45.6,valid=True,state='estimated',basis='manufacturer',age_ms=0,full_range_km=80,reserve_km=8,learned_windows=0,learned_wh_km=None)
state['range_settings']=dict(enabled=True,learning_enabled=True,reference_range_km=80,reserve_km=8,basis='manufacturer',learned_distance_km=0,learning_window_m=0)
requests=[]
mode='fresh'
class Handler(BaseHTTPRequestHandler):
 def log_message(self,*_):pass
 def reply(self,status,data,kind='application/json'):
  if isinstance(data,dict):data=json.dumps(data).encode()
  self.send_response(status);self.send_header('Content-Type',kind);self.send_header('Content-Length',str(len(data)));self.end_headers();self.wfile.write(data)
 def do_GET(self):
  if self.path=='/maintenance/v1/status':
   if mode=='offline':self.reply(503,b'{}');return
   data=json.loads(json.dumps(state))
   if mode=='stale':data['battery']['state']='stale';data['battery']['age_ms']=6000
   self.reply(200,data);return
  if self.path=='/maintenance/v1/wifi-scan':self.reply(200,dict(state='complete',networks=[dict(ssid='Testnetz',rssi_dbm=-42,secured=True)]));return
  if self.path=='/__test/requests':self.reply(200,dict(requests=requests));return
  paths={'/':('index.html','text/html; charset=utf-8'),'/style.css':('style.css','text/css'),'/app.js':('app.js','application/javascript')}
  if self.path not in paths:self.reply(404,b'{}');return
  name,kind=paths[self.path];self.reply(200,(root/'firmware/web'/name).read_bytes(),kind)
 def do_POST(self):
  global mode
  size=int(self.headers.get('Content-Length',0));body=self.rfile.read(size)
  if self.path=='/__test/state':mode=json.loads(body)['mode'];self.reply(200,{});return
  if self.path in ('/maintenance/v1/settings','/maintenance/v1/access','/maintenance/v1/mqtt','/maintenance/v1/range','/maintenance/v1/wifi','/maintenance/v1/wifi-scan'):
   assert self.headers.get('X-MiniAuto-CSRF')==state['csrf_token']
   requests.append(dict(path=self.path,payload=json.loads(body or b'{}')));self.reply(202,dict(accepted=True));return
  if self.path=='/update':requests.append(dict(path=self.path,size=size));self.reply(200,b'Update Successful!','text/plain');return
  self.reply(404,b'{}')
server=ThreadingHTTPServer(('127.0.0.1',0),Handler)
thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
with tempfile.TemporaryDirectory(prefix='mini-auto-browser-',dir='/tmp') as tmp:
 browser=None
 try:
  with (root/'.build/web-v020/browser.log').open('w') as log:
   # Eigener lokaler Browser-Prozess; weder Benutzerprofil noch externe Seiten verwenden.
   browser=subprocess.Popen([shutil.which('chromium'),'--headless','--no-sandbox','--disable-gpu','--disable-background-networking','--no-first-run','--disable-default-apps','--remote-debugging-address=127.0.0.1','--remote-debugging-port=0','--user-data-dir='+tmp,'about:blank'],stdout=log,stderr=log)
   active=Path(tmp)/'DevToolsActivePort';deadline=time.monotonic()+20
   while not active.exists():
    assert browser.poll() is None and time.monotonic()<deadline;time.sleep(.1)
   port=active.read_text().splitlines()[0]
   subprocess.run(['node',str(root/'tests/web_browser_test.mjs'),f'http://127.0.0.1:{port}',f'http://127.0.0.1:{server.server_port}'],check=True,cwd=root,timeout=90)
 finally:
  server.shutdown();server.server_close();thread.join()
  if browser and browser.poll() is None:
   browser.terminate()
   try:browser.wait(timeout=5)
   except subprocess.TimeoutExpired:browser.kill();browser.wait()

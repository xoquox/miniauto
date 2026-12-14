#!/usr/bin/env python3
"""Echtes Gerät: HTTP-Dauerabfragen über AP/Heimnetz mit zusätzlichen offenen Clients."""
import argparse
import http.client
import json
from pathlib import Path
import threading
import time

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--lan',required=True)
p.add_argument('--ap',default='192.168.50.1')
p.add_argument('--seconds',type=int,default=180)
p.add_argument('--idle-clients',type=int,default=5)
p.add_argument('--report',type=Path,required=True)
a=p.parse_args()
if not 1<=a.seconds<=3600 or not 0<=a.idle_clients<=5:p.error('Dauer 1–3600 s, zusätzliche Clients 0–5')
held=[];errors=[];results={};guard=threading.Lock()
def read(connection,path,close=False):
    connection.request('GET',path,headers={'Accept':'application/json',**({'Connection':'close'} if close else {})})
    response=connection.getresponse();data=response.read(4097)
    assert response.status==200 and len(data)<=4096
    return json.loads(data)
def poll(label,host,close):
    connection=None;count=0;latency=0;last_sequence=-1;last_uptime=-1
    for index in range(a.seconds):
        started=time.monotonic()
        try:
            if connection is None:connection=http.client.HTTPConnection(host,timeout=3)
            frame=read(connection,'/api/v1/telemetry',close)
            assert frame['device_id']==identity['device_id'] and frame['boot_id']==identity['boot_id']
            assert frame['demo'] is False and frame['battery']['source']=='kg140f'
            assert frame['sequence']>=last_sequence and frame['uptime_ms']>=last_uptime
            last_sequence=frame['sequence'];last_uptime=frame['uptime_ms'];count+=1
            latency=max(latency,time.monotonic()-started)
        except Exception as error:
            with guard:errors.append({'path':label,'sample':index,'error':type(error).__name__+': '+str(error)})
            if connection:connection.close()
            connection=None
        finally:
            if close and connection:connection.close();connection=None
        time.sleep(max(0,1-(time.monotonic()-started)))
    if connection:connection.close()
    with guard:results[label]={'successful_samples':count,'max_request_seconds':round(latency,3),'last_sequence':last_sequence}
try:
    first=http.client.HTTPConnection(a.lan,timeout=3);held.append(first)
    identity=read(first,'/api/v1/info')
    assert identity['demo'] is False
    for index in range(a.idle_clients-1):
        connection=http.client.HTTPConnection(a.lan,timeout=3);held.append(connection)
        assert read(connection,'/api/v1/info')['boot_id']==identity['boot_id']
    if not a.idle_clients:first.close();held.clear()
    threads=[threading.Thread(target=poll,args=('lan_keepalive',a.lan,False)),threading.Thread(target=poll,args=('ap_close',a.ap,True))]
    for thread in threads:thread.start()
    while any(thread.is_alive() for thread in threads):
        for thread in threads:thread.join(timeout=1)
    report={'identity':identity,'seconds':a.seconds,'idle_clients':a.idle_clients,'results':results,'errors':errors}
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2,ensure_ascii=False))
    print(json.dumps(report,ensure_ascii=False))
    assert not errors and all(value['successful_samples']==a.seconds for value in results.values())
finally:
    for connection in held:connection.close()

'use strict';
(() => {
  const el = id => document.getElementById(id);
  let latest = null, initialized = false, uploading = false, timer = null, staleTimer = null;
  const format = (n, unit, digits = 1) => typeof n === 'number' && Number.isFinite(n) ? `${n.toLocaleString('de-DE',{minimumFractionDigits:digits,maximumFractionDigits:digits})} ${unit}` : '—';
  function blank() { for (const id of ['voltage','current','power','soc','temperature','age','range-value']) el(id).textContent = '—'; }
  function message(text, error = false) { el('notice').textContent = text; el('notice').classList.toggle('error',error); }
  function fill(data) {
    latest = data;
    el("wifi-scan").disabled=uploading || data.updating || data.radio?.connected;
    el("wifi-connect").disabled=uploading || data.updating;
    el('identity').textContent = `${data.demo ? "DEMO · SIMULIERTE DATEN · " : ""}${data.device_id} · ${data.board_profile}`;
    el('version').textContent = data.firmware;
    el('save').disabled = uploading || data.updating;
    el('upload').disabled = uploading || data.updating;
    el('access-save').disabled = uploading || data.updating;
    el('mqtt-save').disabled = uploading || data.updating;
    el('range-save').disabled = uploading || data.updating;
    const range=data.range;
    const source=range?.basis==='learned'?'Angelernt':range?.basis==='learning'?'Anlernphase · geringe Datenbasis':range?.basis==='own_start'?'Eigener Startwert':'Herstellerangabe · ungeprüfter Startwert';
    el('range-quality').textContent=!range || range.state==='not_configured'?'Noch nicht eingerichtet':range.state==='disabled'?'Schätzung ausgeschaltet':`${source} · volle Referenz ${format(range.full_range_km,'km',1)} · Reserve ${format(range.reserve_km,'km',1)} · ${range.learned_windows} Lernabschnitte${range.valid?'':' · keine frischen Batteriedaten'}`;
    const b = data.battery;
    const fresh = b.state === 'fresh' && b.age_ms !== null && b.age_ms < Math.max(5000, data.settings.poll_interval_ms*3);
    blank();
    el('range-value').textContent=fresh && range?.valid ? format(range.estimated_km,'km',0) : '—';
    if (fresh) {
      el('voltage').textContent = format(b.voltage_v,'V');
      el('current').textContent = format(b.current_a,'A');
      el('power').textContent = (b.power_w < 0 ? 'Laden: ' : '') + format(Math.abs(b.power_w)/1000,'kW',2);
      el('soc').textContent = format(b.soc_percent,'%',0);
      el('temperature').textContent = format(b.temperature_c,'°C');
    }
    el('age').textContent = format(b.age_ms === null ? null : b.age_ms/1000,'s');
    const quality = !data.settings.meter_enabled ? 'KG-Abfrage ist ausgeschaltet.' :
      fresh ? 'Gültige KG-Messung · Strom positiv = Entladung, negativ = Laden' :
      b.state === 'unavailable' ? 'Warte auf gültige KG-Antwort. Anschluss, Adresse und Monitor-Modus prüfen.' : 'KG-Daten veraltet oder Verbindung unterbrochen.';
    el('quality').textContent = quality;
    message(data.updating ? 'Firmware-Update läuft. Die KG-Abfrage pausiert.' : fresh ? 'Messung aktuell' : quality, data.settings.meter_enabled && !fresh && !data.updating);
    if (!initialized) {
      const m=data.mqtt || {enabled:false,host:'',port:1883,username:''};
      const r=data.range_settings||{enabled:false,learning_enabled:true,reference_range_km:0,reserve_km:0,basis:'manufacturer'};
      el('range-enabled').checked=r.enabled;el('range-learning').checked=r.learning_enabled;el('range-reference').value=r.reference_range_km||'';el('range-reserve').value=r.reserve_km;el('range-basis').value=r.basis;
      el('mqtt-enabled').checked=m.enabled;el('mqtt-host').value=m.host;el('mqtt-port').value=m.port;el('mqtt-user').value=m.username;
      el('address').value = data.settings.address; el('poll').value = data.settings.poll_interval_ms;
      el('meter-enabled').checked = data.settings.meter_enabled; el('forward').checked = data.settings.forward_is_discharge;
      initialized = true;
    }
    el('home-status').textContent = data.settings.home_configured ? `Gespeichertes Netz: ${data.settings.home_ssid}` : 'Heimnetz noch nicht eingerichtet';
    el('save-state').textContent = data.apply_status;
    el('mqtt-status').textContent=!data.mqtt?.enabled ? 'MQTT ist ausgeschaltet.' : data.mqtt.connected ? 'MQTT verbunden · Home Assistant Discovery aktiv' : 'MQTT nicht verbunden · Broker-Adresse, Port und Anmeldung prüfen';
    const c=data.computer,t=c?.trip;
    el('computer-status').textContent=!c?'Firmware unterstützt noch keinen Bordcomputer':`${c.state==='active'?'Aktuelle Fahrt':c.state==='no_trip'?'Noch keine Fahrt':c.state==='provisional_end'?'Letzte Fahrt · vorläufig beendet':'Fahrt unterbrochen'}${t?.incomplete?' · Daten unvollständig':''}`;
    const computerValues=[['Fahrtstrecke',format(t?.distance_m/1000,'km')],['Fahrtenergie',format(t?.discharge_wh,'Wh')],['Fahrtdurchschnitt',format(t?.average_wh_km,'Wh/km')],['Gesamtdurchschnitt',format(c?.total_average_wh_km,'Wh/km')],['Fahrtdauer erfasst',format(t?.duration_s/60,'min')],['Parkenergie',format(c?.parked_wh,'Wh')]];
    el('computer-values').replaceChildren();for(const [label,value] of computerValues){const dt=document.createElement('dt'),dd=document.createElement('dd');dt.textContent=label;dd.textContent=value;el('computer-values').append(dt,dd);}
    const d = data.diagnostics;
    el('home-status').textContent = data.settings.home_configured ? `Gespeichertes Netz: ${data.settings.home_ssid} · ${d.home_connected ? 'verbunden · ' + (d.home_ip || 'IP wird ermittelt') : 'nicht verbunden'}` : 'Heimnetz noch nicht eingerichtet';
    const entries = [['Laufzeit',format(data.uptime_ms/1000,'s',0)],['Fahrzeug-AP',d.ap_active ? `aktiv · ${d.ap_ip}` : 'aus'],['Heimnetz',d.home_connected ? `verbunden · ${format(d.rssi_dbm,'dBm',0)}` : 'nicht verbunden'],['Empfangene Bytes',d.rx_bytes],['Ungültige Frames',d.invalid_frames],['Antwort-Timeouts',d.timeouts],['KG-Kapazität (ausgelesen)',format(d.kg_capacity_ah,'Ah')],['Freier Heap',format(d.free_heap_bytes/1024,'KiB',0)],['OTA-Status',data.updating ? `${format(data.ota_progress,'%',0)} · aktiv` : `inaktiv · letzter Fehlercode ${data.ota_error}`]];
    el('diagnostics').replaceChildren();
    for (const [label,value] of entries) { const dt=document.createElement('dt'),dd=document.createElement('dd');dt.textContent=label;dd.textContent=String(value);el('diagnostics').append(dt,dd); }
    el('last-frame').textContent = d.last_frame || 'Noch keine vollständige KG-Antwort';
    clearTimeout(staleTimer);
    staleTimer=setTimeout(() => { blank(); message('Wartungsseite hat keine aktuellen Daten mehr.',true); el('save').disabled=true; el('upload').disabled=true; },5000);
  }
  async function poll() {
    if (uploading) return;
    try {
      const response=await fetch('/maintenance/v1/status',{cache:'no-store',credentials:'same-origin',signal:AbortSignal.timeout(3500)});
      if (!response.ok) throw new Error('Nicht erreichbar oder Anmeldung erforderlich');
      const data=await response.json();
      if (data.schema_version!==1) throw new Error('Nicht unterstützte Schnittstellenversion');
      fill(data);
    } catch (error) { blank();message('Keine aktuellen Gerätedaten. Verbindung und Anmeldung prüfen.',true);el('save').disabled=true;el('upload').disabled=true; }
    finally { if (!uploading) timer=setTimeout(poll,2000); }
  }
  el('settings-form').addEventListener('submit',async event => {
    event.preventDefault();
    if (!latest || uploading || latest.updating) return;
    const payload={schema_version:1,address:Number(el('address').value),poll_interval_ms:Number(el('poll').value),meter_enabled:el('meter-enabled').checked,forward_is_discharge:el('forward').checked};
    el('save').disabled=true;
    try {
      const response=await fetch('/maintenance/v1/settings',{method:'POST',credentials:'same-origin',headers:{'Content-Type':'application/json','X-MiniAuto-CSRF':latest.csrf_token},body:JSON.stringify(payload),signal:AbortSignal.timeout(5000)});
      const result=await response.json();
      if (!response.ok) throw new Error(result.error || 'Speichern fehlgeschlagen');
      el('save-state').textContent='Änderung angenommen; Speicherbestätigung folgt.';
    } catch(error) {el('save-state').textContent=error.message;}
    finally {el('save').disabled=false;}
  });
  el('wifi-show-password').addEventListener('change',()=>{el('wifi-password').type=el('wifi-show-password').checked?'text':'password';});
  el('wifi-networks').addEventListener('change',()=>{if(el('wifi-networks').value)el('ssid').value=el('wifi-networks').value;});
  let scanTimer=null,scanDeadline=0;
  async function scanResult() {
    if(Date.now()>scanDeadline){el('wifi-scan-state').textContent='Suche abgelaufen. Verbindung prüfen und erneut suchen.';return;}
    try {
      const response=await fetch('/maintenance/v1/wifi-scan',{credentials:'same-origin',cache:'no-store',signal:AbortSignal.timeout(5000)});
      if(!response.ok)throw new Error('Suchergebnis nicht erreichbar');const result=await response.json();
      if(result.state==='scanning'){scanTimer=setTimeout(scanResult,1500);return;}
      el('wifi-networks').replaceChildren(new Option('Netz auswählen oder Namen direkt eingeben',''));
      for(const ap of result.networks||[]){const option=new Option(`${ap.ssid} · ${ap.rssi_dbm} dBm · ${ap.secured?'geschützt':'offen (nicht unterstützt)'}`,ap.ssid);option.disabled=!ap.secured;el('wifi-networks').add(option);}
      el('wifi-scan-state').textContent=result.state==='complete'?`${result.networks.length} Netze gefunden`:'Suche fehlgeschlagen. Namen direkt eingeben oder erneut suchen.';
    } catch(error){el('wifi-scan-state').textContent='Verbindung kurz unterbrochen; Suchergebnis wird erneut abgefragt.';scanTimer=setTimeout(scanResult,3000);}
  }
  el('wifi-scan').addEventListener('click',async()=>{
    if(!latest||uploading)return;clearTimeout(scanTimer);scanDeadline=Date.now()+45000;el('wifi-scan').disabled=true;
    try{const response=await fetch('/maintenance/v1/wifi-scan',{method:'POST',credentials:'same-origin',headers:{'X-MiniAuto-CSRF':latest.csrf_token},signal:AbortSignal.timeout(5000)});const result=await response.json();if(!response.ok)throw new Error(result.error||'Suche nicht gestartet');el('wifi-scan-state').textContent='Netze werden gesucht …';scanTimer=setTimeout(scanResult,1500);}
    catch(error){el('wifi-scan-state').textContent=error.message;}finally{el('wifi-scan').disabled=false;}
  });
  el('wifi-form').addEventListener('submit',async event=>{
    event.preventDefault();if(!latest||uploading||latest.updating)return;
    const ssid=el('ssid').value,password=el('wifi-password').value;
    if(!ssid || new TextEncoder().encode(ssid).length>32 || new TextEncoder().encode(password).length<8 || new TextEncoder().encode(password).length>63){el('wifi-state').textContent='WLAN-Name und Kennwort prüfen.';return;}
    el('wifi-connect').disabled=true;
    try{const response=await fetch('/maintenance/v1/wifi',{method:'POST',credentials:'same-origin',headers:{'Content-Type':'application/json','X-MiniAuto-CSRF':latest.csrf_token},body:JSON.stringify({home_ssid:ssid,home_password:password}),signal:AbortSignal.timeout(5000)});const result=await response.json();if(!response.ok)throw new Error(result.error||'WLAN nicht gespeichert');el('wifi-password').value='';el('wifi-state').textContent='Verbindung wird hergestellt. Der aktuelle Zustand steht über der Netzauswahl.';}
    catch(error){el('wifi-state').textContent=error.message;}finally{el('wifi-connect').disabled=false;}
  });
  el('range-form').addEventListener('submit',async event => {
    event.preventDefault();if(!latest||uploading||latest.updating)return;
    const payload={schema_version:1,enabled:el('range-enabled').checked,learning_enabled:el('range-learning').checked,reference_range_km:Number(el('range-reference').value),reserve_km:Number(el('range-reserve').value),basis:el('range-basis').value,reset_learning:el('range-reset').checked};
    if(payload.reference_range_km<1||payload.reserve_km<0||payload.reserve_km>=payload.reference_range_km){el('range-state').textContent='Referenz und kleinere Reserve eingeben.';return;}
    el('range-save').disabled=true;
    try{
      const response=await fetch('/maintenance/v1/range',{method:'POST',credentials:'same-origin',headers:{'Content-Type':'application/json','X-MiniAuto-CSRF':latest.csrf_token},body:JSON.stringify(payload),signal:AbortSignal.timeout(5000)});
      const result=await response.json();if(!response.ok)throw new Error(result.error||'Speichern fehlgeschlagen');
      el('range-reset').checked=false;el('range-state').textContent='Änderung angenommen; Speicherbestätigung unter Einstellungen.';
    }catch(error){el('range-state').textContent=error.message;}finally{el('range-save').disabled=false;}
  });
  el('mqtt-form').addEventListener('submit',async event => {
    event.preventDefault();if(!latest || uploading || latest.updating)return;
    const payload={enabled:el('mqtt-enabled').checked,host:el('mqtt-host').value.trim(),port:Number(el('mqtt-port').value),username:el('mqtt-user').value};
    if(payload.enabled && !/^[a-zA-Z0-9._-]+$/.test(payload.host)){el('mqtt-state').textContent='Broker-Hostname oder IPv4-Adresse ohne URL eingeben.';return;}
    if(el('mqtt-clear-password').checked)payload.password='';else if(el('mqtt-password').value)payload.password=el('mqtt-password').value;
    el('mqtt-save').disabled=true;
    try{
      const response=await fetch('/maintenance/v1/mqtt',{method:'POST',credentials:'same-origin',headers:{'Content-Type':'application/json','X-MiniAuto-CSRF':latest.csrf_token},body:JSON.stringify(payload),signal:AbortSignal.timeout(5000)});
      const result=await response.json();if(!response.ok)throw new Error(result.error||'MQTT-Speichern fehlgeschlagen');
      el('mqtt-password').value='';el('mqtt-clear-password').checked=false;el('mqtt-state').textContent='Änderung angenommen; nach bestätigtem Speichern startet das Gerät neu.';
    }catch(error){el('mqtt-state').textContent=error.message;el('mqtt-save').disabled=false;}
  });
  el('access-form').addEventListener('submit',async event => {
    event.preventDefault();
    if (!latest || uploading || latest.updating) return;
    const payload={};
    for (const [id,key,max] of [['ap-password','ap_password',63],['web-password','web_password',64]]) {
      const value=el(id).value;
      if (!value) continue;
      const bytes=new TextEncoder().encode(value).length;
      if (bytes<8 || bytes>max || /[\x00-\x1f\x7f]/.test(value)) {el('access-state').textContent=`Kennwort benötigt 8 bis ${max} Byte ohne Steuerzeichen.`;return;}
      payload[key]=value;
    }
    if (!Object.keys(payload).length) {el('access-state').textContent='Mindestens ein neues Kennwort eingeben.';return;}
    if (!confirm('Neue Kennwörter speichern und Gerät neu starten? Danach gegebenenfalls WLAN neu verbinden und erneut anmelden.')) return;
    el('access-save').disabled=true;
    try {
      const response=await fetch('/maintenance/v1/access',{method:'POST',credentials:'same-origin',headers:{'Content-Type':'application/json','X-MiniAuto-CSRF':latest.csrf_token},body:JSON.stringify(payload),signal:AbortSignal.timeout(5000)});
      const result=await response.json();
      if (!response.ok) throw new Error(result.error || 'Speichern fehlgeschlagen');
      el('ap-password').value='';el('web-password').value='';
      el('access-state').textContent='Änderung angenommen. Nach dem Neustart mit den neuen Zugangsdaten verbinden. Die Speicherbestätigung steht unter Einstellungen.';
    } catch(error) {el('access-state').textContent=error.message;el('access-save').disabled=false;}
  });
  el('update-form').addEventListener('submit',async event => {
    event.preventDefault();
    if (!latest || uploading || latest.updating) return;
    const file=el('firmware-file').files[0];
    try {
      if (!file || !file.name.endsWith('.ota.bin')) throw new Error('Bitte die passende .ota.bin auswählen, kein Factory-Image.');
      if (file.size<288 || file.size>latest.max_ota_bytes) throw new Error('Die Datei passt nicht in die OTA-Partition.');
      const header=new Uint8Array(await file.slice(0,288).arrayBuffer());
      const magic=new DataView(header.buffer).getUint32(32,true);
      const project=new TextDecoder().decode(header.slice(80,112)).split('\0')[0];
      if (header[0]!==0xe9 || magic!==0xabcd5432 || project!==latest.ota_project) throw new Error('Die Datei gehört nicht zum Buildprofil dieses Boards.');
      if (!confirm(`Firmware für ${latest.board_profile} installieren? Das Board startet danach neu.`)) return;
      uploading=true;clearTimeout(timer);clearTimeout(staleTimer);blank();el('save').disabled=true;el('upload').disabled=true;
      el('update-state').textContent='Upload läuft. Verbindung und Stromversorgung beibehalten.';
      const form=new FormData();form.append('update',file,file.name);
      const response=await fetch('/update',{method:'POST',credentials:'same-origin',body:form});
      const result=await response.text();
      if (!response.ok || !result.includes('Update Successful')) throw new Error('Update wurde nicht bestätigt. Verbindung prüfen und nach Neustart Version kontrollieren.');
      el('update-state').textContent='Update bestätigt. Das Gerät startet neu; die Verbindung wird erneut aufgebaut.';
    } catch(error) {el('update-state').textContent=error.message;}
    finally {uploading=false;timer=setTimeout(poll,4000);}
  });
  poll();
})();

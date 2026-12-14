// Automatisch aus firmware/web erzeugt: python3 tools/embed-web.py
#pragma once
namespace mini_auto_web {
inline constexpr char INDEX[] = R"MINIAUTO_WEB(<!doctype html>
<html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Mini Auto · Wartung</title><link rel="stylesheet" href="/style.css"><script src="/app.js" defer></script></head>
<body><header><h1>Mini Auto</h1><p>Messgerät · Einrichtung · Wartung</p><p id="identity">Verbindung wird aufgebaut …</p></header>
<main><p id="notice" role="status">Messwerte werden geladen.</p>
<section><h2>Restreichweite · Schätzung</h2><strong id="range-value">—</strong><p id="range-quality">Berechnungsgrundlage wird geladen.</p></section>
<section aria-labelledby="values-title"><h2 id="values-title">Batteriemonitor</h2><p id="quality">Noch keine Messung</p>
<div class="values"><article><span>Spannung</span><strong id="voltage">—</strong></article><article><span>Strom · Entladung positiv</span><strong id="current">—</strong></article><article><span>Leistung</span><strong id="power">—</strong></article><article><span>Ladezustand · Schätzung</span><strong id="soc">—</strong></article><article><span>Temperatur</span><strong id="temperature">—</strong></article><article><span>Datenalter</span><strong id="age">—</strong></article></div></section>
<section><h2>Einstellungen</h2><p>Diese Einstellungen ändern nur den ESP. Am KG werden keine Kalibrierung, Kapazität oder Schutzfunktionen geschrieben.</p>
<form id="settings-form"><fieldset><legend>KG140F-Abfrage</legend><label class="check"><input type="checkbox" id="meter-enabled"> KG-Abfrage aktivieren</label><p>Nach geprüftem Anschluss am RS485-Link-Port aktivieren.</p>
<label>Abfrageadresse des KG (ändert nicht dessen Geräteadresse)<input id="address" type="number" min="1" max="99" required value="1"></label>
<label>Abfrageintervall in Millisekunden<input id="poll" type="number" min="1000" max="10000" step="100" required value="1000"></label>
<label class="check"><input id="forward" type="checkbox" checked> KG-Richtung „vorwärts“ bedeutet Entladung</label><p>Stromrichtung mit Display und bekannter Last prüfen. Für die Android-App zunächst 1000 ms verwenden.</p></fieldset>

<button id="save" type="submit" disabled>Einstellungen speichern</button><span id="save-state" role="status"></span></form></section>
<section id="wifi"><h2>Heimnetz einrichten</h2><p id="home-status">Nicht eingerichtet</p><p>Netz suchen, auswählen und mit dem WLAN-Kennwort verbinden. Die Suche kann die Funkverbindung kurz unterbrechen. Während aktiver Fahrtübertragung ist sie gesperrt.</p><button id="wifi-scan" type="button" disabled>Netze suchen</button><p id="wifi-scan-state" role="status"></p><label>Gefundene WLANs<select id="wifi-networks"><option value="">Netz auswählen oder Namen direkt eingeben</option></select></label><form id="wifi-form"><label>WLAN-Name (SSID)<input id="ssid" maxlength="32" autocomplete="off" required></label><label>WLAN-Kennwort<input id="wifi-password" type="password" minlength="8" maxlength="63" autocomplete="new-password" required></label><label class="check"><input id="wifi-show-password" type="checkbox"> Kennwort anzeigen</label><p>WPA2/WPA3-Personal mit Kennwort. Versteckte Netze können direkt eingegeben werden. Gespeicherte Kennwörter werden nicht angezeigt.</p><button id="wifi-connect" type="submit" disabled>Verbinden</button><p id="wifi-state" role="status"></p></form></section>
<section><h2>Bordcomputer</h2><p id="computer-status">Noch keine Fahrtübertragung</p><dl id="computer-values"></dl><p>Fahrt- und Gesamtdurchschnitt ab 500 m zugeordneter Strecke. Ohne GPS kein aktueller Streckenverbrauch. Unterbrechungen bleiben als unvollständig markiert.</p></section>
<section id="range"><h2>Reichweitenmodell im Waveshare</h2><p>Die Berechnung läuft auch beim Laden ohne Radio. Der Herstellerwert ist ein ungeprüfter Startwert. Gelernt wird nur aus längeren gültigen Abschnitten mit GPS, Entladeenergie und mindestens drei Prozentpunkten Ladezustandsverlust.</p>
<form id="range-form"><label class="check"><input id="range-enabled" type="checkbox"> Reichweitenschätzung aktivieren</label><label>Referenz bei voller Batterie (km)<input id="range-reference" type="number" min="1" max="1000" step="0.1" required></label><label>Feste Reserve (km)<input id="range-reserve" type="number" min="0" max="999" step="0.1" required value="0"></label><label>Quelle des Startwerts<select id="range-basis"><option value="manufacturer">Herstellerangabe · ungeprüft</option><option value="own_start">Eigener Erfahrungs-/Startwert</option></select></label><label class="check"><input id="range-learning" type="checkbox" checked> Schrittweise aus gültigen Fahrabschnitten lernen</label><label class="check"><input id="range-reset" type="checkbox"> Gelernte Werte zurücksetzen</label><p>Neue Referenz oder Quellenänderung setzt Lernwerte zurück. Bei abruptem Stromausfall können bis zu zehn Minuten neuer Lernwerte verloren gehen.</p><button id="range-save" type="submit" disabled>Reichweitenmodell speichern</button><p id="range-state" role="status"></p></form></section>
<section><h2>Home Assistant · MQTT</h2><p id="mqtt-status">MQTT ist ausgeschaltet.</p><p>Lokaler MQTT-Broker über TCP, normalerweise Port 1883. Home Assistant erkennt die Messwertsensoren über MQTT Discovery automatisch. Ohne Brokerverbindung funktionieren Messung und App weiter.</p>
<form id="mqtt-form"><label class="check"><input id="mqtt-enabled" type="checkbox"> MQTT-Weiterleitung aktivieren</label><label>Broker-Adresse ohne http://<input id="mqtt-host" maxlength="128" autocomplete="off"></label><label>Port<input id="mqtt-port" type="number" min="1" max="65535" value="1883" required></label><label>Benutzername<input id="mqtt-user" maxlength="64" autocomplete="username"></label><label>Neues MQTT-Kennwort<input id="mqtt-password" type="password" maxlength="128" autocomplete="new-password"></label><p>Leeres Kennwortfeld behält das gespeicherte Kennwort.</p><label class="check"><input id="mqtt-clear-password" type="checkbox"> Gespeichertes MQTT-Kennwort löschen</label><button id="mqtt-save" type="submit" disabled>MQTT speichern und neu starten</button><p id="mqtt-state" role="status"></p></form></section>
<section><h2>Zugangsdaten ändern</h2><p>Web-Benutzer: <strong>wartung</strong>. Leere Felder behalten das bisherige Kennwort. Nach dem Speichern startet das Gerät neu. Bei geändertem Hotspot-Kennwort WLAN mit dem neuen Kennwort verbinden; bei geändertem Web-Kennwort erneut anmelden.</p>
<form id="access-form"><label>Neues Hotspot-Kennwort · WLAN MiniAuto<input id="ap-password" type="password" minlength="8" maxlength="63" autocomplete="new-password"></label><label>Neues Web-Kennwort<input id="web-password" type="password" minlength="8" maxlength="64" autocomplete="new-password"></label><button id="access-save" type="submit" disabled>Kennwörter speichern und neu starten</button><p id="access-state" role="status"></p></form></section>
<section><h2>Firmware-Update über WLAN</h2><p>Nur die passende <code>.ota.bin</code> für dieses Board auswählen. Die <code>.factory.bin</code> ist für die erste USB-Installation.</p><p>Während des Updates pausiert die KG-Abfrage. Nach erfolgreichem Update startet das Board neu. USB-Recovery bleibt der Rückweg bei fehlgeschlagenem Start.</p><form id="update-form"><label>OTA-Datei<input id="firmware-file" type="file" accept=".bin" required></label><button id="upload" type="submit" disabled>Datei prüfen und Update starten</button></form><p id="update-state" role="status">Noch kein Update gestartet</p></section>
<section><h2>Diagnose</h2><dl id="diagnostics"></dl><details><summary>Letzte KG-Antwort · Rohdaten</summary><pre id="last-frame">—</pre></details><p>Relais und Fahrzeugsteuerung sind in dieser Version gesperrt. Die Zündung ist noch nicht angebunden.</p></section></main><footer>Lokale Wartungsseite · kein Internet erforderlich · Firmware <span id="version">—</span></footer></body></html>
)MINIAUTO_WEB";
inline constexpr char STYLE[] = R"MINIAUTO_WEB(:root{color-scheme:dark;font:16px/1.5 system-ui,sans-serif;background:#080c10;color:#eaf1f3}*{box-sizing:border-box;border-radius:0!important}body{margin:0}header,main,footer{max-width:1120px;margin:auto;padding:20px}header{border-bottom:2px solid #45d9ba}h1{margin:0;color:#45d9ba;font-weight:500}h2{font-size:1.3rem}p{color:#b4c3cb}section{margin:24px 0;padding:16px;background:#111a20;border:1px solid #2a3943}.values{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:10px}article{padding:16px;background:#18262d;min-width:0}article span{display:block;color:#b4c3cb;font-size:.9rem}strong{display:block;font-size:clamp(1.3rem,3vw,2.4rem);font-weight:500}label{display:block;margin:12px 0}input{display:block;width:100%;padding:12px;background:#080c10;color:inherit;border:1px solid #69818e;font:inherit;min-height:48px}.check{display:flex;align-items:center;gap:12px;min-height:48px}.check input{width:24px;height:24px;min-height:24px;margin:0}fieldset{border:1px solid #40535e;margin:16px 0;padding:16px}legend{padding:0 8px}button{padding:12px 20px;min-height:48px;border:1px solid #45d9ba;background:#173e36;color:#fff;font:inherit;cursor:pointer}button:disabled{opacity:.5;cursor:default}#notice{padding:12px;border-left:4px solid #45d9ba;background:#14252a}.error{border-color:#f0a166!important;color:#ffd2af!important}dl{display:grid;grid-template-columns:minmax(120px,1fr) 2fr;gap:6px 16px}dt{color:#b4c3cb}dd{margin:0;overflow-wrap:anywhere}pre{white-space:pre-wrap;overflow-wrap:anywhere}footer{color:#8fa4af;font-size:.85rem}#save-state{display:block;padding-top:12px}@media(max-width:620px){.values{grid-template-columns:repeat(2,minmax(0,1fr))}header,main,footer{padding:12px}section{padding:12px}dl{grid-template-columns:1fr}dd{margin-bottom:8px}}

select{display:block;width:100%;padding:12px;min-height:48px;background:#080c10;color:inherit;border:1px solid #69818e;font:inherit}
)MINIAUTO_WEB";
inline constexpr char SCRIPT[] = R"MINIAUTO_WEB('use strict';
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
)MINIAUTO_WEB";
}

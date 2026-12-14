#include "mini_auto.h"
#include "esp_timer.h"
#include "cJSON.h"
#include <algorithm>
namespace esphome { namespace mini_auto {
void MiniAuto::scan_request_(AsyncWebServerRequest *req) {
  if(!csrf_ok_(req)){reply_(req,403,"application/json","{\"error\":\"Seite neu laden\"}");return;}
  std::lock_guard<std::mutex> guard(mutex_);
  const uint64_t now=esp_timer_get_time()/1000;
  if(updating_.load() || pending_ || access_restart_ || scan_waiting_ || scan_pending_ || (scan_at_ && now-scan_at_<30000) || range_engine_.radio_fresh(now)) {
    reply_(req,409,"application/json","{\"error\":\"Suche nicht möglich: Fahrtübertragung pausieren und 30 Sekunden Abstand zwischen Suchen lassen.\"}");return;
  }
  scan_pending_=true;scan_json_="{\"state\":\"scanning\",\"networks\":[]}";
  reply_(req,202,"application/json","{\"accepted\":true}");
}
void MiniAuto::apply_scan_() {
  bool start=false;
  {
    std::lock_guard<std::mutex> guard(mutex_);
    if(scan_pending_){scan_pending_=false;scan_waiting_=true;scan_at_=esp_timer_get_time()/1000;start=true;}
    if(scan_waiting_ && esp_timer_get_time()/1000-scan_at_>20000){scan_waiting_=false;scan_json_="{\"state\":\"failed\",\"networks\":[]}";}
  }
  // ESPHome besitzt Scan, Funkmodus und Wiederverbindung. Keine ESP-IDF-Nebensteuerung.
  // HTTP-Antwort erst vollständig ausliefern, bevor die Funkverbindung wechselt.
  if(start)set_timeout("manual_scan",1000,[this](){
    if(updating_.load())return;
    if(settings_.home_configured)restart_home_network_();
    else wifi::global_wifi_component->start_scanning();
  });
}
void MiniAuto::on_wifi_scan_results(const wifi::wifi_scan_vector_t<wifi::WiFiScanResult> &results) {
  std::lock_guard<std::mutex> guard(mutex_);if(!scan_waiting_)return;
  scan_waiting_=false;
  cJSON *root=cJSON_CreateObject();cJSON_AddStringToObject(root,"state","complete");auto *list=cJSON_AddArrayToObject(root,"networks");
  // Begrenzte Liste: pro SSID stärkster Zugang, automatische BSSID-Auswahl durch ESPHome.
  struct Entry{std::string ssid;int rssi;bool secured;};std::vector<Entry> entries;
  for(const auto &ap:results) {
    const std::string ssid(ap.get_ssid().c_str(),ap.get_ssid().size());if(ssid.empty())continue;
    auto found=std::find_if(entries.begin(),entries.end(),[&](const Entry &e){return e.ssid==ssid;});
    if(found!=entries.end()){if(ap.get_rssi()>found->rssi)*found={ssid,ap.get_rssi(),ap.get_with_auth()};}
    else if(entries.size()<32)entries.push_back({ssid,ap.get_rssi(),ap.get_with_auth()});
  }
  std::sort(entries.begin(),entries.end(),[](const Entry &a,const Entry &b){return a.rssi>b.rssi;});
  for(const auto &e:entries){auto *j=cJSON_CreateObject();cJSON_AddStringToObject(j,"ssid",e.ssid.c_str());cJSON_AddNumberToObject(j,"rssi_dbm",e.rssi);cJSON_AddBoolToObject(j,"secured",e.secured);cJSON_AddItemToArray(list,j);}
  char *data=cJSON_PrintUnformatted(root);scan_json_=data?data:"{}";cJSON_free(data);cJSON_Delete(root);
  // AP-only nach dem expliziten Scan wieder ohne STA-Suchbetrieb betreiben.
  // Mit Heimnetz stammt das Ergebnis aus dem normalen Wiederverbindungszyklus.
  if(!settings_.home_configured)set_timeout("scan_restore",750,[this](){restart_home_network_();});
}
}}

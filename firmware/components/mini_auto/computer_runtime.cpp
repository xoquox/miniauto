#include "mini_auto.h"
#include "esp_timer.h"
#include "cJSON.h"
namespace esphome { namespace mini_auto {
static void num(cJSON *j,const char *k,double n) {if(std::isfinite(n))cJSON_AddNumberToObject(j,k,n);else cJSON_AddNullToObject(j,k);}
void MiniAuto::load_computer_() {
  computer_preference_=global_preferences->make_preference<::mini_auto_core::ComputerRecord>(0x4d410601,true);
  ::mini_auto_core::ComputerRecord record;
  if(computer_preference_.load(&record) && ::mini_auto_core::valid_computer_record(record))computer_.restore(record);
  computer_saved_at_=esp_timer_get_time()/1000;
}
void MiniAuto::save_computer_(bool force) {
  const uint64_t now=esp_timer_get_time()/1000;
  if(!computer_dirty_ || (!force && now-computer_saved_at_<120000))return;
  if(computer_preference_.save(&computer_.record()) && global_preferences->sync()){computer_dirty_=false;computer_saved_at_=now;}
}
void MiniAuto::publish_computer_(uint64_t now) {
  const auto &r=computer_.record();const auto &t=r.trip;
  auto put=[](sensor::Sensor *s,double v){if(s)s->publish_state(v);};
  if(trip_status_) {
    const std::string state=computer_.state(now);
    std::string label=state=="active"?"Aktuelle Fahrt":state=="interrupted"?"Fahrt unterbrochen":state=="provisional_end"?"Letzte Fahrt; vorläufig beendet":"Noch keine Fahrt";
    if(t.incomplete)label+="; Daten unvollständig";
    trip_status_->publish_state(label);
  }
  put(trip_coverage_,t.duration_s>0?100*t.matched_s/t.duration_s:NAN);
  put(last_trip_km_,r.last.id[0]?r.last.distance_m/1000:NAN);
  put(last_trip_consumption_,computer_.average(r.last.matched_wh,r.last.matched_m));
  put(instant_consumption_,computer_.current_wh_km(now));
  put(trip_consumption_,computer_.average(t.matched_wh,t.matched_m));
  put(total_consumption_,computer_.average(r.total_wh,r.total_m));
  put(trip_km_,t.id[0]?t.distance_m/1000:NAN);put(trip_energy_,t.id[0]?t.discharge_wh:NAN);
  put(trip_duration_,t.id[0]?t.duration_s:NAN);put(total_km_,r.total_m/1000);
  put(park_energy_,r.parked_wh);put(charge_energy_,r.charge_wh);
}
std::string MiniAuto::computer_fields_(uint64_t now) {
  const auto &r=computer_.record();
  cJSON *root=cJSON_CreateObject(),*c=cJSON_AddObjectToObject(root,"computer");
  cJSON_AddNumberToObject(c,"version",1);cJSON_AddStringToObject(c,"state",computer_.state(now));
  num(c,"current_wh_km",computer_.current_wh_km(now));
  auto trip=[&](const char *name,const ::mini_auto_core::TripValues &t) {
    cJSON *j=cJSON_AddObjectToObject(c,name);const bool has=t.id[0];
    if(has)cJSON_AddStringToObject(j,"id",t.id);else cJSON_AddNullToObject(j,"id");
    cJSON_AddBoolToObject(j,"incomplete",t.incomplete);
    num(j,"distance_m",has?t.distance_m:NAN);num(j,"discharge_wh",has?t.discharge_wh:NAN);num(j,"charge_wh",has?t.charge_wh:NAN);
    num(j,"duration_s",has?t.duration_s:NAN);num(j,"matched_m",has?t.matched_m:NAN);num(j,"matched_s",has?t.matched_s:NAN);
    num(j,"average_wh_km",computer_.average(t.matched_wh,t.matched_m));
    num(j,"average_kmh",t.matched_s>=10?t.matched_m/t.matched_s*3.6:NAN);
  };
  trip("trip",r.trip);trip("last_trip",r.last);
  num(c,"total_matched_m",r.total_m);num(c,"total_average_wh_km",computer_.average(r.total_wh,r.total_m));
  num(c,"total_discharge_wh",r.total_wh);num(c,"parked_wh",r.parked_wh);num(c,"charge_wh",r.charge_wh);
  cJSON_AddBoolToObject(c,"unsaved",computer_dirty_);
  char *data=cJSON_PrintUnformatted(root);std::string s=data?data:"{}";cJSON_free(data);cJSON_Delete(root);
  return ","+s.substr(1,s.size()-2);
}
}}

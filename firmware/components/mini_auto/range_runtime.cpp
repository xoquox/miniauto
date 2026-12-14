#include "mini_auto.h"
#include "settings_json.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "cJSON.h"
#include <algorithm>
#include <cstring>

namespace esphome { namespace mini_auto {
static std::string json_string(cJSON *json) {
  char *data=cJSON_PrintUnformatted(json);std::string value=data?data:"{}";cJSON_free(data);return value;
}
static void number(cJSON *object,const char *key,double value) {
  if (std::isfinite(value)) cJSON_AddNumberToObject(object,key,value);else cJSON_AddNullToObject(object,key);
}
void MiniAuto::load_range_() {
  range_preference_=global_preferences->make_preference<::mini_auto_core::RangeRecord>(0x4d410501,true);
  ::mini_auto_core::RangeRecord saved;
  if (range_preference_.load(&saved) && ::mini_auto_core::valid_range_record(saved)) range_engine_.configure(saved);
  range_saved_at_=esp_timer_get_time()/1000;
}
void MiniAuto::save_range_(bool force) {
  const uint64_t now=esp_timer_get_time()/1000;
  if (!range_dirty_ || (!force && now-range_saved_at_<600000)) return;
  if (range_preference_.save(&range_engine_.record()) && global_preferences->sync()) {range_dirty_=false;range_saved_at_=now;}
}
void MiniAuto::apply_range_pending_() {
  bool begin=false,radio=false,changed=false;
  ::mini_auto_core::RadioSample sample;uint64_t received=0;
  {
    std::lock_guard<std::mutex> guard(mutex_);
    if (range_pending_) {
      if (updating_.load()) {range_pending_=false;apply_status_="Änderung verworfen: Update läuft";}
      else {
        auto next=range_engine_.record();
        if (range_reset_ || pending_range_.reference_km!=next.config.reference_km || pending_range_.basis!=next.config.basis) next.learned={};
        next.config=pending_range_;
        if (range_preference_.save(&next) && global_preferences->sync()) {
          range_engine_.configure(next);range_dirty_=false;range_saved_at_=esp_timer_get_time()/1000;
          apply_status_="Reichweitenmodell gespeichert";changed=true;
        } else apply_status_="Reichweitenmodell konnte nicht gespeichert werden";
        range_pending_=false;
      }
    }
    begin=radio_begin_pending_;radio_begin_pending_=false;
    radio=radio_pending_;radio_pending_=false;
    if (radio) {sample=pending_radio_;received=radio_queued_at_;}
  }
  if (begin) {computer_.begin_session();range_engine_.begin_session();radio_result_="Fahrtsitzung bereit";}
  if (radio && !updating_.load()) {
    const auto result=range_engine_.radio(sample,received);
    if(result==::mini_auto_core::RadioResult::ACCEPTED && computer_.radio(sample,received))computer_dirty_=true;
    radio_result_=result==::mini_auto_core::RadioResult::ACCEPTED ? (sample.gps_valid?"Fahrtmeldung angenommen":"Radio verbunden; GPS ungültig") :
      result==::mini_auto_core::RadioResult::DUPLICATE?"Doppelte Fahrtmeldung ignoriert":"Unplausible Fahrtmeldung verworfen";
  }
  if (changed) snapshot_();
}
void MiniAuto::range_request_(AsyncWebServerRequest *req) {
  ::mini_auto_core::RangeConfig next;bool reset=false;std::string error;
  if (!::mini_auto_core::parse_range_json(body_,next,reset,error)) {
    cJSON *out=cJSON_CreateObject();cJSON_AddStringToObject(out,"error",error.c_str());reply_(req,400,"application/json",json_string(out));cJSON_Delete(out);return;
  }
  pending_range_=next;range_reset_=reset;range_pending_=true;last_save_ms_=esp_timer_get_time()/1000;apply_status_="Reichweitenmodell wird gespeichert";
  reply_(req,202,"application/json","{\"accepted\":true}");
}
void MiniAuto::radio_request_(AsyncWebServerRequest *req,bool begin) {
  auto fail=[&](int code,const char *error){cJSON *out=cJSON_CreateObject();cJSON_AddStringToObject(out,"error",error);reply_(req,code,"application/json",json_string(out));cJSON_Delete(out);};
  if (!csrf_ok_(req)) {fail(403,"Sitzung abgelaufen");return;}
  if (updating_.load()) {fail(409,"Firmware-Update läuft");return;}
  if (req->contentLength()>1024) {fail(413,"Fahrtmeldung zu groß");return;}
  auto type=req->get_header("Content-Type");
  if (!type || type->find("application/json")!=0 || body_invalid_ || body_request_!=req || body_.size()!=req->contentLength()) {fail(400,"Ungültige Fahrtanfrage");return;}
  std::lock_guard<std::mutex> guard(mutex_);
  if (access_restart_) {fail(409,"Neustart folgt");return;}
  const uint64_t now=esp_timer_get_time()/1000;
  if (begin) {
    std::string id,error;if (!::mini_auto_core::parse_radio_session_json(body_,id,error)) {fail(400,error.c_str());return;}
    if (id!=radio_session_request_ || radio_session_.empty()) {
      if (radio_session_at_ && now-radio_session_at_<5000) {fail(429,"Sitzungswechsel zu schnell");return;}
      char token[33];snprintf(token,sizeof(token),"%08lx%08lx%08lx%08lx",(unsigned long)esp_random(),(unsigned long)esp_random(),(unsigned long)esp_random(),(unsigned long)esp_random());
      radio_session_=token;radio_session_request_=id;radio_session_at_=now;radio_begin_pending_=true;radio_pending_=false;
    }
    cJSON *out=cJSON_CreateObject();cJSON_AddStringToObject(out,"session_id",radio_session_.c_str());cJSON_AddStringToObject(out,"boot_id",boot_id_.c_str());
    reply_(req,200,"application/json",json_string(out));cJSON_Delete(out);return;
  }
  const auto token=req->get_header("X-MiniAuto-Radio-Session");
  if (!token || radio_session_.empty() || *token!=radio_session_) {fail(403,"Fahrtsitzung abgelaufen");return;}
  ::mini_auto_core::RadioSample sample;std::string boot,error;
  if (!::mini_auto_core::parse_radio_json(body_,sample,boot,error)) {fail(400,error.c_str());return;}
  if (boot!=boot_id_) {fail(409,"Gerät wurde neu gestartet");return;}
  if (radio_pending_ || (radio_queue_rate_at_ && now-radio_queue_rate_at_<300)) {fail(429,"Fahrtmeldungen zu schnell");return;}
  pending_radio_=sample;radio_queued_at_=now;radio_queue_rate_at_=now;radio_pending_=true;
  reply_(req,202,"application/json","{\"accepted\":true}");
}
void MiniAuto::publish_range_(double soc,bool fresh,uint64_t now) {
  const auto &record=range_engine_.record();const auto km=range_engine_.estimate(soc,fresh);
  if (range_km_) range_km_->publish_state(km);
  if (range_valid_) range_valid_->publish_state(std::isfinite(km));
  if (learned_consumption_) learned_consumption_->publish_state(record.learned.windows ? record.learned.wh_km : NAN);
  if (learning_windows_) learning_windows_->publish_state(record.learned.windows);
  if (radio_connected_) radio_connected_->publish_state(range_engine_.radio_fresh(now));
  if (radio_distance_) radio_distance_->publish_state(range_engine_.gps_fresh(now)?range_engine_.trip_distance_m()/1000:NAN);
  if (range_basis_) {
    const char *label=!record.config.reference_km?"Noch nicht eingerichtet":!record.config.enabled?"Deaktiviert":
      !fresh || !std::isfinite(soc)?"Keine frischen Batteriedaten":record.learned.windows?(record.learned.windows<3?"Anlernphase; geringe Datenbasis":"Angelernt; Schätzung"):
      record.config.basis?"Eigener Startwert; Schätzung":"Herstellerangabe; ungeprüfter Startwert";
    range_basis_->publish_state(label);
  }
}
std::string MiniAuto::range_fields_(double soc,bool fresh,uint64_t age,uint64_t now) {
  const auto &record=range_engine_.record();const double km=range_engine_.estimate(soc,fresh);
  cJSON *root=cJSON_CreateObject(),*range=cJSON_AddObjectToObject(root,"range");
  cJSON_AddNumberToObject(range,"model_version",1);number(range,"estimated_km",km);cJSON_AddBoolToObject(range,"valid",std::isfinite(km));
  const char *state=!record.config.reference_km?"not_configured":!record.config.enabled?"disabled":std::isfinite(km)?"estimated":"battery_unavailable";
  cJSON_AddStringToObject(range,"state",state);cJSON_AddStringToObject(range,"basis",range_engine_.basis());
  number(range,"age_ms",have_sample_?static_cast<double>(age):NAN);
  cJSON_AddNumberToObject(range,"full_range_km",range_engine_.full_range_km());cJSON_AddNumberToObject(range,"reserve_km",record.config.reserve_km);
  cJSON_AddNumberToObject(range,"learned_windows",record.learned.windows);number(range,"learned_wh_km",record.learned.windows?record.learned.wh_km:NAN);
  cJSON *radio=cJSON_AddObjectToObject(root,"radio");cJSON_AddBoolToObject(radio,"connected",range_engine_.radio_fresh(now));cJSON_AddBoolToObject(radio,"gps_valid",range_engine_.gps_fresh(now));
  number(radio,"distance_m",range_engine_.gps_fresh(now)?range_engine_.trip_distance_m():NAN);number(radio,"age_ms",range_engine_.radio_age(now)==UINT64_MAX?NAN:static_cast<double>(range_engine_.radio_age(now)));
  auto result=json_string(root);cJSON_Delete(root);
  return ","+result.substr(1,result.size()-2);
}
}} // namespace esphome::mini_auto

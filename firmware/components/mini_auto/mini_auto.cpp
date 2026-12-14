#include "mini_auto.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include "esp_mac.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "esphome/core/application.h"
#include "esphome/components/wifi/wifi_component.h"
#include <cmath>
#include <algorithm>

namespace esphome { namespace mini_auto {
static const char *const TAG = "mini_auto";
void MiniAuto::setup() {
  uint8_t mac[6]{};
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  char id[65];
  snprintf(id, sizeof(id), "mini_auto_%02x%02x%02x%02x%02x%02x", mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
  device_id_ = id;
  snprintf(id, sizeof(id), "%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random());
  boot_id_ = id;
  snprintf(id, sizeof(id), "%08lx%08lx%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random(),
           (unsigned long)esp_random(), (unsigned long)esp_random());
  csrf_ = id;
  preference_ = global_preferences->make_preference<::mini_auto_core::Settings>(0x4d410201, true);
  ::mini_auto_core::Settings saved;
  if (preference_.load(&saved) && ::mini_auto_core::valid_settings(saved)) settings_ = saved;
  load_access_();
  set_home_network_();
  load_mqtt_();
  load_range_();
  load_computer_();
  wifi::global_wifi_component->add_scan_results_listener(this);
  requested_at_ = millis() - settings_.poll_ms;
  snapshot_();
  auto *base = web_server_base::global_web_server_base;
  if (base == nullptr) { mark_failed(); return; }
  // Ein HTTP-Listener für Wartungsseite, Web-OTA und App-API.
  base->add_handler(this);
  base->add_handler_without_auth(&public_api_);  // Nur freigegebene lesende App-Endpunkte.
  base->init();
  server_active_ = true;
  ESP_LOGI(TAG, "Wartungsseite bereit; Relais bleibt gesperrt");
}

void MiniAuto::on_shutdown() {
  save_range_(true);
  save_computer_(true);
  if (server_active_) {
    web_server_base::global_web_server_base->deinit();
    server_active_ = false;
  }
}

void MiniAuto::set_home_network_() {
  auto *network = wifi::global_wifi_component;
  if (!settings_.home_configured) {
    // Im Einrichtungsmodus kein nicht vorhandenes Platzhalter-WLAN suchen.
    // Der dauerhafte AP bleibt über ESPHomes eigenen Lifecycle aktiv.
    network->clear_sta();
  } else {
    wifi::WiFiAP sta;
    sta.set_ssid(settings_.home_ssid);
    sta.set_password(settings_.home_password);
    network->set_sta(sta);
  }
  // set_sta() aktualisiert nur Zugangsdaten. Aus AP-only bzw. einer bestehenden
  // Verbindung startet erst der öffentliche Disable-/Enable-Zyklus neu.
  // Zur Laufzeit die HTTP-Speicherantwort vor dem Funkwechsel ausliefern.
  auto restart = [this]() { restart_home_network_(); };
  if (server_active_) set_timeout("home_reconnect", 500, restart);
  else restart();
}

void MiniAuto::restart_home_network_() {
  if (updating_.load()) {
    set_timeout("home_reconnect", 1000, [this]() { restart_home_network_(); });
    return;
  }
  auto *network = wifi::global_wifi_component;
  network->disable();
  network->enable();
}

void MiniAuto::invalidate_() {
  range_engine_.gap();
  computer_.gap();
  waiting_ = have_sample_ = have_settings_ = false;
  framer_.reset(); capacity_ah_ = 0;
  requested_at_ = millis() - settings_.poll_ms;
}

void MiniAuto::load_access_() {
  access_preference_ = global_preferences->make_preference<::mini_auto_core::AccessSettings>(0x4d410301, true);
  ::mini_auto_core::AccessSettings saved;
  if (!access_preference_.load(&saved) || !::mini_auto_core::valid_access(saved)) return;
  access_ = saved;
  if (access_.web_password[0]) web_server_base::global_web_server_base->set_auth_password(access_.web_password);
  if (access_.ap_password[0]) {
    auto *network = wifi::global_wifi_component;
    auto ap = network->get_ap();
    ap.set_password(access_.ap_password);
    network->set_ap(ap);
    // set_home_network_ übernimmt anschließend den gemeinsamen WLAN-Neustart.
  }
}

void MiniAuto::restart_for_access_() {
  if (updating_.load()) {
    set_timeout("access_restart", 1000, [this]() { restart_for_access_(); });
    return;
  }
  App.safe_reboot();
}

void MiniAuto::load_mqtt_() {
  mqtt_preference_=global_preferences->make_preference<::mini_auto_core::MqttSettings>(0x4d410401,true);
  ::mini_auto_core::MqttSettings saved;
  if (mqtt_preference_.load(&saved) && ::mini_auto_core::valid_mqtt(saved)) mqtt_settings_=saved;
  auto *client=mqtt::global_mqtt_client;
  client->set_enable_on_boot(mqtt_settings_.enabled);
  if (!mqtt_settings_.enabled) return;
  client->set_broker_address(mqtt_settings_.host);client->set_broker_port(mqtt_settings_.port);
  client->set_username(mqtt_settings_.username);client->set_password(mqtt_settings_.password);
}

void MiniAuto::apply_pending_() {
  bool changed = false;
  {
    std::lock_guard<std::mutex> guard(mutex_);
    if (mqtt_pending_) {
      if (updating_.load()) {mqtt_pending_=false;apply_status_="Änderung verworfen: Update läuft";return;}
      const bool saved=mqtt_preference_.save(&pending_mqtt_) && global_preferences->sync();
      std::memset(pending_mqtt_.password,0,sizeof(pending_mqtt_.password));mqtt_pending_=false;
      apply_status_=saved ? "MQTT gespeichert; Neustart folgt" : "MQTT-Speichern fehlgeschlagen";
      if (saved) {access_restart_=true;set_timeout("mqtt_restart",1500,[this]() {restart_for_access_();});}
      return;
    }
    if (access_pending_) {
      if (updating_.load()) { access_pending_ = false; apply_status_ = "Änderung verworfen: Update läuft"; return; }
      const bool saved = access_preference_.save(&pending_access_) && global_preferences->sync();
      std::memset(pending_access_.ap_password, 0, sizeof(pending_access_.ap_password));
      std::memset(pending_access_.web_password, 0, sizeof(pending_access_.web_password));
      access_pending_ = false;
      apply_status_ = saved ? "Kennwörter gespeichert; Neustart folgt" : "Speichern fehlgeschlagen; bisherige Kennwörter bleiben aktiv";
      if (saved) {
        access_restart_ = true;
        set_timeout("access_restart", 1500, [this]() { restart_for_access_(); });
      }
      return;
    }
    if (!pending_) return;
    if (updating_.load()) { pending_ = false; apply_status_ = "Änderung verworfen: Update läuft"; return; }
    if (!preference_.save(&pending_settings_) || !global_preferences->sync()) {
      pending_ = false; apply_status_ = "Speichern fehlgeschlagen; bisherige Werte bleiben aktiv"; return;
    }
    changed = std::strcmp(settings_.home_ssid, pending_settings_.home_ssid) != 0 ||
              std::strcmp(settings_.home_password, pending_settings_.home_password) != 0;
    settings_ = pending_settings_;
    std::fill(std::begin(pending_settings_.home_password), std::end(pending_settings_.home_password), 0);
    pending_ = false; apply_status_ = "Gespeichert";
  }
  invalidate_();
  if (changed) set_home_network_();
  snapshot_();
}

void MiniAuto::on_ota_state(ota::OTAState state, float progress, uint8_t error) {
  ota_state_ = state; ota_progress_ = progress; ota_error_ = error;
  updating_.store(state == ota::OTA_STARTED || state == ota::OTA_IN_PROGRESS || state == ota::OTA_COMPLETED);
  if (state == ota::OTA_STARTED || state == ota::OTA_ABORT || state == ota::OTA_ERROR) invalidate_();
  snapshot_();
}

void MiniAuto::loop() {
  apply_scan_();
  apply_range_pending_();
  apply_pending_();
  const uint32_t now = millis();
  const uint64_t monotonic_ms = esp_timer_get_time()/1000;
  if (waiting_ && now - requested_at_ >= 800) { waiting_ = false; framer_.reset(); ++timeout_count_; }
  // Begrenzte Arbeit je loop; kein Warten auf serielle Daten.
  for (unsigned budget=0; budget<512 && available(); ++budget) {
    uint8_t byte;
    if (!read_byte(&byte)) break;
    ++rx_bytes_;
    for (const auto &line : framer_.feed(&byte, 1)) {
      last_frame_ = line;
      ::mini_auto_core::Frame frame;
      if (!::mini_auto_core::parse_frame(line, settings_.address, frame)) { ++invalid_frames_; continue; }
      if (!waiting_ || frame.command != expected_ || !settings_.enabled || updating_.load()) continue;
      if (frame.command == 51) {
        capacity_ah_ = frame.values[8]/10.0;
        have_settings_ = true;
        settings_at_ = monotonic_ms;
      } else {
        ::mini_auto_core::Reading decoded;
        if (!::mini_auto_core::decode(frame, settings_.forward_is_discharge, decoded)) continue;
        reading_ = decoded;
        sample_at_ = monotonic_ms;
        have_sample_ = true;
        ++sequence_;
        const double current_soc=capacity_ah_>0 && monotonic_ms-settings_at_<120000 ? reading_.remaining_ah*100/capacity_ah_ : NAN;
        computer_.battery(reading_.power_w,true,monotonic_ms);computer_dirty_=true;
        if (range_engine_.battery(reading_.power_w,current_soc,true,monotonic_ms)) range_dirty_=true;
      }
      waiting_ = false;
    }
  }
  if (settings_.enabled && !updating_.load() && !waiting_ && now - requested_at_ >= settings_.poll_ms) {
    expected_ = (!have_settings_ || now-settings_attempted_at_ >= 60000) ? 51 : 50;
    // Bei ausbleibendem r51 dürfen Messabfragen nicht verhungern.
    if (expected_ == 51) { have_settings_ = true; settings_attempted_at_ = now; }
    const auto request = ::mini_auto_core::read_request(expected_, settings_.address);
    framer_.reset();
    write_str(request.c_str());
    requested_at_ = now;
    waiting_ = true;
  }
  if (now - published_at_ >= 1000) {
    published_at_ = now;
    const auto age = monotonic_ms - sample_at_;
    const bool fresh = have_sample_ && settings_.enabled && !updating_.load() && age < std::max(uint32_t(5000), settings_.poll_ms*3);
    const double soc = capacity_ah_ > 0 && monotonic_ms-settings_at_ < 120000 ? reading_.remaining_ah*100/capacity_ah_ : NAN;
    auto publish = [](sensor::Sensor *sensor, double value) { if (sensor) sensor->publish_state(value); };
    publish(voltage_, fresh ? reading_.voltage_v : NAN);
    publish(current_, fresh ? reading_.current_a : NAN);
    publish(power_, fresh ? reading_.power_w : NAN);
    publish(temperature_, fresh ? reading_.temperature_c : NAN);
    publish(soc_, fresh && soc >= 0 && soc <= 100 ? soc : NAN);
    publish(data_age_, have_sample_ ? age/1000.0 : NAN);
    if (!fresh || age>2500) range_engine_.gap();
    if (!fresh || age>2500) computer_.battery(NAN,false,monotonic_ms);
    publish_computer_(monotonic_ms);
    save_computer_(false);
    publish_range_(soc,fresh,monotonic_ms);
    save_range_(false);
    if (fresh_) fresh_->publish_state(fresh);
    if (fresh) {
      if (reading_.current_a < -0.5) charging_state_ = true;
      if (reading_.current_a > -0.2) charging_state_ = false;
      if (charging_) charging_->publish_state(charging_state_);
    } else {
      charging_state_ = false;
      if (charging_) charging_->invalidate_state();
    }
    snapshot_();
  }
}

void MiniAuto::snapshot_() {
  const uint64_t now = esp_timer_get_time()/1000;
  const uint64_t age = now-sample_at_;
  const uint32_t stale = std::max(uint32_t(5000), settings_.poll_ms*3);
  const bool usable = have_sample_ && settings_.enabled && !updating_.load();
  const char *state = !usable ? "unavailable" : age >= stale*3 ? "disconnected" : age >= stale ? "stale" : "fresh";
  const double soc = capacity_ah_ > 0 && now-settings_at_ < 120000 ? reading_.remaining_ah*100/capacity_ah_ : NAN;
  auto number = [](double value) { char out[48]; if (std::isfinite(value)) snprintf(out,sizeof(out),"%.3f",value); else snprintf(out,sizeof(out),"null"); return std::string(out); };
  char prefix[384];
  snprintf(prefix,sizeof(prefix),"{\"schema_version\":1,\"device_id\":\"%s\",\"boot_id\":\"%s\",\"sequence\":%llu,\"uptime_ms\":%llu,\"demo\":false,", device_id_.c_str(),boot_id_.c_str(),(unsigned long long)sequence_,(unsigned long long)(esp_timer_get_time()/1000));
  const std::string info = std::string(prefix) + "\"firmware\":\"0.5.0\",\"capabilities\":[\"telemetry\",\"range_estimate\",\"radio_distance\"],\"tailgate_enabled\":false}";
  const auto &r = reading_;
  const std::string telemetry = std::string(prefix) + "\"ignition\":null,\"battery\":{\"source\":\"kg140f\",\"state\":\"" + state + "\",\"age_ms\":" + (usable ? std::to_string(age) : "null") +
    ",\"voltage_v\":" + number(usable ? r.voltage_v : NAN) + ",\"current_a\":" + number(usable ? r.current_a : NAN) + ",\"power_w\":" + number(usable ? r.power_w : NAN) + ",\"temperature_c\":" + number(usable ? r.temperature_c : NAN) + ",\"soc_percent\":" + number(usable && soc >= 0 && soc <= 100 ? soc : NAN) + "}" +
    range_fields_(soc,usable && age<stale,age,now) + computer_fields_(now) + "}";
  const auto status = maintenance_snapshot_(telemetry);
  std::lock_guard<std::mutex> guard(mutex_);
  status_json_ = status;
  info_json_ = info;
  telemetry_json_ = telemetry;
}
}}  // namespace esphome::mini_auto

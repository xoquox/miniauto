#include "mini_auto.h"
#include "web_assets.h"
#include "settings_json.h"
#include "esphome/components/wifi/wifi_component.h"
#include "esp_timer.h"
#include "esp_app_desc.h"
#include "esp_ota_ops.h"
#include "esp_heap_caps.h"
#include "esp_http_server.h"
#include "cJSON.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <set>

namespace esphome { namespace mini_auto {
static constexpr size_t MAX_BODY = 1024;
static std::string path_of(AsyncWebServerRequest *req) {
  char path[AsyncWebServerRequest::URL_BUF_SIZE];
  const auto ref = req->url_to(path);
  return std::string(ref.c_str(), ref.size());
}
static std::string json_text(cJSON *json) {
  char *data = cJSON_PrintUnformatted(json);
  std::string out = data ? data : "{}";
  cJSON_free(data);
  return out;
}
static void nullable_number(cJSON *json, const char *key, double value) {
  if (std::isfinite(value)) cJSON_AddNumberToObject(json, key, value);
  else cJSON_AddNullToObject(json, key);
}
void MiniAuto::reply_(AsyncWebServerRequest *req, int status, const char *type, const std::string &body) {
  auto *response = req->beginResponse(status, type, body);
  // ESPHome 2026.11.2 bildet nicht aufgeführte Statuscodes auf 500 ab.
  // Nach beginResponse über die öffentliche ESP-IDF-API berichtigen.
  const char *status_line = nullptr;
  switch (status) {
    case 202: status_line = "202 Accepted"; break;
    case 405: status_line = "405 Method Not Allowed"; break;
    case 413: status_line = "413 Payload Too Large"; break;
    case 415: status_line = "415 Unsupported Media Type"; break;
    case 429: status_line = "429 Too Many Requests"; break;
    case 501: status_line = "501 Not Implemented"; break;
  }
  if (status_line) httpd_resp_set_status(*req, status_line);
  response->addHeader("Cache-Control", "no-store");
  response->addHeader("X-Content-Type-Options", "nosniff");
  response->addHeader("Referrer-Policy", "no-referrer");
  response->addHeader("Access-Control-Allow-Origin", "null");
  response->addHeader("Content-Security-Policy", "default-src 'self'; script-src 'self'; style-src 'self'; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'self'");
  req->send(response);
}
bool PublicApi::canHandle(AsyncWebServerRequest *req) const {
  const auto path = path_of(req);
  return path == "/api/v1/info" || path == "/api/v1/telemetry" ||
         path == "/api/v1/commands/tailgate" || path == "/api/v1/trips";
}
void PublicApi::handleRequest(AsyncWebServerRequest *req) {
  const auto path = path_of(req);
  if (req->method() == HTTP_GET && (path == "/api/v1/info" || path == "/api/v1/telemetry")) {
    std::string copy;
    { std::lock_guard<std::mutex> guard(owner_->mutex_);
      copy = path == "/api/v1/info" ? owner_->info_json_ : owner_->telemetry_json_; }
    MiniAuto::reply_(req, 200, "application/json", copy);
    return;
  }
  const bool tailgate = path == "/api/v1/commands/tailgate";
  if (tailgate) {
    MiniAuto::reply_(req, 403, "application/json", "{\"error\":\"feature_disabled\",\"message\":\"Heckklappe gesperrt\"}");
  } else if (req->method() == HTTP_POST && path == "/api/v1/trips") {
    MiniAuto::reply_(req, 501, "application/json", "{\"error\":\"not_implemented\",\"message\":\"Fahrzeug-Schreibzugriff noch nicht freigegeben\"}");
  } else {
    MiniAuto::reply_(req, 405, "application/json", "{\"error\":\"method_not_allowed\"}");
  }
}
bool MiniAuto::canHandle(AsyncWebServerRequest *req) const {
  const auto path = path_of(req);
  return path == "/" || path == "/style.css" || path == "/app.js" ||
         path == "/maintenance/v1/wifi-scan" || path == "/maintenance/v1/status" || path == "/maintenance/v1/wifi" || path == "/maintenance/v1/settings" || path == "/maintenance/v1/access" || path == "/maintenance/v1/mqtt" || path == "/maintenance/v1/range" || path == "/api/v1/radio-session" || path == "/api/v1/radio-telemetry";
}
bool MiniAuto::csrf_ok_(AsyncWebServerRequest *req) const {
  char token[65]{};
  const auto length = req->get_header_to("X-MiniAuto-CSRF", token);
  return length == csrf_.size() && std::equal(csrf_.begin(), csrf_.end(), token);
}
void MiniAuto::handleBody(AsyncWebServerRequest *req, uint8_t *data, size_t len, size_t index, size_t total) {
  const auto path = path_of(req);
  if (path != "/maintenance/v1/wifi" && path != "/maintenance/v1/settings" && path != "/maintenance/v1/access" && path != "/maintenance/v1/mqtt" && path != "/maintenance/v1/range" && path != "/api/v1/radio-session" && path != "/api/v1/radio-telemetry") return;
  if (index == 0) {
    body_.clear(); body_request_ = req;
    body_invalid_ = total == 0 || total > MAX_BODY || !csrf_ok_(req) || updating_.load();
  }
  if (body_request_ != req || body_invalid_) return;
  if (index != body_.size() || len > MAX_BODY - body_.size()) { body_invalid_ = true; body_.clear(); return; }
  body_.append(reinterpret_cast<const char *>(data), len);
}
void MiniAuto::handleRequest(AsyncWebServerRequest *req) {
  const auto path = path_of(req);
  if(path=="/maintenance/v1/wifi-scan" && req->method()==HTTP_POST){scan_request_(req);return;}
  if ((path == "/api/v1/radio-session" || path == "/api/v1/radio-telemetry") && req->method()==HTTP_POST) {
    radio_request_(req,path=="/api/v1/radio-session");
    std::fill(body_.begin(),body_.end(),'\0');body_.clear();body_request_=nullptr;return;
  }
  if ((path == "/maintenance/v1/wifi" || path == "/maintenance/v1/settings" || path == "/maintenance/v1/access" || path == "/maintenance/v1/mqtt" || path == "/maintenance/v1/range") && req->method() == HTTP_POST) {
    settings_request_(req);
    std::fill(body_.begin(), body_.end(), '\0'); body_.clear(); body_request_ = nullptr;
    return;
  }
  if (req->method() != HTTP_GET) { reply_(req, 405, "application/json", "{\"error\":\"method_not_allowed\"}"); return; }
  if (path == "/") reply_(req, 200, "text/html; charset=utf-8", mini_auto_web::INDEX);
  else if (path == "/style.css") reply_(req, 200, "text/css; charset=utf-8", mini_auto_web::STYLE);
  else if (path == "/app.js") reply_(req, 200, "application/javascript; charset=utf-8", mini_auto_web::SCRIPT);
  else if (path == "/maintenance/v1/status") {
    std::string copy;
    { std::lock_guard<std::mutex> guard(mutex_); copy = status_json_; }
    reply_(req, 200, "application/json", copy);
  } else if(path=="/maintenance/v1/wifi-scan"){std::string copy;{std::lock_guard<std::mutex> guard(mutex_);copy=scan_json_;}reply_(req,200,"application/json",copy);}
  else reply_(req, 404, "application/json", "{\"error\":\"not_found\"}");
}
void MiniAuto::settings_request_(AsyncWebServerRequest *req) {
  auto fail = [&](int status, const char *message) {
    cJSON *out = cJSON_CreateObject(); cJSON_AddStringToObject(out, "error", message);
    reply_(req, status, "application/json", json_text(out)); cJSON_Delete(out);
  };
  if (!csrf_ok_(req)) { fail(403, "Sitzung abgelaufen. Seite neu laden."); return; }
  if (updating_.load()) { fail(409, "Firmware-Update läuft."); return; }
  if (req->contentLength() > MAX_BODY) { fail(413, "Einstellungen zu groß."); return; }
  auto type = req->get_header("Content-Type");
  if (!type.has_value() || type->find("application/json") != 0) { fail(415, "JSON erforderlich."); return; }
  if (body_invalid_ || body_request_ != req || body_.size() != req->contentLength()) { fail(400, "Unvollständige Anfrage."); return; }
  std::lock_guard<std::mutex> guard(mutex_);
  const uint64_t now = esp_timer_get_time()/1000;
  if (access_restart_) { fail(409, "Neustart für geänderte Zugangsdaten folgt."); return; }
  if (pending_ || access_pending_ || mqtt_pending_ || range_pending_ || (last_save_ms_ && now-last_save_ms_ < 5000)) { fail(429, "Bitte fünf Sekunden zwischen Änderungen warten."); return; }
  if (path_of(req)=="/maintenance/v1/range") {range_request_(req);return;}
  if (path_of(req) == "/maintenance/v1/mqtt") {
    ::mini_auto_core::MqttSettings next;
    std::string error;
    if (!::mini_auto_core::parse_mqtt_json(body_,mqtt_settings_,next,error)) {fail(400,error.c_str());return;}
    pending_mqtt_=next;mqtt_pending_=true;last_save_ms_=now;apply_status_="MQTT wird gespeichert";
    reply_(req,202,"application/json","{\"accepted\":true,\"restart\":true}");return;
  }
  if (path_of(req) == "/maintenance/v1/access") {
    ::mini_auto_core::AccessSettings next;
    std::string error;
    if (!::mini_auto_core::parse_access_json(body_, access_, next, error)) { fail(400, error.c_str()); return; }
    pending_access_ = next;
    access_pending_ = true; last_save_ms_ = now; apply_status_ = "Kennwörter werden gespeichert";
    reply_(req, 202, "application/json", "{\"accepted\":true,\"restart\":true}");
    return;
  }
  ::mini_auto_core::Settings next;
  std::string error;
  if (!(path_of(req)=="/maintenance/v1/wifi" ? ::mini_auto_core::parse_wifi_json(body_,settings_,next,error) : ::mini_auto_core::parse_settings_json(body_, settings_, next, error))) { fail(400, error.c_str()); return; }
  pending_settings_ = next;
  pending_ = true; last_save_ms_ = now; apply_status_ = "Wird gespeichert";
  reply_(req, 202, "application/json", "{\"accepted\":true}");
}
std::string MiniAuto::maintenance_snapshot_(const std::string &telemetry) {
  cJSON *status = cJSON_Parse(telemetry.c_str());
  if (!status) return "{}";
  cJSON_AddStringToObject(status,"firmware","0.5.0"); cJSON_AddStringToObject(status,"board_profile",board_profile_);
  cJSON_AddStringToObject(status,"ota_project",esp_app_get_description()->project_name);
  const auto *partition = esp_ota_get_next_update_partition(nullptr);
  cJSON_AddNumberToObject(status,"max_ota_bytes",partition ? partition->size : 0);
  cJSON_AddStringToObject(status,"csrf_token",csrf_.c_str());
  cJSON *config = cJSON_AddObjectToObject(status,"settings");
  cJSON_AddNumberToObject(config,"address",settings_.address); cJSON_AddNumberToObject(config,"poll_interval_ms",settings_.poll_ms);
  cJSON_AddBoolToObject(config,"meter_enabled",settings_.enabled);
  cJSON_AddBoolToObject(config,"forward_is_discharge",settings_.forward_is_discharge);
  cJSON_AddBoolToObject(config,"home_configured",settings_.home_configured);
  cJSON_AddStringToObject(config,"home_ssid",settings_.home_ssid);
  cJSON *mq=cJSON_AddObjectToObject(status,"mqtt");
  cJSON_AddBoolToObject(mq,"enabled",mqtt_settings_.enabled);
  cJSON_AddBoolToObject(mq,"connected",mqtt::global_mqtt_client->is_connected());
  cJSON_AddStringToObject(mq,"host",mqtt_settings_.host);cJSON_AddNumberToObject(mq,"port",mqtt_settings_.port);
  cJSON_AddStringToObject(mq,"username",mqtt_settings_.username);
  cJSON_AddBoolToObject(mq,"password_set",mqtt_settings_.password[0]!=0);
  const auto &record=range_engine_.record();cJSON *model=cJSON_AddObjectToObject(status,"range_settings");
  cJSON_AddNumberToObject(model,"schema_version",1);cJSON_AddBoolToObject(model,"enabled",record.config.enabled);cJSON_AddBoolToObject(model,"learning_enabled",record.config.learning_enabled);
  cJSON_AddNumberToObject(model,"reference_range_km",record.config.reference_km);cJSON_AddNumberToObject(model,"reserve_km",record.config.reserve_km);
  cJSON_AddStringToObject(model,"basis",record.config.basis?"own_start":"manufacturer");cJSON_AddNumberToObject(model,"learned_distance_km",record.learned.distance_km);
  cJSON_AddNumberToObject(model,"learning_window_m",range_engine_.window_distance_m());cJSON_AddBoolToObject(model,"learning_unsaved",range_dirty_);
  cJSON_AddStringToObject(status,"radio_status",radio_result_.c_str());
  cJSON *diag = cJSON_AddObjectToObject(status,"diagnostics");
  cJSON_AddNumberToObject(diag,"rx_bytes",rx_bytes_); cJSON_AddNumberToObject(diag,"invalid_frames",invalid_frames_);
  cJSON_AddNumberToObject(diag,"timeouts",timeout_count_); cJSON_AddNumberToObject(diag,"free_heap_bytes",heap_caps_get_free_size(MALLOC_CAP_8BIT));
  nullable_number(diag,"kg_capacity_ah",capacity_ah_ > 0 ? capacity_ah_ : NAN);
  cJSON_AddStringToObject(diag,"last_frame",last_frame_.c_str());
  auto *network = wifi::global_wifi_component;
  const bool connected = network->is_connected();
  cJSON_AddBoolToObject(diag,"home_connected",connected);
  char home_ip[network::IP_ADDRESS_BUFFER_SIZE]{};
  if (connected) network->get_ip_addresses()[0].str_to(home_ip);
  cJSON_AddStringToObject(diag,"home_ip",home_ip);
  nullable_number(diag,"rssi_dbm",connected ? network->wifi_rssi() : NAN);
  cJSON_AddBoolToObject(diag,"ap_active",network->is_ap_active());
  cJSON_AddStringToObject(diag,"ap_ip","192.168.50.1");
  cJSON_AddBoolToObject(status,"updating",updating_.load());
  cJSON_AddNumberToObject(status,"ota_state",ota_state_); cJSON_AddNumberToObject(status,"ota_progress",ota_progress_);
  cJSON_AddNumberToObject(status,"ota_error",ota_error_);
  { std::lock_guard<std::mutex> guard(mutex_); cJSON_AddStringToObject(status,"apply_status",apply_status_.c_str()); }
  const auto out = json_text(status); cJSON_Delete(status); return out;
}
}}  // namespace esphome::mini_auto

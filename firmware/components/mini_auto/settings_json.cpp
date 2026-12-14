#include "settings_json.h"
#include "cJSON.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <set>
namespace mini_auto_core {
static bool bounded_json(const std::string &body, std::string &error) {
  auto fail = [&](const char *message) { error = message; return false; };
  if (body.empty() || body.size() > 1024 || body.find('\0') != std::string::npos || body.find("\\u0000") != std::string::npos)
    return fail("Anfrage zu groß oder ungültiges Nullzeichen.");
  // Begrenzte Rekursion vor cJSON: der HTTP-Task hat einen kleinen Stack.
  unsigned depth = 0;
  bool quoted = false, escaped = false;
  for (char ch : body) {
    if (quoted) {
      if (escaped) escaped = false;
      else if (ch == '\\') escaped = true;
      else if (ch == '"') quoted = false;
    } else if (ch == '"') quoted = true;
    else if (ch == '[' || ch == '{') { if (++depth > 4) return fail("JSON zu tief verschachtelt."); }
    else if (ch == ']' || ch == '}') { if (depth == 0) return fail("Ungültiges JSON."); --depth; }
  }
  return true;
}
using JsonPtr=std::unique_ptr<cJSON,decltype(&cJSON_Delete)>;
static JsonPtr checked_object(const std::string &body,const std::set<std::string> &allowed,std::string &error) {
  if (!bounded_json(body,error)) return JsonPtr(nullptr,cJSON_Delete);
  JsonPtr json(cJSON_ParseWithLengthOpts(body.c_str(),body.size()+1,nullptr,true),cJSON_Delete);
  if (!json || !cJSON_IsObject(json.get())) {error="Ungültiges JSON-Objekt.";return JsonPtr(nullptr,cJSON_Delete);}
  std::set<std::string> seen;
  for (auto *item=json->child;item;item=item->next)
    if (!item->string || !allowed.count(item->string) || !seen.insert(item->string).second) {
      error="Unbekanntes oder doppeltes Feld.";return JsonPtr(nullptr,cJSON_Delete);
    }
  return json;
}
static bool numeric(cJSON *v,double low,double high,bool integer=false) {
  return cJSON_IsNumber(v) && std::isfinite(v->valuedouble) && v->valuedouble>=low && v->valuedouble<=high && (!integer || std::floor(v->valuedouble)==v->valuedouble);
}
static bool identifier(cJSON *v,size_t maximum) {
  if (!cJSON_IsString(v) || !v->valuestring[0] || std::strlen(v->valuestring)>maximum) return false;
  for (const char *p=v->valuestring;*p;++p)
    if (!((*p>='a'&&*p<='z') || (*p>='A'&&*p<='Z') || (*p>='0'&&*p<='9') || *p=='-' || *p=='_' || *p=='.' || *p==':')) return false;
  return true;
}
bool parse_range_json(const std::string &body,RangeConfig &result,bool &reset_learning,std::string &error) {
  auto json=checked_object(body,{"schema_version","enabled","learning_enabled","reference_range_km","reserve_km","basis","reset_learning"},error);
  if (!json) return false;
  auto field=[&](const char *key){return cJSON_GetObjectItemCaseSensitive(json.get(),key);};
  auto *enabled=field("enabled"), *learning=field("learning_enabled"), *reference=field("reference_range_km"), *reserve=field("reserve_km"), *basis=field("basis"), *reset=field("reset_learning");
  if (!numeric(field("schema_version"),1,1,true) || !cJSON_IsBool(enabled) || !cJSON_IsBool(learning) || !numeric(reference,0,1000) || !numeric(reserve,0,1000) || !cJSON_IsString(basis) || (reset && !cJSON_IsBool(reset))) {error="Ungültige Reichweitenparameter.";return false;}
  const std::string source=basis->valuestring;
  if (source!="manufacturer" && source!="own_start") {error="Unbekannte Berechnungsgrundlage.";return false;}
  RangeConfig next{};next.enabled=cJSON_IsTrue(enabled);next.learning_enabled=cJSON_IsTrue(learning);next.reference_km=reference->valuedouble;next.reserve_km=reserve->valuedouble;next.basis=source=="own_start";
  if (!valid_range_config(next)) {error="Reserve muss kleiner als die volle Referenzreichweite sein.";return false;}
  result=next;reset_learning=reset && cJSON_IsTrue(reset);error.clear();return true;
}
bool parse_radio_session_json(const std::string &body,std::string &request_id,std::string &error) {
  auto json=checked_object(body,{"schema_version","request_id"},error);if (!json) return false;
  auto *id=cJSON_GetObjectItemCaseSensitive(json.get(),"request_id");
  if (!numeric(cJSON_GetObjectItemCaseSensitive(json.get(),"schema_version"),1,1,true) || !identifier(id,64)) {error="Ungültige Sitzungsanfrage.";return false;}
  request_id=id->valuestring;error.clear();return true;
}
bool parse_radio_json(const std::string &body,RadioSample &result,std::string &server_boot_id,std::string &error) {
  auto json=checked_object(body,{"schema_version","server_boot_id","trip_id","sequence","distance_m","gps_valid","gps_age_ms","speed_mps","accuracy_m"},error);if (!json) return false;
  auto field=[&](const char *key){return cJSON_GetObjectItemCaseSensitive(json.get(),key);};
  auto *boot=field("server_boot_id"),*trip=field("trip_id"),*sequence=field("sequence"),*distance=field("distance_m"),*gps=field("gps_valid"),*age=field("gps_age_ms"),*speed=field("speed_mps"),*accuracy=field("accuracy_m");
  if (!numeric(field("schema_version"),1,1,true) || !identifier(boot,16) || std::strlen(boot->valuestring)!=16 || !identifier(trip,64) || !numeric(sequence,1,9007199254740991.0,true) || !numeric(distance,0,1000000000) || !cJSON_IsBool(gps)) {error="Ungültige Fahrtmeldung.";return false;}
  RadioSample next{};std::memcpy(next.trip_id,trip->valuestring,std::strlen(trip->valuestring));next.sequence=sequence->valuedouble;next.distance_m=distance->valuedouble;next.gps_valid=cJSON_IsTrue(gps);
  if (next.gps_valid) {
    if (!numeric(age,0,3000,true) || !numeric(speed,0,30) || !numeric(accuracy,0,25)) {error="GPS-Daten fehlen oder sind ungültig.";return false;}
    next.gps_age_ms=age->valueint;next.speed_mps=speed->valuedouble;next.accuracy_m=accuracy->valuedouble;
  } else {
    if ((!cJSON_IsNull(age) && !numeric(age,0,86400000,true)) || (!cJSON_IsNull(speed) && !numeric(speed,0,30)) || (!cJSON_IsNull(accuracy) && !numeric(accuracy,0,100000))) {error="Ungültige GPS-Fehlerkennzeichnung.";return false;}
  }
  result=next;server_boot_id=boot->valuestring;error.clear();return true;
}
bool parse_settings_json(const std::string &body, const Settings &current, Settings &result, std::string &error) {
  auto fail = [&](const char *message) { error = message; return false; };
  if (!bounded_json(body, error)) return false;
  const char *end = nullptr;
  std::unique_ptr<cJSON, decltype(&cJSON_Delete)> json(cJSON_ParseWithLengthOpts(body.c_str(), body.size()+1, &end, true), cJSON_Delete);
  if (!json || !cJSON_IsObject(json.get())) return fail("Ungültiges JSON.");
  std::set<std::string> seen;
  const std::set<std::string> allowed{"schema_version", "address", "poll_interval_ms", "meter_enabled", "forward_is_discharge", "home_ssid", "home_password"};
  for (auto *item = json->child; item; item = item->next)
    if (!item->string || !allowed.count(item->string) || !seen.insert(item->string).second) return fail("Unbekanntes oder doppeltes Feld.");
  auto field = [&](const char *key) { return cJSON_GetObjectItemCaseSensitive(json.get(), key); };
  auto number = [&](const char *key, int low, int high) {
    auto *v = field(key);
    return cJSON_IsNumber(v) && std::isfinite(v->valuedouble) && std::floor(v->valuedouble) == v->valuedouble && v->valuedouble >= low && v->valuedouble <= high;
  };
  if (!number("schema_version",1,1) || !number("address",1,99) || !number("poll_interval_ms",1000,10000) ||
      !cJSON_IsBool(field("meter_enabled")) || !cJSON_IsBool(field("forward_is_discharge")))
    return fail("Adresse, Intervall oder Schalter ungültig.");
  auto next = current;
  next.address = field("address")->valueint; next.poll_ms = field("poll_interval_ms")->valueint;
  next.enabled = cJSON_IsTrue(field("meter_enabled")); next.forward_is_discharge = cJSON_IsTrue(field("forward_is_discharge"));
  if (field("home_ssid") || field("home_password")) {
    auto *ssid = field("home_ssid"), *password = field("home_password");
    if (!cJSON_IsString(ssid) || !cJSON_IsString(password) || strlen(ssid->valuestring) < 1 || strlen(ssid->valuestring) > 32 ||
        strlen(password->valuestring) < 8 || strlen(password->valuestring) > 63)
      return fail("Heimnetz benötigt SSID (1–32 Byte) und WPA2-Kennwort (8–63 Zeichen).");
    std::fill(std::begin(next.home_ssid), std::end(next.home_ssid), 0);
    std::fill(std::begin(next.home_password), std::end(next.home_password), 0);
    std::strncpy(next.home_ssid, ssid->valuestring, 32); std::strncpy(next.home_password, password->valuestring, 63);
    next.home_configured = 1;
  }
  if (!valid_settings(next)) return fail("Einstellungen ungültig.");
  result = next; error.clear(); return true;
}
bool parse_wifi_json(const std::string &body,const Settings &current,Settings &result,std::string &error) {
  if(!bounded_json(body,error))return false;
  std::unique_ptr<cJSON,decltype(&cJSON_Delete)> json(cJSON_ParseWithLengthOpts(body.c_str(),body.size()+1,nullptr,true),cJSON_Delete);
  if(!json || !cJSON_IsObject(json.get())){error="Ungültiges WLAN-JSON";return false;}
  std::set<std::string> seen;
  for(auto *i=json->child;i;i=i->next)if(!i->string || (std::string(i->string)!="home_ssid" && std::string(i->string)!="home_password") || !seen.insert(i->string).second){error="Unbekanntes oder doppeltes WLAN-Feld";return false;}
  if(seen.size()!=2){error="WLAN-Name und Kennwort erforderlich";return false;}
  cJSON_AddNumberToObject(json.get(),"schema_version",1);cJSON_AddNumberToObject(json.get(),"address",current.address);
  cJSON_AddNumberToObject(json.get(),"poll_interval_ms",current.poll_ms);cJSON_AddBoolToObject(json.get(),"meter_enabled",current.enabled);cJSON_AddBoolToObject(json.get(),"forward_is_discharge",current.forward_is_discharge);
  char *data=cJSON_PrintUnformatted(json.get());const bool ok=data && parse_settings_json(data,current,result,error);cJSON_free(data);return ok;
}
bool parse_mqtt_json(const std::string &body, const MqttSettings &current, MqttSettings &result, std::string &error) {
  auto fail = [&](const char *message) { error=message; return false; };
  if (!bounded_json(body,error)) return false;
  std::unique_ptr<cJSON, decltype(&cJSON_Delete)> json(cJSON_ParseWithLengthOpts(body.c_str(),body.size()+1,nullptr,true),cJSON_Delete);
  if (!json || !cJSON_IsObject(json.get())) return fail("Ungültiges MQTT-JSON.");
  std::set<std::string> seen;
  const std::set<std::string> allowed{"enabled","host","port","username","password"};
  for (auto *item=json->child;item;item=item->next)
    if (!item->string || !allowed.count(item->string) || !seen.insert(item->string).second) return fail("Unbekanntes oder doppeltes MQTT-Feld.");
  auto field=[&](const char *key) {return cJSON_GetObjectItemCaseSensitive(json.get(),key);};
  auto *enabled=field("enabled"), *port=field("port"), *host=field("host"), *user=field("username"), *password=field("password");
  if (!cJSON_IsBool(enabled) || !cJSON_IsNumber(port) || !std::isfinite(port->valuedouble) || std::floor(port->valuedouble)!=port->valuedouble || port->valuedouble<1 || port->valuedouble>65535 || !cJSON_IsString(host) || std::strlen(host->valuestring)>128 || !cJSON_IsString(user) || std::strlen(user->valuestring)>64)
    return fail("MQTT-Adresse, Port, Benutzer oder Schalter ungültig.");
  auto next=current;next.enabled=cJSON_IsTrue(enabled);next.port=port->valueint;
  std::memset(next.host,0,sizeof(next.host));std::memcpy(next.host,host->valuestring,std::strlen(host->valuestring));
  std::memset(next.username,0,sizeof(next.username));std::memcpy(next.username,user->valuestring,std::strlen(user->valuestring));
  if (password) {
    if (!cJSON_IsString(password) || std::strlen(password->valuestring)>128) return fail("MQTT-Kennwort zu lang oder ungültig.");
    std::memset(next.password,0,sizeof(next.password));std::memcpy(next.password,password->valuestring,std::strlen(password->valuestring));
  }
  if (!valid_mqtt(next)) return fail("MQTT benötigt einen Hostnamen oder eine IPv4-Adresse ohne URL/Port und gültige Zugangsdaten.");
  result=next;error.clear();return true;
}
bool parse_access_json(const std::string &body, const AccessSettings &current, AccessSettings &result, std::string &error) {
  auto fail = [&](const char *message) { error = message; return false; };
  if (!bounded_json(body, error)) return false;
  std::unique_ptr<cJSON, decltype(&cJSON_Delete)> json(cJSON_ParseWithLengthOpts(body.c_str(), body.size()+1, nullptr, true), cJSON_Delete);
  if (!json || !cJSON_IsObject(json.get()) || !json->child) return fail("Mindestens ein neues Kennwort eingeben.");
  auto next = current;
  std::set<std::string> seen;
  for (auto *item = json->child; item; item = item->next) {
    if (!item->string || !seen.insert(item->string).second) return fail("Doppeltes Feld.");
    const std::string key = item->string;
    if ((key != "ap_password" && key != "web_password") || !cJSON_IsString(item)) return fail("Ungültiges Kennwortfeld.");
    const auto length = std::strlen(item->valuestring);
    const size_t maximum = key == "ap_password" ? 63 : 64;
    if (length < 8 || length > maximum) return fail("Kennwort benötigt 8 bis 63 Zeichen (Web: 64), gemessen in UTF-8-Bytes.");
    auto *target = key == "ap_password" ? next.ap_password : next.web_password;
    std::memset(target, 0, maximum+1);
    std::memcpy(target, item->valuestring, length);
  }
  if (!valid_access(next)) return fail("Kennwort enthält ungültige Steuerzeichen.");
  result = next; error.clear(); return true;
}
}

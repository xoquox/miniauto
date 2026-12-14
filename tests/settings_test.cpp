#include "firmware/components/mini_auto/settings_json.h"
#include <cassert>
#include <cstring>
#include <iostream>

int main() {
  using namespace mini_auto_core;
  Settings before{}, after{};
  assert(valid_settings(before) && !before.enabled);
  const std::string valid = R"({"schema_version":1,"address":2,"poll_interval_ms":2000,"meter_enabled":true,"forward_is_discharge":false})";
  std::string error;
  assert(parse_settings_json(valid,before,after,error));
  assert(after.enabled && !after.forward_is_discharge && after.address==2 && after.poll_ms==2000);
  for (const auto &bad : {
      R"({"schema_version":2,"address":2,"poll_interval_ms":1000,"meter_enabled":true,"forward_is_discharge":true})",
      R"({"schema_version":1,"address":0,"poll_interval_ms":1000,"meter_enabled":true,"forward_is_discharge":true})",
      R"({"schema_version":1,"address":1.5,"poll_interval_ms":1000,"meter_enabled":true,"forward_is_discharge":true})",
      R"({"schema_version":1,"address":1,"poll_interval_ms":999,"meter_enabled":true,"forward_is_discharge":true})",
      R"({"schema_version":1,"address":1,"address":2,"poll_interval_ms":1000,"meter_enabled":true,"forward_is_discharge":true})",
      R"({"schema_version":1,"address":1,"poll_interval_ms":1000,"meter_enabled":"true","forward_is_discharge":true})",
      R"({"schema_version":1,"address":1,"poll_interval_ms":1000,"meter_enabled":true,"forward_is_discharge":true,"relay":true})",
      R"({"schema_version":1,"address":1,"poll_interval_ms":1000,"meter_enabled":true,"forward_is_discharge":true,"home_ssid":"Test"})",
      "{} trailing", "[]", "null", "{", "{\"x\":NaN}"}) {
    auto old=after;
    assert(!parse_settings_json(bad,before,after,error));
    assert(std::memcmp(&old,&after,sizeof(after))==0); // Fehler dürfen keinen Teilstand anwenden.
  }
  assert(!parse_settings_json(std::string(1025,' '),before,after,error));
  assert(!parse_settings_json("{\"x\":[[[[[[[[0]]]]]]]]}",before,after,error));
  const auto wifi=valid.substr(0,valid.size()-1)+R"(,"home_ssid":"Pruefnetz","home_password":"NurTestwerte123"})";
  assert(parse_settings_json(wifi,before,after,error));
  assert(after.home_configured && std::strcmp(after.home_ssid,"Pruefnetz")==0);
  Settings kept;
  assert(parse_settings_json(valid,after,kept,error));
  assert(std::strcmp(kept.home_password,after.home_password)==0);
  auto corrupt=kept; corrupt.version=2; assert(!valid_settings(corrupt));
  corrupt=kept; std::memset(corrupt.home_password,'x',sizeof(corrupt.home_password)); assert(!valid_settings(corrupt));
  std::cout << "Wartungseinstellungen: Grenzen, Typen, Duplikate, Nullzustand, Teilfehler und Erhalt der WLAN-Daten geprüft\n";
  AccessSettings access{}, changed{};
  assert(parse_access_json(R"({"ap_password":"Testpasswort1","web_password":"Testpasswort2"})",access,changed,error));
  assert(std::strcmp(changed.ap_password,"Testpasswort1")==0);
  AccessSettings kept_access{};
  assert(parse_access_json(R"({"web_password":"AnderesPasswort3"})",changed,kept_access,error));
  assert(std::strcmp(kept_access.ap_password,changed.ap_password)==0);
  for (const auto &bad : {"{}", "null", "{\"x\":[[[[[0]]]]]}", R"({"ap_password":"kurz"})", R"({"ap_password":12345678})", R"({"web_password":"Testpasswort1","web_password":"Testpasswort2"})", R"({"web_password":"Test\npasswort1"})", R"({"web_password":"Test\u0000passwort1"})", R"({"unbekannt":"Testpasswort1"})"}) {
    auto old=kept_access;
    assert(!parse_access_json(bad,changed,kept_access,error));
    assert(std::memcmp(&old,&kept_access,sizeof(old))==0);
  }
  assert(!parse_access_json("{\"ap_password\":\""+std::string(64,'x')+"\"}",access,changed,error));
  assert(parse_access_json("{\"ap_password\":\""+std::string(63,'x')+"\",\"web_password\":\""+std::string(64,'x')+"\"}",access,changed,error));
  std::cout << "Zugangsdaten: Grenzen, Duplikate, Steuerzeichen, Teiländerung und atomare Ablehnung geprüft\n";
  MqttSettings mq{},mq_after{};
  const std::string mq_valid=R"({"enabled":true,"host":"192.0.2.10","port":1883,"username":"test"})";
  assert(parse_mqtt_json(mq_valid,mq,mq_after,error));
  assert(mq_after.enabled && mq_after.port==1883 && std::strcmp(mq_after.host,"192.0.2.10")==0);
  const auto with_password=mq_valid.substr(0,mq_valid.size()-1)+R"(,"password":"Testpasswort1"})";
  assert(parse_mqtt_json(with_password,mq,mq_after,error));
  MqttSettings mq_kept{};assert(parse_mqtt_json(mq_valid,mq_after,mq_kept,error));
  assert(std::strcmp(mq_kept.password,"Testpasswort1")==0);
  const auto clear=mq_valid.substr(0,mq_valid.size()-1)+R"(,"password":""})";
  assert(parse_mqtt_json(clear,mq_kept,mq_after,error) && !mq_after.password[0]);
  for (const auto &bad : {R"({"enabled":true,"host":"http://test","port":1883,"username":""})",R"({"enabled":true,"host":"","port":1883,"username":""})",R"({"enabled":true,"host":"test","port":0,"username":""})",R"({"enabled":true,"host":"test","port":1883.5,"username":""})",R"({"enabled":true,"host":"test","port":1883,"username":"","password":"Test\npass"})",R"({"enabled":true,"host":"test","port":1883,"port":1884,"username":""})"}) {
    auto old=mq_after;assert(!parse_mqtt_json(bad,mq,mq_after,error));assert(std::memcmp(&old,&mq_after,sizeof(old))==0);
  }
  std::cout << "MQTT: Typen, Host, Port, atomare Fehler und Kennworterhalt/-löschung geprüft\n";
  RangeConfig range{};bool reset=false;
  assert(parse_range_json(R"({"schema_version":1,"enabled":true,"learning_enabled":true,"reference_range_km":80,"reserve_km":8,"basis":"manufacturer"})",range,reset,error));
  assert(range.reference_km==80 && range.reserve_km==8 && !reset);
  assert(!parse_range_json(R"({"schema_version":1,"enabled":true,"learning_enabled":true,"reference_range_km":80,"reserve_km":80,"basis":"manufacturer"})",range,reset,error));
  RadioSample report{};std::string boot,id;
  assert(parse_radio_session_json(R"({"schema_version":1,"request_id":"test-session"})",id,error));
  const std::string gps=R"({"schema_version":1,"server_boot_id":"1234567890abcdef","trip_id":"test-trip","sequence":1,"distance_m":0,"gps_valid":false,"gps_age_ms":null,"speed_mps":null,"accuracy_m":null})";
  assert(parse_radio_json(gps,report,boot,error));assert(!report.gps_valid && report.sequence==1);
  assert(!parse_radio_json(R"({"schema_version":1,"server_boot_id":"1234567890abcdef","trip_id":"test-trip","sequence":1,"distance_m":0,"gps_valid":true,"gps_age_ms":4000,"speed_mps":10,"accuracy_m":3})",report,boot,error));
  assert(!parse_radio_json(gps.substr(0,gps.size()-1)+R"(,"latitude":48})",report,boot,error));
  std::cout << "Reichweite/Fahrtprotokoll: Startparameter, Reserve, GPS-Alter, Nullzustand und Koordinaten-Ablehnung geprüft\n";
  Settings wifi_result{};
  assert(parse_wifi_json(R"({"home_ssid":"Testnetz","home_password":"Testpasswort1"})",before,wifi_result,error));
  assert(wifi_result.address==before.address && wifi_result.poll_ms==before.poll_ms && wifi_result.enabled==before.enabled);
  for(const auto &bad:{R"({"home_ssid":"Test","home_password":"kurz"})",R"({"home_ssid":"Test","home_password":"Testpasswort1","meter_enabled":false})",R"({"home_ssid":"Test","home_ssid":"Doppelt","home_password":"Testpasswort1"})"}) {
    auto kept=wifi_result;assert(!parse_wifi_json(bad,before,wifi_result,error));assert(std::memcmp(&kept,&wifi_result,sizeof(kept))==0);
  }
  std::cout<<"WLAN-Teiländerung: Messkonfiguration erhalten, fehlerhafte Felder atomar abgewiesen\n";

}

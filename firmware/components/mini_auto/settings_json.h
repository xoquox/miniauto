#pragma once
#include "settings.h"
#include <string>
namespace mini_auto_core {
bool parse_wifi_json(const std::string &body,const Settings &current,Settings &result,std::string &error);
bool parse_settings_json(const std::string &body, const Settings &current, Settings &result, std::string &error);
bool parse_access_json(const std::string &body, const AccessSettings &current, AccessSettings &result, std::string &error);
bool parse_mqtt_json(const std::string &body, const MqttSettings &current, MqttSettings &result, std::string &error);
bool parse_range_json(const std::string &body, RangeConfig &result, bool &reset_learning, std::string &error);
bool parse_radio_json(const std::string &body, RadioSample &result, std::string &server_boot_id, std::string &error);
bool parse_radio_session_json(const std::string &body, std::string &request_id, std::string &error);
}

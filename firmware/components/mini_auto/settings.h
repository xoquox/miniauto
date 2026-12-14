#pragma once
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include "range_model.h"

namespace mini_auto_core {
struct MqttSettings {
  uint32_t version{1};
  uint16_t port{1883};
  uint8_t enabled{0};
  char host[129]{};
  char username[65]{};
  char password[129]{};
};
inline bool valid_mqtt(const MqttSettings &s) {
  if (s.version!=1 || !s.port || s.enabled>1 || s.host[128] || s.username[64] || s.password[128]) return false;
  if (s.enabled && !s.host[0]) return false;
  for (const char *p=s.host; *p; ++p)
    if (!((*p>='a'&&*p<='z') || (*p>='A'&&*p<='Z') || (*p>='0'&&*p<='9') || *p=='.' || *p=='-' || *p=='_')) return false;
  for (const char *value : {s.username,s.password})
    for (const unsigned char *p=reinterpret_cast<const unsigned char *>(value); *p; ++p) if (*p<32 || *p==127) return false;
  return true;
}
// Zugangsdaten separat halten: bestehende KG-/Heimnetz-Konfiguration bleibt erhalten.
struct AccessSettings {
  uint32_t version{1};
  char ap_password[64]{};
  char web_password[65]{};
};
inline bool valid_access(const AccessSettings &s) {
  if (s.version != 1 || s.ap_password[63] || s.web_password[64]) return false;
  for (const char *password : {s.ap_password, s.web_password}) {
    const auto length = std::strlen(password);
    if (length && length < 8) return false;
    for (const unsigned char *p = reinterpret_cast<const unsigned char *>(password); *p; ++p)
      if (*p < 32 || *p == 127) return false;
  }
  return true;
}
// Stabile NVS-Struktur v1, unabhängig vom ESPHome-Konfigurationshash.
struct Settings {
  uint32_t version{1};
  uint32_t poll_ms{1000};
  uint8_t address{1};
  uint8_t enabled{0};
  uint8_t forward_is_discharge{1};
  uint8_t home_configured{0};
  char home_ssid[33]{};
  char home_password[65]{};
  uint8_t reserved[2]{};
};
static_assert(sizeof(Settings) == 112);
inline bool valid_settings(const Settings &s) {
  if (s.version != 1 || s.address < 1 || s.address > 99 || s.poll_ms < 1000 || s.poll_ms > 10000 ||
      s.enabled > 1 || s.forward_is_discharge > 1 || s.home_configured > 1 ||
      s.home_ssid[32] != 0 || s.home_password[64] != 0) return false;
  if (s.home_configured && (s.home_ssid[0] == 0 || std::strlen(s.home_password) < 8 ||
                           std::strlen(s.home_password) > 63)) return false;
  return true;
}
}  // namespace mini_auto_core

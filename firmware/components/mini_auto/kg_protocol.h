#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace mini_auto_core {
// Eigenständiger, begrenzter Nur-Lese-Parser nach KG-F-Handbuch, S. 22–26.
// Keine Übernahme des Upstream-Parsers (longjmp, fehlende Framebegrenzung).
struct Frame {
  unsigned command{}, address{};
  std::vector<uint32_t> values;
};

inline bool parse_frame(const std::string &line, unsigned address, Frame &out) {
  if (line.size() < 12 || line.size() > 256 || line.compare(0, 2, ":r") != 0 ||
      line[4] != '=' || line.back() != ',' || line[2] < '0' || line[2] > '9' ||
      line[3] < '0' || line[3] > '9') return false;
  std::vector<uint32_t> fields;
  uint64_t number = 0;
  unsigned digits = 0;
  for (size_t i = 5; i < line.size(); ++i) {
    char ch = line[i];
    if (ch >= '0' && ch <= '9') {
      if (++digits > 10) return false;
      number = number * 10 + unsigned(ch - '0');
      if (number > UINT32_MAX) return false;
    } else if (ch == ',' && digits) {
      fields.push_back(uint32_t(number));
      if (fields.size() > 19) return false;
      number = digits = 0;
    } else return false;
  }
  const unsigned command = unsigned(line[2]-'0')*10 + unsigned(line[3]-'0');
  // r51 besitzt je nach KG-F-Firmware 15 oder 17 Einstellfelder.
  if ((command != 50 && command != 51) || fields.size() < 2 || fields[0] != address ||
      (command == 50 && fields.size() != 14) ||
      (command == 51 && fields.size() != 17 && fields.size() != 19)) return false;
  uint64_t sum = 0;
  for (size_t i = 2; i < fields.size(); ++i) sum += fields[i];
  if (fields[1] == 0 || fields[1] != sum % 255 + 1) return false;
  out = {command, address, std::vector<uint32_t>(fields.begin()+2, fields.end())};
  return true;
}

class Framer {
 public:
  std::vector<std::string> feed(const uint8_t *bytes, size_t count) {
    std::vector<std::string> lines;
    for (size_t i=0; i<count; ++i) {
      char ch = char(bytes[i]);
      if (ch == ':') { buffer_ = ":"; cr_ = false; continue; }
      if (buffer_.empty()) continue;
      if (ch == '\n' && cr_) { lines.push_back(buffer_); reset(); }
      else if (ch == '\r' && !cr_) cr_ = true;
      else if (cr_ || ch < 32 || ch > 126 || buffer_.size() >= 256) reset();
      else buffer_ += ch;
    }
    return lines;
  }
  void reset() { buffer_.clear(); cr_ = false; }
 private:
  std::string buffer_;
  bool cr_{false};
};

inline std::string read_request(unsigned command, unsigned address) {
  if ((command != 50 && command != 51) || address < 1 || address > 99) return {};
  char out[32];
  std::snprintf(out, sizeof(out), ":R%02u=%u,2,1,\r\n", command, address);
  return out;
}

struct Reading {
  double voltage_v{}, current_a{}, power_w{}, temperature_c{}, remaining_ah{};
};
inline bool decode(const Frame &frame, bool forward_is_discharge, Reading &out) {
  if (frame.command != 50 || frame.values.size() != 12) return false;
  const auto &v = frame.values;
  if (v[0] > 12000 || v[1] > 40000 || v[6] > 250 || v[9] > 1) return false;
  const double current = v[1] / 100.0 * ((v[9] == 0) == forward_is_discharge ? 1 : -1);
  out = {v[0]/100.0, current, v[0]/100.0 * current, double(v[6])-100.0, v[2]/1000.0};
  // Unklare kumulative Ah-/Wh-Felder werden bewusst nicht als Zähler exportiert.
  return true;
}
}  // namespace mini_auto_core

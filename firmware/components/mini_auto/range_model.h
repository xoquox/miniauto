#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

namespace mini_auto_core {
struct RangeConfig {
  float reference_km{0}, reserve_km{0};
  uint8_t enabled{0}, learning_enabled{1}, basis{0}, reserved{0};
};
struct RangeLearned {
  float full_km{0}, wh_km{0}, distance_km{0};
  uint32_t windows{0};
};
struct RangeRecord {
  uint32_t version{1};
  RangeConfig config{};
  RangeLearned learned{};
};
inline bool valid_range_config(const RangeConfig &c) {
  return std::isfinite(c.reference_km) && std::isfinite(c.reserve_km) &&
    c.enabled<=1 && c.learning_enabled<=1 && c.basis<=1 && c.reference_km>=0 && c.reference_km<=1000 &&
    c.reserve_km>=0 && (c.reference_km>0 ? c.reserve_km<c.reference_km : c.reserve_km==0) &&
    (!c.enabled || c.reference_km>=1);
}
inline bool valid_range_record(const RangeRecord &r) {
  if (r.version!=1 || !valid_range_config(r.config)) return false;
  const auto &l=r.learned;
  return std::isfinite(l.full_km) && std::isfinite(l.wh_km) && std::isfinite(l.distance_km) &&
    l.distance_km>=0 && l.distance_km<=1000000 && l.windows<=1000000 &&
    (l.windows ? l.full_km>=1 && l.full_km<=1000 && l.wh_km>=5 && l.wh_km<=2000 :
      l.full_km==0 && l.wh_km==0 && l.distance_km==0);
}
struct RadioSample {
  char trip_id[65]{};
  uint64_t sequence{0};
  double distance_m{0}, speed_mps{0}, accuracy_m{0};
  uint32_t gps_age_ms{0};
  bool gps_valid{false};
};
enum class RadioResult { ACCEPTED, DUPLICATE, INVALID };

// Alle Zeitwerte gehören zur monotonen ESP-Zeitbasis. Keine GPS-Koordinaten.
class RangeEngine {
 public:
  const RangeRecord &record() const { return record_; }
  void configure(const RangeRecord &record) { record_=record; reset_window_(); }
  void begin_session() {
    radio_={}; have_radio_=false; trip_.clear(); last_sequence_=0;
    closed_count_=0; for (auto &id:closed_trips_) id.clear(); reset_window_();
  }
  bool radio_fresh(uint64_t now) const { return have_radio_ && now>=radio_at_ && now-radio_at_<3000; }
  bool gps_fresh(uint64_t now) const {
    return radio_fresh(now) && radio_.gps_valid && radio_.gps_age_ms+(now-radio_at_)<=3000;
  }
  uint64_t radio_age(uint64_t now) const { return have_radio_ ? now-radio_at_ : UINT64_MAX; }
  double trip_distance_m() const { return have_radio_ ? radio_.distance_m : NAN; }
  double window_distance_m() const { return window_m_; }
  RadioResult radio(const RadioSample &sample, uint64_t now) {
    if (!sample.trip_id[0] || sample.trip_id[64] || !std::isfinite(sample.distance_m) || sample.distance_m<0 || sample.distance_m>1000000000 || !sample.sequence || sample.sequence>9007199254740991ULL ||
        (sample.gps_valid && (!std::isfinite(sample.speed_mps) || sample.speed_mps<0 || sample.speed_mps>30 || !std::isfinite(sample.accuracy_m) || sample.accuracy_m<0 || sample.accuracy_m>25 || sample.gps_age_ms>3000))) return RadioResult::INVALID;
    if (have_radio_ && sample.sequence<=last_sequence_) return RadioResult::DUPLICATE;
    const std::string next_trip=sample.trip_id;
    if (next_trip!=trip_) {
      for (const auto &id:closed_trips_) if (!id.empty() && id==next_trip) return RadioResult::INVALID;
      if (!trip_.empty()) closed_trips_[closed_count_++%8]=trip_;
      reset_window_(); trip_=next_trip;
    } else if (have_radio_) {
      const auto elapsed=now-radio_at_;
      const double delta=sample.distance_m-radio_.distance_m;
      if (delta<0 || (elapsed<=5000 && delta>30.0*elapsed/1000.0+25.0)) return RadioResult::INVALID;
      if (window_active_ && gps_fresh(now) && sample.gps_valid && sample.gps_age_ms<=2500 && elapsed<=2500 &&
          sample.speed_mps>=0.8 && radio_.speed_mps>=0.8 && last_battery_ok_ && now-battery_at_<=2500)
        window_m_+=delta;
      else if (elapsed>2500 || !sample.gps_valid) reset_window_();
    }
    radio_=sample;radio_at_=now;have_radio_=true;last_sequence_=sample.sequence;
    if (!sample.gps_valid) reset_window_();
    return RadioResult::ACCEPTED;
  }
  // Aufruf nur für neue KG-Messungen; bei Verlust/OTA fresh=false setzen.
  bool battery(double watts,double soc,bool fresh,uint64_t now) {
    const bool usable=fresh && std::isfinite(watts) && std::abs(watts)<=48000 &&
      std::isfinite(soc) && soc>=0 && soc<=100 && watts>=-20 && gps_fresh(now) && (window_active_ || radio_.speed_mps>=0.8);
    if (!usable || !record_.config.enabled || !record_.config.learning_enabled) {
      reset_window_();last_battery_ok_=false;return false;
    }
    if (last_battery_ok_ && (now<=battery_at_ || now-battery_at_>2500 || soc>last_soc_+0.2 || last_soc_-soc>5)) reset_window_();
    if (!window_active_) {
      window_active_=true;window_start_=now;window_soc_=soc;window_m_=window_wh_=0;
    } else if (last_battery_ok_ && now>battery_at_ && now-battery_at_<=2500) {
      window_wh_+=(last_watts_+std::max(0.0,watts))*(now-battery_at_)/7200000.0;
    }
    battery_at_=now;last_soc_=soc;last_watts_=std::max(0.0,watts);last_battery_ok_=true;
    const double drop=window_soc_-soc;
    if (window_m_<2000 || window_wh_<50 || drop<3 || now-window_start_<120000) return false;
    const double km=window_m_/1000;
    const double candidate=100*km/drop, consumption=window_wh_/km;
    const double reference=record_.config.reference_km;
    if (candidate<reference*0.1 || candidate>reference*3 || candidate>1000 || consumption<5 || consumption>2000) {
      reset_window_();return false;
    }
    auto &l=record_.learned;
    const double current=l.windows ? l.full_km : reference;
    const double alpha=candidate<current ? 0.2 : 0.05;
    l.full_km=std::clamp(current+alpha*(candidate-current),std::max(1.0,current*0.9),std::min(1000.0,current*1.1));
    l.wh_km=l.windows ? l.wh_km*0.8+consumption*0.2 : consumption;
    l.distance_km=std::min(1000000.0,static_cast<double>(l.distance_km)+km);
    l.windows=std::min(uint32_t(1000000),l.windows+1);
    reset_window_();return true;
  }
  void gap() { reset_window_();last_battery_ok_=false; }
  double full_range_km() const {
    return record_.learned.windows ? record_.learned.full_km : record_.config.reference_km;
  }
  double estimate(double soc,bool fresh) const {
    if (!record_.config.enabled || !fresh || !std::isfinite(soc) || soc<0 || soc>100 || full_range_km()<1) return NAN;
    return std::max(0.0,full_range_km()*soc/100-record_.config.reserve_km);
  }
  const char *basis() const {
    if (record_.learned.windows) return record_.learned.windows<3?"learning":"learned";
    return record_.config.basis ? "own_start" : "manufacturer";
  }
 private:
  void reset_window_() { window_active_=false;window_m_=window_wh_=0;last_battery_ok_=false; }
  RangeRecord record_{};RadioSample radio_{};
  std::string trip_,closed_trips_[8];unsigned closed_count_{0};
  uint64_t last_sequence_{0},radio_at_{0},battery_at_{0},window_start_{0};
  bool have_radio_{false},last_battery_ok_{false},window_active_{false};
  double window_soc_{0},window_m_{0},window_wh_{0},last_soc_{0},last_watts_{0};
};
} // namespace mini_auto_core

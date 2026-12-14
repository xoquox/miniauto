#pragma once
#include "range_model.h"
#include <cstring>
namespace mini_auto_core {
struct TripValues {
  char id[65]{};
  uint8_t incomplete{0};
  double distance_m{0}, discharge_wh{0}, charge_wh{0}, matched_m{0}, matched_wh{0};
  double duration_s{0}, matched_s{0};
};
struct ComputerRecord {
  uint32_t version{1};
  TripValues trip{}, last{};
  double total_m{0}, total_wh{0}, parked_wh{0}, charge_wh{0};
  char closed[8][65]{};
  uint32_t closed_count{0};
};
inline bool valid_trip_values(const TripValues &t) {
  if (t.id[64] || t.incomplete>1) return false;
  for (double n:{t.distance_m,t.discharge_wh,t.charge_wh,t.matched_m,t.matched_wh,t.duration_s,t.matched_s})
    if (!std::isfinite(n) || n<0 || n>1e12) return false;
  return t.matched_m<=t.distance_m+0.001 && t.matched_s<=t.duration_s+0.001;
}
inline bool valid_computer_record(const ComputerRecord &r) {
  if (r.version!=1 || !valid_trip_values(r.trip) || !valid_trip_values(r.last) || r.closed_count>8) return false;
  for (double n:{r.total_m,r.total_wh,r.parked_wh,r.charge_wh}) if (!std::isfinite(n) || n<0 || n>1e12) return false;
  for (const auto &id:r.closed) if (id[64]) return false;
  return true;
}
// Monotone ESP-Zeit; nur bestätigte neue Radio-/KG-Messungen. Keine Koordinaten.
class TripComputer {
 public:
  const ComputerRecord &record() const { return record_; }
  void restore(const ComputerRecord &r) {record_=r;if(record_.trip.id[0])record_.trip.incomplete=1;gap();}
  void begin_session() {have_radio_=false;gap();}
  bool radio(const RadioSample &s,uint64_t now) {
    if (std::strcmp(s.trip_id,record_.trip.id)!=0) {
      for (const auto &id:record_.closed) if (id[0] && std::strcmp(id,s.trip_id)==0) return false;
      if(record_.trip.id[0]) {
        record_.last=record_.trip;
        for(unsigned i=7;i>0;--i)std::memcpy(record_.closed[i],record_.closed[i-1],65);
        std::memcpy(record_.closed[0],record_.trip.id,65);record_.closed_count=std::min<uint32_t>(8,record_.closed_count+1);
      }
      record_.trip={};std::memcpy(record_.trip.id,s.trip_id,65);have_radio_=false;gap();
      if(s.distance_m>0)record_.trip.incomplete=1;
    }
    if(have_radio_) {
      if(s.distance_m<radio_.distance_m)return false;
      const auto elapsed=now-radio_at_;
      if (elapsed<=2500 && gps_fresh(now) && s.gps_valid && s.gps_age_ms<=2500) record_.trip.distance_m+=s.distance_m-radio_.distance_m;
      else {record_.trip.incomplete=1;was_gps_=false;instant_=NAN;}
    } else if(record_.trip.distance_m>0) record_.trip.incomplete=1;
    if(!s.gps_valid){record_.trip.incomplete=1;was_gps_=false;instant_=NAN;}
    radio_=s;radio_at_=now;have_radio_=true;return true;
  }
  bool radio_fresh(uint64_t now) const {return have_radio_ && now>=radio_at_ && now-radio_at_<3000;}
  bool gps_fresh(uint64_t now) const {return radio_fresh(now) && radio_.gps_valid && radio_.gps_age_ms+now-radio_at_<=3000;}
  const char *state(uint64_t now) const {return !record_.trip.id[0]?"no_trip":radio_fresh(now)?"active":!have_radio_?"interrupted":now-radio_at_<30000?"interrupted":"provisional_end";}
  double current_wh_km(uint64_t now) const {return gps_fresh(now) && radio_.speed_mps>=1.4 && have_power_ && now-power_at_<=2500 ? instant_ : NAN;}
  static double average(double wh,double m) {return m>=500 ? wh*1000/m : NAN;}
  void gap() {have_power_=false;instant_=NAN;}
  void battery(double watts,bool fresh,uint64_t now) {
    if(!fresh || !std::isfinite(watts) || std::abs(watts)>48000) {if(record_.trip.id[0])record_.trip.incomplete=1;gap();return;}
    const bool running=radio_fresh(now), gps=gps_fresh(now);
    if(have_power_ && now>power_at_ && now-power_at_<=2500) {
      const double seconds=(now-power_at_)/1000.0;
      // Vorzeichenwechsel: getrennte Dreiecke statt Laden als negative Entladung.
      double out=0,in=0;
      if(watts>=0 && power_>=0)out=(watts+power_)*seconds/7200;
      else if(watts<=0 && power_<=0)in=-(watts+power_)*seconds/7200;
      else {const double sum=std::abs(watts)+std::abs(power_);out=(watts>0?watts*watts:power_*power_)*seconds/(7200*sum);in=(watts<0?watts*watts:power_*power_)*seconds/(7200*sum);}
      record_.charge_wh+=in;
      if(running && was_running_) {
        auto &t=record_.trip;t.discharge_wh+=out;t.charge_wh+=in;t.duration_s+=seconds;
        if(gps && was_gps_ && radio_.distance_m>=distance_at_power_) {
          const double delta=radio_.distance_m-distance_at_power_;
          if(delta<=30*seconds+25) {
            t.matched_m+=delta;t.matched_wh+=out;t.matched_s+=seconds;
            record_.total_m+=delta;record_.total_wh+=out;
          } else t.incomplete=1;
        } else t.incomplete=1;
      } else if(!running && !was_running_) record_.parked_wh+=out;
      else if(record_.trip.id[0])record_.trip.incomplete=1;
    } else if(have_power_ && record_.trip.id[0])record_.trip.incomplete=1;
    if(gps && radio_.speed_mps>=1.4 && watts>=0) {
      const double value=watts/(radio_.speed_mps*3.6);
      instant_=std::isfinite(instant_)?instant_+0.25*(value-instant_):value;
    } else instant_=NAN;
    power_=watts;power_at_=now;distance_at_power_=radio_.distance_m;
    was_running_=running;was_gps_=gps;have_power_=true;
  }
 private:
  ComputerRecord record_{};RadioSample radio_{};
  bool have_radio_{false},have_power_{false},was_running_{false},was_gps_{false};
  uint64_t radio_at_{0},power_at_{0};
  double power_{0},distance_at_power_{0},instant_{NAN};
};
}

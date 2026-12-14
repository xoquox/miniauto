#include "firmware/components/mini_auto/range_model.h"
#include <cassert>
#include <cstring>
#include <iostream>
using namespace mini_auto_core;
static RangeRecord setup() {
  RangeRecord r;r.config.enabled=1;r.config.learning_enabled=1;r.config.reference_km=80;r.config.reserve_km=8;return r;
}
static RadioSample radio(uint64_t sequence,double meters,bool valid=true,double speed=10,const char *trip="test-trip") {
  RadioSample s;std::strcpy(s.trip_id,trip);s.sequence=sequence;s.distance_m=meters;s.gps_valid=valid;s.speed_mps=speed;s.accuracy_m=3;return s;
}
int main() {
  auto record=setup();assert(valid_range_record(record));RangeEngine engine;engine.configure(record);
  assert(std::abs(engine.estimate(80,true)-56)<0.001);
  assert(std::abs(engine.estimate(90,true)-64)<0.001); // Laden ohne Radio aktualisiert die Schätzung.
  assert(engine.estimate(5,true)==0 && !std::isfinite(engine.estimate(80,false)));
  engine.begin_session();auto first=radio(1,0);assert(engine.radio(first,1000)==RadioResult::ACCEPTED);
  assert(engine.radio(radio(1,500),2000)==RadioResult::DUPLICATE);
  assert(engine.trip_distance_m()==0 && !engine.radio_fresh(5000));
  assert(engine.radio(radio(2,4000),2000)==RadioResult::INVALID);
  engine.begin_session();
  for (int i=0;i<=230;++i) {
    assert(engine.radio(radio(i+1,i*10),1000+i*1000)==RadioResult::ACCEPTED);
    engine.battery(3000,100-i*0.017,true,1000+i*1000);
  }
  assert(engine.record().learned.windows==1);
  assert(engine.record().learned.full_km<80 && engine.record().learned.full_km>=72);
  assert(std::abs(engine.record().learned.wh_km-83.3333)<0.1);
  auto learned=engine.record();assert(valid_range_record(learned));
  RangeEngine reloaded;reloaded.configure(learned);assert(reloaded.full_range_km()==engine.full_range_km());
  auto frozen=learned;frozen.config.learning_enabled=0;RangeEngine paused;paused.configure(frozen);assert(paused.full_range_km()==reloaded.full_range_km());
  reloaded.battery(-500,85,true,500000);assert(reloaded.record().learned.windows==1);
  assert(std::isfinite(reloaded.estimate(90,true))); // Ladephase behält gelerntes Modell.
  RangeEngine stop;stop.configure(record);double distance=0;
  for (int i=0;i<=240;++i) {
    const bool waiting=i>=60 && i<80;
    if (i && !waiting) distance+=10;
    stop.radio(radio(i+1,distance,true,waiting?0:10),1000+i*1000);
    stop.battery(waiting?200:3000,100-i*0.017,true,1000+i*1000);
  }
  assert(stop.record().learned.windows==1); // Rote Ampel verwirft nicht die ganze Lernfahrt.
  RangeEngine gap;gap.configure(record);
  for (int i=0;i<100;++i) {gap.radio(radio(i+1,i*10),1000+i*1000);gap.battery(3000,100-i*0.017,true,1000+i*1000);}
  gap.radio(radio(101,1000,false),101000);gap.battery(3000,98,true,101000);
  for (int i=0;i<100;++i) {gap.radio(radio(102+i,1010+i*10),102000+i*1000);gap.battery(3000,98-i*0.017,true,102000+i*1000);}
  assert(gap.record().learned.windows==0); // Keine Überbrückung der GPS-Lücke.
  gap.begin_session();gap.radio(radio(1,1000),300000);gap.radio(radio(2,0,true,10,"new-trip"),301000);
  assert(gap.radio(radio(3,1100),302000)==RadioResult::INVALID);
  auto corrupt=record;corrupt.version=2;assert(!valid_range_record(corrupt));
  corrupt=record;corrupt.config.reserve_km=80;assert(!valid_range_record(corrupt));
  corrupt=record;corrupt.learned.windows=1;assert(!valid_range_record(corrupt));
  std::cout<<"Zentrale Reichweite: Startwert, Laden ohne Radio, Lernfenster, Stop-and-go, Lücken, Duplikate, Fahrtwechsel und Persistenz geprüft\n";
}

#include "firmware/components/mini_auto/trip_computer.h"
#include <cassert>
#include <iostream>
using namespace mini_auto_core;
static RadioSample radio(const char *id,int seq,double m,bool gps=true) {
  RadioSample s;std::strncpy(s.trip_id,id,64);s.sequence=seq;s.distance_m=m;s.speed_mps=10;s.accuracy_m=3;s.gps_valid=gps;return s;
}
static void close(double a,double b){if(std::abs(a-b)>=0.00001){std::cerr<<"Erwartet "<<b<<", erhalten "<<a<<"\n";std::abort();}}
int main(){
 TripComputer c;
 assert(valid_computer_record(c.record()));assert(!std::isfinite(c.current_wh_km(1000)));
 // 36 km/h, 3.6 kW: 100 Wh/km, 1 km und 100 Wh, mit identischen Sekundenfenstern.
 for(int i=0;i<=100;++i){c.radio(radio("a",i+1,i*10),1000+i*1000);c.battery(3600,true,1000+i*1000);}
 close(c.record().trip.distance_m,1000);close(c.record().trip.discharge_wh,100);
 close(c.record().total_m,1000);close(c.record().total_wh,100);
 close(c.current_wh_km(101000),100);close(c.average(c.record().total_wh,c.record().total_m),100);
 // Standverbrauch gehört zur Fahrt, aber keine Standkilometer.
 auto stop=radio("a",102,1000);stop.speed_mps=0;c.radio(stop,102000);c.battery(3600,true,102000);
 close(c.record().trip.distance_m,1000);close(c.record().trip.discharge_wh,101);
 assert(!std::isfinite(c.current_wh_km(102000)));
 // Lücke: keine Energie-/Weg-Brücke; Fahrt unvollständig, gespeicherte Werte verfügbar.
 c.radio(radio("a",103,2000),120000);c.battery(3600,true,120000);
 close(c.record().trip.distance_m,1000);close(c.record().trip.discharge_wh,101);
 assert(c.record().trip.incomplete);assert(std::string(c.state(125000))=="interrupted");
 assert(std::string(c.state(151000))=="provisional_end");
 // Parkenergie bei weiterlaufendem KG; Laden wird getrennt gezählt.
 c.battery(3600,true,121000);c.battery(3600,true,125000);
 c.battery(3600,true,126000);c.battery(3600,true,127000);
 close(c.record().parked_wh,2);
 c.battery(-3600,true,128000);close(c.record().parked_wh,2.25);close(c.record().charge_wh,0.25);
 c.battery(-3600,true,129000);close(c.record().charge_wh,1.25);
 // Wiederanlauf: gespeicherte Werte, keine Integration über Neustart und keine doppelte GPS-Strecke.
 TripComputer restored;restored.restore(c.record());const double total=restored.record().total_m;
 restored.radio(radio("a",1,2000),1000);restored.battery(3600,true,1000);
 close(restored.record().total_m,total);restored.radio(radio("a",2,2010),2000);restored.battery(3600,true,2000);
 close(restored.record().total_m,total+10);
 // Neue Fahrt archiviert vorherige und verhindert Rücksprung zur alten ID.
 restored.radio(radio("b",3,0),3000);assert(std::string(restored.record().last.id)=="a");
 assert(!restored.radio(radio("a",4,3000),4000));
 // Gültige Abschnitte einer zweiten Fahrt: 2 km mit 200 Wh/km; Gesamtmittel gewichtet.
 TripComputer weighted;
 for(int i=0;i<=100;++i){weighted.radio(radio("one",i+1,i*10),1000+i*1000);weighted.battery(3600,true,1000+i*1000);}
 for(int i=0;i<=200;++i){weighted.radio(radio("two",i+102,i*10),102000+i*1000);weighted.battery(7200,true,102000+i*1000);}
 close(weighted.record().total_m,3000);close(weighted.record().total_wh,500);
 close(weighted.average(weighted.record().total_wh,weighted.record().total_m),500.0/3);
 // GPS-Ausfall dazwischen darf nicht durch zwei gültige Batterie-Endpunkte überbrückt werden.
 const double old_m=weighted.record().total_m;
 weighted.radio(radio("two",400,2010,false),303000);weighted.radio(radio("two",401,2020),303500);weighted.battery(7200,true,304000);
 close(weighted.record().total_m,old_m);
 assert(valid_computer_record(weighted.record()));
 auto invalid=weighted.record();invalid.total_wh=NAN;assert(!valid_computer_record(invalid));
 std::cout<<"Bordcomputer: Wh/km, gewichtete Mittel, Stand, Lücken, Parken, Laden, Persistenz und Fahrtwechsel geprüft\n";
}

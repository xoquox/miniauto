#include "firmware/components/mini_auto/kg_protocol.h"
#include <cassert>
#include <cmath>
#include <iostream>

static std::string frame(std::vector<uint32_t> values, unsigned command=50, unsigned address=1) {
  uint64_t sum=0; for(auto v: values) sum+=v;
  std::string s=":r"+std::to_string(command)+"="+std::to_string(address)+","+std::to_string(sum%255+1)+",";
  for(auto v: values) s+=std::to_string(v)+",";
  return s;
}
int main() {
  using namespace mini_auto_core;
  // Originalbeispiel, Handbuch S. 26; Adresse 2, nicht stillschweigend 1.
  Frame f;
  assert(parse_frame(":r50=2,215,2056,200,5408,4592,9437,14353,134,0,0,0,162,30682,",2,f));
  Reading r;
  assert(decode(f,true,r));
  assert(std::abs(r.voltage_v-20.56)<1e-6 && r.current_a==2 && r.temperature_c==34);
  assert(!parse_frame(":r50=2,0,2056,200,5408,4592,9437,14353,134,0,0,0,162,30682,",2,f));
  assert(!parse_frame(":r50=2,215,2056,200,5408,4592,9437,14353,134,0,0,0,162,30682,",1,f));
  std::vector<uint32_t> v={7420,1250,67000,123,456,10,121,0,0,1,123,0};
  auto line=frame(v);
  assert(parse_frame(line,1,f)); assert(decode(f,true,r)); assert(r.current_a==-12.5);
  assert(decode(f,false,r)); assert(r.current_a==12.5);
  v[9]=2; assert(parse_frame(frame(v),1,f)); assert(!decode(f,true,r)); v[9]=0;
  v[0]=12001; assert(parse_frame(frame(v),1,f)); assert(!decode(f,true,r)); v[0]=7420;
  assert(!parse_frame(line+"1,",1,f));
  assert(!parse_frame(":r50=1,1,-1,",1,f));
  assert(!parse_frame(":r50=1,1,42949672960,",1,f));
  assert(!parse_frame(":r50=1,1,1.5,",1,f));
  Framer stream;
  std::vector<std::string> received;
  const auto wire=line+"\r\n"+line+"\r\n";
  for(uint8_t byte: wire) { auto a=stream.feed(&byte,1); received.insert(received.end(),a.begin(),a.end()); }
  assert(received.size()==2 && received[0]==line && received[1]==line);
  const std::string bad=":"+std::string(300,'1')+"\r\n"+line+"\r\n";
  assert(stream.feed((const uint8_t*)bad.data(),bad.size()).size()==1);
  const std::string truncated=line+"\r";
  assert(stream.feed((const uint8_t*)truncated.data(),truncated.size()).empty());
  stream.reset();
  uint8_t lf='\n'; assert(stream.feed(&lf,1).empty());
  auto settings=frame(std::vector<uint32_t>(15,0),51);
  assert(parse_frame(settings,1,f));
  assert(read_request(50,1)==":R50=1,2,1,\r\n");
  assert(read_request(20,1).empty() && read_request(50,0).empty());
  std::cout << "KG-Parser: Prüfsumme, Skalierung, Richtung, Fragmentierung, Grenzen und Reset geprüft\n";
}

#pragma once
#include <stdint.h>
struct BGesture {
 uint32_t pressed=0, released=0;
 uint8_t taps=0;
 bool down=false;
 static constexpr uint32_t hold=180, gap=330;
 bool edge(uint32_t t,bool active){
  if(active==down)return false;
  down=active;
  if(active){
   if(t-released>gap)taps=0;
   pressed=t;
  }else{
   released=t;
   if(t-pressed>=hold)taps=0;
   else if(++taps==4){taps=0;return true;}
  }
  return false;
 }
 bool walk(uint32_t t) const {return down && t-pressed>=hold;}
 bool single(uint32_t t){
  if(down || !taps || t-released<=gap)return false;
  bool use=taps==1;
  taps=0;
  return use;
 }
};

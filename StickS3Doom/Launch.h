#pragma once
#include <WiFi.h>
#include <SD.h>
#include <Preferences.h>
#include "mbedtls/sha256.h"
#include "CardHash.h"
#include "Effects.h"

struct Pins { uint8_t miso,sck,mosi,cs; };
static Pins pins={8,1,2,7};
static uint8_t volumePct=45;
struct Settings { Pins pins; uint8_t volume; };
static void applyVolume(uint8_t pct){
 // Keep peak gain below 75 percent of the device range on battery.
 M5.Speaker.setVolume((pct*190+50)/100);
}
static const uint8_t choices[]={1,2,4,5,6,7,8,9,10};
static bool validPins(Pins p){
 unsigned used=0;
 for(unsigned v:{p.miso,p.sck,p.mosi,p.cs}){
  bool found=false;for(auto n:choices)if(n==v)found=true;
  if(!found || (used&(1u<<v)))return false;
  used|=1u<<v;
 }
 return true;
}
static bool saveSettings(Pins p,uint8_t v){
 if(!validPins(p)||v>100)return false;
 Settings data={p,v};
 Preferences prefs;
 if(!prefs.begin("stickcard",false))return false;
 bool ok=prefs.putBytes("cfg21",&data,sizeof(data))==sizeof(data);
 prefs.end();
 return ok;
}
static void loadPins(){
 Preferences prefs;
 if(prefs.begin("stickcard",true)){
  Settings data;
  if(prefs.getBytes("cfg21",&data,sizeof(data))==sizeof(data)
     &&validPins(data.pins)&&data.volume<=100){
   pins=data.pins;volumePct=data.volume;
  }
  prefs.end();
 }
}
static uint8_t angle=0; // quarter turns from the original landscape view
static bool tall(){return angle&1;}
static void orient(uint8_t n){
 angle=n&3;
 M5.Display.setRotation((1+angle)&3);
 M5.Display.setSwapBytes(true);
}
static void loadOrientation(){
 Preferences prefs;
 uint8_t n=0;
 if(prefs.begin("stickcard",true)){
  n=prefs.getUChar("angle",0);
  prefs.end();
 }
 orient(n);
}
static bool storeOrientation(){
 Preferences prefs;
 if(!prefs.begin("stickcard",false))return false;
 bool ok=prefs.putUChar("angle",angle)==1;
 prefs.end();
 return ok;
}
static void middle(int y,const char* text,int size=1,uint16_t color=0xffff){
 auto &d=M5.Display;
 d.setTextColor(color);d.setTextSize(size);
 d.setCursor((d.width()-int(strlen(text))*6*size)/2,y);d.print(text);
}
static void page(const char *title){
 auto &d=M5.Display;
 d.fillScreen(0x0863);d.fillRect(0,0,d.width(),28,0x1269);
 bool small=int(strlen(title))*12>d.width()-8;
 middle(small?10:6,title,small?1:2);
 d.setTextSize(1);
}
static void home(){
 page(tall()?"FREEDOOM":"FREEDOOM / V0.3.0");
 auto &d=M5.Display;
 if(tall()){
  middle(39,"STICKS3 / V0.3.0",1,0x9edd);
  middle(67,"A  PLAY",2,0x7fef);
  middle(99,"B  WEB",2,0xfe49);
  middle(139,"HOLD B",1,0xfe49);
  middle(154,"SETTINGS",2);
  d.setCursor(17,193);d.printf("DO %d   CLK %d",pins.miso,pins.sck);
  d.setCursor(17,210);d.printf("DI %d   CS  %d",pins.mosi,pins.cs);
 }else{
  middle(37,"A  PLAY",2,0x7fef);
  middle(61,"B  WEB SETUP",2,0xfe49);
  middle(89,"HOLD B   SETTINGS");
  d.setCursor(20,113);d.printf("DO %d   CLK %d   DI %d   CS %d",pins.miso,pins.sck,pins.mosi,pins.cs);
 }
}
static void drawChoice(bool rotation,bool editing,int volume){
 auto &d=M5.Display;
 page(editing?(rotation?"ROTATION":"VOLUME"):"SETTINGS");
 int x=tall()?67:46,y=tall()?85:81,r=tall()?43:35;
 uint16_t accent=rotation?0xfe49:0x7fef;
 int lit=rotation?5*(angle+1):volume/5;
 for(int i=0;i<20;i++){
  float t=i*0.31415927f;
  d.fillCircle(x+roundf(sinf(t)*r),y-roundf(cosf(t)*r),3,i<lit?accent:0x39e8);
 }
 char num[10];snprintf(num,sizeof num,rotation?"%d":"%d%%",rotation?angle*90:volume);
 d.setTextSize(2);d.setTextColor(0xffff);
 d.setCursor(x-int(strlen(num))*6,y-7);d.print(num);
 if(rotation)d.drawCircle(x+int(strlen(num))*6+3,y-7,2,accent);
 const char *label=rotation?"ROTATION":"VOLUME";
 const char *controls=!editing?"A Open    B Next":rotation?"A +90    B -90":"A +5%    B -5%";
 const char *back=editing?"Hold B   Save & exit":"Hold B   Exit";
 if(tall()){
  middle(149,label,2,accent);middle(184,controls);middle(211,back,1,0x9edd);
 }else{
  d.setTextColor(accent);d.setTextSize(2);d.setCursor(99,43);d.print(label);
  d.setTextSize(1);d.setTextColor(0xffff);d.setCursor(99,77);d.print(controls);
  d.setTextColor(0x9edd);d.setCursor(99,104);d.print(back);
 }
}
static void settingsMenu(){
 bool rotation=false,editing=false,paint=true;
 uint8_t v=volumePct,previous=angle;
 bool speaker=false;
 while(M5.BtnB.isPressed()){delay(10);M5.update();}
 for(;;){
  if(paint){
   drawChoice(rotation,editing,v);
   if(speaker && editing && !rotation){
    applyVolume(v);M5.Speaker.tone(740,80,1,true);
   }
   paint=false;
  }
  delay(10);M5.update();
  if(M5.BtnB.wasHold()){
   bool ok=true;
   if(editing && rotation && angle!=previous)ok=storeOrientation();
   if(editing && !rotation && v!=volumePct)ok=saveSettings(pins,v);
   if(ok)volumePct=v;
   else {orient(previous);page("SAVE FAILED");delay(1200);}
   if(speaker)applyVolume(volumePct);
   while(M5.BtnB.isPressed()){delay(10);M5.update();}
   home();return;
  }
  bool a=M5.BtnA.wasClicked(),b=M5.BtnB.wasClicked();
  if(!a&&!b)continue;
  if(!editing){
   if(b)rotation=!rotation;
   else {editing=true;if(!rotation)speaker=M5.Speaker.begin();}
  }else if(rotation)orient(angle+(a?1:3));
  else if(a)v=v>=95?100:v+5;
  else v=v<=5?0:v-5;
  paint=true;
 }
}

static String form(){
 String h=R"html(<!doctype html><meta name="viewport" content="width=device-width,initial-scale=1"><style>body{background:#0b1821;color:white;font:18px system-ui;max-width:380px;margin:6vh auto;padding:16px}select,button{padding:10px;font:inherit;border:0;border-radius:8px}label{display:flex;align-items:center;justify-content:space-between;margin:16px 0}button{background:#68e4c4;width:100%}</style><h2>StickS3 &middot; Settings</h2><p>Select four different GPIO pins.</p><form method=post action="/save">)html";
 const char *names[]={"MISO / DO","SCK / CLK","MOSI / DI","CS"};
 uint8_t values[]={pins.miso,pins.sck,pins.mosi,pins.cs};
 for(int i=0;i<4;i++){
  h+="<label>";h+=names[i];h+="<select name=p";h+=i;h+=">";
  for(auto n:choices){
   h+="<option value=";h+=int(n);if(values[i]==n)h+=" selected";
   h+=">G";h+=int(n);h+="</option>";
  }
  h+="</select></label>";
 }
 h+="<label>Volume <output id=level>";h+=int(volumePct);
 h+="%</output></label><input style='width:100%;margin-bottom:20px' type=range name=vol min=0 max=100 step=5 oninput=\"document.getElementById('level').value=this.value+'%'\" value=";
 h+=int(volumePct);h+=">";
 return h+"<button>Save and restart</button></form>";
}
static bool servePins(WiFiClient &c){
 c.setTimeout(800);
 String line=c.readStringUntil('\n');
 bool post=line.startsWith("POST /save ");
 int size=0;
 for(int i=0;i<40;i++){
  String header=c.readStringUntil('\n');header.trim();
  if(!header.length())break;
  header.toLowerCase();
  if(header.startsWith("content-length:"))size=header.substring(15).toInt();
 }
 bool saved=false;
 String html;
 if(post){
  char buf[64]={};unsigned a,b,d,e,v;int used=0;
  if(size>0 && size<64 && c.readBytes(buf,size)==size &&
     sscanf(buf,"p0=%2u&p1=%2u&p2=%2u&p3=%2u&vol=%3u%n",&a,&b,&d,&e,&v,&used)==5 && used==size && v<=100 && v%5==0){
   Pins tmp={uint8_t(a),uint8_t(b),uint8_t(d),uint8_t(e)};
   saved=saveSettings(tmp,v);
  }
  html=saved?"Saved. The StickS3 is restarting.":"Cannot save. Use four distinct pins. Go back to retry.";
 }else html=form();
 c.print("HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n");
 c.print(html);c.flush();return saved;
}
static void setupCard(){
 page("WEB SETUP");
 char password[12];snprintf(password,sizeof password,"%08lu",(unsigned long)(esp_random()%100000000));
 auto &d=M5.Display;d.setCursor(10,43);
 if(!WiFi.softAP("StickS3-Setup",password,1,0,1)){
  d.print("Wi-Fi unavailable");delay(2000);ESP.restart();return;
 }
 WiFiServer server(80);server.begin();
 if(tall()){
  middle(46,"WI-FI");middle(63,"StickS3-Setup",1,0x7fef);
  middle(90,"PASSWORD");middle(106,password,2,0xfe49);
  middle(148,"OPEN IN BROWSER");middle(166,"http://192.168.4.1");
  middle(210,"B  Cancel / 5 min");
 }else{
 d.print("WI-FI    StickS3-Setup");d.setCursor(10,62);d.printf("PASS     %s",password);
 d.setCursor(10,82);d.print("OPEN     http://192.168.4.1");
 d.setCursor(10,113);d.print("B  Cancel    /    5 min timeout");
 }
 uint32_t start=millis();
 while(millis()-start<300000){
  M5.update();if(M5.BtnB.wasClicked())break;
  auto c=server.accept();
  if(c){bool saved=servePins(c);delay(50);c.stop();if(saved){delay(650);break;}}
  delay(10);
 }
 ESP.restart();
}

static SPIClass cardBus(FSPI);
static File extra,music;
static bool expanded,audioOK;
static int8_t *buffers[3];
static uint8_t nextBuffer;
static bool mountExtra(){
 if(!cardBus.begin(pins.sck,pins.miso,pins.mosi,pins.cs) ||
    !SD.begin(pins.cs,cardBus,16000000))return false;
 extra=SD.open("/FREEDOOM/EXTRA.DAT",FILE_READ);
 if(!extra || extra.size()!=cardBytes)return false;
 auto buf=(uint8_t*)ps_malloc(16384);
 if(!buf)return false;
 uint8_t hash[32];
 mbedtls_sha256_context ctx;
 mbedtls_sha256_init(&ctx);
 bool good=!mbedtls_sha256_starts(&ctx,0);
 for(size_t p=0;good && p<cardBytes;){
  size_t n=std::min(size_t(16384),cardBytes-p);
  good=extra.read(buf,n)==n && !mbedtls_sha256_update(&ctx,buf,n);
  p+=n;
  M5.Display.fillRect(10,92,(M5.Display.width()-20)*p/cardBytes,4,0x7FEF);
  delay(1);
 }
 free(buf);
 good=good && !mbedtls_sha256_finish(&ctx,hash) && !memcmp(hash,cardHash,32);
 mbedtls_sha256_free(&ctx);
 return good && extra.seek(0);
}
extern "C" size_t stick_sd_read(unsigned pos,void *dst,size_t len){
 if(!expanded || (pos && !(pos&0x20000000)))return SIZE_MAX;
 pos&=0x1fffffff;
 if(pos>cardBytes || len>cardBytes-pos || !extra.seek(pos))return 0;
 return extra.read((uint8_t*)dst,len);
}
static void fillMusic(){
 if(!music || !audioOK || !buffers[2])return;
 for(int k=0;k<2 && M5.Speaker.isPlaying(0)<2;k++){
  if(!music.available()&&!music.seek(0)){music.close();return;}
  auto buf=buffers[nextBuffer];
  size_t n=music.read((uint8_t*)buf,12288);
  if(!n || n>12288){music.close();return;}
  if(!M5.Speaker.playRaw(buf,n,16000,false,1,0,false))return;
  nextBuffer=(nextBuffer+1)%3;
 }
}
extern "C" void stick_music(int ep,int map){
 if(!audioOK || !expanded || !buffers[2])return;
 music.close();
 char path[40];snprintf(path,sizeof path,"/FREEDOOM/E%dM%d.PCM",ep,map);
 music=SD.open(path,FILE_READ);
 fillMusic();
}
extern "C" void stick_volume(int musicChannel,int value){
 if(!audioOK)return;
 if(musicChannel)M5.Speaker.setChannelVolume(0,value);
 else for(int i=1;i<=3;i++)M5.Speaker.setChannelVolume(i,value*2);
}
extern "C" void stick_fx(const char *name){
 if(!audioOK)return;
 static unsigned slot;
 #define FX(n) if(!strcasecmp(name,#n)){M5.Speaker.playRaw(fx_##n,sizeof(fx_##n),8000,false,1,1+slot++%3,true);return;}
 FX(pistol) FX(shotgn) FX(sgcock) FX(doropn) FX(dorcls) FX(swtchn)
 FX(itemup) FX(wpnup) FX(plpain) FX(oof) FX(rxplod) FX(firsht) FX(telept)
 FX(pstart) FX(pstop) FX(posit1) FX(podth1) FX(punch) FX(plasma)
 #undef FX
}
static void prepareGame(){
 page("CHECKING SD");
 middle(54,"FREEDOOM/EXTRA.DAT");
 expanded=mountExtra();
 if(!expanded){extra.close();SD.end();cardBus.end();}
 audioOK=M5.Speaker.begin();
 if(audioOK){
  applyVolume(volumePct);
  if(expanded)for(auto &p:buffers){p=(int8_t*)ps_malloc(12288);if(!p)break;}
  stick_volume(0,100);stick_fx("swtchn");
 }
 page(expanded?"SD  /  36 MAPS":"FLASH  /  9 MAPS");
 auto &d=M5.Display;
 if(tall()){
  middle(49,!audioOK?"No speaker":expanded&&buffers[2]&&SD.exists("/FREEDOOM/E1M1.PCM")?"FX + MUSIC":"FX ONLY");
  middle(82,"TILT  Turn");middle(104,"B Walk    A Fire");
  middle(126,"Tap B  Use");middle(148,"4x B   Menu");
  middle(196,"Hold steady",1,0xfe49);middle(211,"to center",1,0xfe49);
 }else{
 d.setCursor(10,39);d.print(!audioOK?"Speaker unavailable":expanded?(buffers[2]&&SD.exists("/FREEDOOM/E1M1.PCM")?"FX + MUSIC":"FX only - check music files"):"FX only - no valid SD pack");
 d.setCursor(10,57);d.print("TILT turn    B walk    A fire");
 d.setCursor(10,74);d.print("TAP B use    4x B menu");
 d.setCursor(10,91);d.print(expanded?"New Game > Choose episode":"Episode 1");
 d.setCursor(10,110);d.print("Hold steady to center...");
 }
 delay(1900);
}

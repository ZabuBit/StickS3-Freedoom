#include <M5Unified.h>
#include "BGesture.h"
#include "src/doomgeneric.h"
#include "src/doomkeys.h"
SET_LOOP_TASK_STACK_SIZE(49152);
extern "C" int stick_menu();
extern "C" int stick_message();
static float x0,neutralY;
static uint16_t *frame;
static uint32_t frames;
static bool started,calibrated;
static uint16_t keys[32];
static unsigned head,tail;
static bool held[256];
static void keyState(uint8_t k,bool on){
 if(held[k]==on || head-tail>=32)return;
 held[k]=on;
 keys[head++%32]=k|(on?256:0);
}
static void tap(uint8_t k){keyState(k,true);keyState(k,false);}
static void center(){
 float z;
 calibrated=M5.Imu.getAccel(&x0,&neutralY,&z);
}
extern "C" void *stick_alloc(size_t n){return ps_malloc(n);}
extern "C" void stick_error(const char* msg){
 M5.Display.fillScreen(0);
 M5.Display.setCursor(0,0);
 M5.Display.setTextSize(1);
 M5.Display.setTextColor(0xFA60);
 M5.Display.println(msg);
 while(true){if(Serial.read()=='?')Serial.println(msg);delay(50);}
}
void DG_Init(){}
void DG_SetWindowTitle(const char*){}
void DG_SleepMs(uint32_t t){delay(t?t:1);}
uint32_t DG_GetTicksMs(){return millis();}
void DG_DrawFrame(){
 for(int y=0;y<135;y++){
  const auto line=DG_ScreenBuffer+((2*y+1)*200/270)*320;
  for(int x=0;x<240;x++){
   uint32_t c=line[(2*x+1)*2/3];
   frame[y*240+x]=((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31);
  }
 }
 M5.Display.pushImage(0,0,240,135,frame);
 ++frames;
 delay(1);
}
int DG_GetKey(int* pressed,unsigned char* k){
 if(head==tail)return 0;
 auto v=keys[tail++%32];*pressed=v>>8;*k=v&255;return 1;
}
// Sample G12 independently so a slow frame does not lose a short B tap.
struct EdgeB { uint32_t time; bool down; };
static QueueHandle_t edges;
static void readB(void*){
 bool last=false, stable=false;
 uint32_t changed=0;
 for(;;){
  bool down=digitalRead(12)==LOW;
  uint32_t now=millis();
  if(down!=last){last=down;changed=now;}
  if(down!=stable && now-changed>=16){
   stable=down;
   EdgeB ev={now,down};
   xQueueSend(edges,&ev,0);
  }
  vTaskDelay(pdMS_TO_TICKS(5));
 }
}
static void pollControls(){
 M5.update();
 static uint32_t repeatAt, useAt;
 static int lastDir;
 static bool useActive=false, chord=false;
 bool menu=stick_menu();
 uint32_t now=millis();
 bool back=false, openMenu=false;
 static BGesture b;
 EdgeB ev;
 while(xQueueReceive(edges,&ev,0)==pdTRUE){
  if(menu){
   b=BGesture();
   if(!ev.down && !chord)back=true;
  }else if(b.edge(ev.time,ev.down)) openMenu=true;
 }
 now=millis();
 if(menu || openMenu){b=BGesture();useActive=false;}
 if(b.single(now)){useActive=true;useAt=now;}
 if(now-useAt>=135)useActive=false;
 float x=0,y=0,z=0;
 bool motion=calibrated && M5.Imu.getAccel(&x,&y,&z);
 float lr=motion?y-neutralY:0, fb=motion?x-x0:0;
 bool play=!menu&&!openMenu;
 keyState(KEY_LEFTARROW,play && lr<-.16f);
 keyState(KEY_RIGHTARROW,play && lr>.16f);
 keyState(KEY_UPARROW,play && b.walk(now));
 keyState(KEY_DOWNARROW,false);
 keyState(KEY_USE,play && useActive);
 keyState(KEY_FIRE,play && M5.BtnA.isPressed());
 if(openMenu)tap(KEY_ESCAPE);
 if(menu){
  if(M5.BtnA.isPressed() && M5.BtnB.isPressed()){
   if(!chord)center();
   chord=true;
  }
  if(!chord){
   if(back)tap(KEY_ESCAPE);
   else if(M5.BtnA.wasPressed())tap(stick_message()?'y':KEY_ENTER);
   int dir=fb>.21f?KEY_UPARROW:fb<-.21f?KEY_DOWNARROW:lr<-.21f?KEY_LEFTARROW:lr>.21f?KEY_RIGHTARROW:0;
   if(dir && (dir!=lastDir || int32_t(now-repeatAt)>=0)){tap(dir);repeatAt=now+330;}
   lastDir=dir;
  }
 }else lastDir=0;
 if(!M5.BtnA.isPressed()&&!M5.BtnB.isPressed())chord=false;
 if(Serial.read()=='?')Serial.printf("StickS3 v2 frames=%lu imu=%d menu=%d walk=%d rgb565=%d psram=%lu\n",(unsigned long)frames,calibrated,menu,held[KEY_UPARROW],M5.Display.getSwapBytes(),(unsigned long)ESP.getFreePsram());
}
extern "C" int alloc_visplanes();
extern "C" int alloc_openings();
extern "C" int alloc_ticdata();
extern "C" int alloc_viewangletox();
void setup(){
 auto cfg=M5.config();
 cfg.internal_imu=true;
 cfg.internal_spk=false;
 cfg.internal_mic=false;
 M5.begin(cfg);
 Serial.begin(115200);
 M5.Display.setRotation(1);
 M5.Display.setSwapBytes(true); // framebuffer contains native RGB565
 M5.Display.setBrightness(148);
 M5.Display.fillScreen(0x0842);
 M5.Display.setTextColor(0xFE49);
 M5.Display.setTextSize(3);
 M5.Display.setCursor(9,8);
 M5.Display.print("FREEDOOM");
 M5.Display.setTextSize(1);
 M5.Display.setTextColor(0xFFFF);
 M5.Display.setCursor(10,43);
 M5.Display.print("TILT   TURN      HOLD B   WALK");
 M5.Display.setCursor(10,58);M5.Display.print("A      FIRE      TAP B    USE");
 M5.Display.setCursor(10,73);M5.Display.print("4x B   MENU      MENU A+B  CENTER");
 M5.Display.setCursor(10,102);M5.Display.setTextSize(2);M5.Display.print("A  START");
 const uint16_t bars[]={0xf800,0x07e0,0x001f};
 for(int i=0;i<3;i++)M5.Display.fillRect(155+24*i,103,22,13,bars[i]);
 frame=(uint16_t*)ps_malloc(240*135*2);
 if(!frame || !alloc_visplanes() || !alloc_openings() || !alloc_ticdata() || !alloc_viewangletox())stick_error("PSRAM unavailable");
}
void loop(){
 if(!started){
  M5.update();
  int cmd=Serial.read();
  if(cmd=='?')Serial.printf("Freedoom ready imu=%d psram=%lu\n",M5.Imu.isEnabled(),(unsigned long)ESP.getFreePsram());
  if(!M5.BtnA.wasClicked() && cmd!='s'){delay(10);return;}
  started=true;center();
  edges=xQueueCreate(32,sizeof(EdgeB));
  if(!edges || xTaskCreatePinnedToCore(readB,"buttonB",3072,nullptr,2,nullptr,1)!=pdPASS)stick_error("B input failed");
  static char args[][20]={"stick","-iwad","doom1.wad","-warp","1","1","-skill","2","-nosound","-mb","5"};
  static char* argv[12]={};
  for(int i=0;i<11;i++)argv[i]=args[i];
  doomgeneric_Create(11,argv);
  xQueueReset(edges);
 }
 pollControls();
 doomgeneric_Tick();
}


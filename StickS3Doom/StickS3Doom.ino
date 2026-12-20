#include <M5Unified.h>
#include "Launch.h"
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
 // Fit the entire 320 x 200 framebuffer in portrait, including the HUD.
 const int w=tall()?135:240,h=tall()?84:135;
 static uint16_t srcX[240];
 static int lastWidth=0;
 if(w!=lastWidth){
  for(int x=0;x<w;x++)srcX[x]=(2*x+1)*320/(2*w);
  lastWidth=w;
 }
 for(int y=0;y<h;y++){
  const auto line=DG_ScreenBuffer+((2*y+1)*200/(2*h))*320;
  for(int x=0;x<w;x++){
   uint32_t c=line[srcX[x]];
   frame[y*w+x]=((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31);
  }
 }
 M5.Display.pushImage(0,tall()?78:0,w,h,frame);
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
 // Rotate the calibrated steering and menu axes with the display.
 const float horizontal=lr,vertical=fb;
 switch(angle){
  case 1:lr=vertical;fb=-horizontal;break;
  case 2:lr=-horizontal;fb=-vertical;break;
  case 3:lr=-vertical;fb=horizontal;break;
 }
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
 if(Serial.read()=='?')Serial.printf("StickS3 v0.3.0 frames=%lu imu=%d menu=%d walk=%d rgb565=%d psram=%lu\n",(unsigned long)frames,calibrated,menu,held[KEY_UPARROW],M5.Display.getSwapBytes(),(unsigned long)ESP.getFreePsram());
}
extern "C" int alloc_visplanes();
extern "C" int alloc_openings();
extern "C" int alloc_ticdata();
extern "C" int alloc_viewangletox();
void setup(){
 auto cfg=M5.config();
 cfg.internal_imu=true;
 cfg.internal_spk=true;
 cfg.internal_mic=false;
 M5.begin(cfg);
 Serial.begin(115200);
 M5.Display.setRotation(1);
 M5.Display.setSwapBytes(true); // framebuffer contains native RGB565
 M5.Display.setBrightness(148);
 loadPins();loadOrientation();
 home();
 frame=(uint16_t*)ps_malloc(240*135*2);
 if(!frame || !alloc_visplanes() || !alloc_openings() || !alloc_ticdata() || !alloc_viewangletox())stick_error("PSRAM unavailable");
}
void loop(){
 if(!started){
  M5.update();
  int cmd=Serial.read();
  if(cmd=='?')Serial.printf("Freedoom ready v0.3.0 angle=%d DO=%u CLK=%u DI=%u CS=%u volume=%u imu=%d psram=%lu\n",angle*90,pins.miso,pins.sck,pins.mosi,pins.cs,volumePct,M5.Imu.isEnabled(),(unsigned long)ESP.getFreePsram());
  if(M5.BtnB.wasHold()){settingsMenu();return;}
  if(M5.BtnB.wasClicked()){setupCard();return;}
  if(!M5.BtnA.wasClicked() && cmd!='s'){delay(10);return;}
  prepareGame();started=true;center();
  if(tall()){
   M5.Display.fillScreen(0x0863);
   middle(16,"FREEDOOM",2,0x7fef);
   middle(48,expanded?"SD  /  36 MAPS":"FLASH  /  9 MAPS");
   middle(177,"TILT  Turn");
   middle(196,"B Walk    A Fire");
   middle(215,"B Use  /  4x B Menu");
  }
  edges=xQueueCreate(32,sizeof(EdgeB));
  if(!edges || xTaskCreatePinnedToCore(readB,"buttonB",3072,nullptr,2,nullptr,1)!=pdPASS)stick_error("B input failed");
  static char args[][20]={"stick","-iwad","doom1.wad","-warp","1","1","-skill","2","-nosound","-mb","5"};
  static char* argv[12]={};
  for(int i=0;i<11;i++)argv[i]=args[i];
  doomgeneric_Create(11,argv);
  xQueueReset(edges);
 }
 fillMusic();
 pollControls();
 doomgeneric_Tick();
}

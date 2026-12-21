#include <Arduino.h>
#include <SPI.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include "world.h"

using namespace adventure;
constexpr int MOSI_PIN=23, SCLK_PIN=18, CS_PIN=15, DC_PIN=2, RST_PIN=4, BL_PIN=32;
#ifndef GAME_BUTTON
#define GAME_BUTTON 0
#endif
#ifndef EXTRA_BUTTON
#define EXTRA_BUTTON -1
#endif
#ifndef TFT_INVERT
#define TFT_INVERT 1
#endif
Adafruit_ST7789 tft(CS_PIN, DC_PIN, RST_PIN);
GFXcanvas16 frame(160,85);
Preferences prefs;
State game;
bool storage=false, dirty=false;
uint8_t view=0;
uint32_t lastTick=0,lastSave=0,lastFrame=0,changed=0,pressedAt=0;
bool raw=false, stable=false, armed=false;
constexpr uint16_t INK=0x10A3, WHITE=0xEF5A, GOLD=0xFDC7, GREEN=0x6D69, RED=0xEAA7, MUTED=0x8C92, BLUE=0x42D1;
uint8_t history[6]={Awoke,Awoke,Awoke,Awoke,Awoke,Awoke};
uint8_t count=0;
void record() {
    if(count<6) ++count;
    for(int i=5;i>0;--i) history[i]=history[i-1];
    history[0]=game.event;
}
void label(int x,int y,const char *s,uint16_t c=WHITE) {
    frame.setCursor(x,y); frame.setTextColor(c); frame.print(s);
}
void bar(int x,int y,int w,int n,int max,uint16_t color) {
    frame.fillRect(x,y,w,4,0x3290);
    frame.fillRect(x,y,w*n/max,4,color);
}
void save() {
    if(storage && dirty && prefs.putBytes("state",&game,sizeof(game))==sizeof(game)) dirty=false;
}
void tree(int x,int y,uint16_t color) {
    frame.fillRect(x-1,y-1,3,7,0x82E5);
    frame.fillTriangle(x,y-13,x-7,y+1,x+7,y+1,color);
    frame.fillTriangle(x,y-9,x-8,y+4,x+8,y+4,color);
}
void hero(int x,int y) {
    frame.fillRect(x-3,y-4,7,8,0xB316);
    frame.fillRect(x-3,y-9,7,5,0xF5D2);
    frame.fillRect(x-4,y-10,9,2,0x8307);
    frame.fillRect(x-3,y+4,2,4,0xB536); frame.fillRect(x+2,y+4,2,4,0xB536);
    frame.drawLine(x+4,y+2,x+8,y-4,WHITE);
    frame.fillRect(x-6,y-2,3,6,0x9B05);
}
void scene() {
    Terrain t=terrain(game.seed,game.x,game.y);
    const uint16_t ground[]={0x32C5,0x6CC8,0x43A8,0x7B87,0x7B69,0x6B86};
    frame.fillRect(0,13,160,44,0x4AF4);
    bool night=(game.steps%12)>=9;
    if(night) frame.fillRect(0,13,160,44,0x18C8);
    frame.fillCircle(135,21,5,night?WHITE:GOLD);
    frame.fillTriangle(0,39,26,18,58,39,0x4B6E);
    frame.fillTriangle(39,39,69,20,112,39,0x3B2C);
    frame.fillTriangle(91,39,126,21,160,39,0x4B6E);
    frame.fillRect(0,38,160,19,ground[t]);
    frame.fillTriangle(69,38,91,38,115,56,0xB44C);
    frame.fillTriangle(69,38,45,56,115,56,0xB44C);
    for(int i=0;i<10;i++){
        uint32_t h=hash(game.seed ^ uint32_t(game.x)*131U ^ uint32_t(game.y)*313U ^ i*171U);
        int x=5+h%150,y=42+(h>>8)%12;
        if(x>60&&x<102) continue;
        if(t==Forest || (t==Marsh && i%2)) tree(x,y,0x24A7);
        else if(t==Town||t==Ruins){
            frame.fillRect(x-5,y-8,10,9,t==Town?0xC50D:0x9C92);
            if(t==Town) frame.fillTriangle(x-7,y-8,x,y-15,x+7,y-8,RED);
            frame.fillRect(x-1,y-4,3,5,INK);
        }else if(t==Marsh)frame.fillRect(x-4,y,8,2,BLUE);
        else frame.drawLine(x,y,x+3,y-2,GREEN);
    }
    hero(80,46 + ((millis()/300)%2));
    label(3,14,terrainName(t),WHITE);
}
void mapView(){
    const uint16_t colors[]={0x2385,0x7588,0x3C4D,0x9C45,0x8B6A,0xD4A7};
    for(int y=-2;y<=2;y++)for(int x=-4;x<=4;x++){
        int px=4+(x+4)*17,py=15+(y+2)*8;
        Terrain t=terrain(game.seed,game.x+x,game.y+y);
        frame.fillRect(px,py,16,7,colors[t]);
        if(t==Town) frame.fillRect(px+6,py+2,4,4,WHITE);
        if(t==Ruins) frame.drawPixel(px+8,py+3,INK);
    }
    frame.drawRect(4+4*17,15+2*8,16,7,GOLD);
    frame.fillCircle(4+4*17+8,15+2*8+3,2,WHITE);
}
void journal(){
    for(int i=0;i<count && i<5;i++) label(3,14+i*8,eventName(history[i]),i?MUTED:WHITE);
}
void draw(){
    if(!frame.getBuffer())return;
    frame.fillScreen(INK); frame.setTextSize(1); frame.setTextWrap(false);
    char b[40];
    snprintf(b,sizeof b,"D%lu  Lv%u  G%u  F%u",(unsigned long)game.day,game.level,game.gold,game.food);
    label(3,2,b,GOLD);
    if(view==0)scene(); else if(view==1)mapView(); else journal();
    snprintf(b,sizeof b,"HP %u/%u",game.hp,game.maxHP); label(3,59,b);
    bar(65,61,46,game.hp,game.maxHP,game.hp<8?RED:GREEN);
    snprintf(b,sizeof b,"Gear %u",game.gear);label(115,59,b,MUTED);
    label(3,68,view==0?eventName(game.event):view==1?"World map / gold=self":"Recent journal",WHITE);
    frame.fillRect(0,77,160,8,0x2948);
    label(2,77,intentName(game.intent),GOLD);
    label(94,77,(millis()/3000)%2?"Hold: goal":"Tap: view",WHITE);
    static uint16_t row[320];
    uint16_t *p=frame.getBuffer();
    for(int y=0;y<85;y++){
        for(int x=0;x<160;x++)row[x*2]=row[x*2+1]=p[y*160+x];
        tft.drawRGBBitmap(0,y*2,row,320,1); tft.drawRGBBitmap(0,y*2+1,row,320,1);
    }
}
bool buttonDown(){
    bool down=digitalRead(GAME_BUTTON)==LOW;
#if EXTRA_BUTTON >= 0
    down=down||digitalRead(EXTRA_BUTTON)==LOW;
#endif
    return down;
}
void updateButton(uint32_t now){
    bool r=buttonDown();
    if(r!=raw){raw=r;changed=now;}
    if(now-changed<30||stable==raw)return;
    stable=raw;
    if(stable){pressedAt=now;armed=true;}
    else if(armed){
        armed=false;
        if(now-pressedAt>=650){cycleIntent(game);dirty=true;}
        else view=(view+1)%3;
        draw();
    }
}
void setup(){
    Serial.begin(115200);
    pinMode(GAME_BUTTON,INPUT_PULLUP);
#if EXTRA_BUTTON >= 0
    pinMode(EXTRA_BUTTON,INPUT_PULLUP);
#endif
    raw=stable=buttonDown();
    pinMode(BL_PIN,OUTPUT);digitalWrite(BL_PIN,LOW);
    SPI.begin(SCLK_PIN,-1,MOSI_PIN,CS_PIN);
    tft.init(170,320);tft.setRotation(1);tft.invertDisplay(TFT_INVERT);
    tft.fillScreen(INK);digitalWrite(BL_PIN,HIGH);
    storage=prefs.begin("adventurer",false);
    if(storage&&prefs.getBytesLength("state")==sizeof(game))prefs.getBytes("state",&game,sizeof(game));
    if(!valid(game)){game=fresh(esp_random());dirty=true;save();}
    record();draw();lastTick=lastSave=lastFrame=millis();
    Serial.println("Adventurer: tap to change view, hold 650ms to change intent.");
}
void loop(){
    uint32_t now=millis();updateButton(now);
    if(now-lastTick>=3000){lastTick=now;tick(game);record();dirty=true;
        Serial.printf("Day %lu: %s\n",(unsigned long)game.day,eventName(game.event));}
    if(now-lastSave>=60000){lastSave=now;save();}
    if(now-lastFrame>=450){lastFrame=now;draw();}
    delay(5);
}

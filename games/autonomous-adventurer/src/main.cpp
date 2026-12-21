#include <Arduino.h>
#include <SPI.h>
#include <BluetoothSerial.h>
#include <atomic>
#include <stdlib.h>
#include <string.h>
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
BluetoothSerial bt;
bool btReady=false;
std::atomic<uint32_t> pairCode{UINT32_MAX};
uint32_t pairStarted=0,shownPair=UINT32_MAX;
State game;
bool storage=false, dirty=false;
uint32_t savedPending=0;
uint8_t view=0;
uint32_t lastTick=0,lastSave=0,lastFrame=0,changed=0,pressedAt=0;
bool raw=false, stable=false, armed=false;
uint8_t pressedEncounter=None;
bool pressedPair=false;
constexpr uint16_t INK=0x10A3, WHITE=0xEF5A, GOLD=0xFDC7, GREEN=0x6D69, RED=0xEAA7, MUTED=0x8C92, BLUE=0x42D1;
void label(int x,int y,const char *s,uint16_t c=WHITE) {
    frame.setCursor(x,y); frame.setTextColor(c); frame.print(s);
}
void bar(int x,int y,int w,int n,int max,uint16_t color) {
    frame.fillRect(x,y,w,4,0x3290);
    frame.fillRect(x,y,w*n/max,4,color);
}
bool save() {
    if(!storage)return false;
    if(!dirty)return true;
    if(prefs.putBytes("state3",&game,sizeof(game))!=sizeof(game))return false;
    dirty=false;savedPending=game.pending.id;return true;
}
void sendSnapshot(){
    if(game.pending.id!=savedPending&&!save()){bt.println("ERR|Expedition save failed; retry");return;}
    char n[32],loc[48],b[900];name(game,n,sizeof n);location(game,loc,sizeof loc);
    String msg;msg.reserve(1600);
    snprintf(b,sizeof b,R"JSON({"v":3,"world":%lu,"name":"%s","background":"%s","location":"%s","day":%lu,"x":%ld,"y":%ld,"level":%u,"hp":%u,"maxHP":%u,"xp":%u,"gold":%u,"food":%u,"weapon":"%s","armor":"%s","charm":"%s","goal":"%s","advice":"%s","event":"%s","courage":%u,"curiosity":%u,"caution":%u,"greed":%u,"wins":%u,"relics":%u,"ruins":%u,"avoids":%u,)JSON",
        (unsigned long)game.seed,n,background(game),loc,(unsigned long)game.day,(long)game.x,(long)game.y,game.level,game.hp,game.maxHP,game.xp,game.gold,game.food,weaponName(game.weapon),armorName(game.armor),charmName(game.charm),goalName(game.goal),intentName(game.intent),eventName(game.event),trait(game.seed,Courage),trait(game.seed,Curiosity),trait(game.seed,Caution),trait(game.seed,Greed),game.victories,game.relics,game.discoveries,game.avoids);
    msg+=b;msg+=R"JSON("map":")JSON";
    for(int y=-4;y<=4;y++)for(int x=-4;x<=4;x++)msg+=char('0'+terrain(game.seed,game.x+x,game.y+y));
    msg+=R"JSON(","journal":[)JSON";
    for(unsigned i=0;i<game.journalCount;i++){
        auto &e=game.journal[i];
        snprintf(b,sizeof b,R"JSON(%s"D%lu: %s (%ld,%ld)")JSON",i?",":"",(unsigned long)e.day,eventName(e.event),(long)e.x,(long)e.y);msg+=b;
    }
    snprintf(b,sizeof b,R"JSON(],"pending":%lu,"mazeSeed":%lu,"ruinX":%ld,"ruinY":%ld,"ruinDay":%lu,"lastCompleted":%lu})JSON",(unsigned long)game.pending.id,(unsigned long)game.pending.seed,(long)game.pending.x,(long)game.pending.y,(unsigned long)game.pending.day,(unsigned long)game.lastCompleted);
    msg+=b;bt.println(msg);
}
bool parseU32(const char *s,uint32_t &n){
    if(!*s)return false;
    uint64_t value=0;
    for(;*s;s++){if(*s<'0'||*s>'9')return false;value=value*10+(*s-'0');if(value>UINT32_MAX)return false;}
    n=uint32_t(value);return true;
}
void handleCommand(char *line){
    if(!strcmp(line,"GET")){sendSnapshot();return;}
    if(!strcmp(line,"SAVE")){
        bt.println(save()?"OK|Saved":"ERR|Save failed");return;
    }
    if(!strncmp(line,"ADVICE ",7)){
        uint32_t n;if(!parseU32(line+7,n)||n>SeekTown){bt.println("ERR|Unknown advice");return;}
        if(n==SeekRuins&&game.pending.id){bt.println("ERR|Finish the active ruin first");return;}
        game.intent=n;dirty=true;bt.println("OK|Advice received");sendSnapshot();return;
    }
    if(!strncmp(line,"COMPLETE ",9)){
        char *id=line+9,*seed=strchr(id,' ');
        if(!seed){bt.println("ERR|Invalid completion");return;}*seed++=0;
        char *route=strchr(seed,' ');if(!route){bt.println("ERR|Invalid completion");return;}*route++=0;
        uint32_t i,k;if(!parseU32(id,i)||!parseU32(seed,k)||!i){bt.println("ERR|Invalid expedition");return;}
        if(game.lastCompleted==i&&game.lastCompletedSeed==k){bt.println("OK|Already rewarded");sendSnapshot();return;}
        State before=game;
        if(!completeExpedition(game,i,k,route)){bt.println("ERR|Invalid route or expired expedition");return;}
        dirty=true;
        if(!save()){game=before;dirty=true;bt.println("ERR|Save failed; retry");return;}
        bt.println("OK|Expedition completed");sendSnapshot();return;
    }
    bt.println("ERR|Unknown command");
}
void updateBluetooth(){
    static char line[240];static unsigned used=0;static bool overflow=false,hadClient=false;
    if(!btReady)return;
    bool client=bt.hasClient();
    if(client!=hadClient){used=0;overflow=false;hadClient=client;}
    if(!client)return;
    // Bound per-loop work and discard oversized or malformed commands.
    for(unsigned i=0;i<256&&bt.available();i++){
        int c=bt.read();if(c=='\r')continue;
        if(c=='\n'){if(!overflow&&used){line[used]=0;handleCommand(line);}used=0;overflow=false;}
        else if(c<32||c>126||used>=sizeof(line)-1)overflow=true;
        else if(!overflow)line[used++]=char(c);
    }
}
void tree(int x,int y,uint16_t color) {
    frame.fillRect(x-1,y-1,3,7,0x82E5);
    frame.fillTriangle(x,y-13,x-7,y+1,x+7,y+1,color);
    frame.fillTriangle(x,y-9,x-8,y+4,x+8,y+4,color);
}
void hero(int x,int y) {
    static const uint16_t cloaks[]={0xB316,0x2D0C,0x9A83,0x4AB7,0xB44C,0xA93A};
    uint16_t cloak=cloaks[hash(game.seed)%6];
    uint16_t armor=game.armor>=3?0xAD75:cloak;
    frame.fillRect(x-6,y+8,13,2,0x2945);
    frame.fillRect(x-3,y-4,7,8,armor);
    frame.fillRect(x-3,y-9,7,5,0xF5D2);
    frame.fillRect(x-4,y-10,9,2,0x8307);
    frame.drawPixel(x+2,y-7,INK);
    bool stride=game.goal!=Rest&&((millis()/300)%2);
    frame.fillRect(x-3-(stride?1:0),y+4,2,4,0xB536);
    frame.fillRect(x+2+(stride?1:0),y+4,2,4,0xB536);
    if(game.weapon)frame.drawLine(x+4,y+2,x+8,y-4,WHITE);
    else frame.drawLine(x+4,y+4,x+6,y-2,0xB44C);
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
    if(game.goal==Rest){
        int f=millis()/200%3;
        frame.fillRect(92,52,12,2,0x82E5);
        frame.fillTriangle(94,52,98,42-f,102,52,RED);
        frame.fillTriangle(96,52,99,46+f,101,52,GOLD);
    }
    hero(80,46);
    char place[45];location(game,place,sizeof place);
    frame.fillRect(0,13,160,9,INK);label(3,14,place,WHITE);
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
    char b[40];
    for(int i=0;i<game.journalCount&&i<5;i++){
        snprintf(b,sizeof b,"%lu %.20s",(unsigned long)game.journal[i].day,eventName(game.journal[i].event));
        label(3,14+i*8,b,i?MUTED:WHITE);
    }
}
void character(){
    char b[40];name(game,b,sizeof b);label(3,14,b,GOLD);
    label(3,23,background(game),MUTED);
    snprintf(b,sizeof b,"Courage %u  Curiosity %u",trait(game.seed,Courage),trait(game.seed,Curiosity));label(3,33,b);
    snprintf(b,sizeof b,"Caution %u   Greed %u",trait(game.seed,Caution),trait(game.seed,Greed));label(3,42,b);
    snprintf(b,sizeof b,"Wins %u  Relics %u",game.victories,game.relics);label(3,51,b,GREEN);
}
void equipment(){
    char b[40];
    snprintf(b,sizeof b,"Weapon: %s",weaponName(game.weapon));label(3,14,b,GOLD);
    snprintf(b,sizeof b,"Armor: %s",armorName(game.armor));label(3,24,b);
    snprintf(b,sizeof b,"Charm: %s",charmName(game.charm));label(3,34,b);
    snprintf(b,sizeof b,"Relics %u  Ruins %u",game.relics,game.discoveries);label(3,44,b,MUTED);
}
void encounterView(){
    char b[40];frame.fillRect(5,14,150,60,INK);
    frame.drawRect(5,14,150,60,GOLD);
    label(10,19,game.encounter==Wildlife?"Wild beast ahead!":"An ancient ruin",GOLD);
    label(10,30,game.encounter==Wildlife?"Fight or slip away?":"Enter or walk past?");
    label(12,43,game.decision==0?">":" ",GOLD);
    label(24,43,game.encounter==Wildlife?"Fight":"Enter",game.decision==0?WHITE:MUTED);
    label(12,53,game.decision==1?">":" ",GOLD);
    label(24,53,game.encounter==Wildlife?"Avoid":"Leave",game.decision==1?WHITE:MUTED);
    snprintf(b,sizeof b,"Auto in ~%us",game.wait*3);
    label(77,64,b,MUTED);
}
void draw(){
    if(!frame.getBuffer())return;
    frame.fillScreen(INK);frame.setTextSize(1);frame.setTextWrap(false);
    char b[48];
    snprintf(b,sizeof b,"D%lu  Lv%u  G%u  F%u",(unsigned long)game.day,game.level,game.gold,game.food);
    label(3,2,b,GOLD);
    if(pairCode.load()!=UINT32_MAX){
        label(4,20,"Bluetooth pairing",GOLD);
        snprintf(b,sizeof b,"Code: %06lu",(unsigned long)pairCode.load());label(4,33,b);
        label(4,46,"Match phone code.");
        label(4,58,"Hold: yes / Tap: no");
    }else if(game.encounter!=None){
        encounterView();
        frame.fillRect(0,77,160,8,0x2948);label(2,77,"Tap: pick   Hold: confirm");
    }else{
        if(view==0)scene();else if(view==1)mapView();else if(view==2)character();else if(view==3)equipment();else journal();
        snprintf(b,sizeof b,"HP %u/%u",game.hp,game.maxHP);label(3,59,b);
        bar(65,61,46,game.hp,game.maxHP,game.hp<8?RED:GREEN);
        snprintf(b,sizeof b,"XP %u",game.xp);label(115,59,b,MUTED);
        label(3,68,game.pending.id&&view==0?"Ruin ready on phone":view==0?eventName(game.event):view==1?"Map / gold=self":view==2?"Character":view==3?"Equipment":"Recent journal",WHITE);
        frame.fillRect(0,77,160,8,0x2948);
        label(2,77,(millis()/3000)%2?intentName(game.intent):goalName(game.goal),GOLD);
        label(94,77,(millis()/3000)%2?"Hold: goal":"Tap: view",WHITE);
    }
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
    if(stable){pressedAt=now;armed=true;pressedEncounter=game.encounter;pressedPair=pairCode.load()!=UINT32_MAX;}
    else if(armed){
        armed=false;
        if(pressedPair){
            if(pairCode.exchange(UINT32_MAX)!=UINT32_MAX)bt.confirmReply(now-pressedAt>=650);
        }else if(pairCode.load()==UINT32_MAX&&pressedEncounter==game.encounter){
            if(game.encounter!=None){
                if(now-pressedAt>=650){uint32_t old=game.pending.id;resolve(game,game.decision==0);if(old!=game.pending.id){dirty=true;save();}}
                else game.decision=1-game.decision;
                dirty=true;
            }else if(now-pressedAt>=650){cycleIntent(game);dirty=true;}
            else view=(view+1)%5;
        }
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
    if(storage&&prefs.getBytesLength("state3")==sizeof(game))prefs.getBytes("state3",&game,sizeof(game));
    if(!valid(game)){
        StateV2 v2{};
        if(storage&&prefs.getBytesLength("state2")==sizeof(v2))prefs.getBytes("state2",&v2,sizeof(v2));
        LegacyState old{};
        if(storage&&prefs.getBytesLength("state")==sizeof(old))prefs.getBytes("state",&old,sizeof(old));
        if(validV2(v2)){game=migrateV2(v2);Serial.println("Migrated v0.2 save.");}
        else if(legacyValid(old)){game=migrate(old);Serial.println("Migrated v0.1 save.");}
        else game=fresh(esp_random());
        dirty=true;save();
    }
    if(valid(game)&&!dirty)savedPending=game.pending.id;
    bt.enableSSP();
    bt.onConfirmRequest([](uint32_t code){pairCode.store(code);});
    bt.onAuthComplete([](boolean){pairCode.store(UINT32_MAX);});
    btReady=bt.begin("Pocket Adventurer");
    Serial.printf("Bluetooth: %s\n",btReady?"ready":"unavailable");
    draw();lastTick=lastSave=lastFrame=millis();
    Serial.println("Adventurer v0.3 Companion: tap to change view, hold 650ms for advice. Encounters: tap selects, hold confirms.");
}
void loop(){
    uint32_t now=millis();updateButton(now);
    uint32_t code=pairCode.load();
    if(code!=shownPair){shownPair=code;pairStarted=now;draw();}
    if(code!=UINT32_MAX&&now-pairStarted>30000){pairCode.store(UINT32_MAX);bt.confirmReply(false);}
    updateBluetooth();
    if(now-lastTick>=3000){lastTick=now;uint32_t old=game.pending.id;tick(game);dirty=true;
        if(old!=game.pending.id)save();
        Serial.printf("Day %lu: %s\n",(unsigned long)game.day,eventName(game.event));}
    if(now-lastSave>=60000){lastSave=now;save();}
    if(now-lastFrame>=450){lastFrame=now;draw();}
    delay(5);
}

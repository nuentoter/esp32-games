#include <Arduino.h>
#include <SPI.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include "fishing.h"

using namespace fishgame;
constexpr int MOSI_PIN=23,SCLK_PIN=18,CS_PIN=15,DC_PIN=2,RST_PIN=4,BL_PIN=32;
#ifndef GAME_BUTTON
#define GAME_BUTTON 0
#endif
#ifndef EXTRA_BUTTON
#define EXTRA_BUTTON -1
#endif
#ifndef TFT_INVERT
#define TFT_INVERT 1
#endif
Adafruit_ST7789 tft(CS_PIN,DC_PIN,RST_PIN);
GFXcanvas16 frame(160,85);
Preferences prefs;
State state;
Session game;
enum View { Lake, Menu, Waters, Baits, Rod, Line, Journal };
View view=Lake;
uint8_t cursor=0;
bool storage=false, raw=false, down=false, longHandled=false, dirty=false;
Phase pressedPhase=Idle;
uint32_t changed=0,pressed=0,lastTick=0,lastDraw=0,lastSave=0,noticeUntil=0;
const char* notice="";
constexpr uint16_t INK=0x1084,WHITE=0xEF5B,GOLD=0xFDE7,GREEN=0x87AB,RED=0xFA87,MUTED=0x9CD3,BLUE=0x5D9D;
void textAt(int x,int y,const char*s,uint16_t c=WHITE){frame.setCursor(x,y);frame.setTextColor(c);frame.print(s);}
void message(const char*s){notice=s;noticeUntil=millis()+1800;}
void save(){if(storage&&dirty){Save data=pack(state);if(prefs.putBytes("state1",&data,sizeof data)==sizeof data){dirty=false;lastSave=millis();}else message("Save failed");}}
uint16_t rgb(unsigned r,unsigned g,unsigned b){return uint16_t(((r&248)<<8)|((g&252)<<3)|(b>>3));}
void landscape(){
    bool day=daytime(state);unsigned loc=state.location;Weather w=weather(state);
    for(int y=0;y<48;y++){
        int r=day?52+y*2:10+y/3,g=day?103+y*2:20+y/2,b=day?143+y:49+y;
        if(w==Overcast||w==Rain||w==Fog){r=(r+100)/2;g=(g+115)/2;b=(b+120)/2;}
        frame.drawFastHLine(0,y,160,rgb(r,g,b));
    }
    frame.fillCircle(126,24,7,day?0xff32:0xdf5d);
    if(!day){frame.fillCircle(129,21,6,rgb(16,32,72));for(int i=0;i<15;i++){uint32_t h=hash(i+state.seed);frame.drawPixel(h%160,12+(h>>8)%19,0xc6db);}}
    for(int x=0;x<160;x++){
        int ridge=loc>=Cove?36+int(hash(x/16+loc)%4):32+int(hash(x/9+loc)%9);
        frame.drawFastVLine(x,ridge,48-ridge,day?0x4bc9:0x21c7);
    }
    if(loc<Cove){
        for(int x=0;x<160;x+=9){int h=7+hash(state.seed+loc*200+x)%12;uint16_t c=day?0x2367:0x1145;frame.fillTriangle(x-5,46,x,46-h,x+5,46,c);frame.drawFastVLine(x,43,5,0x39a6);}
    }else if(loc==Cove){frame.fillTriangle(0,47,18,31,45,47,0x6329);frame.fillTriangle(145,47,157,26,170,47,0x73ab);}
    uint16_t water=day?uint16_t(loc==Fen?0x3a87:0x3451):0x19ab;
    frame.fillRect(0,48,160,28,water);
    for(unsigned i=0;i<22;i++){
        unsigned h=hash(state.seed+i*71+loc*354);int x=(h%160+millis()/400*(1+i%2))%160,y=49+(h>>10)%25;
        frame.drawFastHLine(x,y,3+(h>>18)%18,day?0x6e17:0x3290);
    }
    if(w==Rain){for(int i=0;i<15;i++){unsigned h=hash(i+state.seed);int x=(h%160+millis()/35)%160,y=13+(h/256+millis()/25)%58;frame.drawLine(x,y,x-2,y+4,0x9d78);}}
    frame.fillTriangle(0,62,0,76,41,76,0x4265);frame.fillRect(0,72,28,4,0x7b89);
    if(loc==Fen||loc==Pond){for(int i=0;i<7;i++){int x=3+i*4;frame.drawLine(x,72,x-2,59+i%3,0x9d89);frame.drawLine(x,72,x+3,61,0x84c5);}}
    frame.fillCircle(20,57,3,0xd58a);frame.fillRect(17,60,7,9,0xae26);frame.drawLine(17,68,12,72,INK);frame.drawLine(22,68,27,72,INK);
    frame.drawLine(23,62,43,41,0xeba8);
    if(game.phase==Waiting||game.phase==Bite||game.phase==Fighting){
        int x=103+int((millis()/250)%3)-1,y=57+(game.phase==Bite?int((millis()/100)%4):0);
        frame.drawLine(43,41,x,y,0xce3a);
        frame.fillRect(x-1,y-3,3,3,WHITE);frame.fillRect(x-1,y,3,2,RED);
        if(game.phase==Bite||(game.phase==Fighting&&game.pull)){frame.drawCircle(x,y,5+(millis()/100)%5,WHITE);}
    }
}
void fishSprite(int x,int y,const Species&f){
    frame.fillTriangle(x-13,y,x-24,y-9,x-24,y+9,f.color);
    frame.fillRoundRect(x-15,y-8,34,17,8,f.color);
    frame.fillTriangle(x-5,y-7,x+3,y-15,x+9,y-7,f.color);
    frame.drawFastHLine(x-10,y+3,23,0xbdf5);frame.fillCircle(x+12,y-3,2,WHITE);frame.drawPixel(x+13,y-3,INK);
}
void header(const char*title){frame.fillRect(0,0,160,11,INK);textAt(3,2,title,GOLD);}
void footer(const char*s){frame.fillRect(0,76,160,9,INK);textAt(2,77,s);}
void meter(int x,int y,int w,int value,int max,uint16_t c){frame.fillRect(x,y,w,5,0x3188);frame.fillRect(x,y,w*value/max,5,c);}
void renderLake(){
    landscape();header(waterName(state.location));char b[32];
    snprintf(b,sizeof b,"%02lu:%02lu",(unsigned long)(state.minute/60%24),(unsigned long)(state.minute%60));textAt(127,2,b);
    textAt(3,13,weatherName(weather(state)),INK);textAt(3,22,seasonName(state),INK);
    if(game.phase==Idle){snprintf(b,sizeof b,"%s  %lu coins",baitName(state.bait),(unsigned long)state.coins);frame.fillRect(0,66,160,10,INK);textAt(3,67,b,GOLD);footer("Tap cast / Hold menu");}
    if(game.phase==Waiting)footer("Waiting for a bite...");
    if(game.phase==Bite){frame.fillRect(49,31,76,13,INK);textAt(58,34,"BITE! TAP",GOLD);footer("Tap now to hook!");}
    if(game.phase==Fighting){
        frame.fillRect(0,60,160,16,INK);
        textAt(3,60,"LINE",game.tension>=80?RED:WHITE);meter(31,61,92,game.tension,100,game.tension>=80?RED:game.tension<=15?GOLD:GREEN);
        textAt(127,60,game.pull==2?"RUN!":(game.tension<=15?"REEL":" " ),GOLD);
        textAt(3,68,"LAND");meter(31,69,123,game.progress,1000,BLUE);footer("Hold reel / Release ease");
    }
    if(game.phase==Landed){
        const Species& f=species[game.selected];frame.fillRect(7,18,146,55,INK);
        textAt(11,21,f.name,GOLD);fishSprite(117,46,f);
        snprintf(b,sizeof b,"%ug",game.grams);textAt(11,33,b);
        snprintf(b,sizeof b,"+%u coins",game.reward);textAt(11,43,b);
        textAt(11,53,rarityName(f.rarity),GREEN);textAt(11,63,game.newSpecies?"New species!":game.record?"New record!":"Released safely");
        footer("Tap to continue");
    }
    if(game.phase==Escaped){frame.fillRect(15,31,130,21,INK);textAt(20,38,failureName(game.failure),GOLD);footer("Tap to continue");}
}
const char* menuNames[]={"Travel waters","Change bait","Upgrade rod","Upgrade line","Fish journal","Back to water"};
void row(int y,const char*s,bool active){if(active)frame.fillRect(2,y-1,156,10,0x39c9);textAt(6,y,s,active?GOLD:WHITE);}
void renderMenu(){
    frame.fillScreen(INK);char b[32];
    if(view==Menu){header("Tackle box");snprintf(b,sizeof b,"%lu",(unsigned long)state.coins);textAt(124,2,b);for(int i=0;i<6;i++)row(14+i*10,menuNames[i],cursor==i);}
    if(view==Waters){header("Choose water");if(cursor==WATER_COUNT){textAt(8,32,"Back to tackle box");}else{const unsigned u=unlockAt(cursor);textAt(8,19,waterName(cursor),GOLD);snprintf(b,sizeof b,"Water %u / %u",cursor+1,WATER_COUNT);textAt(8,32,b);if(unlocked(state,cursor))textAt(8,45,"Hold to travel",GREEN);else{snprintf(b,sizeof b,"Find %u species first",u);textAt(8,45,b,RED);}}}
    if(view==Baits){header("Select bait");if(cursor==BAIT_COUNT)textAt(8,32,"Back to tackle box");else{textAt(8,19,baitName(cursor),GOLD);textAt(8,35,"Unlimited bait");textAt(8,47,cursor==state.bait?"Currently equipped":"Hold to equip",GREEN);}}
    if(view==Rod||view==Line){bool rod=view==Rod;unsigned lv=rod?state.rod:state.line;header(rod?"Rod workshop":"Line workshop");snprintf(b,sizeof b,"Level %u / 5",lv+1);textAt(8,18,b,GOLD);textAt(8,30,rod?"Faster reeling":"Stronger tension limit");if(lv<4){snprintf(b,sizeof b,"Upgrade: %lu coins",(unsigned long)(rod?rodCost(state):lineCost(state)));textAt(8,43,b);row(57,cursor?"Back":"Buy upgrade",true);}else{row(43,"Max level - Back",true);}}
    if(view==Journal){header("Catch journal");snprintf(b,sizeof b,"%u/%u found",unique(state),FISH_COUNT);textAt(91,2,b);auto&r=state.records[cursor];snprintf(b,sizeof b,"Species %u / %u",cursor+1,FISH_COUNT);textAt(8,16,b,MUTED);if(r.caught){textAt(8,29,species[cursor].name,GOLD);fishSprite(122,53,species[cursor]);snprintf(b,sizeof b,"Caught: %u",r.caught);textAt(8,44,b);snprintf(b,sizeof b,"Best: %ug",r.bestGrams);textAt(8,56,b);}else{textAt(8,32,"Undiscovered fish");textAt(8,48,"Try other baits/waters",MUTED);}}
    footer(view==Journal?"Tap next / Hold back":"Tap next / Hold select");
}
void draw(){if(view==Lake)renderLake();else renderMenu();if(int32_t(noticeUntil-millis())>0){frame.fillRect(0,64,160,12,INK);textAt(3,66,notice,GOLD);}
    static uint16_t rowPixels[640];const uint16_t*p=frame.getBuffer();
    for(int y=0;y<85;y++){for(int x=0;x<160;x++){rowPixels[x*2]=rowPixels[x*2+1]=rowPixels[320+x*2]=rowPixels[320+x*2+1]=p[y*160+x];}tft.drawRGBBitmap(0,y*2,rowPixels,320,2);}
}
void backMenu(){view=Menu;cursor=0;}
void select(){
    if(view==Lake){if(game.phase==Idle){backMenu();}return;}
    if(view==Menu){switch(cursor){case 0:view=Waters;cursor=state.location;break;case 1:view=Baits;cursor=state.bait;break;case 2:view=Rod;cursor=0;break;case 3:view=Line;cursor=0;break;case 4:view=Journal;cursor=0;break;default:view=Lake;break;}return;}
    if(view==Waters){if(cursor==WATER_COUNT){backMenu();return;}if(!unlocked(state,cursor)){message("Water is locked");return;}state.location=cursor;dirty=true;save();view=Lake;}
    else if(view==Baits){if(cursor==BAIT_COUNT){backMenu();return;}state.bait=cursor;dirty=true;save();view=Lake;}
    else if(view==Journal)backMenu();
    else if(view==Rod||view==Line){bool rod=view==Rod;if(cursor||(rod?state.rod:state.line)>=4){backMenu();return;}if(buy(state,rod)){dirty=true;save();message("Upgrade purchased");}else message("Not enough coins");}
}
void shortPress(){
    if(view==Lake){if(pressedPhase==game.phase||(pressedPhase==Waiting&&game.phase==Bite)){tap(state,game);dirty=true;if(game.phase==Escaped)save();}return;}
    unsigned n=view==Menu?6:view==Waters?WATER_COUNT+1:view==Baits?BAIT_COUNT+1:view==Journal?FISH_COUNT:2;cursor=(cursor+1)%n;
}
bool button(){return digitalRead(GAME_BUTTON)==LOW||(EXTRA_BUTTON>=0&&digitalRead(EXTRA_BUTTON)==LOW);}
void input(uint32_t now){
    bool r=button();if(r!=raw){raw=r;changed=now;}
    if(raw!=down&&now-changed>=25){
        down=raw;
        if(down){pressed=now;pressedPhase=game.phase;longHandled=(view==Lake&&game.phase==Fighting);}
        else if(!longHandled)shortPress();
    }
    if(down&&!longHandled&&now-pressed>=650&&(view!=Lake||pressedPhase==Idle)&&game.phase==Idle){longHandled=true;select();}
}
void setup(){
    Serial.begin(115200);pinMode(GAME_BUTTON,INPUT_PULLUP);if(EXTRA_BUTTON>=0)pinMode(EXTRA_BUTTON,INPUT_PULLUP);
    pinMode(BL_PIN,OUTPUT);digitalWrite(BL_PIN,LOW);SPI.begin(SCLK_PIN,-1,MOSI_PIN,CS_PIN);
    tft.init(170,320);tft.setRotation(1);tft.invertDisplay(TFT_INVERT);tft.fillScreen(INK);digitalWrite(BL_PIN,HIGH);frame.setTextSize(1);frame.setTextWrap(false);
    storage=prefs.begin("pocketfish",false);Save data{};
    if(!storage||prefs.getBytesLength("state1")!=sizeof data||prefs.getBytes("state1",&data,sizeof data)!=sizeof data||!unpack(data,state)){state=fresh(esp_random());dirty=true;save();}
    if(!storage)message("Storage unavailable");
    lastTick=lastSave=lastDraw=millis();Serial.println("Pocket Fishing v0.1 ready");draw();
}
void loop(){
    uint32_t now=millis();input(now);
    for(int i=0;i<5&&now-lastTick>=100;i++){
        lastTick+=100;Phase old=game.phase;uint32_t oldMinute=state.minute;tick(state,game,down&&view==Lake);
        if(state.minute!=oldMinute)dirty=true;
        if(old!=game.phase&&(game.phase==Landed||game.phase==Escaped)){dirty=true;save();if(down)longHandled=true;}
    }
    if(now-lastTick>500)lastTick=now;
    if(dirty&&now-lastSave>=60000)save();
    if(now-lastDraw>=150){lastDraw=now;draw();}
    delay(5);
}

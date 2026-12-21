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
#include "landscape.h"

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
    if(prefs.putBytes("state7",&game,sizeof(game))!=sizeof(game))return false;
    dirty=false;savedPending=game.pending.id;return true;
}
void sendSnapshot(){
    if(game.pending.id!=savedPending&&!save()){bt.println("ERR|Expedition save failed; retry");return;}
    char n[32],loc[48],b[900];name(game,n,sizeof n);location(game,loc,sizeof loc);
    String msg;msg.reserve(6800);
    snprintf(b,sizeof b,R"JSON({"v":3,"world":%lu,"name":"%s","background":"%s","location":"%s","day":%lu,"x":%ld,"y":%ld,"level":%u,"hp":%u,"maxHP":%u,"xp":%u,"gold":%u,"food":%u,"weapon":"%s","armor":"%s","charm":"%s","goal":"%s","advice":"%s","event":"%s","courage":%u,"curiosity":%u,"caution":%u,"greed":%u,"wins":%u,"relics":%u,"ruins":%u,"avoids":%u,)JSON",
        (unsigned long)game.seed,n,background(game),loc,(unsigned long)game.day,(long)game.x,(long)game.y,game.level,game.hp,game.maxHP,game.xp,game.gold,game.food,weaponName(game.weapon),armorName(game.armor),charmName(game.charm),goalName(game.goal),intentName(game.intent),eventName(game.event),trait(game,Courage),trait(game,Curiosity),trait(game,Caution),trait(game,Greed),game.victories,game.relics,game.discoveries,game.avoids);
    msg+=b;msg+=R"JSON("map":")JSON";
    for(int y=-4;y<=4;y++)for(int x=-4;x<=4;x++)msg+=char('0'+terrain(game.seed,game.x+x,game.y+y));
    msg+=R"JSON(","journal":[)JSON";
    for(unsigned i=0;i<game.journalCount;i++){
        auto &e=game.journal[i];
        snprintf(b,sizeof b,R"JSON(%s"D%lu: %s (%ld,%ld)")JSON",i?",":"",(unsigned long)e.day,eventName(e.event),(long)e.x,(long)e.y);msg+=b;
    }
    snprintf(b,sizeof b,R"JSON(],"pending":%lu,"mazeSeed":%lu,"ruinX":%ld,"ruinY":%ld,"ruinDay":%lu,"lastCompleted":%lu})JSON",(unsigned long)game.pending.id,(unsigned long)game.pending.seed,(long)game.pending.x,(long)game.pending.y,(unsigned long)game.pending.day,(unsigned long)game.lastCompleted);
    // Preserve the existing protocol shape for maze compatibility, add versioned fields.
    msg+=b;msg.remove(msg.length()-1);
    char w[48],a[48];itemName(game,true,w,sizeof w);itemName(game,false,a,sizeof a);
    snprintf(b,sizeof b,R"JSON(,"release":7,"kind":%u,"attack":%u,"defense":%u,"season":"%s","weather":"%s","temperature":%d,"weaponTitle":"%s","armorTitle":"%s","weaponCondition":%u,"armorCondition":%u,"weaponQuality":%u,"armorQuality":%u,"weaponDay":%lu,"armorDay":%lu,"questsDone":%u,"met":%u,"questActive":%u,"quest":"%s","questProgress":%u,"questTarget":%u,"questX":%ld,"questY":%ld,"towns":[)JSON",game.challenge.type,game.challenge.attack,game.challenge.armor,seasonName(season(game)),weatherName(weather(game)),temperature(game),w,a,game.weaponCondition,game.armorCondition,game.weaponQuality,game.armorQuality,(unsigned long)game.weaponDay,(unsigned long)game.armorDay,game.questsDone,game.met,game.quest.active,questName(game.quest.kind),game.quest.progress,game.quest.target,(long)game.quest.x,(long)game.quest.y);
    msg+=b;
    for(unsigned i=0;i<game.townCount;i++){
        auto &t=game.towns[i];char town[28],npc[40];settlementName(game,t.x,t.y,town,sizeof town);npcName(game,t.x,t.y,npc,sizeof npc);
        snprintf(b,sizeof b,R"JSON(%s{"name":"%s","npc":"%s","x":%ld,"y":%ld,"visits":%u,"reputation":%d,"stock":%u,"day":%lu})JSON",i?",":"",town,npc,(long)t.x,(long)t.y,t.visits,t.reputation,t.stock,(unsigned long)t.lastVisit);msg+=b;
    }
    msg+="]";
    char companion[40]="None";if(game.companionActive)npcName(game,game.companionX,game.companionY,companion,sizeof companion);
    char pet[40];petName(game,pet,sizeof pet);
    snprintf(b,sizeof b,R"JSON(,"companion":"%s","generation":%u,"age":%u,"title":"%s","ambition":"%s","ambitionProgress":%u,"ambitionTarget":%u,"ambitionsDone":%u,"home":"%s","homeLevel":%u,"homeX":%ld,"homeY":%ld,"pet":"%s","petBond":%u,"retired":%u,"retireEligible":%u,"retireAdvice":%u,"successorReady":%u,"chainStage":%u,"chainsDone":%u,"legacy":[)JSON",companion,game.generation,age(game),title(game),ambitionName(game.ambition),game.ambitionProgress,game.ambitionTarget,game.ambitionsDone,homeName(game.homeLevel),game.homeLevel,(long)game.homeX,(long)game.homeY,pet,game.petBond,game.retired,retireEligible(game),game.retireAdvice,successionReady(game),game.chainStage,game.chainsDone);msg+=b;
    for(unsigned i=0;i<game.legacyCount;i++){
        const auto &r=game.legacy[i];char who[32];identityName(r.identity,game.seed,who,sizeof who);
        snprintf(b,sizeof b,R"JSON(%s{"name":"%s","generation":%u,"start":%lu,"end":%lu,"age":%u,"level":%u,"wins":%u,"relics":%u,"quests":%u,"ambitions":%u})JSON",i?",":"",who,r.generation,(unsigned long)r.startDay,(unsigned long)r.endDay,r.age,r.level,r.wins,r.relics,r.quests,r.ambitions);msg+=b;
    }
    msg+="],\"life\":[";
    for(unsigned i=0;i<game.lifeCount;i++){
        const auto &r=game.life[i];const char *description=r.event==AmbitionFulfilled?ambitionName(r.value):eventName(r.event);
        snprintf(b,sizeof b,R"JSON(%s{"day":%lu,"generation":%u,"event":"%s","value":%u})JSON",i?",":"",(unsigned long)r.day,r.generation,description,r.value);msg+=b;
    }
    msg+="]}";bt.println(msg);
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
    if(!strcmp(line,"RETIRE")){
        if(game.retired||!retireEligible(game)){bt.println("ERR|Retirement advice is available at age 50");return;}
        State before=game;game.retireAdvice=1;game.intent=Explore;dirty=true;
        if(!save()){game=before;dirty=true;bt.println("ERR|Save failed; retry");return;}
        bt.println("OK|Retirement advice received");sendSnapshot();return;
    }
    if(!strcmp(line,"HEIR")){
        State before=game;
        if(!succeed(game)){bt.println("ERR|Retire and finish the expedition first");return;}
        dirty=true;if(!save()){game=before;dirty=true;bt.println("ERR|Save failed; retry");return;}
        bt.println("OK|Successor begins");sendSnapshot();return;
    }
    if(!strncmp(line,"ADVICE ",7)){
        uint32_t n;if(!parseU32(line+7,n)||n>SeekTown){bt.println("ERR|Unknown advice");return;}
        if(n==SeekRuins&&game.pending.id){bt.println("ERR|Finish the active ruin first");return;}
        if(game.retired){bt.println("ERR|Your adventurer has retired");return;}
        game.intent=n;if(n==Explore)game.retireAdvice=0;dirty=true;bt.println("OK|Advice received");sendSnapshot();return;
    }
    if(!strncmp(line,"COMPLETE ",9)){
        char *id=line+9,*seed=strchr(id,' ');
        if(!seed){bt.println("ERR|Invalid completion");return;}*seed++=0;
        char *route=strchr(seed,' ');if(!route){bt.println("ERR|Invalid completion");return;}*route++=0;
        uint32_t i,k;if(!parseU32(id,i)||!parseU32(seed,k)||!i){bt.println("ERR|Invalid expedition");return;}
        if(game.lastCompleted==i&&game.lastCompletedSeed==k){bt.println("OK|Already rewarded");sendSnapshot();return;}
        State before=game;
        if(!completeExpedition(game,i,k,route)){bt.println("ERR|Invalid route or expired expedition; check app version");return;}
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
void scene(){
    pocketart::scene(frame,game,millis());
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
        if(game.homeLevel&&game.x+x==game.homeX&&game.y+y==game.homeY)frame.drawRect(px+2,py,12,7,GREEN);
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
    snprintf(b,sizeof b,"Courage %u  Curiosity %u",trait(game,Courage),trait(game,Curiosity));label(3,33,b);
    snprintf(b,sizeof b,"Caution %u   Greed %u",trait(game,Caution),trait(game,Greed));label(3,42,b);
    snprintf(b,sizeof b,"Wins %u  Relics %u",game.victories,game.relics);label(3,51,b,GREEN);
}
void equipment(){
    char b[40];
    itemName(game,true,b,sizeof b);label(3,14,b,GOLD);bar(3,22,62,game.weaponCondition,100,GREEN);
    itemName(game,false,b,sizeof b);label(3,28,b);bar(3,36,62,game.armorCondition,100,GREEN);
    snprintf(b,sizeof b,"Charm: %s",charmName(game.charm));label(3,42,b);
    snprintf(b,sizeof b,"Relics %u  Ruins %u",game.relics,game.discoveries);label(3,51,b,MUTED);
}
void worldInfo(){
    char b[48];snprintf(b,sizeof b,"%s / %s",seasonName(season(game)),weatherName(weather(game)));label(3,14,b,GOLD);
    snprintf(b,sizeof b,"Temp %d C  Towns %u",temperature(game),game.townCount);label(3,24,b);
    if(game.quest.active){label(3,35,questName(game.quest.kind));snprintf(b,sizeof b,"%u/%u at %ld,%ld",game.quest.progress,game.quest.target,(long)game.quest.x,(long)game.quest.y);label(3,45,b,GREEN);}
    else label(3,35,"No active quest");
    if(game.pending.id)label(3,52,miniName(game.challenge.type),GOLD);
}
void lifeView(){
    char b[48];snprintf(b,sizeof b,"Gen %u  Age %u",game.generation,age(game));label(3,14,b,GOLD);
    label(3,23,title(game));
    snprintf(b,sizeof b,"%s %u/%u",ambitionName(game.ambition),game.ambitionProgress,game.ambitionTarget);label(3,33,b,GREEN);
    snprintf(b,sizeof b,"%s (%ld,%ld)",homeName(game.homeLevel),(long)game.homeX,(long)game.homeY);label(3,42,b);
    petName(game,b,sizeof b);label(3,51,b,MUTED);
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
        if(view==0)scene();else if(view==1)mapView();else if(view==2)character();else if(view==3)equipment();else if(view==4)journal();else if(view==5)worldInfo();else lifeView();
        snprintf(b,sizeof b,"HP %u/%u",game.hp,game.maxHP);label(3,59,b);
        bar(65,61,46,game.hp,game.maxHP,game.hp<8?RED:GREEN);
        snprintf(b,sizeof b,"XP %u",game.xp);label(115,59,b,MUTED);
        label(3,68,game.pending.id&&view==0?"Expedition on phone":view==0?eventName(game.event):view==1?"Map / gold=self":view==2?"Character":view==3?"Equipment":view==4?"Recent journal":view==5?"World and quest":"Life and legacy",WHITE);
        frame.fillRect(0,77,160,8,0x2948);
        label(2,77,(millis()/3000)%2?intentName(game.intent):goalName(game.goal),GOLD);
        label(94,77,(millis()/3000)%2?"Hold: goal":"Tap: view",WHITE);
    }
    static uint16_t row[640];
    uint16_t *p=frame.getBuffer();
    for(int y=0;y<85;y++){
        for(int x=0;x<160;x++)row[x*2]=row[x*2+1]=row[320+x*2]=row[321+x*2]=p[y*160+x];
        tft.drawRGBBitmap(0,y*2,row,320,2);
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
            }else if(now-pressedAt>=650){if(!game.retired){cycleIntent(game);dirty=true;}}
            else view=(view+1)%7;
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
    if(storage&&prefs.getBytesLength("state7")==sizeof(game))prefs.getBytes("state7",&game,sizeof(game));
    if(!valid(game)){
        StateV6 v6{};
        if(storage&&prefs.getBytesLength("state6")==sizeof(v6))prefs.getBytes("state6",&v6,sizeof(v6));
        StateV3 v3{};
        if(storage&&prefs.getBytesLength("state3")==sizeof(v3))prefs.getBytes("state3",&v3,sizeof(v3));
        StateV2 v2{};
        if(storage&&prefs.getBytesLength("state2")==sizeof(v2))prefs.getBytes("state2",&v2,sizeof(v2));
        LegacyState old{};
        if(storage&&prefs.getBytesLength("state")==sizeof(old))prefs.getBytes("state",&old,sizeof(old));
        if(validV6(v6)){game=migrateV6(v6);Serial.println("Migrated v0.6 save.");}
        else if(validV3(v3)){game=migrateV3(v3);Serial.println("Migrated v0.3 save.");}
        else if(validV2(v2)){game=migrateV2(v2);Serial.println("Migrated v0.2 save.");}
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
    Serial.println("Adventurer v0.7: tap to change view, hold 650ms for advice. Encounters: tap selects, hold confirms.");
}
void loop(){
    uint32_t now=millis();updateButton(now);
    uint32_t code=pairCode.load();
    if(code!=shownPair){shownPair=code;pairStarted=now;draw();}
    if(code!=UINT32_MAX&&now-pairStarted>30000){pairCode.store(UINT32_MAX);bt.confirmReply(false);}
    updateBluetooth();
    if(now-lastTick>=3000){lastTick=now;State before=game;tick(game);dirty=true;
        if(before.generation!=game.generation||before.retired!=game.retired){
            if(!save()){game=before;dirty=true;}
        }else if(before.pending.id!=game.pending.id||before.homeLevel!=game.homeLevel||before.pet!=game.pet)save();
        Serial.printf("Day %lu: %s\n",(unsigned long)game.day,eventName(game.event));}
    if(now-lastSave>=60000){lastSave=now;save();}
    if(now-lastFrame>=180){lastFrame=now;draw();}
    delay(5);
}

#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include "maze.h"

namespace adventure {
enum Terrain : uint8_t { Forest, Plains, Marsh, Hills, Ruins, Town };
enum Event : uint8_t { Awoke, Travel, Forage, Beast, Victory, Wounded, Found, Rested, Trade, Retreat, Defeat, LevelUp, Hungry, Avoided, Relic, Upgrade, Explored, Queued, Completed };
enum Intent : uint8_t { Explore, Recover, Supply, Return, SeekRuins, SeekTown };
enum Encounter : uint8_t { None, Wildlife, RuinGate };
enum Goal : uint8_t { Roam, Rest, Gather, Home, Treasure, Market };
enum Trait : uint8_t { Courage, Curiosity, Caution, Greed };
constexpr uint32_t MAGIC = 0x41445631, V2_MAGIC = 0x41445632, V3_MAGIC = 0x41445633;
constexpr uint8_t JOURNAL_SIZE=12;

// Frozen v0.1 NVS layout. Do not change fields or ordering.
struct LegacyState {
    uint32_t magic, seed, rng, day, steps;
    int32_t x, y;
    uint16_t xp, gold, encounters;
    uint8_t hp, maxHP, food, level, gear, event, intent;
};
static_assert(sizeof(LegacyState)==44, "v0.1 layout changed");
struct JournalEntry { uint32_t day; int32_t x,y; uint8_t event; };
struct StateV2 : LegacyState {
    uint32_t version;
    uint16_t discoveries, relics, victories, avoids;
    uint8_t weapon, armor, charm, encounter, decision, wait, goal, journalCount;
    JournalEntry journal[JOURNAL_SIZE];
};
static_assert(sizeof(StateV2)==256,"v0.2 layout changed");
struct Expedition { uint32_t id, seed, day; int32_t x,y; };
struct State : StateV2 {
    uint32_t nextId;
    Expedition pending;
    uint32_t lastCompleted, lastCompletedSeed;
};
inline uint32_t hash(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; return x ^ (x >> 16);
}
inline uint32_t random(State &s, uint32_t n) {
    s.rng = s.rng * 1664525U + 1013904223U;
    return n ? (s.rng >> 8) % n : 0;
}
inline uint8_t bound(int n, int lo, int hi) { return uint8_t(n < lo ? lo : n > hi ? hi : n); }
inline uint16_t add16(uint16_t n, unsigned add) { return uint16_t(add > 65535U - n ? 65535U : n + add); }
inline uint32_t placeHash(uint32_t seed, int32_t x, int32_t y) { return hash(seed ^ (uint32_t(x)*0x9e3779b9U) ^ (uint32_t(y)*0x85ebca6bU)); }
inline Terrain terrain(uint32_t seed, int32_t x, int32_t y) {
    if (!x && !y) return Town;
    uint32_t v=placeHash(seed,x,y)%100;
    return v < 30 ? Forest : v < 56 ? Plains : v < 69 ? Hills : v < 79 ? Marsh : v < 93 ? Ruins : Town;
}
inline const char *terrainName(Terrain t) {
    static const char *names[] = {"Forest", "Plains", "Marsh", "Hills", "Ruins", "Village"};
    return names[t];
}
inline const char *eventName(uint8_t e) {
    static const char *names[] = {"A journey begins","On the road","Gathered food","A beast appears","Won a battle","Wounded in battle","Found a treasure","Rested at camp","Traded in town","Retreated safely","Rescued by villagers","Gained a level","Hunger takes its toll","Avoided danger","Recovered a relic","Upgraded equipment","Explored a ruin","Ruin awaits phone","Ruin completed"};
    return e <= Completed ? names[e] : "Unknown";
}
inline const char *intentName(uint8_t i) {
    static const char *names[]={"Free roam","Rest advice","Food advice","Home advice","Ruin advice","Town advice"};
    return i<=SeekTown?names[i]:"Unknown";
}
inline const char *goalName(uint8_t g) {
    static const char *names[]={"Wandering","Recovering","Foraging","Heading home","Seeking ruins","Seeking town"};
    return g<=Market?names[g]:"Unknown";
}
inline unsigned trait(uint32_t seed,Trait t) { return 1+hash(seed ^ (0xAC43U+uint32_t(t)*0x91EDU))%9; }
inline void name(const State &s,char *out,size_t n) {
    static const char *first[]={"Aldren","Mira","Rook","Iona","Brann","Sable","Edda","Corin","Vesper","Rowan","Tamsin","Orin"};
    static const char *last[]={"Ash","Thorn","Reed","Vale","Flint","Moss","Crow","Wren"};
    uint32_t h=hash(s.seed^0xF132U);
    snprintf(out,n,"%s %s",first[h%12],last[(h>>8)%8]);
}
inline const char *background(const State &s) {
    static const char *names[]={"Exiled scout","Woods keeper","Lost scholar","Farm runaway","Old apprentice","Wandering smith"};
    return names[hash(s.seed^0x22A7U)%6];
}
inline void location(const State &s,char *out,size_t n) {
    if(!s.x&&!s.y){snprintf(out,n,"Hearthhaven");return;}
    static const char *parts[]={"Ash","Mire","Thorn","Moon","Crow","Iron","Pine","Mist","Frost","Oak","Dusk","Fern"};
    static const char *ends[]={"wood","field","fen","ridge","crypt","stead"};
    uint32_t h=placeHash(s.seed,s.x,s.y);
    snprintf(out,n,"%s%s %ld,%ld",parts[(h>>8)%12],ends[terrain(s.seed,s.x,s.y)],(long)s.x,(long)s.y);
}
inline const char *weaponName(uint8_t v){static const char *a[]={"Stick","Knife","Shortsword","Saber","Longsword","Runeblade"};return a[v<=5?v:0];}
inline const char *armorName(uint8_t v){static const char *a[]={"Cloth","Leather","Hide","Chain","Plate","Wardmail"};return a[v<=5?v:0];}
inline const char *charmName(uint8_t v){static const char *a[]={"None","Leaf charm","Bone charm","Moonstone"};return a[v<=3?v:0];}
inline bool legacyValid(const LegacyState &s) {
    return s.magic==MAGIC && s.day && s.level>=1 && s.level<=20 &&
        s.maxHP==24+(s.level-1)*3 && s.hp>0 && s.hp<=s.maxHP &&
        s.food<=30 && s.gear<=5 && s.event<=Hungry && s.intent<=Return &&
        s.x>=-1000000 && s.x<=1000000 && s.y>=-1000000 && s.y<=1000000;
}
inline void remember(State &s){
    if(s.journalCount && s.journal[0].event==s.event && s.journal[0].day==s.day && s.journal[0].x==s.x && s.journal[0].y==s.y)return;
    for(int i=JOURNAL_SIZE-1;i>0;--i)s.journal[i]=s.journal[i-1];
    s.journal[0]={s.day,s.x,s.y,s.event};
    if(s.journalCount<JOURNAL_SIZE)++s.journalCount;
}
inline State migrate(const LegacyState &old) {
    State s{};static_cast<LegacyState&>(s)=old;s.version=V3_MAGIC;s.nextId=1;
    s.weapon=s.armor=s.gear;s.goal=Roam;remember(s);return s;
}
inline State fresh(uint32_t seed) {
    LegacyState s{};s.magic=MAGIC;s.seed=seed;s.rng=hash(seed);s.day=1;
    s.hp=s.maxHP=24;s.food=12;s.level=1;s.gold=5;return migrate(s);
}
inline bool validV2(const StateV2 &s) {
    LegacyState old=s;old.event=Awoke;
    if(!legacyValid(old)||s.version!=V2_MAGIC||s.event>Explored||s.weapon>5||s.armor>5||s.charm>3||
        s.encounter>RuinGate||s.decision>1||s.wait>4||s.goal>Market||s.journalCount>JOURNAL_SIZE||
        (s.encounter==None && (s.wait||s.decision))||(s.encounter!=None && !s.wait))return false;
    for(unsigned i=0;i<s.journalCount;i++)if(!s.journal[i].day||s.journal[i].event>Explored)return false;
    return true;
}
inline State migrateV2(const StateV2 &old){
    State s{};static_cast<StateV2&>(s)=old;s.version=V3_MAGIC;s.nextId=1;return s;
}
inline bool valid(const State &s){
    if(s.version!=V3_MAGIC||!s.nextId||s.intent>SeekTown||s.event>Completed||s.journalCount>JOURNAL_SIZE)return false;
    StateV2 old=s;old.version=V2_MAGIC;old.event=Awoke;old.intent=Explore;
    for(unsigned i=0;i<old.journalCount;i++){
        if(old.journal[i].event>Completed)return false;
        old.journal[i].event=Awoke;
    }
    if(!validV2(old))return false;
    if(s.pending.id&&(!s.pending.day||s.pending.x<-1000000||s.pending.x>1000000||s.pending.y<-1000000||s.pending.y>1000000||s.encounter==RuinGate))return false;
    return true;
}
inline void gain(State &s,unsigned xp) {
    s.xp=add16(s.xp,xp);
    if(s.level<20 && s.xp>=s.level*12U){s.xp-=s.level*12U;++s.level;s.maxHP+=3;s.hp=bound(s.hp+3,1,s.maxHP);s.event=LevelUp;}
}
inline void rescue(State &s) {
    if(s.hp)return;
    s.x=s.y=0;s.hp=s.maxHP;s.food=8;s.gold/=2;s.intent=Explore;s.goal=Roam;s.event=Defeat;
}
inline void cycleIntent(State &s){s.intent=(s.intent+1)%4;}
inline void move(State &s,bool home) {
    if(home&&(s.x||s.y)){if(s.x)s.x+=s.x>0?-1:1;else s.y+=s.y>0?-1:1;return;}
    // Choose among neighboring tiles, with a preference for the current goal.
    int best=-100;int32_t bx=s.x,by=s.y;
    for(int i=0;i<4;++i){
        int32_t x=s.x+(i==0?1:i==1?-1:0),y=s.y+(i==2?1:i==3?-1:0);
        if(x<-1000000||x>1000000||y<-1000000||y>1000000)continue;
        Terrain t=terrain(s.seed,x,y);int score=int(random(s,12));
        if(s.goal==Treasure&&t==Ruins)score+=9;
        if(s.goal==Market&&t==Town)score+=12;
        if(s.goal==Roam&&t==Ruins)score+=int(trait(s.seed,Curiosity))/2;
        if(s.hp<s.maxHP/2&&t==Town)score+=9;
        if(score>best){best=score;bx=x;by=y;}
    }
    s.x=bx;s.y=by;
}
inline void chooseGoal(State &s){
    if(s.intent==Return){s.goal=Home;return;}
    if(s.intent==Supply){s.goal=Gather;return;}
    if(s.intent==Recover){s.goal=Rest;return;}
    if(s.food<=4){s.goal=Gather;return;}
    if(s.hp<=s.maxHP*(25+trait(s.seed,Caution)*3)/100){s.goal=Rest;return;}
    if(s.intent==SeekTown){s.goal=Market;return;}
    if(s.intent==SeekRuins&&!s.pending.id){s.goal=Treasure;return;}
    if(s.gold>=20U+unsigned(s.weapon<s.armor?s.weapon:s.armor)*12U&& (s.weapon<5||s.armor<5)){s.goal=Market;return;}
    s.goal=(!s.pending.id&&random(s,12)<trait(s.seed,Curiosity))?Treasure:Roam;
}
inline bool preferredRisk(const State &s){
    if(s.hp<s.maxHP/3||s.food<3)return false;
    int score=int(trait(s.seed,Courage))+int(s.encounter==RuinGate?trait(s.seed,Curiosity):s.weapon+2)+int(trait(s.seed,Greed))/2-int(trait(s.seed,Caution));
    return score>=7;
}
inline void beginEncounter(State &s,Encounter e) {
    if(e==RuinGate&&s.pending.id)return;
    s.encounter=e;s.decision=preferredRisk(s)?0:1;s.wait=4;
    s.event=e==Wildlife?Beast:Explored;
}
inline void resolve(State &s,bool risk){
    Encounter e=Encounter(s.encounter);if(e==None)return;
    s.encounter=None;s.wait=s.decision=0;
    if(!risk){s.avoids=add16(s.avoids,1);s.event=Avoided;remember(s);return;}
    if(e==Wildlife){
        unsigned threat=3+random(s,7)+(terrain(s.seed,s.x,s.y)==Ruins?2:0);
        unsigned damage=threat>s.armor?threat-s.armor:1;
        s.hp=bound(int(s.hp)-int(damage),0,s.maxHP);
        if(s.hp&&random(s,10)+s.level+s.weapon+(s.charm==2)>=6){
            s.victories=add16(s.victories,1);s.gold=add16(s.gold,3+random(s,9));s.event=Victory;gain(s,5);
        }else s.event=Wounded;
    }else{
        if(!s.pending.id){
            uint32_t id=s.nextId++;if(!s.nextId)s.nextId=1;
            s.pending={id,hash(s.seed ^ s.rng ^ id),s.day,s.x,s.y};
            s.event=Queued;
        }else s.event=Avoided;
        if(s.intent==SeekRuins)s.intent=Explore;
    }
    rescue(s);remember(s);
}
inline bool completeExpedition(State &s,uint32_t id,uint32_t seed,const char *route){
    if(!id||id!=s.pending.id||seed!=s.pending.seed||!Maze(seed).solve(route))return false;
    s.lastCompleted=id;s.lastCompletedSeed=seed;
    s.pending={};s.discoveries=add16(s.discoveries,1);s.relics=add16(s.relics,1);
    s.charm=bound(s.charm+1,0,3);s.gold=add16(s.gold,15+seed%16);
    gain(s,8);s.event=Completed;remember(s);return true;
}
inline void trade(State &s){
    s.hp=s.maxHP;s.food=bound(s.food+8,0,30);s.event=Trade;
    bool buyWeapon=s.weapon<=s.armor;
    uint8_t &item=buyWeapon?s.weapon:s.armor;
    unsigned cost=20+item*12;
    if(item<5&&s.gold>=cost){s.gold-=cost;++item;s.gear=s.weapon>s.armor?s.weapon:s.armor;s.event=Upgrade;}
    else if(s.gold>=2)s.gold-=2;
    s.intent=Explore;
}
inline void tick(State &s) {
    if(s.encounter!=None){if(--s.wait==0)resolve(s,s.decision==0);return;}
    ++s.steps;if(s.steps%12==0&&s.day<UINT32_MAX)++s.day;
    if(s.steps%3==0&&s.food)--s.food;
    Terrain t=terrain(s.seed,s.x,s.y);chooseGoal(s);
    if(s.goal==Home&&(s.x||s.y)){move(s,true);s.event=Retreat;}
    else if(t==Town&&(s.goal==Home||s.goal==Market||s.goal==Rest||s.goal==Gather||s.food<5||random(s,4)==0))trade(s);
    else if(s.goal==Rest){
        s.hp=bound(s.hp+(s.food?4+(s.charm==3):1),0,s.maxHP);s.event=Rested;
        if(s.hp==s.maxHP||!s.food)s.intent=Explore;
    }else if(s.goal==Gather){
        s.food=bound(s.food+3+random(s,5)+(s.charm==1),0,30);s.event=Forage;
        if(s.food>=14)s.intent=Explore;
    }else if(s.intent==SeekRuins&&!s.pending.id&&t==Ruins){
        beginEncounter(s,RuinGate);
    }else {
        move(s,false);t=terrain(s.seed,s.x,s.y);uint32_t roll=random(s,100);
        if(t!=Town&&roll<17){s.encounters=add16(s.encounters,1);beginEncounter(s,Wildlife);}
        else if(t==Ruins&&!s.pending.id&&(roll<65||s.intent==SeekRuins))beginEncounter(s,RuinGate);
        else if(roll<36){s.gold=add16(s.gold,3+random(s,8));s.event=Found;gain(s,2);}
        else if(roll<56){s.food=bound(s.food+2+random(s,4),0,30);s.event=Forage;}
        else s.event=Travel;
    }
    if(!s.food&&s.steps%3==0&&s.encounter==None){s.hp=bound(int(s.hp)-2,0,s.maxHP);s.event=Hungry;}
    rescue(s);
    if(s.event!=Travel&&s.event!=Retreat)remember(s);
}
}

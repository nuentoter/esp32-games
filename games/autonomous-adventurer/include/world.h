#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include "challenge.h"

namespace adventure {
enum Terrain : uint8_t { Forest, Plains, Marsh, Hills, Ruins, Town };
enum Event : uint8_t { Awoke, Travel, Forage, Beast, Victory, Wounded, Found, Rested, Trade, Retreat, Defeat, LevelUp, Hungry, Avoided, Relic, Upgrade, Explored, Queued, Completed, MetNPC, QuestStarted, QuestDone, Repaired, Storm, Bonded, HomeBought, HomeImproved, PetAdopted, PetRetired, AmbitionFulfilled, Birthday, Retired, Successor, ChainDone };
enum Intent : uint8_t { Explore, Recover, Supply, Return, SeekRuins, SeekTown };
enum Encounter : uint8_t { None, Wildlife, RuinGate };
enum Goal : uint8_t { Roam, Rest, Gather, Home, Treasure, Market };
enum Trait : uint8_t { Courage, Curiosity, Caution, Greed };
constexpr uint32_t MAGIC = 0x41445631, V2_MAGIC = 0x41445632, V3_MAGIC = 0x41445633, V6_MAGIC = 0x41445636, V7_MAGIC = 0x41445637;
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
struct StateV3 : StateV2 {
    uint32_t nextId;
    Expedition pending;
    uint32_t lastCompleted, lastCompletedSeed;
};
static_assert(sizeof(StateV3)==288,"v0.3 layout changed");
constexpr uint8_t TOWN_LIMIT=16;
struct Settlement {
    int32_t x,y;
    uint32_t lastVisit;
    uint16_t visits;
    int8_t reputation;
    uint8_t stock;
};
struct Quest { int32_t x,y; uint8_t kind,progress,target,active; };
struct StateV6 : StateV3 {
    Challenge challenge;
    Settlement towns[TOWN_LIMIT];
    Quest quest;
    uint32_t weaponDay,armorDay;
    uint16_t questsDone,met,travelDays;
    int32_t companionX,companionY;
    uint8_t companionActive;
    uint8_t townCount,weaponCondition,armorCondition,weaponQuality,armorQuality;
};
static_assert(sizeof(StateV6)==592,"v0.6 layout changed");
constexpr uint8_t LEGACY_LIMIT=6, LIFE_LIMIT=16;
enum Ambition : uint8_t { Scholar, Defender, Prosper, Helper, Homestead, Fellowship };
struct LifeMark { uint32_t day; uint16_t generation; uint8_t event,value; };
struct LegacyRecord {
    uint32_t identity, startDay,endDay;
    uint16_t generation,wins,relics,quests,ambitions;
    uint8_t age,level,home,padding;
};
struct State : StateV6 {
    uint32_t startDay,retiredDay,petDay,petSeed;
    int32_t homeX,homeY;
    uint16_t generation,ambitionsDone,chainsDone;
    uint8_t traits[4],baseAge,lastAge,ambition,ambitionProgress,ambitionTarget;
    uint8_t homeLevel,pet,petBond,retired,retireAdvice,chainStage,legacyCount,lifeCount;
    LegacyRecord legacy[LEGACY_LIMIT];
    LifeMark life[LIFE_LIMIT];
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
    static const char *names[] = {"A journey begins","On the road","Gathered food","A beast appears","Won a battle","Wounded in battle","Found a treasure","Rested at camp","Traded in town","Retreated safely","Rescued by villagers","Gained a level","Hunger takes its toll","Avoided danger","Recovered a relic","Upgraded equipment","Explored a ruin","Ruin awaits phone","Ruin completed","Met a villager","Accepted a quest","Quest fulfilled","Repaired equipment","Weather hardship","A friendship grows","Bought a home","Improved the home","Adopted a pet","Pet settled at home","Ambition achieved","Another birthday","Retired at home","A new heir begins","Quest chain complete"};
    return e <= ChainDone ? names[e] : "Unknown";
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
inline uint32_t identity(const State &s){return s.generation<=1?s.seed:hash(s.seed^uint32_t(s.generation)*0x9e3779b9U);}
inline unsigned trait(const State &s,Trait t){return s.traits[t]?s.traits[t]:trait(identity(s),t);}
inline void identityName(uint32_t who,uint32_t family,char *out,size_t n){
    static const char *first[]={"Aldren","Mira","Rook","Iona","Brann","Sable","Edda","Corin","Vesper","Rowan","Tamsin","Orin"};
    static const char *last[]={"Ash","Thorn","Reed","Vale","Flint","Moss","Crow","Wren"};
    snprintf(out,n,"%s %s",first[hash(who^0xF132U)%12],last[(hash(family^0xF132U)>>8)%8]);
}
inline void name(const State &s,char *out,size_t n){identityName(identity(s),s.seed,out,n);}
inline const char *background(const State &s) {
    static const char *names[]={"Exiled scout","Woods keeper","Lost scholar","Farm runaway","Old apprentice","Wandering smith"};
    return s.generation>1?"Trained successor":names[hash(s.seed^0x22A7U)%6];
}
inline uint8_t age(const State &s){uint32_t n=s.baseAge+(s.day-s.startDay)/120;return n>250?250:uint8_t(n);}
inline const char* ambitionName(unsigned k){
    static const char* a[]={"Discover relics","Defend the wilds","Build prosperity","Help settlements","Build a homestead","Find companionship"};
    return a[k<6?k:0];
}
inline const char* homeName(unsigned k){static const char* a[]={"Ancestral village","Cottage","Hearth house","Manor"};return a[k<4?k:0];}
inline const char* title(const State &s){
    if(s.retired)return "Esteemed elder";
    if(s.ambitionsDone>=5)return "Living legend";
    if(s.relics>=8)return "Relic keeper";
    if(s.victories>=15)return "Wilds defender";
    if(s.questsDone>=6)return "Friend of villages";
    if(s.homeLevel>=2)return "Hearth keeper";
    return "Wayfarer";
}
inline void petName(const State &s,char *out,size_t n){
    static const char* a[]={"Bramble","Pip","Ash","Fern","Moth","Cinder","Nettle","Wren"};
    static const char* b[]={"None","dog","cat","fox"};
    if(!s.pet)snprintf(out,n,"None");else snprintf(out,n,"%s the %s",a[s.petSeed%8],b[s.pet<=3?s.pet:0]);
}
inline void markLife(State &s,uint8_t event,uint8_t value=0){
    for(int i=LIFE_LIMIT-1;i>0;i--)s.life[i]=s.life[i-1];
    s.life[0]={s.day,s.generation,event,value};if(s.lifeCount<LIFE_LIMIT)++s.lifeCount;
}
inline void initAmbition(State &s){
    unsigned k=hash(identity(s)^uint32_t(s.ambitionsDone)*0x3a25U)%6;
    // Completed property/companion goals remain useful only when the estate can grow.
    if((k==Homestead&&s.homeLevel>=3)||(k==Fellowship&&(s.pet||s.companionActive)))k=Helper;
    s.ambition=k;s.ambitionProgress=0;
    static const uint8_t target[]={3,6,6,3,1,1};
    s.ambitionTarget=target[k];
}
inline void initLife(State &s){
    s.version=V7_MAGIC;s.generation=1;s.startDay=s.day;
    s.baseAge=20+hash(s.seed^0xB17U)%5;s.lastAge=s.baseAge;
    for(unsigned i=0;i<4;i++)s.traits[i]=trait(s.seed,Trait(i));
    initAmbition(s);markLife(s,Awoke,s.baseAge);
}
inline void progressAmbition(State &s,unsigned kind){
    if(s.ambition!=kind||s.ambitionProgress>=s.ambitionTarget)return;
    if(++s.ambitionProgress==s.ambitionTarget){
        s.ambitionsDone=add16(s.ambitionsDone,1);markLife(s,AmbitionFulfilled,s.ambition);
        initAmbition(s);
    }
}
inline void growTrait(State &s,Trait t,int change){
    s.traits[t]=bound(int(s.traits[t])+change,1,9);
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
    if(s.generation){
        switch(s.event){
            case Victory: if(s.victories%5==0)growTrait(s,Courage,1);progressAmbition(s,Defender);break;
            case Wounded: case Defeat: growTrait(s,Caution,1);if(s.event==Defeat)growTrait(s,Courage,-1);break;
            case Completed: growTrait(s,Curiosity,1);progressAmbition(s,Scholar);break;
            case Found: progressAmbition(s,Prosper);break;
            case QuestDone: progressAmbition(s,Helper);growTrait(s,Greed,-1);break;
            case HomeBought: case HomeImproved: progressAmbition(s,Homestead);break;
            case Bonded: case PetAdopted: progressAmbition(s,Fellowship);break;
            default: break;
        }
        if(s.event>=HomeBought||s.event==Bonded||s.event==LevelUp||s.event==Defeat)markLife(s,s.event,s.event==Birthday?age(s):0);
    }
}
inline State migrate(const LegacyState &old) {
    State s{};static_cast<LegacyState&>(s)=old;s.version=V6_MAGIC;s.nextId=1;s.weaponCondition=s.armorCondition=100;s.weaponDay=s.armorDay=s.day;
    s.weapon=s.armor=s.gear;s.goal=Roam;initLife(s);remember(s);return s;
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
    State s{};static_cast<StateV2&>(s)=old;s.version=V6_MAGIC;s.nextId=1;s.weaponCondition=s.armorCondition=100;s.weaponDay=s.armorDay=s.day;initLife(s);return s;
}
inline bool validV3(const StateV3 &s){
    if(s.version!=V3_MAGIC||!s.nextId||s.intent>SeekTown||s.event>Completed||s.journalCount>JOURNAL_SIZE)return false;
    StateV2 old=s;old.version=V2_MAGIC;old.event=Awoke;old.intent=Explore;
    for(unsigned i=0;i<old.journalCount;i++){if(old.journal[i].event>Completed)return false;old.journal[i].event=Awoke;}
    if(!validV2(old))return false;
    if(s.pending.id&&(!s.pending.day||s.pending.x<-1000000||s.pending.x>1000000||s.pending.y<-1000000||s.pending.y>1000000||s.encounter==RuinGate))return false;
    return true;
}
inline State migrateV3(const StateV3 &old){
    State s{};static_cast<StateV3&>(s)=old;s.version=V6_MAGIC;
    s.weaponCondition=s.armorCondition=100;s.weaponDay=s.armorDay=s.day;initLife(s);return s;
}
inline bool validV6(const StateV6 &s){
    if(s.version!=V6_MAGIC||s.event>Bonded||s.journalCount>JOURNAL_SIZE||s.townCount>TOWN_LIMIT||
       s.companionActive>1||s.weaponCondition>100||s.armorCondition>100||s.weaponQuality>3||s.armorQuality>3||
       s.challenge.type>=MiniCount||s.challenge.attack>8||s.challenge.armor>8||
       s.quest.kind>2||s.quest.active>1||s.quest.progress>s.quest.target||
       (s.quest.active&&(!s.quest.target||s.quest.target>8)))return false;
    StateV3 old=s;old.version=V3_MAGIC;old.event=Awoke;
    for(unsigned i=0;i<old.journalCount;i++){if(old.journal[i].event>Bonded)return false;old.journal[i].event=Awoke;}
    if(!validV3(old))return false;
    for(unsigned i=0;i<s.townCount;i++){const auto &t=s.towns[i];
        if(t.x<-1000000||t.x>1000000||t.y<-1000000||t.y>1000000||!t.visits||t.stock>30||t.reputation<-20||t.reputation>20)return false;
        for(unsigned j=0;j<i;j++)if(s.towns[j].x==t.x&&s.towns[j].y==t.y)return false;
    }
    return true;
}
inline State migrateV6(const StateV6 &old){
    State s{};static_cast<StateV6&>(s)=old;initLife(s);return s;
}
inline bool valid(const State &s){
    if(s.version!=V7_MAGIC||!s.generation||!s.startDay||s.startDay>s.day||s.baseAge<18||s.baseAge>30||
       s.lastAge< s.baseAge||s.lastAge>age(s)||s.ambition>=6||!s.ambitionTarget||s.ambitionTarget>6||
       s.ambitionProgress>=s.ambitionTarget||s.homeLevel>3||s.pet>3||s.petBond>100||s.retired>1||s.retireAdvice>1||
       s.chainStage>3||s.legacyCount>LEGACY_LIMIT||s.lifeCount>LIFE_LIMIT||s.event>ChainDone||s.journalCount>JOURNAL_SIZE||
       (s.retired&&(!s.retiredDay||s.retiredDay>s.day||s.encounter!=None))||
       (s.pet&&(!s.petDay||s.petDay>s.day))||s.homeX<-1000000||s.homeX>1000000||s.homeY<-1000000||s.homeY>1000000)return false;
    for(unsigned i=0;i<4;i++)if(s.traits[i]<1||s.traits[i]>9)return false;
    StateV6 old=s;old.version=V6_MAGIC;old.event=Awoke;
    for(unsigned i=0;i<old.journalCount;i++){if(old.journal[i].event>ChainDone)return false;old.journal[i].event=Awoke;}
    if(!validV6(old))return false;
    for(unsigned i=0;i<s.legacyCount;i++)if(!s.legacy[i].generation||s.legacy[i].startDay>s.legacy[i].endDay||s.legacy[i].endDay>s.day)return false;
    for(unsigned i=0;i<s.lifeCount;i++)if(!s.life[i].generation||s.life[i].event>ChainDone||s.life[i].day>s.day)return false;
    return true;
}
inline bool atHome(const State &s){return s.x==s.homeX&&s.y==s.homeY;}
inline void walkHome(State &s){
    if(s.x!=s.homeX)s.x+=s.x<s.homeX?1:-1;
    else if(s.y!=s.homeY)s.y+=s.y<s.homeY?1:-1;
}
inline bool successionReady(const State &s){return s.retired&&!s.pending.id&&s.generation<65535;}
inline bool retireEligible(const State &s){return age(s)>=50;}
inline bool wantsRetirement(const State &s){return age(s)>=uint8_t(58+trait(s,Courage)/2)||(s.retireAdvice&&retireEligible(s));}
inline void retire(State &s){
    if(s.retired||s.encounter!=None||!atHome(s)||!retireEligible(s))return;
    s.retired=1;s.retiredDay=s.day;s.intent=Explore;s.goal=Rest;s.hp=s.maxHP;s.food=30;s.event=Retired;remember(s);
}
inline bool succeed(State &s){
    if(!successionReady(s))return false;
    for(int i=LEGACY_LIMIT-1;i>0;i--)s.legacy[i]=s.legacy[i-1];
    s.legacy[0]={identity(s),s.startDay,s.day,s.generation,s.victories,s.relics,s.questsDone,s.ambitionsDone,age(s),s.level,s.homeLevel,0};
    if(s.legacyCount<LEGACY_LIMIT)++s.legacyCount;
    ++s.generation;s.startDay=s.day;s.baseAge=18+hash(identity(s))%5;s.lastAge=s.baseAge;
    for(unsigned i=0;i<4;i++)s.traits[i]=trait(identity(s),Trait(i));
    s.retired=s.retireAdvice=0;s.retiredDay=0;
    s.ambitionsDone=s.chainsDone=s.victories=s.relics=s.discoveries=s.avoids=s.questsDone=s.encounters=0;
    s.xp=0;s.level=1;s.maxHP=s.hp=24;s.food=18;s.gold/=2;
    // The family estate, worn heirloom gear, world, towns and claim ledger stay.
    s.weaponCondition=bound(s.weaponCondition,25,80);s.armorCondition=bound(s.armorCondition,25,80);
    s.weaponQuality=bound(s.weaponQuality,0,2);s.armorQuality=bound(s.armorQuality,0,2);
    s.companionActive=0;s.quest={};s.chainStage=0;
    s.intent=Explore;s.goal=Roam;initAmbition(s);s.event=Successor;remember(s);return true;
}
inline void lifeDay(State &s){
    uint8_t a=age(s);if(a!=s.lastAge){s.lastAge=a;s.event=Birthday;remember(s);}
    if(s.pet&&s.day-s.petDay>=120U*8){s.pet=0;s.petBond=0;s.event=PetRetired;remember(s);}
}
enum Weather : uint8_t { Clear, Rain, Fog, Snow, Thunder };
inline uint8_t season(const State &s){return ((s.day-1)/30)%4;}
inline const char* seasonName(uint8_t n){static const char* a[]={"Spring","Summer","Autumn","Winter"};return a[n%4];}
inline Weather weather(const State &s){
    uint32_t h=placeHash(s.seed^hash(s.day/2),s.x/5,s.y/5)%100;
    if(h<45)return Clear;
    if(season(s)==3)return h<80?Snow:Fog;
    return h<72?Rain:h<90?Fog:Thunder;
}
inline const char* weatherName(Weather w){static const char* a[]={"Clear","Rain","Fog","Snow","Thunder"};return a[w];}
inline int temperature(const State &s){static const int base[]={12,24,10,-3};return base[season(s)]+int(placeHash(s.seed,s.x/5,s.y/5)%9)-4-(weather(s)==Rain?3:0);}
inline void npcName(const State &s,int32_t x,int32_t y,char *out,size_t n){
    static const char* names[]={"Aster","Bryn","Cato","Della","Elwin","Fenn","Gilda","Hale","Isla","Jora","Kest","Lark"};
    static const char* jobs[]={"the innkeeper","the smith","the herbalist","the scout","the trader"};
    uint32_t h=placeHash(s.seed^0xCAFEU,x,y);snprintf(out,n,"%s %s",names[h%12],jobs[(h>>8)%5]);
}
inline void settlementName(const State &s,int32_t x,int32_t y,char *out,size_t n){
    if(!x&&!y){snprintf(out,n,"Hearthhaven");return;}
    static const char *a[]={"Ash","Mire","Thorn","Moon","Crow","Iron","Pine","Mist","Frost","Oak","Dusk","Fern"};
    snprintf(out,n,"%sstead",a[(placeHash(s.seed,x,y)>>8)%12]);
}
inline const char* questName(unsigned k){static const char* a[]={"Gather provisions","Defeat wild beasts","Recover a relic"};return a[k<3?k:0];}
inline void advanceQuest(State &s,unsigned kind,unsigned amount=1){
    if(s.quest.active&&s.quest.kind==kind){unsigned p=s.quest.progress+amount;s.quest.progress=p>s.quest.target?s.quest.target:p;}
}
inline void itemName(const State &s,bool weapon,char *out,size_t n){
    static const char* epithets[]={"Ashen","Silver","Warden's","Moonlit","Ember","Thorn","Frost","Dawn"};
    uint32_t d=weapon?s.weaponDay:s.armorDay;unsigned q=weapon?s.weaponQuality:s.armorQuality;
    const char* base=weapon?weaponName(s.weapon):armorName(s.armor);
    if(!q)snprintf(out,n,"%s",base);else snprintf(out,n,"%s %s",epithets[hash(s.seed^d^(weapon?111U:333U))%8],base);
}
inline unsigned attackPower(const State &s){return (s.weaponCondition?s.weapon:0)+(s.weaponCondition?s.weaponQuality:0);}
inline unsigned armorPower(const State &s){return (s.armorCondition?s.armor:0)+(s.armorCondition?s.armorQuality:0);}
inline Settlement &visitTown(State &s){
    unsigned k=0;
    for(;k<s.townCount;k++)if(s.towns[k].x==s.x&&s.towns[k].y==s.y)break;
    if(k==s.townCount){
        if(s.townCount<TOWN_LIMIT)++s.townCount;
        else {k=0;for(unsigned i=1;i<TOWN_LIMIT;i++)if(s.towns[i].lastVisit<s.towns[k].lastVisit)k=i;}
        s.towns[k]={s.x,s.y,s.day,0,0,18};s.met=add16(s.met,1);s.event=MetNPC;remember(s);
    }
    Settlement &t=s.towns[k];unsigned elapsed=s.day-t.lastVisit;
    t.stock=bound(t.stock+(elapsed>10?30:int(elapsed)*3),0,30);
    t.lastVisit=s.day;t.visits=add16(t.visits,1);
    return t;
}
inline void gain(State &s,unsigned xp) {
    s.xp=add16(s.xp,xp);
    if(s.level<20 && s.xp>=s.level*12U){s.xp-=s.level*12U;++s.level;s.maxHP+=3;s.hp=bound(s.hp+3,1,s.maxHP);s.event=LevelUp;}
}
inline void rescue(State &s) {
    if(s.hp)return;
    s.x=s.homeX;s.y=s.homeY;s.hp=s.maxHP;s.food=8;s.gold/=2;s.intent=Explore;s.goal=Roam;s.event=Defeat;
}
inline void cycleIntent(State &s){s.intent=(s.intent+1)%4;}
inline void move(State &s,bool home) {
    if(home&&!atHome(s)){walkHome(s);return;}
    // Choose among neighboring tiles, with a preference for the current goal.
    int best=-100;int32_t bx=s.x,by=s.y;
    for(int i=0;i<4;++i){
        int32_t x=s.x+(i==0?1:i==1?-1:0),y=s.y+(i==2?1:i==3?-1:0);
        if(x<-1000000||x>1000000||y<-1000000||y>1000000)continue;
        Terrain t=terrain(s.seed,x,y);int score=int(random(s,12));
        if(s.goal==Treasure&&t==Ruins)score+=9;
        if(s.goal==Market&&t==Town)score+=12;
        if(s.goal==Roam&&t==Ruins)score+=int(trait(s,Curiosity))/2;
        if(s.hp<s.maxHP/2&&t==Town)score+=9;
        if(score>best){best=score;bx=x;by=y;}
    }
    s.x=bx;s.y=by;
}
inline void chooseGoal(State &s){
    if(s.intent==Return&&!wantsRetirement(s)){s.goal=Home;return;}
    if(s.intent==Supply){s.goal=Gather;return;}
    if(s.intent==Recover){s.goal=Rest;return;}
    if(s.food<=4){s.goal=Gather;return;}
    if(s.hp<=s.maxHP*(25+trait(s,Caution)*3)/100){s.goal=Rest;return;}
    if(wantsRetirement(s)){s.goal=Home;return;}
    if(s.quest.active&&s.quest.progress==s.quest.target){s.goal=Market;return;}
    if(s.intent==SeekTown){s.goal=Market;return;}
    if(s.intent==SeekRuins&&!s.pending.id){s.goal=Treasure;return;}
    if(s.gold>=20U+unsigned(s.weapon<s.armor?s.weapon:s.armor)*12U&& (s.weapon<5||s.armor<5)){s.goal=Market;return;}
    s.goal=(!s.pending.id&&random(s,12)<trait(s,Curiosity))?Treasure:Roam;
}
inline bool preferredRisk(const State &s){
    if(s.hp<s.maxHP/3||s.food<3)return false;
    int score=int(trait(s,Courage))+int(s.encounter==RuinGate?trait(s,Curiosity):s.weapon+2)+int(trait(s,Greed))/2-int(trait(s,Caution));
    return score>=7;
}
inline void beginEncounter(State &s,Encounter e) {
    if(s.retired||(e==RuinGate&&s.pending.id))return;
    s.encounter=e;s.decision=preferredRisk(s)?0:1;s.wait=4;
    s.event=e==Wildlife?Beast:Explored;
}
inline void resolve(State &s,bool risk){
    Encounter e=Encounter(s.encounter);if(e==None)return;
    s.encounter=None;s.wait=s.decision=0;
    if(!risk){s.avoids=add16(s.avoids,1);s.event=Avoided;remember(s);return;}
    if(e==Wildlife){
        unsigned threat=3+random(s,7)+(terrain(s.seed,s.x,s.y)==Ruins?2:0);
        unsigned def=armorPower(s);
        unsigned damage=threat>def?threat-def:1;
        s.weaponCondition=bound(s.weaponCondition-2,0,100);s.armorCondition=bound(s.armorCondition-3,0,100);
        s.hp=bound(int(s.hp)-int(damage),0,s.maxHP);
        if(s.hp&&random(s,10)+s.level+attackPower(s)+(s.charm==2)+s.companionActive>=6){
            s.victories=add16(s.victories,1);advanceQuest(s,1);s.gold=add16(s.gold,3+random(s,9));s.event=Victory;gain(s,5);
        }else s.event=Wounded;
    }else{
        if(!s.pending.id){
            uint32_t id=s.nextId++;if(!s.nextId)s.nextId=1;
            s.pending={id,hash(s.seed ^ s.rng ^ id),s.day,s.x,s.y};
            s.challenge={uint8_t(s.pending.seed%MiniCount),uint8_t(attackPower(s)),uint8_t(armorPower(s)),0};
            s.event=Queued;
        }else s.event=Avoided;
        if(s.intent==SeekRuins)s.intent=Explore;
    }
    rescue(s);remember(s);
}
inline bool completeExpedition(State &s,uint32_t id,uint32_t seed,const char *route){
    if(!id||id!=s.pending.id||seed!=s.pending.seed||!solveChallenge(s.challenge,seed,route))return false;
    s.lastCompleted=id;s.lastCompletedSeed=seed;
    unsigned type=s.challenge.type;s.pending={};s.challenge={};s.discoveries=add16(s.discoveries,1);s.relics=add16(s.relics,1);
    s.charm=bound(s.charm+1,0,3);s.gold=add16(s.gold,15+seed%16);
    advanceQuest(s,2);
    if(type==Fishing)s.food=bound(s.food+10,0,30);
    if(type==Forge){s.weaponCondition=s.armorCondition=100;s.weaponQuality=bound(s.weaponQuality+1,0,3);}
    gain(s,8);s.event=Completed;remember(s);return true;
}
inline void trade(State &s){
    Settlement &t=visitTown(s);
    s.hp=s.maxHP;s.event=Trade;
    unsigned food=8;
    if(t.stock<food)food=t.stock;
    if(food){s.food=bound(s.food+food,0,30);t.stock-=food;}
    else s.food=bound(s.food+2,0,30); // inn's emergency ration
    if(s.quest.active&&s.quest.x==s.x&&s.quest.y==s.y&&s.quest.progress>=s.quest.target){
        uint8_t oldKind=s.quest.kind; s.quest={};s.questsDone=add16(s.questsDone,1);s.gold=add16(s.gold,18+s.chainStage*3);
        t.reputation=int8_t(t.reputation<17?t.reputation+3:20);s.event=QuestDone;remember(s);
        if(s.chainStage&&s.chainStage<3){
            ++s.chainStage;uint8_t k=(oldKind+1)%3;s.quest={s.x,s.y,k,0,uint8_t(k==0?4:k==1?3:1),1};
            s.event=QuestStarted;remember(s);
        }else if(s.chainStage==3){s.chainStage=0;s.chainsDone=add16(s.chainsDone,1);s.gold=add16(s.gold,25);s.event=ChainDone;remember(s);}
    }else if(!s.quest.active&&t.visits%3==1){
        s.quest={s.x,s.y,uint8_t(random(s,3)),0,0,1};
        s.quest.target=s.quest.kind==0?3:s.quest.kind==1?2:1;s.chainStage=1;
        s.event=QuestStarted;remember(s);
    }
    // Market price depends on supply and personal reputation; inn sustains recovery.
    bool buyWeapon=s.weapon<=s.armor;
    uint8_t &item=buyWeapon?s.weapon:s.armor;
    int cost=20+item*12+(30-t.stock)/5-t.reputation/3;
    if(item<5&&s.gold>=unsigned(cost)){
        s.gold-=cost;++item;s.gear=s.weapon>s.armor?s.weapon:s.armor;s.event=Upgrade;
        uint8_t &q=buyWeapon?s.weaponQuality:s.armorQuality;
        q=uint8_t(random(s,4));if(buyWeapon){s.weaponCondition=100;s.weaponDay=s.day;}else{s.armorCondition=100;s.armorDay=s.day;}
        if(t.reputation<20)++t.reputation;
    }else if((s.weaponCondition<65||s.armorCondition<65)&&s.gold>=4){
        s.gold-=4;s.weaponCondition=s.armorCondition=100;s.event=Repaired;
    }else if(s.gold>=2){s.gold-=2;if(t.reputation<20)++t.reputation;}
    else if(t.reputation>-20)--t.reputation;
    if(t.reputation>=8&&!s.companionActive&&t.visits>=4){
        s.companionActive=1;s.companionX=t.x;s.companionY=t.y;s.event=Bonded;remember(s);
    }
    // Investment is autonomous after essential purchases; only improve at the estate.
    unsigned costHome=s.homeLevel==0?55:s.homeLevel==1?100:180;
    if(s.homeLevel<3&&s.gold>=costHome+20&&t.reputation>=3&&(!s.homeLevel||atHome(s))){
        s.gold-=costHome;if(!s.homeLevel){s.homeX=s.x;s.homeY=s.y;s.event=HomeBought;}else s.event=HomeImproved;
        ++s.homeLevel;remember(s);
    }
    if(!s.pet&&s.gold>=15&&t.reputation>=5&&(s.ambition==Fellowship||s.homeLevel)){
        s.gold-=8;s.petSeed=random(s,UINT32_MAX);s.pet=1+s.petSeed%3;s.petDay=s.day;s.petBond=20;s.event=PetAdopted;remember(s);
    }
    s.intent=Explore;
}
inline void tick(State &s) {
    if(s.encounter!=None){if(--s.wait==0)resolve(s,s.decision==0);return;}
    ++s.steps;if(s.steps%12==0&&s.day<UINT32_MAX){++s.day;s.travelDays=add16(s.travelDays,1);lifeDay(s);}
    if(s.retired){
        s.hp=s.maxHP;s.food=30;s.goal=Rest;
        if(successionReady(s)&&s.day-s.retiredDay>=5)succeed(s);
        return;
    }
    if(wantsRetirement(s)&&atHome(s)){retire(s);return;}
    if(s.pet&&s.steps%12==0){if(s.food>5){--s.food;s.petBond=bound(s.petBond+1,0,100);}else s.petBond=bound(s.petBond-1,0,100);}
    if(s.steps%3==0&&s.food)--s.food;
    if(weather(s)==Snow&&s.steps%6==0&&s.food)--s.food;
    if(s.companionActive&&s.steps%6==0){if(s.food>2)--s.food;else s.companionActive=0;}
    Terrain t=terrain(s.seed,s.x,s.y);chooseGoal(s);
    if(s.goal==Home&&!atHome(s)){move(s,true);s.event=Retreat;}
    else if(s.goal==Home&&s.homeLevel&&atHome(s)){s.hp=s.maxHP;s.food=bound(s.food+8+s.homeLevel,0,30);s.intent=Explore;s.event=Rested;}
    else if(s.intent==Explore&&s.quest.active&&s.quest.progress==s.quest.target&&(s.x!=s.quest.x||s.y!=s.quest.y)&&s.goal==Market){
        if(s.x!=s.quest.x)s.x+=s.x<s.quest.x?1:-1;else s.y+=s.y<s.quest.y?1:-1;s.event=Travel;
    }else if(t==Town&&(s.goal==Home||s.goal==Market||s.goal==Rest||s.goal==Gather||s.food<5||random(s,4)==0))trade(s);
    else if(s.goal==Rest){
        s.hp=bound(s.hp+(s.food?4+(s.charm==3):1),0,s.maxHP);s.event=Rested;
        if(s.hp==s.maxHP||!s.food)s.intent=Explore;
    }else if(s.goal==Gather){
        s.food=bound(s.food+3+random(s,5)+(s.charm==1)+(s.pet&&s.petBond>=30),0,30);s.event=Forage;advanceQuest(s,0);
        if(s.food>=14)s.intent=Explore;
    }else if(s.intent==SeekRuins&&!s.pending.id&&t==Ruins){
        beginEncounter(s,RuinGate);
    }else {
        move(s,false);t=terrain(s.seed,s.x,s.y);uint32_t roll=random(s,100);
        if(t!=Town&&roll<17){s.encounters=add16(s.encounters,1);beginEncounter(s,Wildlife);}
        else if(t==Ruins&&!s.pending.id&&(roll<65||s.intent==SeekRuins))beginEncounter(s,RuinGate);
        else if(roll<36){s.gold=add16(s.gold,3+random(s,8));s.event=Found;gain(s,2);}
        else if(roll<56){s.food=bound(s.food+2+random(s,4),0,30);s.event=Forage;advanceQuest(s,0);}
        else s.event=Travel;
    }
    if(weather(s)==Thunder&&s.goal!=Rest&&terrain(s.seed,s.x,s.y)!=Town&&s.encounter==None&&s.steps%8==0){s.hp=bound(int(s.hp)-1,0,s.maxHP);s.event=Storm;}
    if(!s.food&&s.steps%3==0&&s.encounter==None){s.hp=bound(int(s.hp)-2,0,s.maxHP);s.event=Hungry;}
    rescue(s);
    if(s.event!=Travel&&s.event!=Retreat)remember(s);
}
}

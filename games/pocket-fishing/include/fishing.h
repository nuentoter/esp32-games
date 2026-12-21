#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace fishgame {
constexpr uint32_t MAGIC=0x50465331;
constexpr unsigned FISH_COUNT=32, WATER_COUNT=6, BAIT_COUNT=4;
enum Water : uint8_t { Pond, Brook, Fen, River, Cove, Offshore };
enum Bait : uint8_t { Worm, Fly, Spinner, Shrimp };
enum Rarity : uint8_t { Common, Uncommon, Rare, Legendary };
enum Weather : uint8_t { Clear, Overcast, Rain, Wind, Fog };
enum Phase : uint8_t { Idle, Waiting, Bite, Fighting, Landed, Escaped };
enum Failure : uint8_t { NoFailure, Early, Missed, Snapped, Slack, Tired, Cancelled };
struct Species {
    const char *name;uint8_t habitats, bait, rarity, strength, period;
    uint16_t minGrams,maxGrams;
    uint16_t color;
};
constexpr uint8_t mask(unsigned w){return uint8_t(1U<<w);}
constexpr uint8_t dayMask=1,nightMask=2,anyTime=3;
constexpr Species species[FISH_COUNT]={
    {"Bluegill",mask(Pond)|mask(Fen),Worm,Common,1,dayMask,60,650,0x44D8},
    {"Yellow perch",mask(Pond)|mask(River),Worm,Common,1,anyTime,75,1200,0xDDA5},
    {"Pumpkinseed",mask(Pond)|mask(Fen),Fly,Common,1,dayMask,30,400,0xED05},
    {"Largemouth bass",mask(Pond)|mask(Fen),Spinner,Uncommon,3,dayMask,250,4500,0x6D88},
    {"Chain pickerel",mask(Pond)|mask(Fen),Spinner,Uncommon,3,dayMask,200,3200,0x9DC7},
    {"Golden shiner",mask(Pond)|mask(Fen),Fly,Common,1,anyTime,20,220,0xF640},
    {"Brown bullhead",mask(Pond)|mask(Fen),Worm,Uncommon,2,nightMask,200,1800,0x9A84},
    {"Brook trout",mask(Brook)|mask(River),Fly,Common,2,dayMask,120,1800,0x9B66},
    {"Rainbow trout",mask(Brook)|mask(River),Fly,Uncommon,3,dayMask,250,4500,0xC618},
    {"Brown trout",mask(Brook)|mask(River),Spinner,Rare,4,nightMask,300,6500,0xC52A},
    {"Creek chub",mask(Brook),Worm,Common,1,anyTime,30,500,0xA5AA},
    {"Dace",mask(Brook)|mask(River),Fly,Common,1,dayMask,20,300,0xA5D7},
    {"White sucker",mask(Brook)|mask(River),Worm,Common,2,anyTime,200,2200,0xA50B},
    {"Northern pike",mask(Fen)|mask(River),Spinner,Rare,5,dayMask,500,12000,0x73E6},
    {"Bowfin",mask(Fen),Shrimp,Uncommon,4,anyTime,350,6500,0x8C89},
    {"American eel",mask(Fen)|mask(River)|mask(Cove),Worm,Rare,3,nightMask,180,2500,0x7386},
    {"Smallmouth bass",mask(River)|mask(Brook),Spinner,Uncommon,3,dayMask,200,3500,0xB4A7},
    {"Walleye",mask(River),Spinner,Rare,4,nightMask,350,7000,0xBCC4},
    {"Channel catfish",mask(River)|mask(Fen),Shrimp,Uncommon,4,nightMask,400,9000,0x6B6C},
    {"Landlocked salmon",mask(River)|mask(Brook),Fly,Rare,4,dayMask,450,6500,0xBDF7},
    {"Atlantic mackerel",mask(Cove)|mask(Offshore),Spinner,Common,2,dayMask,150,1600,0x6CDA},
    {"Winter flounder",mask(Cove),Shrimp,Common,2,anyTime,180,2000,0x9AEB},
    {"Striped bass",mask(Cove)|mask(Offshore),Spinner,Uncommon,4,nightMask,500,11000,0xA5F8},
    {"Atlantic cod",mask(Cove)|mask(Offshore),Shrimp,Uncommon,3,anyTime,300,13000,0x9C28},
    {"Pollock",mask(Cove)|mask(Offshore),Spinner,Common,3,anyTime,300,5500,0x738A},
    {"Haddock",mask(Offshore),Shrimp,Uncommon,3,anyTime,350,4000,0x7BCF},
    {"Atlantic halibut",mask(Offshore),Shrimp,Rare,5,anyTime,900,28000,0x8C69},
    {"Bluefin tuna",mask(Offshore),Spinner,Rare,5,dayMask,1800,35000,0x3AD5},
    {"Moonfin",mask(Pond)|mask(Brook),Fly,Legendary,4,nightMask,1000,4000,0xDF7E},
    {"Ember pike",mask(Fen)|mask(River),Spinner,Legendary,5,nightMask,2000,14000,0xF9A4},
    {"Pearl ray",mask(Cove),Shrimp,Legendary,5,dayMask,3000,18000,0xE71C},
    {"Storm leviathan",mask(Offshore),Spinner,Legendary,5,anyTime,10000,55000,0x7E7F}
};
inline uint32_t hash(uint32_t x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;return x^(x>>16);}
inline const char* waterName(unsigned w){static const char* a[]={"Cedar Pond","Alder Brook","Blackwater Fen","Stonebend River","Tidal Cove","North Reach"};return a[w<WATER_COUNT?w:0];}
inline const char* baitName(unsigned b){static const char* a[]={"Worm","Dry fly","Spinner","Shrimp"};return a[b<BAIT_COUNT?b:0];}
inline const char* rarityName(unsigned r){static const char* a[]={"Common","Uncommon","Rare","Legendary"};return a[r<4?r:0];}
inline const char* weatherName(unsigned w){static const char* a[]={"Clear","Cloudy","Rain","Wind","Fog"};return a[w<5?w:0];}
inline const char* failureName(unsigned r){static const char* a[]={"","Too soon!","Missed the bite","Line snapped","Line went slack","Fish got away","Reeled in"};return a[r<7?r:0];}
struct Record { uint16_t caught,bestGrams; };
struct State {
    uint32_t magic,seed,rng,minute,coins,total,catchesLost,casts;
    Record records[FISH_COUNT];
    uint8_t location,bait,rod,line;
};
static_assert(sizeof(State)==164,"save layout changed");
struct Save { State state;uint32_t crc; };
inline uint32_t crc32(const void* ptr,size_t n){
    const uint8_t* p=static_cast<const uint8_t*>(ptr);uint32_t crc=0xffffffffU;
    while(n--){crc^=*p++;for(int i=0;i<8;i++)crc=(crc>>1)^((crc&1)?0xedb88320U:0U);}
    return ~crc;
}
inline uint32_t random(State &s,uint32_t n){s.rng=s.rng*1664525U+1013904223U;return n?(s.rng>>8)%n:0;}
inline uint32_t satAdd(uint32_t a,uint32_t b){return b>UINT32_MAX-a?UINT32_MAX:a+b;}
inline unsigned unique(const State &s){unsigned n=0;for(const auto&r:s.records)if(r.caught)++n;return n;}
inline unsigned unlockAt(unsigned w){static const unsigned a[]={0,0,4,7,11,16};return a[w<WATER_COUNT?w:0];}
inline bool unlocked(const State &s,unsigned w){return w<WATER_COUNT&&unique(s)>=unlockAt(w);}
inline State fresh(uint32_t seed){State s{};s.magic=MAGIC;s.seed=seed;s.rng=hash(seed);s.minute=8*60;s.coins=0;return s;}
inline bool valid(const State&s){
    if(s.magic!=MAGIC||s.location>=WATER_COUNT||s.bait>=BAIT_COUNT||s.rod>4||s.line>4||s.casts<s.total||s.casts<s.catchesLost||!unlocked(s,s.location))return false;
    uint32_t count=0;for(unsigned i=0;i<FISH_COUNT;i++){auto &r=s.records[i];if((!r.caught&&r.bestGrams)||(r.caught&&(r.bestGrams<species[i].minGrams||r.bestGrams>species[i].maxGrams)))return false;count+=r.caught;}
    return count<=s.total;
}
inline Save pack(const State&s){Save b{};b.state=s;b.crc=crc32(&b.state,sizeof(b.state));return b;}
inline bool unpack(const Save&b,State&s){if(b.crc!=crc32(&b.state,sizeof(b.state))||!valid(b.state))return false;s=b.state;return true;}
inline bool daytime(const State&s){unsigned h=s.minute/60%24;return h>=6&&h<19;}
inline unsigned season(const State&s){return s.minute/1440/4%4;}
inline const char* seasonName(const State&s){static const char* a[]={"Spring","Summer","Autumn","Winter"};return a[season(s)];}
inline Weather weather(const State&s){unsigned v=hash(s.seed^hash(s.minute/180)^uint32_t(s.location)*31337U)%100;return v<40?Clear:v<64?Overcast:v<80?Rain:v<92?Wind:Fog;}
inline uint32_t rodCost(const State&s){return (s.rod+1U)*35U;}
inline uint32_t lineCost(const State&s){return (s.line+1U)*25U;}
inline bool buy(State&s,bool rod){uint8_t &v=rod?s.rod:s.line;uint32_t c=rod?rodCost(s):lineCost(s);if(v>=4||s.coins<c)return false;s.coins-=c;v++;return true;}
inline unsigned weight(const State&s,unsigned i){
    const Species &f=species[i];if(!(f.habitats&mask(s.location)))return 0;
    static const unsigned freq[]={34,16,5,1};
    unsigned w=freq[f.rarity]*8;
    if(f.bait==s.bait)w*=3;
    if(!(f.period&(daytime(s)?dayMask:nightMask)))w=(w+3)/4;
    Weather a=weather(s);
    if((a==Rain||a==Overcast)&&f.bait==Fly)w+=w/2;
    if(a==Wind&&f.bait==Spinner)w+=w/2;
    if(f.rarity==Legendary&&f.period!=(daytime(s)?dayMask:nightMask)&&f.period!=anyTime)w=1;
    return w?w:1;
}
inline uint8_t chooseFish(State&s){
    unsigned sum=0;for(unsigned i=0;i<FISH_COUNT;i++)sum+=weight(s,i);unsigned r=random(s,sum);
    for(unsigned i=0;i<FISH_COUNT;i++){unsigned w=weight(s,i);if(r<w)return i;r-=w;}return 0;
}
struct Session {
    Phase phase=Idle;Failure failure=NoFailure;
    uint16_t elapsed=0,wait=0,grams=0,progress=0,pullLeft=0,reward=0;
    uint8_t selected=0,tension=0,pull=0,high=0,low=0,clockSub=0;
    bool record=false,newSpecies=false;
};
inline void clockTick(State&s,Session&g){if(++g.clockSub>=10){g.clockSub=0;s.minute=satAdd(s.minute,1);}}
inline void cast(State&s,Session&g){
    if(g.phase!=Idle)return;
    g.phase=Waiting;g.elapsed=0;g.failure=NoFailure;g.record=g.newSpecies=false;s.casts=satAdd(s.casts,1);
    g.selected=chooseFish(s);
    auto &f=species[g.selected];unsigned span=f.maxGrams-f.minGrams;
    unsigned a=random(s,256),b=random(s,256);
    g.grams=uint16_t(f.minGrams+span*((a*b)/255)/255); // bias towards small catches
    g.wait=25+random(s,75)+(weather(s)==Wind?15:0);
}
inline void fail(State&s,Session&g,Failure why){g.phase=Escaped;g.failure=why;g.elapsed=0;s.catchesLost=satAdd(s.catchesLost,1);}
inline void hook(State&s,Session&g){
    if(g.phase!=Bite)return;
    g.phase=Fighting;g.elapsed=0;g.tension=34;g.progress=0;g.pull=0;g.pullLeft=18+random(s,12);g.high=g.low=0;
}
inline void land(State&s,Session&g){
    const auto &f=species[g.selected];auto &r=s.records[g.selected];
    g.newSpecies=r.caught==0;g.record=g.grams>r.bestGrams;
    if(r.caught<UINT16_MAX)++r.caught;
    if(g.record)r.bestGrams=g.grams;
    g.reward=uint16_t(4+f.rarity*5+g.grams/500+(g.newSpecies?8:0)+(g.record?2:0));s.total=satAdd(s.total,1);s.coins=satAdd(s.coins,g.reward);
    g.phase=Landed;g.elapsed=0;
}
inline void tap(State&s,Session&g){
    switch(g.phase){
        case Idle:cast(s,g);break;
        case Waiting:fail(s,g,Early);break;
        case Bite:hook(s,g);break;
        case Landed:case Escaped:g.phase=Idle;g.elapsed=0;break;
        default:break;
    }
}
inline int clamp(int n,int lo,int hi){return n<lo?lo:n>hi?hi:n;}
inline void tick(State&s,Session&g,bool reel){
    clockTick(s,g);
    if(g.phase==Idle||g.phase==Landed||g.phase==Escaped)return;
    ++g.elapsed;
    if(g.phase==Waiting){if(g.elapsed>=g.wait){g.phase=Bite;g.elapsed=0;}return;}
    if(g.phase==Bite){if(g.elapsed>=18)fail(s,g,Missed);return;}
    if(g.phase!=Fighting)return;
    const auto &f=species[g.selected];
    if(g.pullLeft==0){g.pull=uint8_t(random(s,3));g.pullLeft=12+random(s,20);}
    --g.pullLeft;
    int gain=reel?2+g.pull*2+f.strength/2-int(s.line)/2: -3+g.pull;
    g.tension=uint8_t(clamp(g.tension+gain,0,100));
    unsigned snap=88+s.line*2;
    g.high=g.tension>=snap?uint8_t(g.high+1):0;g.low=g.tension<=5?uint8_t(g.low+1):0;
    if(g.high>=7){fail(s,g,Snapped);return;}
    if(g.low>=12){fail(s,g,Slack);return;}
    if(g.elapsed>=750){fail(s,g,Tired);return;}
    if(reel&&g.tension>=12&&g.tension<snap){
        unsigned delta=unsigned(clamp(12+int(s.rod)*2-f.strength-(g.grams>f.maxGrams/2?2:0),5,20));
        g.progress=uint16_t(clamp(g.progress+delta,0,1000));
    }else if(g.tension<10&&g.progress>2)g.progress-=2;
    if(g.progress>=1000)land(s,g);
}
}

#include "world.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <string>
using namespace adventure;
static std::string runeRoute(uint32_t seed){
    std::string p;for(int i=0;i<6;i++)p+=char('0'+(runeValue(seed,i)+1+i%2)%4);return p;
}
int main(){
    auto s=fresh(42);
    assert(valid(s)&&s.generation==1&&age(s)>=20&&age(s)<=24);
    char original[32];name(s,original,sizeof original);
    s.day+=120;lifeDay(s);assert(age(s)==s.baseAge+1&&s.lastAge==age(s));
    s.gold=1000;
    for(int i=0;i<20;i++)trade(s);
    assert(valid(s)&&s.homeLevel>0&&s.pet&&s.petBond>0);
    auto homeX=s.homeX,homeY=s.homeY;
    auto oldWorld=s.seed;auto oldGold=s.gold;
    // Explicit chain progresses through all three kinds and ends.
    s.quest={s.x,s.y,0,3,3,1};s.chainStage=1;auto count=s.questsDone;
    trade(s);assert(s.chainStage==2&&s.quest.kind==1&&s.questsDone==count+1);
    advanceQuest(s,1,8);trade(s);assert(s.chainStage==3&&s.quest.kind==2);
    advanceQuest(s,2,1);trade(s);assert(s.chainStage==0&&!s.quest.active&&s.chainsDone==1);
    auto ageBefore=age(s);assert(!retireEligible(s));
    s.day=s.startDay+120U*(55-s.baseAge);lifeDay(s);assert(age(s)==55&&age(s)>ageBefore);
    s.retireAdvice=1;s.x=homeX;s.y=homeY;
    // Keep a live expedition through retirement and enforce the single slot.
    beginEncounter(s,RuinGate);resolve(s,true);
    s.challenge.type=RunePuzzle;uint32_t id=s.pending.id,seed=s.pending.seed;
    retire(s);assert(s.retired&&s.pending.id==id&&!successionReady(s));assert(!succeed(s));
    auto before=s;
    for(int i=0;i<100;i++)tick(s);
    assert(s.retired&&s.generation==1&&s.pending.id==id&&valid(s));
    assert(completeExpedition(s,id,seed,runeRoute(seed).c_str()));assert(successionReady(s));
    assert(succeed(s));assert(valid(s)&&s.generation==2&&s.seed==oldWorld&&s.homeX==homeX&&s.homeY==homeY);
    assert(s.legacyCount==1&&s.legacy[0].generation==1&&s.legacy[0].relics==before.relics+1);
    assert(s.lastCompleted==id&&s.nextId!=id&&!completeExpedition(s,id,seed,runeRoute(seed).c_str()));
    assert(s.gold<=oldGold+1000&&s.level==1&&s.questsDone==0&&age(s)<25&&!s.retired);
    char successor[32];name(s,successor,sizeof successor);
    assert(!strcmp(strchr(original,' '),strchr(successor,' ')));
    // V6 migration keeps identity, economic state, and frozen pending challenge.
    auto legacy=fresh(77);beginEncounter(legacy,RuinGate);resolve(legacy,true);
    StateV6 v6=legacy;v6.version=V6_MAGIC;assert(validV6(v6));
    auto upgraded=migrateV6(v6);assert(valid(upgraded)&&upgraded.pending.id==legacy.pending.id&&upgraded.challenge.type==legacy.challenge.type&&upgraded.seed==legacy.seed);
    assert(upgraded.generation==1&&upgraded.startDay==legacy.day);
    // Eight generations, bounded archives, automatic succession, unchanged world.
    s=fresh(12);
    for(int g=0;g<8;g++){
        s.day=s.startDay+120U*(65-s.baseAge);lifeDay(s);s.x=s.homeX;s.y=s.homeY;
        tick(s);assert(s.retired);
        for(int j=0;j<65&&s.generation==g+1;j++)tick(s);
        assert(s.generation==g+2&&!s.retired&&valid(s));
    }
    assert(s.legacyCount==LEGACY_LIMIT&&s.lifeCount==LIFE_LIMIT&&s.seed==12);
    State restored{};memcpy(&restored,&s,sizeof(s));assert(valid(restored)&&restored.generation==9);
    printf("Lifetime tests passed: v0.6 migration, estate, pet, quest chain, retirement, pending reward, 8 successions, bounded history; %zu-byte save\n",sizeof(State));
}

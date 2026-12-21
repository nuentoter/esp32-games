#include "world.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace adventure;
int main(){
    auto a=fresh(123),b=fresh(123);
    assert(valid(a));assert(terrain(123,0,0)==Town);
    unsigned encounters=0;
    for(int i=0;i<100000;i++){
        if(i%17==0){cycleIntent(a);cycleIntent(b);}
        tick(a);tick(b);assert(valid(a)&&valid(b));
        assert(a.rng==b.rng&&a.day==b.day&&a.x==b.x&&a.y==b.y&&a.hp==b.hp&&a.gold==b.gold&&a.event==b.event&&a.encounter==b.encounter&&a.relics==b.relics);
        if(a.encounter!=None)++encounters;
    }
    assert(encounters>0);
    auto c=fresh(1);c.x=6;c.y=-3;c.intent=Return;
    for(int i=0;i<9;i++)tick(c);
    assert(c.x==0&&c.y==0);tick(c);assert(c.intent==Explore);
    c.hp=0;rescue(c);assert(valid(c)&&c.event==Defeat);
    LegacyState v1=c;v1.gold=321;v1.gear=4;v1.event=Found;v1.day=99;
    assert(legacyValid(v1));auto migrated=migrate(v1);
    assert(valid(migrated)&&migrated.gold==321&&migrated.weapon==4&&migrated.armor==4&&migrated.day==99);
    assert(migrated.seed==v1.seed&&migrated.rng==v1.rng);
    char n1[40],n2[40];name(migrated,n1,sizeof n1);name(migrate(v1),n2,sizeof n2);assert(!strcmp(n1,n2));
    beginEncounter(migrated,Wildlife);assert(valid(migrated));resolve(migrated,false);
    assert(migrated.encounter==None&&migrated.event==Avoided&&migrated.avoids==1);
    beginEncounter(migrated,RuinGate);
    for(int i=0;i<4;i++)tick(migrated);
    assert(valid(migrated)&&migrated.encounter==None);
    migrated.gold=1000;migrated.weapon=0;migrated.armor=0;trade(migrated);
    assert(migrated.weapon==1&&migrated.gold==980&&migrated.event==Upgrade);
    trade(migrated);assert(migrated.armor==1);
    for(unsigned i=0;i<100;i++){migrated.day++;remember(migrated);}
    assert(migrated.journalCount==JOURNAL_SIZE&&migrated.journal[0].day==migrated.day);
    migrated.version=0;assert(!valid(migrated));
    printf("100000 deterministic turns, encounters, legacy migration, inventory, journal and rescue passed (%zu-byte save)\n",sizeof(State));
}

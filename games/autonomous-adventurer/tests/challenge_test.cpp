#include "world.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <cstring>
using namespace adventure;
std::string solution(unsigned k,uint32_t seed,unsigned attack,unsigned armor){
    std::string p;
    for(int t=0;t<192;t++){
        auto r=replayPuzzle(k,seed,attack,armor,p.c_str());
        assert(r.valid);if(r.won)return p;
        if(k==RunePuzzle)p+=char('0'+(runeValue(seed,r.progress)+1+r.progress%2)%4);
        else if(k==Lockpick){
            int dials[3]={};for(char c:p)dials[c-'A']=(dials[c-'A']+1)%6;
            int i=0;while(i<3&&dials[i]==lockTarget(seed,i))++i;
            p+=char('A'+(i==3?0:i)); // zero combination needs a full rotation
        }else if(k==Boss)p+="GDA"[bossCue(seed,r.progress)];
        else if(k==Fishing){int drift=fishCue(seed,r.turn)-1;int n=r.energy+drift;p+=n+2<=6?'0':n-2>=1?'1':'2';}
        else{int target=2+int(puzzleRoll(seed,r.progress+20)%3);p+=r.energy<target?'H':r.energy>target?'C':'S';}
    }
    assert(false);return {};
}
int main(){
    for(uint32_t i=0;i<100;i++)for(unsigned k=1;k<MiniCount;k++){
        uint32_t seed=i*123456789U;unsigned attack=i%9,armor=(i/3)%9;
        auto p=solution(k,seed,attack,armor);
        printf("%u %lu %u %u %s\n",k,(unsigned long)seed,attack,armor,p.c_str());
        auto r=replayPuzzle(k,seed,attack,armor,p.c_str());assert(r.valid&&r.won);
        auto s=fresh(seed);beginEncounter(s,RuinGate);resolve(s,true);
        s.pending.seed=seed;s.challenge={uint8_t(k),uint8_t(attack),uint8_t(armor),0};
        uint32_t id=s.pending.id;
        assert(!completeExpedition(s,id,seed,"?"));assert(s.pending.id==id);
        assert(completeExpedition(s,id,seed,p.c_str()));assert(valid(s)&&!s.pending.id);
        assert(!completeExpedition(s,id,seed,p.c_str()));
    }
    auto s=fresh(123);s.gold=1000;trade(s);assert(s.townCount==1&&s.towns[0].visits==1);
    auto first=s.towns[0];trade(s);assert(s.towns[0].visits==2&&s.townCount==1);
    assert(s.towns[0].reputation>=first.reputation);
    s.quest={0,0,0,0,3,1};advanceQuest(s,0,3);trade(s);assert(s.questsDone==1);
    s.day=91;assert(season(s)==3);
    s.weaponCondition=0;assert(attackPower(s)==0);
    // Preserve an existing v0.3 maze, character, and journal.
    auto oldGame=fresh(42);beginEncounter(oldGame,RuinGate);resolve(oldGame,true);
    StateV3 old=oldGame;old.version=V3_MAGIC;assert(validV3(old));
    auto migrated=migrateV3(old);assert(valid(migrated)&&migrated.pending.id==old.pending.id&&migrated.pending.seed==old.pending.seed&&migrated.challenge.type==Vault);
    State roundtrip{};memcpy(&roundtrip,&s,sizeof(s));assert(valid(roundtrip)&&roundtrip.townCount==s.townCount&&roundtrip.questsDone==s.questsDone);
}

#include "world.h"
#include <cassert>
#include <cstdio>
#include <string>
using namespace adventure;
bool route(const Maze &m,int p,int target,int parent,std::string &out){
    if(p==target)return true;
    for(int d=0;d<4;d++)if(m.open[p]&(1<<d)){
        int q=Maze::neighbor(p,d);if(q==parent)continue;
        out+="NESW"[d];if(route(m,q,target,p,out))return true;out.pop_back();
    }return false;
}
int main(){
    for(uint32_t seed=0;seed<100;seed++){
        uint32_t k=seed*123456789U;Maze m(k);
        for(int i=0;i<25;i++)printf("%x",m.open[i]);
        printf(" %u %u %u\n",m.keys[0],m.keys[1],m.keys[2]);
        std::string solution;int p=0;
        for(int i=0;i<4;i++){int q=i<3?m.keys[i]:24;assert(route(m,p,q,-1,solution));p=q;}
        assert(m.solve(solution.c_str()));assert(!m.solve("???"));
        auto s=fresh(seed);beginEncounter(s,RuinGate);resolve(s,true);
        assert(s.pending.id&&valid(s));auto original=s.pending;s.challenge.type=Vault;
        beginEncounter(s,RuinGate);assert(s.encounter==None);
        for(int j=0;j<500;j++){tick(s);assert(valid(s));assert(s.pending.id==original.id&&s.pending.seed==original.seed);}
        Maze quest(s.pending.seed);solution.clear();p=0;
        for(int i=0;i<4;i++){int q=i<3?quest.keys[i]:24;assert(route(quest,p,q,-1,solution));p=q;}
        assert(!completeExpedition(s,original.id+1,original.seed,solution.c_str()));
        assert(!completeExpedition(s,original.id,original.seed,"N"));
        assert(completeExpedition(s,original.id,original.seed,solution.c_str()));
        assert(!s.pending.id&&s.lastCompleted==original.id&&valid(s));
        assert(!completeExpedition(s,original.id,original.seed,solution.c_str()));
    }
    auto cur=fresh(9);StateV2 old=cur;old.version=V2_MAGIC;assert(validV2(old));auto m=migrateV2(old);assert(valid(m)&&m.seed==old.seed&&!m.pending.id);
}

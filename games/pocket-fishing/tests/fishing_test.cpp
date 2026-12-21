#include "fishing.h"
#include <cassert>
#include <cstdio>
using namespace fishgame;
static void bite(State&s,Session&g){cast(s,g);for(int i=0;i<150&&g.phase==Waiting;i++)tick(s,g,false);assert(g.phase==Bite);}
static void unlockAll(State&s){for(unsigned i=0;i<16;i++){s.records[i]={1,species[i].minGrams};}s.casts=s.total=16;}
int main(){
    State s=fresh(42);Session g;assert(valid(s));assert(unlocked(s,Pond)&&unlocked(s,Brook)&&!unlocked(s,Fen));
    Save saved=pack(s);State restored{};assert(unpack(saved,restored));assert(!memcmp(&s,&restored,sizeof s));saved.state.coins++;assert(!unpack(saved,restored));
    bite(s,g);for(int i=0;i<18;i++)tick(s,g,false);assert(g.phase==Escaped&&g.failure==Missed);tap(s,g);
    cast(s,g);tap(s,g);assert(g.phase==Escaped&&g.failure==Early);tap(s,g);
    bite(s,g);hook(s,g);for(int i=0;i<100&&g.phase==Fighting;i++)tick(s,g,false);assert(g.failure==Slack);tap(s,g);
    bite(s,g);hook(s,g);for(int i=0;i<100&&g.phase==Fighting;i++)tick(s,g,true);assert(g.failure==Snapped);tap(s,g);
    s.coins=1000;for(int i=0;i<4;i++){assert(buy(s,true));assert(buy(s,false));}assert(!buy(s,true)&&!buy(s,false));assert(s.coins==400);
    State a=fresh(123),b=fresh(123);Session ga,gb;cast(a,ga);cast(b,gb);assert(ga.selected==gb.selected&&ga.wait==gb.wait&&ga.grams==gb.grams);
    s=fresh(91);unlockAll(s);assert(unlocked(s,Offshore));bool landed[FISH_COUNT]={};int won=0;
    for(unsigned i=0;i<4000;i++){
        g=Session{};s.location=i%WATER_COUNT;s.bait=(i/WATER_COUNT)%BAIT_COUNT;s.minute=((i/24)%2?12:23)*60;
        bite(s,g);assert(species[g.selected].habitats&mask(s.location));assert(g.grams>=species[g.selected].minGrams&&g.grams<=species[g.selected].maxGrams);hook(s,g);
        bool reel=true;for(int t=0;t<750&&g.phase==Fighting;t++){if(g.tension>=60)reel=false;else if(g.tension<=30)reel=true;tick(s,g,reel);}
        if(g.phase==Landed){won++;landed[g.selected]=true;}
        assert(valid(s));
    }
    int n=0;for(bool v:landed)if(v)n++;
    printf("Controlled fights landed %d/4000; species landed %d/32\n",won,n);
    assert(won>=3900&&n==32);
    // Start from an ordinary save and unlock each water through actual catches.
    s=fresh(2026);for(unsigned i=0;i<2000&&unique(s)<FISH_COUNT;i++){
        g=Session{};s.location=i%WATER_COUNT;while(!unlocked(s,s.location))s.location--;s.bait=(i/6)%4;s.minute=(i/24%2?12:23)*60;
        bite(s,g);hook(s,g);bool reel=true;while(g.phase==Fighting){if(g.tension>=60)reel=false;else if(g.tension<=30)reel=true;tick(s,g,reel);}
        if(s.rod<4)buy(s,true);
        if(s.line<4)buy(s,false);
    }
    printf("Fresh save progression: %u/32 species, %u catches\n",unique(s),s.total);assert(unique(s)==FISH_COUNT);
    saved=pack(s);assert(unpack(saved,restored));assert(restored.total==s.total);
    puts("All fishing tests passed.");
}

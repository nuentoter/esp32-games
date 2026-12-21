#pragma once
#include <stdint.h>
#include "maze.h"

namespace adventure {
enum MiniGame : uint8_t { Vault, RunePuzzle, Lockpick, Boss, Fishing, Forge, MiniCount };
inline const char* miniName(unsigned t){
    static const char *n[]={"Rune Vault","Rune Cipher","Clockwork Lock","Guardian Duel","Moonpool Fishing","Relic Forge"};
    return n[t<MiniCount?t:0];
}
struct Challenge {
    uint8_t type, attack, armor, reserved;
};
inline uint32_t puzzleRoll(uint32_t seed,unsigned i){
    for(unsigned j=0;j<=i;j++)seed=seed*1664525U+1013904223U;
    return seed>>8;
}
// A puzzle is an independently replayable transcript. No phone-supplied rewards.
struct PuzzleResult { int progress, hp, enemy, energy, turn; bool valid, won; };
inline int runeValue(uint32_t seed,int i){return int(puzzleRoll(seed,i)%4);}
inline int lockTarget(uint32_t seed,int i){return int(puzzleRoll(seed,i+2)%6);}
inline int fishCue(uint32_t seed,int i){return int(puzzleRoll(seed,i+5)%3);}
inline int forgeHeat(uint32_t seed){return 2+int(puzzleRoll(seed,1)%3);}
inline int bossCue(uint32_t seed,int i){return int(puzzleRoll(seed,i+10)%3);}
inline PuzzleResult replayPuzzle(unsigned type,uint32_t seed,unsigned attack,unsigned armor,const char *path){
    PuzzleResult r={0,18+int(armor)*2,18+int(seed%7),type==Fishing?3:forgeHeat(seed),0,true,false};
    if(type==Vault){r.won=Maze(seed).solve(path);return r;}
    if(type>=MiniCount){r.valid=false;return r;}
    int tumblers[3]={0,0,0};
    for(unsigned i=0;path[i];i++){
        if(i>=192||r.won||r.hp<=0){r.valid=false;return r;}
        char c=path[i];
        if(type==RunePuzzle){
            // An ancient inscription uses successive +1/+2 shifts.
            int wanted=(runeValue(seed,r.progress)+1+r.progress%2)%4;
            if(c!='0'+wanted){r.valid=false;return r;}
            if(++r.progress==6)r.won=true;
        }else if(type==Lockpick){
            if(c<'A'||c>'C'){r.valid=false;return r;}
            int k=c-'A';tumblers[k]=(tumblers[k]+1)%6;
            r.progress=0;
            for(int j=0;j<3;j++)if(tumblers[j]==lockTarget(seed,j))++r.progress;
            r.won=r.progress==3;
        }else if(type==Boss){
            int cue=bossCue(seed,r.progress);
            if(c!='A'&&c!='G'&&c!='D'){r.valid=false;return r;}
            // Enemy telegraph: strike -> guard; sweep -> dodge; opening -> attack.
            if(c=='A'){r.enemy-=cue==2?5+int(attack):2+int(attack)/2;r.hp-=cue==2?0:4-int(armor)/2;}
            else if(c=='G'){r.hp-=cue==0?0:cue==1?4:1;r.enemy-=cue==0?2:0;}
            else {r.hp-=cue==1?0:cue==0?3:1;r.enemy-=cue==1?2:0;}
            ++r.progress;r.won=r.enemy<=0&&r.hp>0;
        }else if(type==Fishing){
            if(c<'0'||c>'2'){r.valid=false;return r;}
            int drift=fishCue(seed,r.turn)-1;
            int delta=c=='0'?2:c=='1'?-2:0;
            r.energy+=drift+delta;++r.turn;
            if(r.energy<1||r.energy>6){r.valid=false;return r;}
            if(c=='0'&&++r.progress==6)r.won=true;
        }else {
            // Heat 0..6, strike only in the indicated temper band.
            if(c=='H')r.energy++;
            else if(c=='C')r.energy--;
            else if(c=='S'){
                int target=2+int(puzzleRoll(seed,r.progress+20)%3);
                if(r.energy!=target){r.valid=false;return r;}
                ++r.progress;--r.energy;
                if(r.progress==5)r.won=true;
            }else{r.valid=false;return r;}
            if(r.energy<0||r.energy>6){r.valid=false;return r;}
        }
    }
    return r;
}
inline bool solveChallenge(const Challenge &c,uint32_t seed,const char *path){
    auto r=replayPuzzle(c.type,seed,c.attack,c.armor,path);return r.valid&&r.won;
}
}

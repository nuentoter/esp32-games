#pragma once
#include <stdint.h>
#include <stddef.h>
namespace adventure {
// Shared wire algorithm: 5x5 DFS perfect maze. N,E,S,W bits 1,2,4,8.
// Java implementation must reproduce the same unsigned 32-bit arithmetic.
struct Maze {
    uint8_t open[25]={}, keys[3]={};
    uint32_t rng;
    explicit Maze(uint32_t seed):rng(seed){
        uint8_t stack[25]={0};int depth=1;bool seen[25]={true};
        while(depth){
            int p=stack[depth-1], options[4],count=0;
            for(int d=0;d<4;d++){int q=neighbor(p,d);if(q>=0&&!seen[q])options[count++]=d;}
            if(!count){--depth;continue;}
            int d=options[next(count)],q=neighbor(p,d);open[p]|=1<<d;open[q]|=1<<((d+2)%4);
            seen[q]=true;stack[depth++]=q;
        }
        for(int i=0;i<3;i++){int q;bool used;do{q=1+next(23);used=false;for(int j=0;j<i;j++)if(keys[j]==q)used=true;}while(used);keys[i]=q;}
    }
    unsigned next(unsigned n){rng=rng*1664525U+1013904223U;return (rng>>8)%n;}
    static int neighbor(int p,int d){
        if(d==0&&p>=5)return p-5;
        if(d==1&&p%5<4)return p+1;
        if(d==2&&p<20)return p+5;
        if(d==3&&p%5>0)return p-1;
        return -1;
    }
    bool solve(const char *path) const {
        int p=0,mask=0;size_t len=0;
        for(;*path;path++){
            if(++len>192)return false;
            int d=*path=='N'?0:*path=='E'?1:*path=='S'?2:*path=='W'?3:-1;
            if(d<0||!(open[p]&(1<<d)))return false;
            p=neighbor(p,d);if(p<0)return false;
            for(int i=0;i<3;i++)if(keys[i]==p)mask|=1<<i;
        }
        return p==24&&mask==7;
    }
};
}

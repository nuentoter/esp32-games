#include "world.h"
#include <cassert>
#include <cstdio>
using namespace adventure;
int main(){
    auto a=fresh(123),b=fresh(123);
    assert(valid(a));assert(terrain(123,0,0)==Town);
    for(int i=0;i<100000;i++){
        if(i%17==0){cycleIntent(a);cycleIntent(b);}
        tick(a);tick(b);
        assert(valid(a));assert(valid(b));
        assert(a.rng==b.rng&&a.day==b.day&&a.x==b.x&&a.y==b.y&&a.hp==b.hp&&a.gold==b.gold&&a.event==b.event);
    }
    auto c=fresh(1);c.x=6;c.y=-3;c.intent=Return;
    for(int i=0;i<9;i++)tick(c);
    assert(c.x==0&&c.y==0);
    tick(c);assert(c.intent==Explore);
    c.hp=0;rescue(c);assert(valid(c)&&c.event==Defeat);
    c.magic=0;assert(!valid(c));
    printf("100000 deterministic turns, validation, return and rescue passed\n");
}

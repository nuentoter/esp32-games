#include "weather_logic.h"
#include <cassert>
#include <cstdio>
using namespace bastard;
int main(){
    Config c{};c.magic=CONFIG_MAGIC;strcpy(c.ssid,"Example");strcpy(c.password,"12345678");strcpy(c.place,"Example");strcpy(c.country,"US");
    assert(valid(c));Save s=pack(c);Config restored{};assert(unpack(s,restored));s.config.clean=1;assert(!unpack(s,restored));c.coordinates=1;c.lat=91;assert(!valid(c));c.lat=45;c.lon=-70;assert(valid(c));c.lon=NAN;assert(!valid(c));
    c.lon=-70;strcpy(c.password,"bad");assert(!valid(c));c.password[0]=0;assert(valid(c));
    const int codes[]={0,1,2,3,45,48,51,53,55,56,57,61,63,65,66,67,71,73,75,77,80,81,82,85,86,95,96,99};
    for(int code:codes){assert(knownCode(code));assert(conditions(code,true)!=Unknown);}
    assert(!knownCode(52)&&conditions(255,true)==Unknown);
    Report r{};r.day=1;r.code=0;r.feels=33;assert(mood(r)==Heat);r.feels=-12;assert(mood(r)==Cold);r.feels=15;r.wind=41;assert(mood(r)==Wind);
    r.code=95;assert(mood(r)==Storm);r.code=71;assert(mood(r)==Snow);r.code=66;assert(mood(r)==Rain);r.code=45;assert(mood(r)==Fog);r.code=3;r.wind=0;assert(mood(r)==Cloud);r.code=0;r.day=0;assert(mood(r)==Night);
    assert(temperature(0,false)==32&&temperature(-40,false)==-40&&temperature(20,true)==20&&speed(100,false)==62);
    unsigned count=0;for(unsigned i=0;i<MoodCount;i++)for(unsigned j=0;j<QUIPS;j++){const char*q=quip(Mood(i),j,false);char lines[3][27]{};unsigned n=wrap(q,lines,3,25);assert(n>=1&&n<=3);for(unsigned k=0;k<n;k++)assert(strlen(lines[k])<=25);assert(!strstr(lines[n-1],"..."));count++;}
    assert(count==66);assert(strstr(quip(Rain,0,false),"fucking"));assert(!strstr(quip(Rain,0,true),"fuck"));
    printf("%u distinct rude quips; all condition classes, wrap, configuration CRC and conversion tests passed.\n",count);
}

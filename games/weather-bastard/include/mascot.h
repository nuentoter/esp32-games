#pragma once
#include "weather_logic.h"
namespace bastard {
namespace mascot {
constexpr uint16_t rgb(int r,int g,int b){return uint16_t(((r&248)<<8)|((g&252)<<3)|(b>>3));}
constexpr uint16_t ink=rgb(13,23,38),white=rgb(250,241,215),gold=rgb(255,198,74);
inline uint32_t hash(uint32_t a){a^=a>>16;a*=0x7feb352dU;a^=a>>15;a*=0x846ca68bU;return a^(a>>16);}
struct Colors {uint16_t sky,cloud,shade,accent;};
inline Colors palette(Mood m){
    switch(m){
    case Storm:return {rgb(35,32,68),rgb(148,135,179),rgb(83,71,114),gold};
    case Rain:return {rgb(28,57,83),rgb(157,192,208),rgb(84,120,147),rgb(83,191,240)};
    case Snow:return {rgb(42,80,113),rgb(224,238,238),rgb(146,184,209),rgb(101,219,246)};
    case Cold:return {rgb(30,58,105),rgb(186,222,245),rgb(117,155,207),rgb(136,233,250)};
    case Fog:return {rgb(73,83,96),rgb(194,205,207),rgb(126,149,155),white};
    case Heat:return {rgb(131,57,43),rgb(254,177,103),rgb(205,100,65),gold};
    case Wind:return {rgb(46,87,88),rgb(171,216,195),rgb(83,156,149),white};
    case Cloud:return {rgb(46,57,77),rgb(165,180,195),rgb(100,122,147),white};
    case Clear:return {rgb(38,94,144),rgb(242,233,208),rgb(180,199,222),gold};
    case Night:return {rgb(28,30,67),rgb(147,159,207),rgb(91,106,155),gold};
    default:return {rgb(52,64,80),rgb(180,180,180),rgb(120,120,120),white};
    }
}
// Animated backdrop is clipped by construction to the top live-weather panel.
template<class C> void paint(C&c,Mood m,uint32_t ms){
    Colors p=palette(m);
    c.fillRect(0,11,160,38,p.sky);
    c.fillRect(0,11,98,38,ink);
    for(int i=0;i<13;i++){
        uint32_t h=hash(i+97);int x=100+int((h%60+ms/(m==Wind?60:250))%60),y=12+int((h/256+ms/(m==Snow?170:90))%36);
        if(m==Rain||m==Storm){if(x>=102&&y<=43)c.drawLine(x,y,x-2,y+4,p.accent);}
        else if(m==Snow||m==Cold){c.drawPixel(x,y,white);if(i%3==0&&x<159)c.drawPixel(x+1,y,white);}
        else if(m==Wind||m==Fog){if(x<151)c.drawFastHLine(x,y,8,p.shade);}
        else if(m==Night){if(i%3==0)c.drawPixel(x,12+int(h%34),p.accent);}
        else if(m==Heat||m==Clear){if(i%4==0)c.drawPixel(x,y,p.accent);}
        else if(x<154)c.drawFastHLine(x,y,5,p.shade);
    }
    int x=129,y=30+int(ms/320%3)-1;
    if(m==Cold||m==Snow)x+=int(ms/100%3)-1;
    if(m==Wind)x+=int(ms/150%5)-2;
    // Original angry cloud with a chunky outline and feet.
    c.fillCircle(x-8,y-2,11,ink);c.fillCircle(x+4,y-6,12,ink);c.fillCircle(x+13,y,9,ink);c.fillRect(x-18,y,39,12,ink);
    c.fillCircle(x-8,y-2,9,p.cloud);c.fillCircle(x+4,y-6,10,p.cloud);c.fillCircle(x+13,y,7,p.cloud);c.fillRect(x-16,y,35,10,p.cloud);
    c.fillRect(x-14,y+6,31,3,p.shade);
    c.drawFastHLine(x-10,y-10,6,white);c.drawFastHLine(x+2,y-15,5,white);
    // Eyebrows change independently of blinks; never obscure weather text.
    bool blink=ms%4200>3940;
    c.drawLine(x-10,y-4,x-3,y-1,ink);c.drawLine(x+4,y-1,x+11,y-4,ink);
    if(m==Night||blink){c.drawFastHLine(x-9,y+2,6,ink);c.drawFastHLine(x+5,y+2,6,ink);}
    else {c.fillRect(x-8,y,4,4,ink);c.fillRect(x+6,y,4,4,ink);c.drawPixel(x-7,y,white);c.drawPixel(x+7,y,white);}
    if(m==Storm||m==Heat){c.fillRect(x-3,y+5,8,3,ink);c.drawFastHLine(x-2,y+5,6,white);}
    else if(m==Cold||m==Snow){c.drawLine(x-4,y+6,x-2,y+4,ink);c.drawLine(x-2,y+4,x,y+6,ink);c.drawLine(x,y+6,x+2,y+4,ink);c.drawLine(x+2,y+4,x+4,y+6,ink);}
    else {c.drawFastHLine(x-3,y+5,7,ink);c.drawPixel(x-4,y+6,ink);c.drawPixel(x+4,y+6,ink);}
    c.fillRect(x-10,y+12,7,2,ink);c.fillRect(x+6,y+12,7,2,ink);
    if(m==Cold||m==Snow){c.fillRect(x-14,y+9,30,4,rgb(215,89,65));c.fillRect(x+10,y+12,4,5,rgb(215,89,65));}
    if(m==Heat){int yy=y-2+int(ms/150%5);c.fillCircle(x+17,yy,2,rgb(103,207,240));}
    if(m==Storm){c.fillTriangle(x+18,y-14,x+12,y-6,x+19,y-6,gold);c.fillTriangle(x+14,y-8,x+21,y-8,x+14,y,gold);}
    if(m==Rain){c.drawFastHLine(x-15,y-15,30,p.accent);c.drawLine(x-15,y-15,x,y-16,p.accent);c.drawLine(x,y-16,x+15,y-15,p.accent);}
    if(m==Clear){c.fillRect(x-11,y-1,23,4,ink);c.fillRect(x-9,y,6,2,p.shade);c.fillRect(x+5,y,5,2,p.shade);}
}
}
}

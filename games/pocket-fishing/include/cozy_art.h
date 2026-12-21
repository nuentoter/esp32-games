#pragma once
#include "fishing.h"

namespace cozy {
using namespace fishgame;
constexpr uint16_t color(int r,int g,int b){return uint16_t(((r&248)<<8)|((g&252)<<3)|(b>>3));}
inline uint16_t blend(uint16_t a,uint16_t b,int t,int max=16){
    return uint16_t((((a>>11)*(max-t)+(b>>11)*t)/max<<11)|
       ((((a>>5)&63)*(max-t)+((b>>5)&63)*t)/max<<5)|
       (((a&31)*(max-t)+(b&31)*t)/max));
}
constexpr uint16_t outline=0x1128, cream=0xff38;
struct Palette {
    uint16_t sky, horizon, cloud, shade, far, mid, tree, pine, tip, grass, grassLight, earth, rock, water, deep, ripple, glint;
};
inline Palette palette(const State&s){
    Palette p={color(50,132,218),color(174,219,236),color(255,236,194),color(186,177,182),color(83,151,194),color(44,103,153),color(19,67,65),color(43,104,66),color(101,153,66),color(68,112,45),color(184,195,83),color(130,84,58),color(131,137,142),color(37,122,175),color(21,66,116),color(69,158,195),color(149,211,218)};
    if(s.location==Fen){p.water=color(50,113,102);p.deep=color(31,63,67);p.ripple=color(98,151,116);}
    if(s.location>=Cove){p.water=color(37,112,159);p.deep=color(24,59,109);p.grass=color(115,121,69);}
    if(season(s)==2){p.tip=color(189,149,66);p.grass=color(127,97,49);p.grassLight=color(218,178,81);}
    if(season(s)==3){p.tip=color(171,203,210);p.grass=color(125,162,175);p.grassLight=color(229,239,235);p.earth=color(108,115,128);}
    unsigned h=s.minute/60%24;
    if(h==6||h==18){p.sky=color(144,113,151);p.horizon=color(246,175,123);p.cloud=color(255,212,160);p.glint=color(243,171,133);}
    if(!daytime(s)){
        uint16_t night=color(11,24,57);
        p.sky=color(17,27,67);p.horizon=color(69,81,125);p.cloud=color(107,111,148);p.shade=color(61,67,105);
        p.far=blend(p.far,night,9);p.mid=blend(p.mid,night,8);p.tree=blend(p.tree,night,6);p.pine=blend(p.pine,night,8);p.tip=blend(p.tip,night,9);
        p.grass=blend(p.grass,night,9);p.grassLight=blend(p.grassLight,night,10);p.earth=blend(p.earth,night,8);p.rock=blend(p.rock,night,8);p.water=blend(p.water,night,10);p.deep=blend(p.deep,night,9);p.ripple=blend(p.ripple,night,10);p.glint=color(107,144,184);
    }
    if(weather(s)==Rain||weather(s)==Overcast||weather(s)==Fog){
        uint16_t mist=daytime(s)?color(151,169,181):color(59,67,91);
        p.sky=blend(p.sky,mist,8);p.horizon=blend(p.horizon,mist,9);p.cloud=blend(p.cloud,mist,8);p.far=blend(p.far,mist,7);p.mid=blend(p.mid,mist,4);p.water=blend(p.water,mist,3);
    }
    return p;
}
template<class C> void pineTree(C&c,int x,int y,int h,const Palette&p,bool front){
    int w=h/3+1; c.fillRect(x-1,y-h+3,3,h-2,front?p.earth:p.tree);
    for(int i=0;i<3;i++){
        int yy=y-h+i*h/5, ww=w*(i+2)/4;
        c.fillTriangle(x,yy,x-ww,yy+h/2,x+ww,yy+h/2,p.tree);
        c.fillTriangle(x,yy+1,x-ww+2,yy+h/2-2,x+1,yy+h/2-2,p.pine);
        if(front){c.drawFastHLine(x-ww+2,yy+h/2-3,ww>2?ww-1:1,p.tip);}
    }
}
template<class C> void cottage(C&c,int x,int y,const Palette&p,bool night){
    uint16_t wall=night?color(102,67,68):color(171,99,54), dark=color(83,48,44), roof=night?color(61,56,79):color(119,59,47);
    c.fillRect(x+2,y-13,24,13,dark);c.fillRect(x+3,y-12,22,11,wall);
    for(int k=0;k<10;k+=3)c.drawFastHLine(x+3,y-11+k,22,dark);
    c.fillRect(x+19,y-23,4,10,p.rock);c.fillRect(x+18,y-24,6,2,p.shade);
    c.fillTriangle(x-1,y-13,x+13,y-25,x+29,y-13,dark);
    c.fillTriangle(x+1,y-14,x+13,y-23,x+27,y-14,roof);
    for(int i=0;i<4;i++)c.drawFastHLine(x+10-i*2,y-21+i*2,7+i*4,blend(roof,cream,3));
    c.fillRect(x+11,y-9,6,9,dark);c.fillRect(x+4,y-10,6,6,dark);c.fillRect(x+5,y-9,4,4,color(255,200,90));c.drawFastVLine(x+6,y-9,4,wall);
    c.fillRect(x+20,y-9,3,4,color(255,200,90));c.drawFastHLine(x,y,28,p.earth);
}
template<class C> void rock(C&c,int x,int y,int w,const Palette&p){
    c.fillTriangle(x,y,x+w/3,y-w/3,x+w,y,p.rock);c.fillRect(x+w/3,y-w/3,w/3,w/3,p.rock);
    c.drawFastHLine(x+w/3,y-w/3,w/3,blend(p.rock,cream,5));
    c.drawFastHLine(x+1,y,w-1,blend(p.rock,outline,6));
    c.drawLine(x+w*2/3,y-w/3,x+w-1,y-1,blend(p.rock,outline,4));
}
template<class C> void angler(C&c,int x,int y,bool night,bool fight,bool reel,uint32_t ms,int &rx,int&ry){
    const uint16_t coat=night?color(144,75,74):color(206,77,47), light=night?color(194,112,82):color(244,136,73);
    uint16_t skin=night?color(189,145,117):color(255,199,136), pack=color(128,83,45);
    c.fillRect(x-3,y-13,7,11,outline);c.fillRect(x-2,y-12,5,9,pack);c.fillRect(x-1,y-11,3,3,color(184,130,63));
    c.fillRect(x+3,y-14,10,12,outline);c.fillRect(x+4,y-13,8,9,coat);c.fillRect(x+4,y-13,3,7,light);
    c.fillRect(x+3,y-22,11,9,outline);c.fillRect(x+5,y-20,8,6,skin);c.fillRect(x+11,y-19,3,3,skin);c.drawPixel(x+12,y-18,outline);
    c.fillRect(x+1,y-23,13,4,outline);c.fillRect(x+2,y-25,10,5,outline);c.fillRect(x+3,y-24,9,3,coat);c.drawFastHLine(x+3,y-24,6,light);c.drawFastHLine(x+2,y-21,12,coat);
    c.fillRect(x+3,y-4,13,4,outline);c.fillRect(x+5,y-5,10,3,color(63,84,106));c.fillRect(x+12,y-3,7,3,outline);
    int handY=y-10-(fight&&reel?2:0);c.drawLine(x+10,y-11,x+17,handY,light);c.fillRect(x+16,handY-1,3,3,skin);
    rx=x+38;ry=y-34+(fight?(reel?int(ms/110%3)-5:2):0);
    c.drawLine(x+16,handY+1,x+26,y-24,outline);c.drawLine(x+17,handY,x+27,y-24,color(192,124,65));
    c.drawLine(x+27,y-24,rx,ry,cream);
}
template<class C> void scene(C&c,const State&s,const Session&g,uint32_t ms,bool reel){
    Palette p=palette(s);const unsigned loc=s.location;bool night=!daytime(s);Weather w=weather(s);
    const int shore=44; const uint32_t seed=71291U+loc*119U;
    for(int y=0;y<shore;y++)c.drawFastHLine(0,y,160,blend(p.sky,p.horizon,y,shore));
    if(night){for(unsigned i=0;i<32;i++){uint32_t a=hash(seed+i*77);c.drawPixel(a%160,2+(a>>8)%28, i%4?color(177,192,208):cream);}c.fillCircle(128,21,6,cream);c.fillCircle(131,19,5,p.sky);}
    else if(w==Clear||w==Wind)c.fillCircle(128,20,7,color(255,223,154));
    for(int i=0;i<4;i++){
        int x=int((hash(seed+i*43)%185+ms/(w==Wind?180:700))%190)-15,y=11+(i*7)%16;
        c.fillRect(x,y+3,22,3,p.shade);c.fillRect(x+2,y,15,4,p.cloud);c.fillRect(x+6,y-3,9,6,p.cloud);c.fillRect(x+16,y+2,9,3,p.cloud);
    }
    if(loc!=Offshore){
        for(int i=-1;i<8;i++){int x=i*26,h=9+hash(seed+i*75)%17;c.fillTriangle(x-25,shore,x+4,shore-h,x+34,shore,p.far);c.fillTriangle(x+4,shore-h,x+11,shore-8,x+34,shore,blend(p.far,p.mid,3));}
        for(int i=-1;i<6;i++){int x=i*34,h=8+hash(seed+i*33+53)%13;c.fillTriangle(x-30,shore,x+1,shore-h,x+40,shore,p.mid);}
    }
    if(loc<Cove){
        for(int i=0;i<34;i++){int x=i*5,h=6+hash(seed+i*19)%9;pineTree(c,x,shore,h,p,false);}
        for(int i=0;i<17;i++){int x=i*10+2,h=8+hash(seed+i*91)%14;if(loc==Fen&&i%3)continue;pineTree(c,x,shore,h,p,true);}
        if(loc==Pond)cottage(c,13,43,p,night);
        if(loc==Brook){c.fillRect(104,40,29,3,p.earth);c.drawFastHLine(105,39,27,p.grassLight);for(int i=0;i<3;i++)c.drawFastVLine(110+i*9,43,4,p.earth);}
        if(loc==River){for(int i=0;i<4;i++){int x=103+i*12;c.drawFastVLine(x,36,8,p.earth);c.drawFastHLine(x,36,10,p.rock);}}
    }else if(loc==Cove){
        c.fillTriangle(0,44,20,27,49,44,p.rock);c.fillTriangle(0,44,13,31,35,44,p.mid);
        c.fillTriangle(137,44,148,26,159,44,p.rock);c.fillRect(143,17,7,17,cream);c.fillRect(143,23,7,4,color(181,75,57));c.fillRect(142,15,9,3,outline);c.fillRect(145,18,3,3,color(255,219,119));
    }else{c.fillTriangle(108,39,114,26,114,39,cream);c.fillTriangle(115,30,115,39,122,39,p.shade);c.fillRect(106,40,18,2,p.earth);}
    // Reflections are deliberately broken horizontal pixel bands.
    for(int y=shore;y<85;y++)c.drawFastHLine(0,y,160,blend(p.water,p.deep,y-shore,85-shore));
    for(int x=0;x<160;x+=3){
        uint32_t a=hash(seed+x*63);int len=3+(a%10);
        for(int j=0;j<len;j+=2)c.drawFastHLine(x+(j%3),shore+j,3,blend(p.water,loc<Cove?p.tree:p.mid,6-j/3));
    }
    for(unsigned i=0;i<76;i++){
        uint32_t a=hash(seed+i*81);int y=shore+1+(a>>8)%39, speed=(w==Wind?3:1)+(i%2);
        int x=int((a%160+ms/(350/speed))%160),len=2+(a>>16)%13;
        c.drawFastHLine(x,y,len,i%7==0?p.glint:i%3==0?p.deep:p.ripple);
    }
    if(loc==Brook||loc==River)for(int i=0;i<12;i++){int x=50+(i*29+ms/90)%110,y=47+(i*7)%27;c.drawFastHLine(x,y,4+i%6,p.glint);}
    if(loc==Fen||loc==Pond)for(int i=0;i<7;i++){int x=65+(i*33)%92,y=54+(i*7)%18;c.fillRect(x,y,7,2,p.pine);c.drawFastHLine(x+1,y,4,p.tip);if(i%3==0)c.drawPixel(x+3,y-1,cream);}
    // Stepped grassy bank and rocks sit in front of the water.
    for(int x=0;x<57;x++){int y=55+x/3+(x%7)/3;c.drawFastVLine(x,y,85-y,p.earth);c.drawFastVLine(x,y,4,p.grass);c.drawPixel(x,y,p.grassLight);}
    for(int i=0;i<30;i++){uint32_t a=hash(seed+i*65);int x=a%48,y=62+x/3+(a>>12)%8;if(y<85){c.drawFastHLine(x,y,2+a%4,p.grass);if(i%5==0)c.drawPixel(x,y-1,p.grassLight);}}
    rock(c,2,72,12,p);rock(c,38,75,13,p);
    if(loc!=Offshore){pineTree(c,2,60,31,p,true);pineTree(c,11,55,18,p,true);}
    if(loc==Fen||loc==Brook)for(int i=0;i<7;i++){int x=49+i*2,y=70+i/2;c.drawLine(x,y,x-1,y-7,p.tip);c.fillRect(x-2,y-8,2,3,p.earth);}
    int rx,ry;angler(c,18,72,night,g.phase==Fighting,reel,ms,rx,ry);
    if(g.phase==Waiting||g.phase==Bite||g.phase==Fighting){
        int x=108+(g.phase==Fighting?int(ms/180%11)-5:int(ms/500%3)-1),y=60+(g.phase==Bite?int(ms/75%4):int(ms/400%2));
        c.drawLine(rx,ry,x,y-2,night?p.glint:cream);
        c.drawFastHLine(x-6,y+2,13,p.ripple);c.drawFastHLine(x-4,y+3,9,p.glint);
        c.fillRect(x-2,y-2,5,4,outline);c.fillRect(x-1,y-3,3,2,cream);c.fillRect(x-1,y-1,3,2,color(226,72,48));c.drawPixel(x,y-4,cream);
        if(g.phase==Bite||(g.phase==Fighting&&g.pull)){int k=3+ms/90%7;c.drawFastHLine(x-k,y+4,k*2+1,cream);c.drawPixel(x-k-2,y-3,cream);c.drawPixel(x+k+2,y-4,cream);}
    }
    if(w==Rain){for(int i=0;i<25;i++){uint32_t a=hash(seed+i*83);int x=(a%160+ms/45)%160,y=11+(a/256+ms/30)%64;c.drawLine(x,y,x-2,y+4,p.glint);}}
    if(w==Fog)for(int i=0;i<9;i++){int x=(i*23+ms/600)%160;c.drawFastHLine(x,39+i%4,18,p.horizon);}
}
template<class C> void fish(C&c,int x,int y,unsigned id){
    const Species&f=species[id];uint16_t base=f.color,sh=blend(base,outline,6),hi=blend(base,cream,7);
    // Long-bodied pike/eels, broad sunfish, flatfish and pelagic fish.
    bool slender=id==4||id==13||id==15||id==29||id==31;
    bool flat=id==21||id==26||id==30;
    int h=slender?4:flat?6:8, l=slender?19:15;
    for(int dx=-l;dx<=l;dx++){
        int ad=dx<0?-dx:dx;
        int ht=h-(ad*ad*h)/(l*l+1);if(ht<1)ht=1;
        c.drawFastVLine(x+dx,y-ht,2*ht+1,outline);
        if(ht>1)c.drawFastVLine(x+dx,y-ht+1,2*ht-1,base);
        if(ht>2){c.drawPixel(x+dx,y-ht+1,sh);c.drawPixel(x+dx,y+ht-1,hi);}
    }
    c.fillTriangle(x-l+3,y,x-l-8,y-7,x-l-8,y+7,sh);
    c.drawLine(x-l-7,y-5,x-l+1,y,hi);c.drawLine(x-l-7,y+5,x-l+1,y,hi);
    c.fillTriangle(x-7,y-h+2,x,y-h-5,x+6,y-h+1,sh);
    c.fillTriangle(x-2,y+2,x-8,y+8,x-10,y+3,sh);
    for(int i=0;i<7;i++){uint32_t a=hash(id*911+i*41);int dx=int(a%21)-10,dy=int((a>>9)%5)-2;c.drawPixel(x+dx,y+dy,i%2?hi:sh);}
    if(id==1||id==3||id==13||id==20||id==22)for(int i=-8;i<9;i+=5)c.drawFastVLine(x+i,y-h+2,h,sh);
    if(id==7||id==8||id==9||id==19)c.drawFastHLine(x-12,y+1,22,id==8?color(222,130,128):hi);
    c.drawLine(x+l-7,y-4,x+l-9,y+3,sh);c.fillCircle(x+l-4,y-2,2,cream);c.drawPixel(x+l-3,y-2,outline);
}
}

#pragma once
// Original procedural pixel art, rendered into the existing 160x85 RGB565 canvas.
// No external assets, allocations or additional framebuffer.
namespace pocketart {
inline uint16_t rgb(int r,int g,int b){return uint16_t(((r&248)<<8)|((g&252)<<3)|(b>>3));}
inline uint16_t mix(uint16_t a,uint16_t b,int q){
    int ar=(a>>11)&31,ag=(a>>5)&63,ab=a&31,br=(b>>11)&31,bg=(b>>5)&63,bb=b&31;
    return uint16_t(((ar*(16-q)+br*q)/16<<11)|((ag*(16-q)+bg*q)/16<<5)|(ab*(16-q)+bb*q)/16);
}
inline void pine(GFXcanvas16 &f,int x,int y,int h,uint16_t dark,uint16_t light){
    f.fillRect(x-1,y-h/3,3,h/3+1,0x72C5);
    for(int i=0;i<3;i++){
        int top=y-h+i*h/4,wide=h/4+i;
        f.fillTriangle(x,top,x-wide,top+h/2,x+wide,top+h/2,dark);
        f.drawLine(x,top,x-wide+1,top+h/2-1,light);
        f.drawLine(x-wide+2,top+h/2-1,x-2,top+h/2-1,light);
    }
}
inline void cottage(GFXcanvas16 &f,int x,int y,int w,bool night,uint32_t h){
    int top=y-12;
    f.fillRect(x-w/2,top,w,12,0x9BCE);f.fillRect(x-w/2,top,w/3,12,0x6AEB);
    f.fillTriangle(x-w/2-3,top,x+2,top-9,x+w/2+3,top,0x6948);
    f.drawLine(x-w/2-3,top,x+2,top-9,0xC38D);f.drawLine(x+2,top-9,x+w/2+3,top,0xA24A);
    f.fillRect(x-2,top+5,4,7,0x38C5);
    f.fillRect(x-w/2+2,top+3,3,4,night?0xFE29:0x5B8D);
    f.drawPixel(x-w/2+3,top+4,0xF5CC);
    if(h&1){f.fillRect(x+w/2-2,top-7,3,5,0x6AEB);f.drawPixel(x+w/2-1,top-9,0xA514);}
}
inline void ruin(GFXcanvas16 &f,int x,int y,uint32_t h){
    int w=13+(h%8);f.fillRect(x-w/2,y-14,w,14,0x7B8D);
    for(int k=0;k<4;k++)f.drawLine(x-w/2,y-3-k*3,x+w/2-1,y-3-k*3,0x5A89);
    f.fillRect(x-3,y-8,6,8,0x21C5);f.fillRect(x-2,y-10,4,3,0x21C5);
    f.fillRect(x-w/2,y-17,3,3,0x7B8D);f.fillRect(x+w/2-3,y-17,3,3,0x7B8D);
    f.drawPixel(x-w/2+2,y-1,0x8D2A);f.drawPixel(x+w/2-2,y-4,0x8D2A);
}
inline void grass(GFXcanvas16 &f,int x,int y,uint16_t c){f.drawLine(x,y,x-2,y-3,c);f.drawLine(x,y,x+2,y-2,c);f.drawPixel(x,y-4,c);}
inline void drawHero(GFXcanvas16 &f,const adventure::State &s,int x,int y,uint32_t ms){
    static const uint16_t cloaks[]={0xB316,0x2D0C,0x9A83,0x4AB7,0xB44C,0xA93A};
    uint16_t cloak=cloaks[adventure::hash(adventure::identity(s))%6];
    bool moving=s.goal!=adventure::Rest;int stride=moving?int(ms/140%4):0;int bob=(stride==1||stride==3);
    y-=bob;
    f.fillRect(x-7,y+7,15,2,0x2945);
    f.fillRect(x-4,y-5,9,11,cloak);f.fillRect(x+2,y-4,3,8,mix(cloak,0,5));
    f.fillRect(x-3,y-9,7,5,0xF5D2);f.fillRect(x-4,y-10,9,2,s.armor>=3?0xAD75:0x8307);
    f.drawPixel(x+2,y-7,0x1082);f.drawPixel(x+3,y-6,0xA34D);
    f.fillRect(x-3,y+4,2,3+(stride==1),0x5A69);f.fillRect(x+2,y+4,2,3+(stride==3),0x5A69);
    f.fillRect(x-4-(stride==1),y+7,3,1,0x5A69);f.fillRect(x+2+(stride==3),y+7,3,1,0x5A69);
    if(s.armor>=2){f.fillRect(x-3,y-3,7,5,0xBDF7);f.drawLine(x-3,y-3,x+3,y-3,0xFFFF);f.drawLine(x-3,y-1,x+3,y-1,0x738E);}
    f.fillRect(x-7,y-3,4,6,0x9B05);f.drawPixel(x-6,y-2,0xFDC7);
    if(s.weapon){f.drawLine(x+5,y+3,x+9,y-5,0xEF7D);f.drawLine(x+4,y,x+7,y+2,0xFDC7);}
    else f.drawLine(x+5,y+5,x+7,y-3,0xB44C);
}
inline void scene(GFXcanvas16 &f,const adventure::State &s,uint32_t ms){
    using namespace adventure;
    Terrain t=terrain(s.seed,s.x,s.y);Weather w=weather(s);uint8_t se=season(s);
    int hour=s.steps%12;bool night=hour>=9, dusk=hour>=7&&hour<9;
    uint16_t sky=night?0x10A8:dusk?0xC4B0:0x4B9A;
    uint16_t horizon=night?0x324D:dusk?0xF5AE:0xBEBB;
    if(w==Rain||w==Thunder||w==Fog){sky=mix(sky,0x52CA,8);horizon=mix(horizon,0x8C92,8);}
    for(int y=13;y<42;y++)f.drawLine(0,y,159,y,mix(sky,horizon,(y-13)*16/29));
    if(night){for(int i=0;i<17;i++){uint32_t h=hash(s.seed+i*71U);if((h+ms/1100)%5)f.drawPixel(h%160,14+(h>>8)%19,0xC698);}f.fillCircle(132,25,6,0xD6BA);f.fillCircle(135,23,5,sky);}
    else if(w==Clear){f.fillCircle(131,24,5,dusk?0xFC43:0xFF52);}
    for(int i=0;i<7;i++){
        int x=i*28-20-int(ms/240%28);int ht=8+hash(s.seed+i*29U)%12;
        f.fillTriangle(x,40,x+17,39-ht,x+42,40,mix(night?0x39A9:0x7C8D,0x52CA,i%4));
        if(se==3)f.fillTriangle(x+10,39-ht/2,x+17,39-ht,x+25,39-ht/2,0xD6DA);
    }
    for(int i=0;i<9;i++){int x=i*20-12-int(ms/130%20),h=4+hash(s.seed+i*53U)%7;f.fillTriangle(x,44,x+12,44-h,x+24,44,night?0x21E7:0x4BA9);}
    static const uint16_t base[]={0x3385,0x7C89,0x3BAC,0x8B69,0x7B49,0x9BCE};
    uint16_t ground=se==3?mix(base[t],0xD6BA,11):se==2?mix(base[t],0xC3A8,6):base[t];
    if(night)ground=mix(ground,0x1084,8);
    f.fillRect(0,40,160,18,ground);
    f.fillTriangle(69,40,91,40,127,58,mix(0xB48B,ground,5));f.fillTriangle(69,40,34,58,127,58,mix(0xB48B,ground,5));
    uint32_t local=placeHash(s.seed,s.x,s.y);
    for(int i=0;i<24;i++){
        uint32_t h=hash(local+i*73U);int x=h%160,y=42+(h>>10)%15;
        if(x>63&&x<98)continue;
        f.drawPixel(x,y,mix(ground,h&1?0xFFFF:0,4));
        if(t==Marsh&&i%3==0){f.fillRect(x-4,y,8,2,night?0x2230:0x43B5);f.drawLine(x-2,y,x+2,y,0x7D9A);}
        else if(i%3==0)grass(f,x,y,se==2?0xA329:mix(ground,0x3185,9));
    }
    // Fixed local landmark positions avoid random popping while walking.
    if(t==Forest){for(int i=0;i<4;i++){int x=i<2?11+i*33:119+(i-2)*30;int h=13+hash(local+i)%10;pine(f,x,49-i%2*5,h,night?0x19C4:0x2385,night?0x2A87:0x5CCB);}}
    else if(t==Town){cottage(f,19,49,19,night,local);cottage(f,46,46,15,night,local+1);cottage(f,132,49,23,night,local+3);}
    else if(t==Ruins){ruin(f,27,49,local);ruin(f,130,51,local>>8);f.drawLine(34,49,56,53,0x8B6D);}
    else if(t==Hills){for(int i=0;i<4;i++){int x=i*43+7;f.fillTriangle(x,53,x+9,41,x+21,53,0x8BCE);f.drawLine(x,53,x+9,41,0xB532);}}
    else if(t==Plains){for(int i=0;i<5;i++){int x=int((local+i*39U+ms/420)%160);if(x>60&&x<98)continue;f.fillRect(x,49,5,3,0xA34B);f.drawPixel(x+4,48,0xD595);f.drawPixel(x,52,0x4227);f.drawPixel(x+4,52,0x4227);}}
    if(s.goal==Rest){int flame=ms/100%3;f.fillRect(92,53,12,2,0x7286);f.fillTriangle(94,53,98,43-flame,102,53,0xEA44);f.fillTriangle(96,53,99,47+flame,101,53,0xFF25);f.drawPixel(99,39-flame,0xFDC7);}
    drawHero(f,s,80,47,ms);
    if(s.pet){
        int x=67,y=53;uint16_t coat=s.pet==3?0xC3A5:s.pet==2?0x8C92:0xA34D;
        f.fillRect(x-3,y-4,7,4,coat);f.fillRect(x+3,y-6,3,4,coat);
        f.drawPixel(x+3,y-7,coat);f.drawPixel(x+5,y-7,coat);f.drawPixel(x+5,y-5,0x1082);
        f.drawLine(x-3,y-3,x-6,y-6,coat);f.drawPixel(x-2,y,0x4208);f.drawPixel(x+2,y,0x4208);
    }
    if(w==Rain||w==Thunder||w==Snow){
        for(int i=0;i<32;i++){uint32_t h=hash(local+i*401U);int x=(h+ms/(w==Snow?100:28))%160,y=23+(h/160+ms/(w==Snow?65:16))%35;
            if(w==Snow)f.drawPixel(x,y,0xE75D);else f.drawLine(x,y,x-1,y+2,0x8D78);
        }
        if(w==Thunder&&ms%7000<90)f.drawLine(105,20,99,33,0xFFFF);
    }else if(w==Fog){for(int i=0;i<5;i++){int x=(i*35+ms/120)%160;f.drawLine(x,31+i*4,x+20,31+i*4,0xAD75);}}
}
}

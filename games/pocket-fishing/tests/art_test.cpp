#include "cozy_art.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace fishgame;
struct Canvas {
    uint16_t pixels[85][160]{};
    void drawPixel(int x,int y,uint16_t c){if(x>=0&&x<160&&y>=0&&y<85)pixels[y][x]=c;}
    void drawFastHLine(int x,int y,int w,uint16_t c){for(int i=0;i<w;i++)drawPixel(x+i,y,c);}
    void drawFastVLine(int x,int y,int h,uint16_t c){for(int i=0;i<h;i++)drawPixel(x,y+i,c);}
    void fillRect(int x,int y,int w,int h,uint16_t c){for(int j=0;j<h;j++)drawFastHLine(x,y+j,w,c);}
    void drawLine(int x,int y,int x2,int y2,uint16_t c){int dx=abs(x2-x),dy=-abs(y2-y),sx=x<x2?1:-1,sy=y<y2?1:-1,e=dx+dy;while(true){drawPixel(x,y,c);if(x==x2&&y==y2)break;int d=2*e;if(d>=dy){e+=dy;x+=sx;}if(d<=dx){e+=dx;y+=sy;}}}
    void fillCircle(int x,int y,int r,uint16_t c){for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(i*i+j*j<=r*r)drawPixel(x+i,y+j,c);}
    static int edge(int x,int y,int a,int b,int u,int v){return (x-a)*(v-b)-(y-b)*(u-a);}
    void fillTriangle(int a,int b,int u,int v,int p,int q,uint16_t c){
        int lo=a<u?a:u,hi=a>u?a:u,top=b<v?b:v,bottom=b>v?b:v;
        if(p<lo)lo=p;
        if(p>hi)hi=p;
        if(q<top)top=q;
        if(q>bottom)bottom=q;
        for(int y=top;y<=bottom;y++)for(int x=lo;x<=hi;x++){int i=edge(x,y,a,b,u,v),j=edge(x,y,u,v,p,q),k=edge(x,y,p,q,a,b);if((i>=0&&j>=0&&k>=0)||(i<=0&&j<=0&&k<=0))drawPixel(x,y,c);}
    }
    uint32_t digest() const {return crc32(pixels,sizeof pixels);}
    void ppm(const char*path){FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n160 85\n255\n");for(auto&row:pixels)for(uint16_t c:row){unsigned char b[3]={uint8_t((c>>11)*255/31),uint8_t(((c>>5)&63)*255/63),uint8_t((c&31)*255/31)};fwrite(b,1,3,f);}fclose(f);}
};
int main(int argc,char**argv){
    State s=fresh(42);Session g;g.phase=Waiting;Canvas a,b;uint32_t sceneIds[WATER_COUNT]{};
    for(unsigned loc=0;loc<WATER_COUNT;loc++){
        s.location=loc;s.minute=8*60;cozy::scene(a,s,g,0,false);cozy::scene(b,s,g,0,false);
        assert(a.digest()==b.digest());sceneIds[loc]=a.digest();for(unsigned i=0;i<loc;i++)assert(sceneIds[i]!=sceneIds[loc]);
        cozy::scene(b,s,g,1000,false);assert(a.digest()!=b.digest());
        s.minute=23*60;cozy::scene(b,s,g,0,false);assert(a.digest()!=b.digest());
        for(unsigned seasonId=0;seasonId<4;seasonId++){s.minute=seasonId*4*1440+480;for(unsigned phase=Idle;phase<=Escaped;phase++){g.phase=Phase(phase);cozy::scene(b,s,g,1500,true);}}
        g.phase=Waiting;
    }
    uint32_t fishIds[FISH_COUNT]{};
    for(unsigned i=0;i<FISH_COUNT;i++){
        a.fillRect(0,0,160,85,0);cozy::fish(a,80,40,i);fishIds[i]=a.digest();for(unsigned j=0;j<i;j++)assert(fishIds[i]!=fishIds[j]);
    }
    if(argc>1){s.location=Pond;s.minute=8*60;while(weather(s)!=Clear)s.seed++;cozy::scene(a,s,g,1000,false);a.ppm(argv[1]);}
    puts("Cozy renderer: six distinct waters, animated frames, day/night, all seasons/phases, 32 unique fish sprites.");
}

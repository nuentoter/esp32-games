#include "personality.h"
#include "mascot.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
using namespace bastard;
struct Canvas {
    uint16_t pixels[85][160]{};
    void drawPixel(int x,int y,uint16_t c){assert(x>=0&&x<160&&y>=11&&y<49);pixels[y][x]=c;}
    void drawFastHLine(int x,int y,int w,uint16_t c){for(int i=0;i<w;i++)drawPixel(x+i,y,c);}
    void fillRect(int x,int y,int w,int h,uint16_t c){for(int i=0;i<h;i++)drawFastHLine(x,y+i,w,c);}
    void drawLine(int x,int y,int x2,int y2,uint16_t c){int dx=abs(x2-x),dy=-abs(y2-y),sx=x<x2?1:-1,sy=y<y2?1:-1,e=dx+dy;while(true){drawPixel(x,y,c);if(x==x2&&y==y2)break;int d=2*e;if(d>=dy){e+=dy;x+=sx;}if(d<=dx){e+=dx;y+=sy;}}}
    void fillCircle(int x,int y,int r,uint16_t c){for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(i*i+j*j<=r*r)drawPixel(x+i,y+j,c);}
    static int edge(int x,int y,int a,int b,int u,int v){return (x-a)*(v-b)-(y-b)*(u-a);}
    void fillTriangle(int a,int b,int u,int v,int p,int q,uint16_t c){int lo=a<u?a:u,hi=a>u?a:u,top=b<v?b:v,bottom=b>v?b:v;if(p<lo)lo=p;if(p>hi)hi=p;if(q<top)top=q;if(q>bottom)bottom=q;
        for(int y=top;y<=bottom;y++)for(int x=lo;x<=hi;x++){int i=edge(x,y,a,b,u,v),j=edge(x,y,u,v,p,q),k=edge(x,y,p,q,a,b);if((i>=0&&j>=0&&k>=0)||(i<=0&&j<=0&&k<=0))drawPixel(x,y,c);}}
    uint32_t digest() const{return crc32(pixels,sizeof pixels);}
};
int main(){
    std::set<std::string> lines;char phrase[100];
    for(unsigned m=0;m<MoodCount;m++)for(unsigned level=0;level<3;level++)for(unsigned j=0;j<LINES_PER_MOOD;j++){
        dialogue(phrase,sizeof phrase,Mood(m),j,level);assert(lines.insert(phrase).second);
        char wrapped[3][27]{};unsigned n=wrap(phrase,wrapped,3,25);assert(n&&n<=3&&!strstr(wrapped[n-1],"..."));
        if(level==1){for(const char*bad:{"fuck","shit","damn","bastard"," asshole"," ass ","hell"})assert(!strstr(phrase,bad));}
    }
    assert(lines.size()==DIALOGUE_COUNT&&lines.size()==330);
    // Old configurations retain their existing settings; value 2 is newly supported.
    Config c{};c.magic=CONFIG_MAGIC;strcpy(c.ssid,"Home");strcpy(c.place,"Maine");strcpy(c.password,"testpass");
    for(unsigned i=0;i<3;i++){c.clean=i;assert(valid(c));Config restored{};assert(unpack(pack(c),restored)&&restored.clean==i);}c.clean=3;assert(!valid(c));
    Report r{};strcpy(r.observed,"2026-12-21T09:15");strcpy(r.place,"Van Buren, Maine");r.northern=true;
    assert(summaryDay(r)==0&&seasonIndex(r)==0&&strstr(seasonalLine(r,2),"Maine"));
    assert(futureHour("2026-12-21T10:00",r.observed));assert(!futureHour("2026-12-21T09:00",r.observed));assert(futureHour("2026-12-22T00:00",r.observed));
    strcpy(r.observed,"2026-12-21T18:00");assert(summaryDay(r)==1);r.northern=false;assert(seasonIndex(r)==2);
    r.days[1].code=71;dailyLine(phrase,sizeof phrase,r,0,0);assert(strstr(phrase,"driveway"));
    Canvas a,b;std::set<uint32_t> scenes;
    for(unsigned m=0;m<MoodCount;m++){mascot::paint(a,Mood(m),0);assert(scenes.insert(a.digest()).second);mascot::paint(b,Mood(m),1000);assert(a.digest()!=b.digest());for(unsigned t=0;t<5000;t+=73)mascot::paint(b,Mood(m),t);}
    printf("%zu unique dialogue variants, legacy config, seasonal/summary logic, hourly selection and 11 animated mood backgrounds passed.\n",lines.size());
}

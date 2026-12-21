#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <math.h>
#include <stdio.h>

namespace bastard {
constexpr uint32_t CONFIG_MAGIC=0x57425431;
struct Config {
    uint32_t magic;
    char ssid[33],password[65],place[65],country[3];
    float lat,lon;
    uint8_t coordinates,metric,clean;
};
inline bool terminated(const char*s,size_t n){return memchr(s,0,n)!=nullptr;}
inline bool valid(const Config&c){
    if(c.magic!=CONFIG_MAGIC||!terminated(c.ssid,sizeof c.ssid)||!terminated(c.password,sizeof c.password)||!terminated(c.place,sizeof c.place)||!terminated(c.country,sizeof c.country)||!c.ssid[0]||!c.place[0]||c.coordinates>1||c.metric>1||c.clean>2)return false;
    size_t n=strlen(c.password);if(n&&(n<8||n>63))return false;
    if(c.country[0]&&(!(c.country[0]>='A'&&c.country[0]<='Z')||!(c.country[1]>='A'&&c.country[1]<='Z')||c.country[2]))return false;
    return !c.coordinates||(isfinite(c.lat)&&isfinite(c.lon)&&c.lat>=-90&&c.lat<=90&&c.lon>=-180&&c.lon<=180);
}
inline uint32_t crc32(const void*ptr,size_t n){const uint8_t*p=static_cast<const uint8_t*>(ptr);uint32_t c=0xffffffff;while(n--){c^=*p++;for(int i=0;i<8;i++)c=(c>>1)^((c&1)?0xedb88320U:0);}return ~c;}
struct Save {Config config;uint32_t crc;};
inline Save pack(const Config&c){Save s{};s.config=c;s.crc=crc32(&s.config,sizeof(Config));return s;}
inline bool unpack(const Save&s,Config&c){if(s.crc!=crc32(&s.config,sizeof(Config))||!valid(s.config))return false;c=s.config;return true;}
struct Day {char date[11];float high,low;uint8_t code,chance;};
struct Hour {char time[17];float temp;uint8_t code,chance;};
constexpr unsigned HOURS=6;
struct Report {
    char place[65],observed[17];
    float temp,feels,wind,gust,precip;
    uint8_t humidity,code,day;
    Day days[4];
    Hour hours[HOURS];
    uint8_t hourCount;
    bool northern;
    uint32_t fetchedMs;
    bool valid;
};
enum Mood : uint8_t { Storm,Snow,Rain,Fog,Heat,Cold,Wind,Cloud,Clear,Night,Unknown,MoodCount };
inline bool knownCode(int c){return c==0||c==1||c==2||c==3||c==45||c==48||c==51||c==53||c==55||c==56||c==57||c==61||c==63||c==65||c==66||c==67||c==71||c==73||c==75||c==77||c==80||c==81||c==82||c==85||c==86||c==95||c==96||c==99;}
inline Mood conditions(int c,bool day){
    if(c>=95&&knownCode(c))return Storm;
    if(c==71||c==73||c==75||c==77||c==85||c==86)return Snow;
    if((c>=51&&c<=67&&knownCode(c))||c==80||c==81||c==82)return Rain;
    if(c==45||c==48)return Fog;
    if(c==2||c==3)return Cloud;
    if(c==0||c==1)return day?Clear:Night;
    return Unknown;
}
inline Mood mood(const Report&r){
    Mood m=conditions(r.code,r.day);
    if(m==Unknown||m==Storm||m==Snow||m==Rain||m==Fog)return m;
    if(r.feels>=32)return Heat;
    if(r.feels<=-10)return Cold;
    if(r.wind>=40||r.gust>=60)return Wind;
    return m;
}
inline const char* conditionName(int c,bool day){
    if(c==56||c==57||c==66||c==67)return "Freezing rain";
    if(c==51||c==53||c==55)return "Drizzle";
    if(c==1)return "Mostly clear";
    if(c==2)return "Partly cloudy";
    switch(conditions(c,day)){
        case Storm:return "Thunderstorms";case Snow:return "Snow";case Rain:return "Rain";case Fog:return "Fog";case Cloud:return "Overcast";case Clear:return "Clear";case Night:return "Clear night";default:return "Unknown";
    }
}
constexpr unsigned QUIPS=6;
static const char* const rude[MoodCount][QUIPS]={
    {"The sky is throwing a fucking tantrum.","Thunder. Apparently clouds have anger issues.","Nature has chosen violence. Again.","The clouds are having a shitty day. Join the club.","Free fireworks, courtesy of the angry fucking sky.","The atmosphere is being a dramatic asshole."},
    {"White bullshit falling from the sky. Lovely.","Oh good. The driveway can go fuck itself.","It's snowing. Your shovel sends its condolences.","Winter has arrived to fuck up your plans.","Congratulations, the world is a frozen shitshow.","Snow: glitter for miserable bastards."},
    {"It's pissing down. What a fucking surprise.","The sky is leaking. Again. Cheap bastard.","Everything's wet. Including your damn plans.","Beautiful day to be a depressed duck.","The clouds are crying. At least someone gets it.","Rain, because apparently joy was too much to ask."},
    {"Can't see shit. Excellent work, atmosphere.","The world forgot to finish rendering.","Visibility? Fucking optional, apparently.","The fog has eaten the entire damn neighborhood.","Someone turned the graphics distance to zero.","Even the horizon said fuck this and left."},
    {"Hot as hell. The sun is a vindictive bastard.","Congratulations, you're being slow-roasted.","The air feels like Satan's armpit.","Sweat is now your entire fucking personality.","Outside is a goddamn oven with trees.","The sun is absolutely taking the piss."},
    {"Cold as balls. And getting fucking colder.","Your face has filed a formal complaint.","Even hell would turn the damn heating on.","The air is made of tiny frozen assholes.","Temperature: fuck that.","Your toes have resigned from their positions."},
    {"The wind is being an aggressive little shit.","Your hair never stood a fucking chance.","The atmosphere has lost its damn mind.","Trash cans are having an unauthorized parade.","Windy. Even the air is an asshole today.","Hold onto your hat. The sky wants the bastard."},
    {"Fifty shades of boring fucking gray.","The sun couldn't be arsed to show up.","Gray skies. Nature's default depressing wallpaper.","Clouds. The universe is phoning it in.","Another day of celestial mediocrity. Shit.","The sky looks like it hates its job."},
    {"It's actually nice. Don't get fucking used to it.","The sun showed up. Alert the goddamn media.","Beautiful outside. Suspicious as hell.","Well shit. A decent day for once.","Blue skies. Even nature can get lucky.","Go enjoy it before the weather screws it up."},
    {"Clear night. The sun finally fucked off.","The moon is doing the bare fucking minimum.","Stars. Tiny lights in a massive void. Cheers.","Dark and peaceful. Don't ruin it, asshole.","The sky looks decent when the sun pisses off.","Nighttime: nature finally shuts the hell up."},
    {"Weather code unknown. The sky is a mystery, damn it.","The forecast shrugged. Bloody helpful.","No idea what that shit means.","Meteorological nonsense, apparently.","The weather refuses to explain itself.","Even the forecast is confused as hell."}
};
static const char* const clean[MoodCount]={"The sky is throwing a tantrum.","The shovel sends its condolences.","Apparently joy was too much to ask.","The world forgot to finish rendering.","Outside is an oven with trees.","Your toes have filed a complaint.","Your hair never stood a chance.","Fifty shades of boring gray.","A decent day. Suspicious.","The sun finally clocked out.","The forecast shrugged."};
inline const char* quip(Mood m,unsigned n,bool safe){if(m>=MoodCount)m=Unknown;return safe?clean[m]:rude[m][n%QUIPS];}
// Preserve the v0.1 Config layout: clean 0=foul, 1=sarcastic, 2=unhinged.
constexpr size_t LEGACY_CONFIG_SIZE=184;
static_assert(sizeof(Config)==LEGACY_CONFIG_SIZE,"v0.1 config layout must remain unchanged");
inline bool futureHour(const char*stamp,const char*current){return stamp&&current&&strlen(stamp)==16&&strlen(current)==16&&strcmp(stamp,current)>0;}
inline unsigned localHour(const Report&r){return unsigned((r.observed[11]-'0')*10+r.observed[12]-'0');}
inline unsigned summaryDay(const Report&r){return localHour(r)>=18?1:0;}
inline int rounded(float v){return int(lroundf(v));}
inline int temperature(float c,bool metric){return rounded(metric?c:c*1.8f+32);}
inline int speed(float k,bool metric){return rounded(metric?k:k*0.621371f);}
inline float precipitation(float mm,bool metric){return metric?mm:mm/25.4f;}
// Wrap a phrase at word boundaries. Each output span is NUL terminated.
inline unsigned wrap(const char*src,char lines[][27],unsigned maxLines,unsigned width=25){
    if(width>26)width=26;
    if(!width)return 0;
    unsigned n=0;
    while(*src&&n<maxLines){
        while(*src==' ')src++;
        if(!*src)break;
        size_t len=strlen(src),take=len<width?len:width;
        if(len>width&&src[take]!=' '){size_t split=take;while(split&&src[split]!=' ')split--;if(split)take=split;}
        memcpy(lines[n],src,take);lines[n][take]=0;src+=take;n++;
    }
    if(*src&&n&&width>=3){size_t z=strlen(lines[n-1]);if(z>width-3)z=width-3;memcpy(lines[n-1]+z,"...",4);}
    return n;
}
}

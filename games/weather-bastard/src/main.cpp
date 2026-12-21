#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <time.h>
#include "weather_logic.h"
#include "weather_ca.h"
#include "personality.h"
#include "mascot.h"

using namespace bastard;
constexpr int MOSI_PIN=23,SCLK_PIN=18,CS_PIN=15,DC_PIN=2,RST_PIN=4,BL_PIN=32;
#ifndef GAME_BUTTON
#define GAME_BUTTON 0
#endif
#ifndef EXTRA_BUTTON
#define EXTRA_BUTTON -1
#endif
#ifndef TFT_INVERT
#define TFT_INVERT 1
#endif
Adafruit_ST7789 tft(CS_PIN,DC_PIN,RST_PIN);
GFXcanvas16 frame(160,85);
Preferences prefs;
WebServer server(80);
DNSServer dnsServer;
IPAddress portalIP(192,168,4,1),portalMask(255,255,255,0);
bool portalReady=false,dnsReady=false;
uint8_t portalClients=255;
uint32_t portalLastLog=0;
Config cfg{};
bool storage=false,setupMode=false,rebootPending=false;
uint32_t rebootAt=0;
char apPassword[9],token[17];
constexpr uint16_t BG=0x10C6,PANEL=0x21AC,WHITE=0xffbd,MUTED=0xa5b8,YELLOW=0xff05,RED=0xf9a6,CYAN=0x6e9f,GREEN=0x9e8d;
enum Status:uint8_t{Connecting,Clock,Locating,Fetching,Ready,Failed};
struct Snapshot {Report report;Status status;char error[64];};
QueueHandle_t updates=nullptr;
TaskHandle_t workerHandle=nullptr;
Snapshot shown{};
uint8_t page=0;unsigned jokeNonce=0;uint32_t lastDraw=0,started=0,lastRaw=0,pressAt=0,lastJoke=0;
bool raw=false,down=false;uint32_t noticeUntil=0;const char* notice="";
void textAt(int x,int y,const char*s,uint16_t c=WHITE,uint8_t size=1){frame.setTextSize(size);frame.setCursor(x,y);frame.setTextColor(c);frame.print(s);frame.setTextSize(1);}
void clipped(int x,int y,const char*s,unsigned n,uint16_t c=WHITE){char b[27]{};if(n>26)n=26;unsigned len=strlen(s);for(unsigned i=0;i<len&&i<n;i++){unsigned char v=s[i];b[i]=v>=32&&v<127?v:'?';}if(len>n&&n>2){b[n-2]='.';b[n-1]='.';}textAt(x,y,b,c);}
void center(int y,const char*s,uint16_t c=WHITE){int x=(160-int(strlen(s))*6)/2;textAt(x<1?1:x,y,s,c);}
void body(const char*s,int x,int y,int maxLines=3,uint16_t c=WHITE,unsigned width=25){char lines[4][27]{};unsigned n=wrap(s,lines,maxLines,width);for(unsigned i=0;i<n;i++)textAt(x,y+9*i,lines[i],c);}
void pushFrame(){static uint16_t row[640];const uint16_t*p=frame.getBuffer();for(int y=0;y<85;y++){for(int x=0;x<160;x++)row[2*x]=row[2*x+1]=row[320+2*x]=row[321+2*x]=p[y*160+x];tft.drawRGBBitmap(0,2*y,row,320,2);}}
void publish(Snapshot&s,Status status,const char*error=""){s.status=status;snprintf(s.error,sizeof s.error,"%s",error);xQueueOverwrite(updates,&s);}
String urlEncode(const char*s){String a;const char*h="0123456789ABCDEF";for(;*s;s++){uint8_t c=*s;if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.')a+=char(c);else{a+='%';a+=h[c>>4];a+=h[c&15];}}return a;}
bool getJson(const String&url,DynamicJsonDocument&doc,char*error,size_t n){
    WiFiClientSecure client;client.setCACert(WEATHER_CA);client.setTimeout(12);
    HTTPClient http;http.setConnectTimeout(8000);http.setTimeout(12000);http.useHTTP10(true);
    if(!http.begin(client,url)){snprintf(error,n,"HTTPS setup failed");return false;}
    int code=http.GET();bool ok=false;
    if(code==200){DeserializationError e=deserializeJson(doc,http.getStream());if(e)snprintf(error,n,"Bad weather response");else ok=true;}
    else snprintf(error,n,"HTTPS request: %d",code);
    http.end();return ok;
}
bool num(JsonVariantConst v,float&out,float lo,float hi){if(!(v.is<float>()||v.is<int>()))return false;out=v.as<float>();return isfinite(out)&&out>=lo&&out<=hi;}
bool small(JsonVariantConst v,uint8_t&out,int lo,int hi){if(!v.is<int>())return false;int x=v.as<int>();if(x<lo||x>hi)return false;out=uint8_t(x);return true;}
bool dateText(const char*s,size_t length){if(!s||strlen(s)!=length)return false;for(size_t i=0;i<length;i++){if(i==4||i==7){if(s[i]!='-')return false;}else if(i==10){if(s[i]!='T')return false;}else if(i==13){if(s[i]!=':')return false;}else if(s[i]<'0'||s[i]>'9')return false;}return true;}
bool parseReport(const DynamicJsonDocument&doc,const char*place,Report&r){
    JsonObjectConst c=doc["current"],d=doc["daily"];const char*stamp=c["time"]|"";
    if(!dateText(stamp,16)||!num(c["temperature_2m"],r.temp,-100,100)||!num(c["apparent_temperature"],r.feels,-150,150)||!num(c["wind_speed_10m"],r.wind,0,500)||!num(c["wind_gusts_10m"],r.gust,0,700)||!num(c["precipitation"],r.precip,0,1000)||!small(c["relative_humidity_2m"],r.humidity,0,100)||!small(c["weather_code"],r.code,0,255)||!small(c["is_day"],r.day,0,1))return false;
    for(int i=0;i<4;i++){Day&a=r.days[i];const char*date=d["time"][i]|"";if(!dateText(date,10)||!num(d["temperature_2m_max"][i],a.high,-100,100)||!num(d["temperature_2m_min"][i],a.low,-100,100)||a.low>a.high||!small(d["weather_code"][i],a.code,0,255)||!small(d["precipitation_probability_max"][i],a.chance,0,100))return false;snprintf(a.date,sizeof a.date,"%s",date);}
    // Optional hourly section: keep the core report usable if a provider omits it.
    JsonObjectConst h=doc["hourly"];JsonArrayConst times=h["time"];
    for(unsigned i=0;i<times.size()&&r.hourCount<HOURS;i++){
        const char*t=times[i]|"";if(!dateText(t,16)||!futureHour(t,stamp))continue;
        Hour a{};if(!num(h["temperature_2m"][i],a.temp,-100,100)||!small(h["weather_code"][i],a.code,0,255))continue;
        if(!small(h["precipitation_probability"][i],a.chance,0,100))a.chance=255;
        snprintf(a.time,sizeof a.time,"%s",t);r.hours[r.hourCount++]=a;
    }
    snprintf(r.observed,sizeof r.observed,"%s",stamp);snprintf(r.place,sizeof r.place,"%s",place);r.fetchedMs=millis();r.valid=true;return true;
}
bool resolve(float&lat,float&lon,char*place,size_t n,char*err,size_t en){
    if(cfg.coordinates){lat=cfg.lat;lon=cfg.lon;snprintf(place,n,"%s",cfg.place);return true;}
    String url="https://geocoding-api.open-meteo.com/v1/search?name="+urlEncode(cfg.place)+"&count=1&language=en&format=json";
    if(cfg.country[0])url+="&countryCode="+String(cfg.country);
    DynamicJsonDocument doc(6144);if(!getJson(url,doc,err,en))return false;
    JsonObjectConst r=doc["results"][0];const char*name=r["name"]|"",*region=r["admin1"]|"",*country=r["country_code"]|"";
    if(!*name||!num(r["latitude"],lat,-90,90)||!num(r["longitude"],lon,-180,180)){snprintf(err,en,"Place not found. Check setup.");return false;}
    snprintf(place,n,"%s%s%s%s%s",name,*region?", ":"",region,*country?", ":"",country);return true;
}
void weatherWorker(void*){
    Snapshot s{};float lat=0,lon=0;char place[65]{},err[64]{};bool located=false,clocked=false;
    WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(true);WiFi.begin(cfg.ssid,cfg.password);
    for(;;){
        uint32_t waitMs=60000;
        if(WiFi.status()!=WL_CONNECTED){publish(s,Connecting);for(int i=0;i<40&&WiFi.status()!=WL_CONNECTED;i++)vTaskDelay(pdMS_TO_TICKS(500));}
        if(WiFi.status()!=WL_CONNECTED){publish(s,Failed,"Wi-Fi failed. Check setup.");WiFi.reconnect();}
        else {
            if(!clocked){publish(s,Clock);configTime(0,0,"pool.ntp.org","time.nist.gov");for(int i=0;i<30&&time(nullptr)<1700000000;i++)vTaskDelay(pdMS_TO_TICKS(500));clocked=time(nullptr)>=1700000000;}
            if(!clocked)publish(s,Failed,"Clock sync failed; retrying.");
            else{
                if(!located){publish(s,Locating);located=resolve(lat,lon,place,sizeof place,err,sizeof err);if(!located)publish(s,Failed,err);}
                if(located){
                    publish(s,Fetching);
                    String url="https://api.open-meteo.com/v1/forecast?latitude="+String(lat,5)+"&longitude="+String(lon,5)+"&current=temperature_2m,apparent_temperature,relative_humidity_2m,weather_code,is_day,precipitation,wind_speed_10m,wind_gusts_10m&hourly=temperature_2m,weather_code,precipitation_probability&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max&timezone=auto&forecast_days=4&temperature_unit=celsius&wind_speed_unit=kmh&precipitation_unit=mm";
                    DynamicJsonDocument doc(24576);Report next{};
                    if(!getJson(url,doc,err,sizeof err))publish(s,Failed,err);
                    else if(!parseReport(doc,place,next))publish(s,Failed,"Incomplete weather data.");
                    else{next.northern=lat>=0;s.report=next;publish(s,Ready);waitMs=900000;}
                }
            }
        }
        // Wait for scheduled refresh or an explicit hold. Manual requests coalesce.
        ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(waitMs));vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
String escapeHtml(const char*s){String o;for(;*s;s++){switch(*s){case '&':o+="&amp;";break;case '<':o+="&lt;";break;case '>':o+="&gt;";break;case '"':o+="&quot;";break;case '\'':o+="&#39;";break;default:o+=*s;}}return o;}
void configPage(){
    Serial.println("Setup HTTP: GET /");
    String h=F("<!doctype html><meta name=viewport content='width=device-width,initial-scale=1'><title>Weather Bastard setup</title><style>body{background:#172333;color:#f7f2df;font:16px system-ui;max-width:520px;margin:24px auto;padding:0 16px}h1{color:#ffd643}label{display:block;margin:14px 0}input:not([type=checkbox]),select,button{box-sizing:border-box;width:100%;padding:12px;font:inherit;border:1px solid #67778a;border-radius:6px}input,select{background:#263a4d;color:white}button{background:#ffd643;color:#13212f;font-weight:bold;margin-top:16px}small{color:#c0cbd5}</style><h1>Weather Bastard</h1><p>Set up your angry little forecast.</p><form method=POST action=/save><input type=hidden name=token value='");
    h+=token;h+=F("'><label>Wi-Fi network (2.4 GHz)<input name=ssid required maxlength=32 value=\"");h+=escapeHtml(cfg.ssid);h+=F("\"></label><label>Wi-Fi password<input type=password name=pass maxlength=63 autocomplete=new-password></label><small>Leave blank for an open network, or check the option below to keep the saved password.</small><label><input type=checkbox name=keep value=1 checked> Keep existing password if network unchanged and password blank</label><label>Town / ZIP / location label<input name=place required maxlength=64 value=\"");h+=escapeHtml(cfg.place);h+=F("\"></label><label>Country code (optional, e.g. US)<input name=country maxlength=2 value=\"");h+=escapeHtml(cfg.country);h+=F("\"></label><small>Town/ZIP lookup uses the first matching result. Verify the resolved place on the device. For exact choice, enter both coordinates.</small><label>Latitude (optional)<input name=lat type=number step=any min=-90 max=90 value='");
    if(cfg.coordinates)h+=String(cfg.lat,5);h+=F("'></label><label>Longitude (optional)<input name=lon type=number step=any min=-180 max=180 value='");if(cfg.coordinates)h+=String(cfg.lon,5);h+=F("'></label><label>Units<select name=metric><option value=0");if(!cfg.metric)h+=" selected";h+=F(">Fahrenheit / mph</option><option value=1");if(cfg.metric)h+=" selected";h+=F(">Celsius / km/h</option></select></label><label>Personality<select name=level><option value=1");if(cfg.clean==1)h+=" selected";h+=F(">Sarcastic (no swearing)</option><option value=0");if(cfg.clean==0)h+=" selected";h+=F(">Foul-mouthed</option><option value=2");if(cfg.clean==2)h+=" selected";h+=F(">Absolutely Unhinged</option></select></label><button>Save and restart</button></form><p><small>Weather by Open-Meteo. Location goes to the forecast provider; Wi-Fi credentials stay on your device. Setup is a local, password-protected Wi-Fi network.</small></p>");
    server.send(200,"text/html",h);
}
bool parseFloat(const String&v,float&out){char*end=nullptr;out=strtof(v.c_str(),&end);return end!=v.c_str()&&*end==0&&isfinite(out);}
void saveSetup(){
    Serial.println("Setup HTTP: POST /save");
    if(server.arg("token")!=token){server.send(403,"text/plain","Invalid setup token.");return;}
    String ssid=server.arg("ssid"),pass=server.arg("pass"),place=server.arg("place"),country=server.arg("country"),lat=server.arg("lat"),lon=server.arg("lon");place.trim();country.trim();country.toUpperCase();
    if(!pass.length()&&server.arg("keep")=="1"&&ssid==cfg.ssid)pass=cfg.password;
    Config next{};next.magic=CONFIG_MAGIC;next.coordinates=lat.length()||lon.length();next.metric=server.arg("metric")=="1";next.clean=server.arg("level")=="1"?1:server.arg("level")=="2"?2:0;
    if(ssid.length()>32||pass.length()>63||place.length()>64||country.length()>2||(next.coordinates&&(!parseFloat(lat,next.lat)||!parseFloat(lon,next.lon)))){server.send(400,"text/plain","Invalid settings. Go back and check the form.");return;}
    ssid.toCharArray(next.ssid,sizeof next.ssid);pass.toCharArray(next.password,sizeof next.password);place.toCharArray(next.place,sizeof next.place);country.toCharArray(next.country,sizeof next.country);
    if(!valid(next)||!storage){server.send(400,"text/plain","Invalid settings or unavailable storage.");return;}
    Save data=pack(next);if(prefs.putBytes("config1",&data,sizeof data)!=sizeof data||prefs.putBool("setup",false)!=1){server.send(500,"text/plain","Could not save settings.");return;}
    server.send(200,"text/html","<meta name=viewport content='width=device-width'><h2>Saved. The device is restarting.</h2><p>Return your phone to your normal Wi-Fi.</p>");rebootPending=true;rebootAt=millis()+1200;
}
void redirectPortal(){
    server.sendHeader("Cache-Control","no-store");
    server.sendHeader("Location","http://"+WiFi.softAPIP().toString()+"/",true);
    server.send(302,"text/plain","Open the local Weather Bastard setup page.");
}
void startSetup(){
    setupMode=true;WiFi.persistent(false);WiFi.mode(WIFI_AP);
    snprintf(apPassword,sizeof apPassword,"%08lu",(unsigned long)(esp_random()%100000000));snprintf(token,sizeof token,"%08lx%08lx",(unsigned long)esp_random(),(unsigned long)esp_random());
    // Configure the address before enabling the AP; report failures instead of silently continuing.
    bool configured=WiFi.softAPConfig(portalIP,portalIP,portalMask);
    bool startedAP=WiFi.softAP("WeatherBastard-Setup",apPassword,6,false,4);
    if(!configured||!startedAP){
        Serial.printf("Setup AP failed: config=%d start=%d; retrying\n",configured,startedAP);
        WiFi.softAPdisconnect(true);delay(250);WiFi.mode(WIFI_AP);
        configured=WiFi.softAPConfig(portalIP,portalIP,portalMask);
        startedAP=WiFi.softAP("WeatherBastard-Setup",apPassword,1,false,4);
    }
    portalReady=startedAP&&WiFi.softAPIP()!=IPAddress(0,0,0,0);
    if(!portalReady){Serial.println("Setup AP unavailable; reboot to retry");return;}
    portalIP=WiFi.softAPIP();
    dnsReady=dnsServer.start(53,"*",portalIP);
    server.on("/",HTTP_GET,configPage);
    server.on("/health",HTTP_GET,[](){Serial.println("Setup HTTP: GET /health");server.send(200,"text/plain","Weather Bastard setup server OK");});
    server.on("/save",HTTP_POST,saveSetup);
    server.on("/generate_204",HTTP_GET,redirectPortal);server.on("/hotspot-detect.html",HTTP_GET,redirectPortal);
    server.on("/connecttest.txt",HTTP_GET,redirectPortal);server.on("/ncsi.txt",HTTP_GET,redirectPortal);
    server.onNotFound(redirectPortal);server.begin();
    Serial.printf("Setup AP ready: %s; HTTP port 80; DNS=%d; IP config=%d\n",portalIP.toString().c_str(),dnsReady,configured);
}
void icon(int x,int y,Mood m){
    if(m==Clear||m==Heat){frame.fillCircle(x,y,8,YELLOW);for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)if(i||j)frame.drawLine(x+i*10,y+j*10,x+i*13,y+j*13,YELLOW);return;}
    if(m==Night||m==Cold){frame.fillCircle(x,y,9,YELLOW);frame.fillCircle(x+4,y-4,8,BG);if(m==Cold)frame.drawLine(x-12,y+12,x+12,y+12,CYAN);return;}
    if(m==Wind){for(int i=0;i<3;i++){frame.drawFastHLine(x-12+i*3,y-6+i*6,22-i*4,CYAN);frame.fillCircle(x+9-i,y-6+i*6,2,CYAN);}return;}
    frame.fillCircle(x-6,y,6,MUTED);frame.fillCircle(x+1,y-5,8,MUTED);frame.fillCircle(x+8,y,6,MUTED);frame.fillRect(x-12,y,26,7,MUTED);
    if(m==Rain||m==Storm||m==Snow){for(int i=0;i<3;i++){int xx=x-8+i*8;if(m==Snow){frame.drawFastHLine(xx-2,y+12,5,WHITE);frame.drawFastVLine(xx,y+10,5,WHITE);}else frame.drawLine(xx,y+9,xx-2,y+15,CYAN);}}
    if(m==Storm){frame.fillTriangle(x+1,y+3,x-4,y+12,x+4,y+12,YELLOW);frame.fillTriangle(x-2,y+10,x+6,y+10,x-2,y+18,YELLOW);}
    if(m==Fog){for(int i=0;i<3;i++)frame.drawFastHLine(x-12+i*2,y+10+i*3,24-i*4,MUTED);}
}
const char* statusText(Status s){switch(s){case Connecting:return "Connecting Wi-Fi";case Clock:return "Syncing clock";case Locating:return "Finding location";case Fetching:return "Fetching forecast";case Ready:return "Weather ready";default:return "Weather unavailable";}}
void header(const char*label){frame.fillRect(0,0,160,11,PANEL);clipped(3,2,label,20,YELLOW);textAt(139,2,"WB",WHITE);}
void footer(const char*s){frame.fillRect(0,76,160,9,PANEL);clipped(2,77,s,26,MUTED);}
bool stale(const Snapshot&s,uint32_t now){return s.report.valid&&(s.status==Failed||now-s.report.fetchedMs>1800000);}
void render(uint32_t now){
    frame.fillScreen(BG);char b[40];
    if(setupMode){header("SETUP");
        if(!portalReady){center(23,"Setup Wi-Fi failed",RED);center(37,"Power cycle to retry");footer("Saved settings unchanged");pushFrame();return;}
        center(15,"Join Wi-Fi:",MUTED);center(25,"WeatherBastard-Setup",YELLOW);snprintf(b,sizeof b,"Password: %s",apPassword);center(37,b);
        snprintf(b,sizeof b,"http://%s",portalIP.toString().c_str());center(49,b,CYAN);
        snprintf(b,sizeof b,"%u device(s) connected",WiFi.softAPgetStationNum());center(61,b);
        footer("Stay connected / no net");pushFrame();return;}
    const Report&r=shown.report;
    if(!r.valid){header("WEATHER BASTARD");center(16,statusText(shown.status),YELLOW);body(shown.status==Failed?shown.error:cfg.clean==1?"Give it a minute.":"Give the damn thing a minute.",4,33,3,WHITE);footer("Hold 4s: setup");pushFrame();return;}
    header(r.place);bool old=stale(shown,now);
    if(page==0){
        mascot::paint(frame,mood(r),now);
        snprintf(b,sizeof b,"%d%c",temperature(r.temp,cfg.metric),cfg.metric?'C':'F');textAt(4,14,b,YELLOW,2);
        snprintf(b,sizeof b,"Feels %d%c",temperature(r.feels,cfg.metric),cfg.metric?'C':'F');textAt(4,31,b,MUTED);
        clipped(4,40,conditionName(r.code,r.day),15,CYAN);
        frame.fillRect(0,49,160,27,PANEL);
        char phrase[100];unsigned q=jokeNonce+r.fetchedMs/1000;
        if(jokeNonce%7==6)snprintf(phrase,sizeof phrase,"%s",idleLine(cfg.clean,q));
        else if(jokeNonce%7==3)snprintf(phrase,sizeof phrase,"%s",seasonalLine(r,cfg.clean));
        else dialogue(phrase,sizeof phrase,mood(r),q,cfg.clean);
        body(phrase,4,50,3,WHITE,25);
    }else if(page==1){
        center(13,"NEXT 3 DAYS",YELLOW);
        for(int i=1;i<4;i++){const Day&d=r.days[i];int y=25+(i-1)*16;snprintf(b,sizeof b,"%.5s  %d/%d%c  %u%%",d.date+5,temperature(d.high,cfg.metric),temperature(d.low,cfg.metric),cfg.metric?'C':'F',d.chance);clipped(3,y,b,26,WHITE);clipped(3,y+8,conditionName(d.code,true),26,CYAN);}
    }else if(page==2||page==3){
        center(13,page==2?"NEXT HOURS 1-3":"NEXT HOURS 4-6",YELLOW);
        unsigned begin=page==2?0:3;
        if(r.hourCount<=begin)center(35,"Hourly data unavailable",MUTED);
        for(unsigned j=0;j<3&&begin+j<r.hourCount;j++){const Hour&a=r.hours[begin+j];int y=25+j*16;
            char chance[8];if(a.chance<=100)snprintf(chance,sizeof chance,"%u%%",a.chance);else snprintf(chance,sizeof chance,"--");
            snprintf(b,sizeof b,"%.5s %d%c   %s",a.time+11,temperature(a.temp,cfg.metric),cfg.metric?'C':'F',chance);clipped(3,y,b,26,WHITE);
            clipped(3,y+8,conditionName(a.code,true),26,CYAN);
        }
    }else if(page==4){
        center(13,"THE BORING DETAILS",YELLOW);
        snprintf(b,sizeof b,"Wind %d %s",speed(r.wind,cfg.metric),cfg.metric?"km/h":"mph");textAt(4,25,b);
        snprintf(b,sizeof b,"Gusts %d %s",speed(r.gust,cfg.metric),cfg.metric?"km/h":"mph");textAt(4,34,b);
        snprintf(b,sizeof b,"Humidity %u%%",r.humidity);textAt(4,43,b);
        snprintf(b,sizeof b,"Precip %.2f %s",precipitation(r.precip,cfg.metric),cfg.metric?"mm":"in");textAt(4,52,b);
        snprintf(b,sizeof b,"Today %d/%d%c",temperature(r.days[0].high,cfg.metric),temperature(r.days[0].low,cfg.metric),cfg.metric?'C':'F');textAt(4,61,b);
    }else if(page==5){
        unsigned d=summaryDay(r);center(13,d?"EVENING: TOMORROW":"TODAY'S VERDICT",YELLOW);
        snprintf(b,sizeof b,"%d/%d%c  Rain/snow %u%%",temperature(r.days[d].high,cfg.metric),temperature(r.days[d].low,cfg.metric),cfg.metric?'C':'F',r.days[d].chance);clipped(3,24,b,26,WHITE);
        clipped(3,33,conditionName(r.days[d].code,true),26,CYAN);
        char phrase[100];dailyLine(phrase,sizeof phrase,r,cfg.clean,jokeNonce+r.fetchedMs/1000);body(phrase,3,45,3,WHITE,25);
    }else{
        center(13,"STATUS",YELLOW);clipped(4,25,r.place,25);snprintf(b,sizeof b,"Model: %s",r.observed);clipped(4,34,b,25);snprintf(b,sizeof b,"Fetched %lu min ago",(unsigned long)((now-r.fetchedMs)/60000));textAt(4,43,b);clipped(4,52,shown.status==Failed?shown.error:statusText(shown.status),25,old?RED:GREEN);textAt(4,61,"Data: Open-Meteo",MUTED);
    }
    if(old)footer("STALE DATA | Tap: next");else if(shown.status!=Ready)footer("Updating | Tap: next");else footer("Tap: next | Hold: fetch");
    if(int32_t(noticeUntil-now)>0){frame.fillRect(0,65,160,11,BG);center(66,notice,YELLOW);}
    if(down&&now-pressAt>=900){frame.fillRect(0,65,160,11,BG);center(66,now-pressAt>=4000?"Release: setup":"Release: fetch",YELLOW);}
    pushFrame();
}
bool button(){return digitalRead(GAME_BUTTON)==LOW||(EXTRA_BUTTON>=0&&digitalRead(EXTRA_BUTTON)==LOW);}
void input(uint32_t now){
    bool b=button();if(b!=raw){raw=b;lastRaw=now;}
    if(raw!=down&&now-lastRaw>=30){down=raw;if(down)pressAt=now;else{
        uint32_t duration=now-pressAt;if(setupMode)return;
        if(duration>=4000){if(storage&&prefs.putBool("setup",true)==1){ESP.restart();}else{notice="Cannot save setup flag";noticeUntil=now+1500;}}
        else if(duration>=900){if(workerHandle&&now-started>=30000){started=now;xTaskNotifyGive(workerHandle);jokeNonce++;notice="Fetching weather...";}else{jokeNonce++;notice="Wait before refreshing";}noticeUntil=now+1400;}
        else{page=(page+1)%7;if(page==0){jokeNonce++;lastJoke=now;}}
    }}
}
void setup(){
    Serial.begin(115200);pinMode(GAME_BUTTON,INPUT_PULLUP);if(EXTRA_BUTTON>=0)pinMode(EXTRA_BUTTON,INPUT_PULLUP);
    pinMode(BL_PIN,OUTPUT);digitalWrite(BL_PIN,LOW);SPI.begin(SCLK_PIN,-1,MOSI_PIN,CS_PIN);tft.init(170,320);tft.setRotation(1);tft.invertDisplay(TFT_INVERT);tft.fillScreen(BG);digitalWrite(BL_PIN,HIGH);frame.setTextWrap(false);
    storage=prefs.begin("weatherbastard",false);Save save{};bool ok=storage&&prefs.getBytesLength("config1")==sizeof save&&prefs.getBytes("config1",&save,sizeof save)==sizeof save&&unpack(save,cfg);
    if(!ok||prefs.getBool("setup",false))startSetup();
    else{updates=xQueueCreate(1,sizeof(Snapshot));shown.status=Connecting;if(!updates||xTaskCreate(weatherWorker,"weather",12288,nullptr,1,&workerHandle)!=pdPASS){shown.status=Failed;snprintf(shown.error,sizeof shown.error,"Worker unavailable; restart.");}}
    started=millis()-30000U;lastJoke=millis();Serial.println("Weather Bastard v0.2.1");render(millis());
}
void loop(){
    uint32_t now=millis();input(now);
    if(setupMode){
        if(portalReady){
            if(dnsReady)dnsServer.processNextRequest();
            server.handleClient();
            uint8_t count=WiFi.softAPgetStationNum();
            if(count!=portalClients||now-portalLastLog>=15000){
                Serial.printf("Setup: %u client(s), IP=%s, free heap=%u\n",count,portalIP.toString().c_str(),ESP.getFreeHeap());
                portalClients=count;portalLastLog=now;
                if(now-lastDraw>=500){lastDraw=now;render(now);}
            }
        }
        if(rebootPending&&int32_t(now-rebootAt)>=0)ESP.restart();
        delay(2);return;
    }
    if(updates)xQueuePeek(updates,&shown,0);
    if(page==0&&shown.report.valid&&now-lastJoke>=40000){lastJoke=now;jokeNonce++;}
    if(now-lastDraw>=200){lastDraw=now;render(now);}delay(8);
}

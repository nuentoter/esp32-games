#pragma once
#include "weather_logic.h"
namespace bastard {
constexpr unsigned LINES_PER_MOOD=10;
constexpr unsigned DIALOGUE_COUNT=MoodCount*LINES_PER_MOOD*3;
// Every setup is condition-specific; each has three independently selectable
// intensity versions via a short punchline. No generated language or network call.
static const char* const setups[MoodCount][LINES_PER_MOOD]={
    {"The sky has a management problem.","Clouds are arguing with furniture.","Thunder is just sky furniture moving.","Nature has entered its shouting era.","The sky is having a public meltdown.","Clouds cannot regulate their emotions.","Atmosphere: now with unnecessary noise.","The clouds have a grievance.","The sky is auditioning for a metal band.","That is one dramatic ceiling."},
    {"The driveway has vanished. Again.","Sky confetti. Nobody invited it.","The shovel is planning its resignation.","The lawn is wearing a white disguise.","The snow has applied for squatter rights.","Even the mailbox looks offended.","A winter wonderland. Convenient lie.","The plow has the last laugh.","The weather is making powdered regret.","The yard has been reset to white."},
    {"The sky has a plumbing problem.","The clouds have sprung another leak.","The lawn is auditioning for a swamp.","The forecast is damp and disappointing.","The sky is crying at work.","Your umbrella has a full-time job.","The puddles are getting ambitious.","The clouds are pouring their feelings.","The sunshine has been outsourced.","A lovely day to be a sponge."},
    {"The map has stopped loading.","The horizon went on unpaid leave.","The sky installed a privacy screen.","The landscape is buffering.","Visibility has been laid off.","The trees are in witness protection.","The scenery is keeping secrets.","The fog swallowed the scenery.","The world is a low-budget mystery.","Somebody misplaced the horizon."},
    {"The sun has chosen the broil setting.","Outside is a poorly insulated oven.","The sidewalk regrets everything.","The sun is doing unpaid overtime.","The shade has become prime real estate.","Your sweat has its own weather system.","The air feels like a wet wool sock.","The pavement is a giant frying pan.","The sun took the thermostat personally.","The atmosphere is slow-cooking lunch."},
    {"The air has teeth today.","Your nose is a frozen asset.","The thermometer needs a therapist.","The wind has chilled the enthusiasm.","Your toes are drafting a resignation.","The freezer called. It wants a break.","The cold is charging rent.","Your coat has become a workplace.","The outside has negative charisma.","The weather is hoarding the heat."},
    {"The wind has opinions about hats.","Trash cans have formed a racing league.","The trees are arguing with the air.","Your hair has lost the election.","The air has forgotten its indoor voice.","Leaves are fleeing the neighborhood.","The wind is taking everything personally.","The atmosphere has no chill.","The breeze is suffering from ambition.","The sky is redecorating the yard."},
    {"The sun called in sick. Again.","The sky picked the gray paint sample.","The clouds are phoning it in.","The ceiling looks emotionally exhausted.","The sky has the personality of lint.","The sunlight budget was cut.","The great outdoors looks like paperwork.","The sky forgot to add color.","Cloud cover is doing the minimum.","The sun is stuck in a meeting."},
    {"The weather actually did its job.","The sky has a rare moment of competence.","Sunshine. An alarming development.","A decent day. Check the warranty.","The clouds appear to be on vacation.","Blue sky. Must be a clerical error.","The sun has decided to cooperate.","A suspiciously nice day.","Nature has briefly stopped sulking.","Nice weather. What is the catch?"},
    {"The sun has left the building.","The moon is doing the night shift.","The stars look unbearably smug.","The sky finally stopped showing off.","The night shift seems understaffed.","The moon is judging the neighborhood.","The cosmos has dimmed the office lights.","The sky is on airplane mode.","The dark has taken over management.","The moon has zero customer service."},
    {"The weather report has gone abstract.","The forecast lost the plot.","The sky refuses to provide a receipt.","The weather is speaking in riddles.","The clouds have classified the data.","The forecast is shrugging at me.","Meteorology has taken a coffee break.","The weather has withheld its homework.","The sky failed to label its nonsense.","The report is objectively unhelpful."}
};
// Short endings keep full lines readable on a 25-column, three-line panel.
// Indexed by level then line index; all 330 combinations are distinct.
static const char* const endings[3][10]={
    {" Delightful."," Brilliant."," Outstanding."," Truly inspiring."," Naturally."," How original."," What a triumph."," Classic."," Ten out of ten."," Superb."},
    {" Fucking lovely."," Well, shit."," Goddamn brilliant."," What a load of shit."," Typical bullshit."," Bloody marvelous."," Fucking great."," For fuck's sake."," What a bastard."," Damn impressive."},
    {" Fucking shitshow."," Oh, for fuck's sake."," What a goddamn clusterfuck."," Fuck this bullshit."," Shit on a stick."," Goddamn fuckery."," What a fucking disaster."," Fucking hell, what a mess."," Motherfucking weather."," What a shit-ass forecast."}
};
inline unsigned levelIndex(uint8_t stored){return stored==1?0:stored==2?2:1;}
inline const char* levelName(uint8_t stored){return stored==1?"Sarcastic":stored==2?"Unhinged":"Foul-mouthed";}
inline void dialogue(char*out,size_t n,Mood m,unsigned index,uint8_t stored){
    if(m>=MoodCount)m=Unknown;
    unsigned i=index%LINES_PER_MOOD;
    snprintf(out,n,"%s%s",setups[m][i],endings[levelIndex(stored)][i]);
}
static const char* const idle[3][6]={
    {"Still here. Still weather.","I have nothing better to do.","The sky remains above us. Riveting.","I am being paid in electricity.","Meteorology never takes a lunch.","No, I do not control the weather."},
    {"Still here. Still this fucking weather.","Do I look like a damn meteorologist?","The sky remains a pain in the ass.","I'm powered by spite and electricity.","Go on, stare at the damn forecast.","No, I can't fix the fucking weather."},
    {"Still stuck reporting this fucking shit.","My whole job is sky bullshit.","What a goddamn glamorous existence.","The sky is a full-time pain in the ass.","I have had it with this fucking atmosphere.","Electricity and rage. That's my whole life."}
};
inline const char* idleLine(uint8_t stored,unsigned n){return idle[levelIndex(stored)][n%6];}
inline bool maine(const char*place){return strstr(place,"Maine")||strstr(place,", ME")||strstr(place," ME,");}
inline unsigned seasonIndex(const Report&r){
    unsigned m=unsigned((r.observed[5]-'0')*10+r.observed[6]-'0');
    unsigned season=m==12||m<=2?0:m<=5?1:m<=8?2:3;
    return r.northern?season:(season+2)%4;
}
static const char* const seasonal[3][5]={
    {"Winter. The year has chosen hard mode.","Spring. Mud with a marketing department.","Summer. Sunscreen is now a lifestyle.","Autumn. The trees are shedding again.","Maine winter. The shovel is unionizing."},
    {"Winter. The whole damn world is frozen.","Spring. Mud season, you filthy bastard.","Summer. The damn sun won't clock out.","Autumn. Leaves everywhere. Bloody lovely.","Maine winter. The plow buried your damn driveway."},
    {"Winter. Frozen fucking bullshit season.","Spring. A goddamn mud-covered shitshow.","Summer. Satan's fucking heating bill.","Autumn. The trees are dumping their shit.","Maine winter. The snowbank can go fuck itself."}
};
inline const char* seasonalLine(const Report&r,uint8_t stored){unsigned s=seasonIndex(r);if(s==0&&maine(r.place))s=4;return seasonal[levelIndex(stored)][s];}
inline void dailyLine(char*out,size_t n,const Report&r,uint8_t stored,unsigned index){
    Mood m=conditions(r.days[summaryDay(r)].code,true);dialogue(out,n,m,index,stored);
}
}

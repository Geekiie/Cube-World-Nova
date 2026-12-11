#include "cube/ClaimedDrop.h"
#include "Nova.h"
// 2.2.39: lifeways - the mortal journey's character-wide oath, earned epithets and the wandering
// musician's sets. The rules are in include/cube/Lifeways.h.
#include "cube/Lifeways.h"
#include "cube/BytesIO.h"
#include "cube/CelestialFarewell.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/Interaction.h"
#include "cube/ItemIds.h"
#include "cube/LivingLegacy.h"
#include "cube/RaceIds.h"
#include "cube/ServerUpdates.h"
#include "cube/SoundIds.h"
#include "cube/TravelCamp.h"
#include "cube/WalkPathBehavior.h"
#include "cube/WollayAngling.h"
#include "cube/WollayJourney.h"
#include "cube/WollayLands.h"
#include "cube/WollayLocal.h"
#include "cube/WollayResidents.h"
#include "cube/World.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <vector>
#ifndef CUBE_SERVER
#include "cube/GameController.h"
#include "cube/WollayControls.h"
#include "cube/WollayHome.h"
#include "cube/CubeShader.h"
#include "cube/Sprite.h"
#include "cube/NovaUiFeel.h"
#endif

namespace cube { namespace lifeway {
namespace {
using Pos=plasma::Vector<3,Fixed>;
using Dir=plasma::Vector<3,float>;
constexpr int MaxListeners=6;
constexpr float ListenReach=13.f;
enum Venue { NoVenue=0, Square, Campfire, Tavern };

// The eight-note songs. Their first bars are the four-note phrases the reed pipe has always
// played (TravelCamp.cpp campTick), so a song a keeper taught is the song the townsfolk know.
const float songs[SongCount][Beats]={
    {.75f,.94f,1.12f,.94f, .84f,1.f,.94f,.75f},     // woodland
    {.8f,1.f,.9f,1.2f, 1.07f,.9f,1.f,.8f},          // savanna
    {.7f,.84f,.94f,.7f, .63f,.75f,.84f,.7f},        // emberroot
    {.88f,1.05f,.93f,1.18f, 1.05f,.93f,.88f,.79f},  // marsh
    {.8f,.9f,1.067f,.8f, .9f,1.f,.9f,.8f}};         // the plain call
// The drum keeps the same bar in two voices: a low stroke on the downbeats, the rim between.
const float drumBar[Beats]={.78f,1.12f,1.f,1.12f,.82f,1.12f,1.f,1.2f};

bool humanoid(int race) { return (race>=0 && race<=15) || (race>=RaceVulpinMale && race<=RacePlumekinFemale); }
float distanceSquared(const Pos &a,const Pos &b) { return Dir(a-b).squaredLength(); }
bool listenerFor(const Creature &c) {
    const auto &e=c.m_entityData;
    if(e.hostilityType!=HostilityFriendlyNpc || e.hp<=0 || !humanoid(e.race) || e.ownerId)return false;
    if(c.m_streetDuty || c.m_streetActive || c.m_shopServiceMs || c.m_opponentId || !c.m_aggro.empty())return false;
    if(e.classType>ClassRunekeeper)return false;  // shopkeepers and innkeepers stay at their counters
    const int tag=e.questZone[2];
    if(legacy::memorial(c)!=legacy::Regular || local::resident(tag) || (tag&0xffff0000)==0x4c480000)return false;
    return true;
}
int region(const World &w,int x,int y) {
    const auto land=wollay::landAt(w.m_generationSeed,x,y,w.m_compactSettlements,w.m_livingGeography);
    if(land.biome==wollay::Savanna)return Savanna;
    if(land.biome==wollay::DeadLands)return Emberroot;
    if(land.biome==wollay::Swamp || land.biome==wollay::Mushroom)return Marsh;
    return Woodland;
}
bool withinEarshot(World &w,const Creature &performer,const Creature &listener) {
    return distanceSquared(performer.m_entityData.position,listener.m_entityData.position)<=ListenReach*ListenReach &&
        w.interactionLine(performer.m_entityData.position,listener.m_entityData.position,ListenReach);
}
bool campfireNear(World &w,const Pos &p,float reach) {
    const int cx=int(p[0])/8,cy=int(p[1])/8;
    for(int x=cx-1;x<=cx+1;++x)for(int y=cy-1;y<=cy+1;++y) {
        auto *cell=w.getCellObjects(x,y);
        if(!cell)continue;
        for(const auto &s:*cell)
            if(s.object && s.object->type==StaticObjectCampfire && distanceSquared(s.object->position,p)<reach*reach &&
               w.canTouch(p,*s.object,reach))return true;
    }
    return false;
}
// Where a set is being played: an inn in the evening, a fire, or townsfolk about.
Venue venueAt(World &w,const Creature &player,int *listeners=nullptr,const Creature **host=nullptr) {
    const auto &p=player.m_entityData.position;
    int count=0;const Creature *keeper=nullptr;
    float keeperDistance=ListenReach*ListenReach;
    for(const auto &it:w.m_creatures) {
        const Creature *c=it.second;
        if(!c || c==&player)continue;
        const float d=distanceSquared(c->m_entityData.position,p);
        if(d>ListenReach*ListenReach || std::abs(float(c->m_entityData.position[2]-p[2]))>6.f)continue;
        const bool innkeeper=c->m_entityData.hostilityType==HostilityFriendlyNpc && c->m_entityData.classType==ClassInnkeeper &&
            c->m_entityData.hp>0 && !c->m_opponentId && c->m_aggro.empty();
        const bool listener=listenerFor(*c);
        if((!innkeeper && !listener) || !withinEarshot(w,player,*c))continue;
        if(innkeeper && (!keeper || d<keeperDistance || (d==keeperDistance && c->m_id<keeper->m_id))) {
            keeper=c;keeperDistance=d;
        }
        if(listener)++count;
    }
    if(listeners)*listeners=count;
    if(host)*host=keeper;
    if(keeper && local::tavernSong(w.m_time))return Tavern;
    if(campfireNear(w,p,7.f))return Campfire;
    return count>=2?Square:NoVenue;
}
std::string sealHex(const Creature &c) {
    static const char digits[]="0123456789abcdef";
    std::string s;
    for(unsigned char b:c.m_legacySeal){s+=digits[b>>4];s+=digits[b&15];}
    return s;
}
void sound(ServerUpdates &out,const Pos &at,int id,float pitch,float volume) {
    ServerUpdates::SoundPacket s;s.sound=id;s.position=Dir(at);s.pitch=pitch;s.volume=volume;
    out.sounds.push_back(s);
}
void gesture(World &w,Creature &player,ServerUpdates &out) {
    journey::Cue cue;cue.actor=player.m_id;cue.worldSeed=w.getSeed();cue.art=wollay::ReedGesture;cue.time=1080;
    journey::receive(player,cue,true);out.journeyCues.push_back(cue);
}
void playNote(World &w,Creature &player,int beat,ServerUpdates &out) {
    const int kind=player.m_performInstrument;
    sound(out,player.m_entityData.position,voice(kind),notePitch(kind,player.m_performSong,beat),kind==Drum?.62f:.55f);
    player.m_performNoteAt=w.getClock();player.m_performNoteBeat=beat;
    gesture(w,player,out);
}
// Each listener tosses a coin purse once a day for each performer (host memory, not saved).
} // namespace
struct AudienceDay {
    int day=-1;
    std::set<std::pair<long long,std::string>> paid;
    struct Performance {
        unsigned number=0;
        long long keeper=0;
        std::map<long long,legacy::Seal> guests;
    };
    std::map<long long,Performance> playing;
};
namespace {
bool canPlay(const Creature &p) {
    return p.m_entityData.hp>0 && !legacy::immobilized(p) && !p.m_opponentId && p.m_aggro.empty();
}
bool listeningGuest(World &w,const Creature &p,const Creature *guest) {
    return guest && guest!=&p && guest->m_entityData.hostilityType==HostilityPlayer &&
        guest->m_entityData.currentAbility==AbilitySit && canPlay(*guest) && withinEarshot(w,p,*guest);
}
void checkGuests(World &w,const Creature &p,AudienceDay::Performance &set) {
    for(auto it=set.guests.begin();it!=set.guests.end();) {
        const Creature *guest=w.creatureByID(it->first);
        if(!listeningGuest(w,p,guest) || guest->m_legacySeal!=it->second) it=set.guests.erase(it);
        else ++it;
    }
}
}

int instrument(const Item &special) {
    if(special.category!=ItemCategorySpecial)return NoInstrument;
    if(special.id==wollay::ReedPipe)return Pipe;
    if(special.id==LuteItem)return Lute;
    if(special.id==DrumItem)return Drum;
    return NoInstrument;
}
const wchar_t *titleName(int t) {
    static const wchar_t *const names[]={L"",L"Angler",L"Wayfinder",L"Delver",L"Myth-keeper",L"Bard"};
    return t>=0 && t<TitleCount?names[t]:L"";
}
const wchar_t *songName(int s) {
    static const wchar_t *const names[]={L"woodland",L"savanna",L"emberroot",L"marsh",L"plain"};
    return s>=0 && s<SongCount?names[s]:L"plain";
}
int voice(int kind) { return kind==Lute?LuteNote:kind==Drum?DrumBeat:wollay::FieldReedNote; }
float notePitch(int kind,int song,int beat) {
    song=std::clamp(song,0,SongCount-1);beat=((beat%Beats)+Beats)%Beats;
    if(kind==Drum)return drumBar[beat]*(.92f+.08f*songs[song][beat]);
    return songs[song][beat];
}
Record *record(Creature &c) { return c.m_playerData?&c.m_playerData->lifeways:nullptr; }
const Record *record(const Creature &c) { return c.m_playerData?&c.m_playerData->lifeways:nullptr; }
bool ended(const Creature &c) {
    const Record *r=record(c);
    return r && r->oath==OathSworn && r->ending!=Living;
}
int title(Creature &c) {
    Record *r=record(c);
    if(!r)return NoTitle;
    const auto &d=*c.m_playerData;
    size_t charted=0;
    for(const auto &survey:d.atlas)charted+=survey.second.tiles.size();
    unsigned learned=0;
    for(int s=0;s<PlainCall;++s)if(r->songs&(1u<<s))++learned;
    float score[TitleCount]={0.f,
        r->fish/40.f,
        float(d.exploredLands.size())/18.f,
        // The player, 2026-12-06: "The known as the delver thing comes way too fast, I've been down here for
        // like 4 minutes". 5,000 charted tiles is about four minutes of walking a cave; 120,000 is
        // an hour and a half or more underground, in step with forty fish or eighteen lands.
        float(charted)/120000.f,
        r->myths/25.f,
        (r->sets+3.f*learned)/16.f};
    int best=NoTitle;
    for(int t=Angler;t<TitleCount;++t)if(score[t]>=1.f && (best==NoTitle || score[t]>score[best]))best=t;
    // A new calling has to clearly overtake the old one before people start using it.
    if(r->title>NoTitle && r->title<TitleCount && score[r->title]>=1.f && best!=r->title &&
       score[best]<score[r->title]*1.2f)best=r->title;
    if(best!=r->title){r->title=static_cast<unsigned char>(best);r->dirty=true;}
    return best;
}
unsigned syncWord(const Creature &c) {
    const Record *r=record(c);
    if(!r)return 0;
    unsigned flags=0;
    if(r->oath==OathSworn && r->ending==Living)flags|=SyncSworn;
    if(r->fromFirstDay)flags|=SyncFirstDay;
    return SyncTag|(flags<<8)|(r->title<TitleCount?r->title:0u);
}

// ---- the LWY1 trailer -------------------------------------------------------------------------
bool worthSaving(const Record &r) {
    return r.oath || r.ending || r.title || r.fish || r.myths || r.sets || r.coins || r.songs || r.heir[0];
}
void write(BytesIO &out,const Record &r) {
    BytesIO body;
    const unsigned version=2;
    body.write(&version,4);
    body.write(&r.oath,1);body.write(&r.ending,1);body.write(&r.fromFirstDay,1);body.write(&r.title,1);
    body.write(&r.oathDay,4);body.write(&r.endDay,4);
    body.write(r.oathWorld,sizeof(r.oathWorld));body.write(r.endWorld,sizeof(r.endWorld));body.write(r.heir,sizeof(r.heir));
    body.write(&r.fish,4);body.write(&r.myths,4);body.write(&r.sets,4);body.write(&r.coins,4);body.write(&r.songs,4);
    body.write(&r.lastSong,1);
    const unsigned count=unsigned(r.stories.size());
    body.write(&count,sizeof(count));
    if(count) body.write(r.stories.data(),int(count*sizeof(std::uint64_t)));
    const unsigned length=unsigned(body.size());
    out.write(&TrailerTag,4);out.write(&length,4);
    out.write(body.m_data.data(),int(length));
}
void read(BytesIO &in,Record &result) {
    // Tagged blocks after the skill book; any other tag is stepped over by its length.
    while(in.size()-in.m_offset>=8) {
        unsigned tag=0,length=0;
        in.read(&tag,4);in.read(&length,4);
        if(length>unsigned(in.size()-in.m_offset))return;
        if(tag!=TrailerTag){in.skip(int(length));continue;}
        BytesIO body;
        body.m_data.assign(in.m_data.begin()+in.m_offset,in.m_data.begin()+in.m_offset+int(length));
        in.skip(int(length));
        Record r;unsigned version=0;
        constexpr int Fixed1=4+4+8+24+24+16+20+1;
        if(body.size()<Fixed1)return;
        body.read(&version,4);
        if(version<1)return;
        body.read(&r.oath,1);body.read(&r.ending,1);body.read(&r.fromFirstDay,1);body.read(&r.title,1);
        body.read(&r.oathDay,4);body.read(&r.endDay,4);
        body.read(r.oathWorld,sizeof(r.oathWorld));body.read(r.endWorld,sizeof(r.endWorld));body.read(r.heir,sizeof(r.heir));
        body.read(&r.fish,4);body.read(&r.myths,4);body.read(&r.sets,4);body.read(&r.coins,4);body.read(&r.songs,4);
        body.read(&r.lastSong,1);
        r.oathWorld[sizeof(r.oathWorld)-1]=r.endWorld[sizeof(r.endWorld)-1]=r.heir[sizeof(r.heir)-1]=0;
        if(r.oath>OathSworn || r.ending>Settled || r.title>=TitleCount || r.lastSong>=SongCount)return;
        if(version>=2) {
            unsigned count=0;
            if(body.size()-body.m_offset<4) return;
            body.read(&count,4);
            if(count>131072 || count>unsigned(body.size()-body.m_offset)/sizeof(std::uint64_t)) return;
            r.stories.resize(count);
            if(count) body.read(r.stories.data(),int(count*sizeof(std::uint64_t)));
            if(!std::is_sorted(r.stories.begin(),r.stories.end()) ||
               std::adjacent_find(r.stories.begin(),r.stories.end())!=r.stories.end()) return;
        }
        r.songs&=(1u<<PlainCall)-1;
        result=r;
        return;
    }
}

// ---- the oath, seen through the host's legacy signal ------------------------------------------
void sawPhase(World &w,Creature &c,int before,int after) {
    Record *r=record(c);
    if(!r || before==after)return;
    const std::string world=w.getName().empty()?std::string("a shared world"):w.getName();
    auto stamp=[&](char (&field)[24]){std::memset(field,0,sizeof(field));std::memcpy(field,world.data(),(std::min)(world.size(),sizeof(field)-1));};
    if(after==legacy::Vowed) {
        if(before==legacy::Regular && r->oath!=OathSworn) {
            // Sworn now, at a keeper: from 2.2.39 the oath goes with the traveler everywhere.
            r->oath=OathSworn;r->oathDay=w.m_day;stamp(r->oathWorld);r->dirty=true;r->announce|=3;
        } else if(before<0 && r->oath==OathNone) {
            // An oath from an older build, found on arrival: it keeps to the world it was sworn in.
            r->oath=OathWorld;r->oathDay=w.m_day;stamp(r->oathWorld);r->dirty=true;r->announce|=2;
        }
        return;
    }
    if(after==legacy::Dead || after==legacy::Retired) {
        if(r->ending!=Living)return;
        // Found on arrival (not seen happen): a life that ended in another world before a keeper's oath
        // (an old one-world death, a plain retirement) does not end the character-wide journey.
        if(before<0 && r->oath==OathSworn && !r->fromFirstDay) {
            char here[24];stamp(here);
            if(std::strncmp(here,r->oathWorld,sizeof(here))!=0)return;
        }
        if(r->oath==OathNone && after==legacy::Dead){r->oath=OathWorld;stamp(r->oathWorld);}
        if(r->oath==OathSworn) {
            r->ending=after==legacy::Dead?Fallen:Settled;
            r->endDay=w.m_day;stamp(r->endWorld);r->dirty=true;r->announce|=2;
        } else if(after==legacy::Dead) {
            stamp(r->endWorld);r->endDay=w.m_day;r->dirty=true;r->announce|=2;   // a one-world oath: remembered on the card
        }
    }
}

// ---- host: sets, listeners and coins ----------------------------------------------------------
void command(World &w,Creature &player,const Interaction &a,ServerUpdates &out) {
    if(w.m_client || player.m_entityData.hostilityType!=HostilityPlayer || !w.m_livingGeography)return;
    if(player.m_legacySeal==legacy::Seal{} ||
       std::memcmp(player.m_legacySeal.data(),a.homeOwner,player.m_legacySeal.size())) return;
    const int clock=w.getClock();
    const bool open=player.m_performNext>=0 && player.m_performNext<=Beats;
    if(a.type==static_cast<InteractionType>(PerformBegin)) {
        const int beat=int(a.pickupKey);
        if(!canPlay(player))return;
        const int kind=instrument(player.m_entityData.equipment.special);
        if(kind==NoInstrument)return;
        if(beat==0) {
            if(open && unsigned(clock)-unsigned(player.m_performStart)<unsigned(Beats*beatMs(player.m_performInstrument)+1500))return;
            const Creature *keeper=nullptr;
            const Venue where=venueAt(w,player,nullptr,&keeper);
            if(where==NoVenue) return;
            player.m_performNotes=1;
            player.m_performOrigin=player.m_entityData.position;
            player.m_performInstrument=kind;
            player.m_performSong=std::clamp(a.position[1],0,SongCount-1);
            player.m_performStart=clock;player.m_performNext=1;
            player.m_performVenue=where;
            if(!w.m_musicAudience) w.m_musicAudience=std::make_shared<AudienceDay>();
            auto &show=w.m_musicAudience->playing[player.m_id];
            show={};show.number=a.homeRevision;show.keeper=keeper?keeper->m_id:0;
            // Sitting at the fire is how another traveler chooses to listen.
            if(player.m_performVenue==Campfire) {
                for(const auto &entry:w.m_creatures)
                    if(listeningGuest(w,player,entry.second)) show.guests.emplace(entry.first,entry.second->m_legacySeal);
            }
            // Townsfolk nearby come over and stand round the player.
            std::vector<std::pair<float,Creature*>> nearby;
            for(auto &it:w.m_creatures) {
                Creature *c=it.second;
                if(!c || !listenerFor(*c))continue;
                const float d=distanceSquared(c->m_entityData.position,player.m_entityData.position);
                if(d>ListenReach*ListenReach || std::abs(float(c->m_entityData.position[2]-player.m_entityData.position[2]))>6.f)continue;
                if(!withinEarshot(w,player,*c))continue;
                if(c->m_listenTo && c->m_listenTo!=player.m_id && int(unsigned(c->m_listenUntil)-unsigned(clock))>0)continue;
                nearby.emplace_back(d,c);
            }
            std::sort(nearby.begin(),nearby.end(),[](const auto &x,const auto &y){return x.first!=y.first?x.first<y.first:x.second->m_id<y.second->m_id;});
            int slot=0;
            for(auto &n:nearby) {
                if(slot>=MaxListeners)break;
                Creature &c=*n.second;
                c.m_listenSlot=slot;
                c.m_listenTo=player.m_id;c.m_listenUntil=clock+Beats*beatMs(kind)+4000;c.m_listenHop=-1;
                ++slot;
            }
            playNote(w,player,0,out);
            return;
        }
        if(!w.m_musicAudience) return;
        auto concert=w.m_musicAudience->playing.find(player.m_id);
        if(concert==w.m_musicAudience->playing.end() || concert->second.number!=a.homeRevision) return;
        if(!open || beat<player.m_performNext || beat>=Beats || kind!=player.m_performInstrument)return;
        // A late or doubled packet cannot play past the end of the bar it belongs to.
        if(unsigned(clock)-unsigned(player.m_performStart)>unsigned((beat+2)*beatMs(kind)+1200))return;
        ++player.m_performNotes;
        player.m_performNext=beat+1;
        playNote(w,player,beat,out);
        return;
    }
    if(a.type!=static_cast<InteractionType>(PerformEnd) || !open)return;
    if(!w.m_musicAudience) return;
    auto found=w.m_musicAudience->playing.find(player.m_id);
    if(found==w.m_musicAudience->playing.end() || found->second.number!=a.homeRevision) return;
    auto concert=std::move(found->second);
    w.m_musicAudience->playing.erase(found);
    checkGuests(w,player,concert);
    player.m_performNext=Beats+1;
    const unsigned elapsed=unsigned(clock)-unsigned(player.m_performStart);
    const int duration=Beats*beatMs(player.m_performInstrument);
    // Timing accuracy is judged at the instrument. Only notes the room heard can score.
    const bool finished=distanceSquared(player.m_performOrigin,player.m_entityData.position)<4.f && canPlay(player) && instrument(player.m_entityData.equipment.special)==player.m_performInstrument &&
        elapsed+350u>=unsigned(duration) && elapsed<=unsigned(duration+3000);
    const int score=finished && a.pickupKey>0 && a.pickupKey<=2*Beats+1 ?
        (std::min)(int(a.pickupKey)-1,2*player.m_performNotes) : -1;
    const int grade=score<0?-1:score>=14?3:score>=10?2:score>=6?1:0;
    player.m_performGrade=grade;player.m_performEnd=clock;
    std::vector<Creature*> audience;
    for(auto &it:w.m_creatures) {
        Creature *c=it.second;
        if(c && listenerFor(*c) && c->m_listenTo==player.m_id && int(unsigned(c->m_listenUntil)-unsigned(clock))>0 &&
           withinEarshot(w,player,*c)) {
            c->m_listenUntil=clock+(grade>=2?5200:grade>=0?2600:600);
            audience.push_back(c);
        }
    }
    if(grade<0)return;
    // The closing chord.
    sound(out,player.m_entityData.position,voice(player.m_performInstrument),
          notePitch(player.m_performInstrument,player.m_performSong,0)*.5f,.5f);
    const Creature *keeper=concert.keeper?w.creatureByID(concert.keeper):nullptr;
    const bool houseHeard=player.m_performVenue==Tavern && keeper && keeper->m_entityData.hp>0 &&
        !keeper->m_opponentId && keeper->m_aggro.empty() && withinEarshot(w,player,*keeper);
    const bool localAudience=houseHeard || !audience.empty();
    if(grade>=2 && localAudience) {
        std::set<Zone*> changed;
        auto &day=*w.m_musicAudience;
        if(day.day!=w.m_day) { day.day=w.m_day;day.paid.clear(); }
        const std::string who=player.m_legacySeal==legacy::Seal{} ? std::to_string(player.m_id) : sealHex(player);
        for(Creature *c:audience) {
            if(day.paid.count({c->m_id,who}))continue;
            if(distanceSquared(c->m_entityData.position,player.m_entityData.position)>9.f*9.f)continue;
            Item coin;coin.category=ItemCategoryCoin;coin.id=CoinCoin;coin.material=ItemMaterialCopper;
            const int level=std::clamp(c->m_entityData.level,1,60);
            coin.level=short((3+level)*(grade==3?3:2)*(player.m_performVenue==Tavern?2:1));
            const Pos at=c->m_entityData.position+Pos(Dir(player.m_entityData.position-c->m_entityData.position)*.65f);
            std::set<Zone*> landed;
            w.dropReservedItem(coin,at,0.f,1.f,&landed,&player);
            if(landed.empty())continue;
            changed.insert(*landed.begin());
            day.paid.emplace(c->m_id,who);
            sound(out,at,SoundDropCoin,1.f+.06f*float(c->m_listenSlot),.7f);
        }
        // Once in each world, a fine evening set earns the inn's forgotten instrument.
        if(grade==3 && houseHeard && w.m_database.isOpen()) {
            const std::string key="nova/lifeways/v1/gift/"+sealHex(player);
            Item gift;gift.category=ItemCategorySpecial;gift.material=ItemMaterialWood;gift.level=1;
            gift.id=static_cast<unsigned char>(player.m_performInstrument==Lute?DrumItem:LuteItem);
            const Pos at=keeper->m_entityData.position+Pos(Dir(player.m_entityData.position-keeper->m_entityData.position)*.5f);
            bool claimed=false;
            leaveClaimedDrop(w,key,gift,at,0.f,&player,true,claimed,changed);
        }
        for(auto *z:changed){z->m_modified=true;out.items.emplace_back(*z);}
    }
    // A traveler who learned the locals' own song carries it on from here (the pipe's phrase,
    // star vaults and keepers' lessons all read the one tune).
    const auto &p=player.m_entityData.position;
    const int localSong=region(w,int(p[0]),int(p[1]));
    const bool learned=grade>=2 && localAudience && a.position[2]==1 &&
        (player.m_performVenue==Square || player.m_performVenue==Tavern) && wollay::learnTune(w,player,a,localSong,out);
    const unsigned listeners=unsigned(audience.size()+concert.guests.size())+unsigned(houseHeard);
    if(!listeners || player.m_performVenue==NoVenue) return;
    ServerUpdates::ScarPassage page{};
    page.reply=ConcertPage;page.player=player.m_id;page.worldSeed=w.getSeed();page.position=player.m_performOrigin;
    page.depth=concert.number;page.deepest=houseHeard?keeper->m_id:audience.empty()?0:audience.front()->m_id;
    page.anchor=learned?localSong+1:0;page.layer=player.m_performSong;page.archiveDone=player.m_performVenue;
    page.discoveries=listeners;page.move=grade;
    out.scarPassages.push_back(page);
    if(grade>=1) for(const auto &guest:concert.guests) {
        page.player=guest.first;page.reply=HeardSetPage;page.anchor=0;page.deepest=player.m_id;
        out.scarPassages.push_back(page);
    }
}
void tick(World &w,Creature &player,int,ServerUpdates &) {
    if(w.m_client || player.m_entityData.hostilityType!=HostilityPlayer)return;
    if(player.m_performNext<0 || player.m_performNext>Beats) return;
    auto *room=w.m_musicAudience.get();
    if(room) {
        auto show=room->playing.find(player.m_id);
        if(show!=room->playing.end()) {
            auto &set=show->second;
            if(set.keeper) {
                const Creature *keeper=w.creatureByID(set.keeper);
                if(!keeper || keeper->m_entityData.hp<=0 || keeper->m_opponentId || !keeper->m_aggro.empty() ||
                   !withinEarshot(w,player,*keeper)) set.keeper=0;
            }
            checkGuests(w,player,set);
        }
    }
    // A set whose closing packet never came (a lost connection) closes itself.
    if(player.m_performNext>=0 && player.m_performNext<=Beats &&
       (!canPlay(player) || distanceSquared(player.m_performOrigin,player.m_entityData.position)>=4.f ||
        instrument(player.m_entityData.equipment.special)!=player.m_performInstrument ||
        unsigned(w.getClock())-unsigned(player.m_performStart)>unsigned(Beats*beatMs(player.m_performInstrument)+5000))) {
        if(room) room->playing.erase(player.m_id);
        player.m_performNext=Beats+1;player.m_performGrade=-1;player.m_performEnd=w.getClock();
    }
}
bool listen(World &w,Creature &c,int elapsed,ServerUpdates *out) {
    if(w.m_client || !c.m_listenTo)return false;
    const int clock=w.getClock();
    Creature *player=w.creatureByID(c.m_listenTo);
    if(!player || (player->m_performNext>Beats && player->m_performGrade<0) || int(unsigned(c.m_listenUntil)-unsigned(clock))<=0 || !listenerFor(c) || !canPlay(*player) ||
       distanceSquared(player->m_entityData.position,c.m_entityData.position)>(ListenReach+6.f)*(ListenReach+6.f)) {
        c.m_listenTo=0;c.m_listenHop=-1;
        return false;
    }
    auto &e=c.m_entityData;
    const auto &p=player->m_entityData.position;
    // A half ring in front of the player, widening for each listener after the first three.
    const float yaw=player->m_entityData.rotation[2]*.0174532925f;
    const float angle=yaw+1.5707963f+(float(c.m_listenSlot%3)-1.f)*.78f+(c.m_listenSlot>=3?.39f:0.f);
    const float radius=c.m_listenSlot>=3?3.9f:2.8f;
    Pos spot=p+Pos(Dir(-std::sin(angle)*radius,std::cos(angle)*radius,0.f));
    spot[2]=e.position[2];
    if(distanceSquared(spot,e.position)>1.6f*1.6f && !WalkPathBehavior::blocked(&c,&w,spot)) {
        if(e.currentAbility==AbilitySit || e.currentAbility==AbilitySleep)e.currentAbility=AbilityNone;
        WalkPathBehavior walk(1.2f);walk.m_timer=0;walk.m_path.push_back(spot);
        walk.Update(&c,&w,elapsed,out);
        return true;
    }
    c.clearPath();e.acceleration={0,0,0};
    const Dir toward(p-e.position);
    e.rotation[2]=std::atan2(-toward[0],toward[1])*57.29578f;
    // Two in three listeners dance: a small hop on the beats the player actually hits.
    const bool dancer=(unsigned(c.m_id)*2654435761u>>29)%3u!=0u;
    const bool onGround=(e.flags&(1<<CreatureFlagOnGround))!=0;
    const bool live=player->m_performNext>=0 && player->m_performNext<=Beats;
    if(live && dancer && onGround && player->m_performNoteBeat!=c.m_listenHop &&
       clock-player->m_performNoteAt<160 && (player->m_performNoteBeat+c.m_listenSlot)%2==0) {
        e.velocity[2]=3.6f+.25f*float(c.m_listenSlot%2);
        c.m_listenHop=player->m_performNoteBeat;
    }
    // A cheer when a good set ends.
    if(!live && player->m_performGrade>=2 && onGround && c.m_listenHop!=100 && clock-player->m_performEnd<1500) {
        e.velocity[2]=5.f;c.m_listenHop=100;
    }
    return true;
}

#ifndef CUBE_SERVER
// ---- client: the set itself -------------------------------------------------------------------
namespace {
using Clock=std::chrono::steady_clock;
long long nowMs() { return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count(); }
enum Judgement : unsigned char { Waiting=0, Great, Good, Missed };
struct Set {
    bool active=false;
    long long start=0, endedAt=-100000;
    int instrument=NoInstrument, song=PlainCall, venue=NoVenue, beatMs=470;
    std::array<unsigned char,Beats> judged{};
    int score=0;
    unsigned number=0;
    bool learnsHere=false;
    long long speaker=0;
    long long reactionAt=0; int reactionGrade=-1; long long giftCheckUntil=0;
} set;
struct VenueCache { long long at=-100000; Venue venue=NoVenue; } venueCache;
constexpr int GreatMs=70, GoodMs=150;
int gradeOf(int score) { return score>=14?3:score>=10?2:score>=6?1:0; }
void send(GameController &g,int type,int key,int a=0,int b=0,int c=0) {
    Interaction act;act.type=static_cast<InteractionType>(type);act.pickupKey=unsigned(key);act.position={a,b,c};act.homeRevision=set.number;
    if(wollay::signHomeAction(g,act))g.m_player->m_interactions.push_back(act);
}
void localNote(GameController &g,int beat,float volume=.55f,float detune=1.f) {
    g.playSound(voice(set.instrument),g.m_player->m_entityData.position,volume,notePitch(set.instrument,set.song,beat)*detune);
}
void finish(GameController &g,bool cancelled) {
    if(!set.active)return;
    set.active=false;set.endedAt=nowMs();
    if(cancelled){send(g,PerformEnd,0);return;}
    const int grade=gradeOf(set.score);
    Record *r=record(*g.m_player);
    const bool learn=r && grade>=2 && set.learnsHere;
    send(g,PerformEnd,set.score+1,set.instrument,set.song,learn?1:0);
    localNote(g,0,.5f,.5f);

}
void react(GameController &g) {
    if(set.reactionGrade<0 || nowMs()<set.reactionAt)return;
    const int grade=set.reactionGrade;set.reactionGrade=-1;
    const Creature *who=g.m_world.creatureByID(set.speaker);
    if(!who || who->m_entityData.hp<=0 || !withinEarshot(g.m_world,*g.m_player,*who))return;
    const int here=region(g.m_world,int(g.m_player->m_entityData.position[0]),int(g.m_player->m_entityData.position[1]));
    const unsigned pick=unsigned(who->m_id)^unsigned(g.m_world.m_day*7919);
    std::wstring line;
    if(grade==4) {
        line=std::wstring(L"You keep good time. Here - this is how we play it in ")+
            (here==Savanna?L"the dry grass country":here==Emberroot?L"the dead lands":here==Marsh?L"the marshes":L"the green woods")+
            L". Mind the turn in the second half.";
    } else if(grade==3) {
        static const wchar_t *const fine[]={L"Now that was music! Play that one again sometime.",
            L"I haven't heard it played like that since I was small.",L"Ha! My feet are still going.",
            L"Stay a while. The place feels warmer with a tune in it."};
        line=fine[pick%4u];
        if(set.song==here)line=std::wstring(L"That's our song, played proper! ")+line;
    } else if(grade==2) {
        static const wchar_t *const good[]={L"Not bad at all, traveler.",L"A good tune for a quiet hour.",
            L"You've got a bit of rhythm in you."};
        line=good[pick%3u];
    } else if(grade==1) {
        static const wchar_t *const rough[]={L"Bit rough round the edges. Keep at it.",
            L"You lost the beat in the middle there. Happens to everyone.",L"Practice by the fire. It comes."};
        line=rough[pick%3u];
    } else {
        static const wchar_t *const poor[]={L"Was that a tune? I couldn't tell.",L"Maybe tune it first next time."};
        line=poor[pick%2u];
    }
    g.speakNearby(who->m_id,line,true);
}
void giftLine(GameController &g) {
    if(!set.giftCheckUntil)return;
    if(nowMs()>set.giftCheckUntil){set.giftCheckUntil=0;return;}
    const auto &p=g.m_player->m_entityData.position;
    const int zx=int(p[0])/256,zy=int(p[1])/256;
    for(int x=zx-1;x<=zx+1;++x)for(int y=zy-1;y<=zy+1;++y) {
        Zone *z=g.m_world.zone(x,y);
        if(!z)continue;
        for(const auto &drop:z->m_items) {
            const int kind=instrument(drop.item);
            if((kind!=Lute && kind!=Drum) || drop.reservedId!=g.m_player->m_id || drop.dropDay!=g.m_world.m_day ||
               distanceSquared(drop.position,p)>8.f*8.f)continue;
            set.giftCheckUntil=0;
            if(const Creature *keeper=g.m_world.creatureByID(set.speaker); keeper && keeper->m_entityData.classType==ClassInnkeeper && withinEarshot(g.m_world,*g.m_player,*keeper))
                g.speakNearby(keeper->m_id,kind==Lute?
                    L"A minstrel left that lute here years back and never came for it. It ought to be played.":
                    L"That drum's hung behind the bar since before my time. Take it - it wants hands like yours.",true);
            return;
        }
    }
}
Venue cachedVenue(GameController &g) {
    const long long now=nowMs();
    if(now-venueCache.at>450){venueCache.at=now;venueCache.venue=venueAt(g.m_world,*g.m_player);}
    return venueCache.venue;
}
// Record the name carried by the first inherited keepsake.
void sample(GameController &g,Record &r) {
    static long long next=0;
    const long long now=nowMs();
    if(r.heir[0] || now<next)return;
    next=now+2000;

    auto look=[&](const Item &item) {
        if(!r.heir[0] && item.category==ItemCategoryNeck && (unsigned(item.modifier)&0xffffff00u)==0x4d454d00u) {
            int n=0;for(;n<15 && item.spirits[n].material;++n)r.heir[n]=char(item.spirits[n].material);
            r.heir[n]=0;if(n)r.dirty=true;
        }
    };
    for(const auto &tab:g.m_player->m_inventory.m_inventoryTabs)for(const auto &stack:tab)
        if(stack.quantity>0)look(stack.item);
    look(g.m_player->m_entityData.equipment.neck);

}
}

namespace {
struct MusicVisit {
    const Creature *player=nullptr;
    legacy::Seal seal{};
    std::string world;
    int seed=0, character=-1;
    unsigned epoch=0;
    unsigned lastCountedSet=0;
    long long saveAfter=0,retryAfter=0;
    std::map<long long,int> greetings;
    long long lastGreeting=-1000000;
};
MusicVisit visit;
void enterVisit(GameController &g) {
    auto *p=g.m_player;
    if(p==visit.player && (!p || visit.seal==legacy::Seal{} || visit.seal==p->m_legacySeal) && visit.world==g.m_world.getName() &&
       visit.seed==g.m_world.getSeed() && visit.character==g.m_selectedCharacter && visit.epoch==g.m_travelerEpoch.load()) {
        if(p) visit.seal=p->m_legacySeal;
        return;
    }
    visit=MusicVisit{};
    visit.player=p; if(p) visit.seal=p->m_legacySeal;
    visit.world=g.m_world.getName();visit.seed=g.m_world.getSeed();visit.character=g.m_selectedCharacter;visit.epoch=g.m_travelerEpoch.load();
    set=Set{};venueCache=VenueCache{};
}
}
void heardSet(GameController &g,const ServerUpdates::ScarPassage &e) {
    enterVisit(g);
    const bool guest=e.reply==HeardSetPage;
    const bool mine=!guest && e.depth==set.number && set.number!=0;
    if(!g.m_player || e.move<0 || e.move>3 || e.layer<0 || e.layer>=SongCount ||
       e.archiveDone<Square || e.archiveDone>Tavern || !e.discoveries) return;
    Record *r=record(*g.m_player);
    if(!guest) {
        const unsigned number=unsigned(e.depth);
        if(!number || (visit.lastCountedSet && int(number-visit.lastCountedSet)<=0)) return;
        visit.lastCountedSet=number;
        if(r && e.move>=1 && r->sets!=UINT_MAX) { ++r->sets;r->dirty=true; }
    }
    if(!guest && r && e.anchor>0 && e.anchor<=PlainCall) {
        const int tune=int(e.anchor)-1;
        r->songs|=1u<<tune;r->lastSong=static_cast<unsigned char>(tune);r->dirty=true;
        ui_feel::runesLine(std::wstring(L"You learned the ")+songName(tune)+L" song.");
    }
    if(mine) {
        set.speaker=e.deepest;set.reactionAt=nowMs()+650;set.reactionGrade=e.anchor?4:e.move;
        set.giftCheckUntil=e.move==3 && set.venue==Tavern?nowMs()+4000:0;
    }
    if(e.move>=1 && nova::active(nova::FieldRecord)) {
        nova::fire(nova::FieldRecord,0,{&g.m_world,g.m_player,nullptr,&g},
            {{"record",guest?"heard-set":"played-set"},{"layer",e.layer},{"marks",e.archiveDone},
             {"listeners",int(e.discoveries)},{"day",g.m_world.m_day},{"px",int(e.position[0])},
             {"py",int(e.position[1])},{"pz",int(e.position[2])}});
    }
}
bool performing(const GameController &g) { return set.active && g.m_player==visit.player; }
void frame(GameController &g,int) {
    enterVisit(g);
    Creature *p=g.m_player;
    if(!p || g.m_world.getName().empty()){set=Set{};venueCache=VenueCache{};return;}
    Record *r=record(*p);
    if(!r)return;
    sample(g,*r);
    static long long nextTitle=0;
    if(nowMs()>=nextTitle) {
        nextTitle=nowMs()+5000;
        const int before=r->title;
        const int now=title(*p);
        // Runes for a newly earned epithet (ui_feel, sparingly: titles change rarely).
        if(now!=before && now!=NoTitle)
            ui_feel::runes(std::wstring(L"Known as the ")+titleName(now),L"Folk have started calling you by what you do most.");
    }
    if(r->announce&1) {
        r->announce&=~1;
        ui_feel::runes(L"Hardcore",L"Death is permanent for this character now.");
    }
    if(set.active) {
        const long long t=nowMs()-set.start;
        for(int k=1;k<Beats;++k)if(set.judged[k]==Waiting && t>k*set.beatMs+GoodMs)set.judged[k]=Missed;
        if(t>=Beats*set.beatMs)finish(g,false);
    }
    react(g);
    giftLine(g);
    // The oath and its ending are written at once; tallies at most once a minute.
    if(r->dirty && nowMs()>=visit.retryAfter && ((r->announce&2) || nowMs()>=visit.saveAfter) &&
       g.m_selectedCharacter>=0 && g.m_selectedCharacter<int(g.m_characters.size())) {
        visit.retryAfter=nowMs()+1500;
        if(g.persistCharacter(g.m_selectedCharacter,p,false)) {
            visit.saveAfter=nowMs()+60000;
            r->dirty=false;r->announce&=~2;
        }
    }
}
bool perform(GameController &g,bool tap,bool clearAim,std::wstring *offer) {
    enterVisit(g);
    Creature *p=g.m_player;
    if(!p)return false;
    auto &e=p->m_entityData;
    const int kind=instrument(e.equipment.special);
    const bool still=(e.flags&(1<<CreatureFlagOnGround)) && !g.m_inputs[InputKeyW] && !g.m_inputs[InputKeyA] &&
        !g.m_inputs[InputKeyS] && !g.m_inputs[InputKeyD] && g.m_moveStick[0]==0 && g.m_moveStick[1]==0 &&
        e.velocity[0]*e.velocity[0]+e.velocity[1]*e.velocity[1]<.5f;
    if(set.active) {
        if(kind!=set.instrument || e.hp<=0 || !still || (e.currentAbility && e.currentAbility!=AbilityNone) ||
           legacy::immobilized(*p)) {finish(g,true);return false;}
        if(tap) {
            const long long t=nowMs()-set.start;
            const int k=int((t+set.beatMs/2)/set.beatMs);
            const long long off=t-(long long)k*set.beatMs;
            if(k>=1 && k<Beats && set.judged[k]==Waiting && std::llabs(off)<=GoodMs) {
                const bool great=std::llabs(off)<=GreatMs;
                set.judged[k]=great?Great:Good;set.score+=great?2:1;
                localNote(g,k);
                send(g,PerformBegin,k,set.instrument,set.song,set.venue);
            } else {
                localNote(g,k,.22f,.94f);   // a fumbled note, heard only by the player
            }
        }
        return true;
    }
    if(kind==NoInstrument || !clearAim || !still || e.hp<=0 || e.currentAbility || !g.m_world.m_livingGeography ||
       nowMs()-set.endedAt<350)return false;
    const Venue venue=cachedVenue(g);
    if(venue==NoVenue)return false;
    if(offer)*offer=controls::prompt("tool",L"Play");
    if(!tap)return true;
    Record *r=record(*p);
    const int here=region(g.m_world,int(e.position[0]),int(e.position[1]));
    set=Set{};
    static unsigned nextNumber=0;
    if(++nextNumber==0) ++nextNumber;
    set.number=nextNumber;
    set.active=true;set.start=nowMs();set.instrument=kind;set.venue=venue;set.beatMs=beatMs(kind);
    const unsigned known=r?r->songs:0u;
    set.song=(known&(1u<<here))?here:(r && known && r->lastSong<PlainCall)?r->lastSong:PlainCall;
    set.learnsHere=venue!=Campfire && !(known&(1u<<here));
    set.judged[0]=Great;set.score=2;
    localNote(g,0);
    send(g,PerformBegin,0,set.instrument,set.song,set.venue);
    return true;
}
void draw(GameController &g,Creature &c,const plasma::Matrix<float> &view) {
    if(&c!=g.m_player || !set.active || !g.m_cubeSprite || !g.m_shader)return;
    const auto &e=c.m_entityData;
    const float lift=e.appearance.size[2]*.5f+1.05f;
    const Pos center=c.m_drawnPosition+Pos(Dir(0,0,lift));
    Dir look(center-g.m_cameraPosition);
    if(look.squaredLength()<.0001f)return;
    look.normalize();
    Dir right=look.cross(Dir(0,0,1));
    if(right.squaredLength()<.0001f)right=Dir(1,0,0);
    right.normalize();
    Dir up=right.cross(look);up.normalize();
    {   // clockwise as the viewer sees it (PartyDowned's ring does the same)
        const Pos origin(g.m_drawOriginX,g.m_drawOriginY,Fixed(0));
        Dir a=g.m_viewMatrix*Dir(center+origin),b=g.m_viewMatrix*Dir(center+Pos(right)+origin);
        if(a[2]>0.f && b[2]>0.f) {
            g.m_projectionMatrix.transform(a);g.m_projectionMatrix.transform(b);
            if(b[0]<a[0])right=right*-1.f;
        }
    }
    const float t=float(nowMs()-set.start);
    const float turn=std::clamp(t/float(Beats*set.beatMs),0.f,1.f);
    constexpr float radius=.5f;
    auto *sprite=g.m_cubeSprite;
    auto cube=[&](const Dir &offset,float size,const plasma::Vector<4,float> &color,float spin) {
        g.m_shader->setMaterialColor(color);
        plasma::Matrix<float> model;model.identity();
        model.translate(Dir(center+Pos(offset)));
        model.translate(float(g.m_drawOriginX),float(g.m_drawOriginY),0.f);
        model.rotateZ(spin);model.rotateX(spin*.6f);
        model.scale(size,size,size);
        model.translate(float(sprite->sizeX())*-.5f,float(sprite->sizeY())*-.5f,float(sprite->sizeZ())*-.5f);
        g.m_shader->setMatrices(model,view,g.m_projectionMatrix);
        sprite->draw();
    };
    for(int k=0;k<Beats;++k) {
        const float a=float(k)/Beats*6.2831853f;
        const Dir offset=right*(std::sin(a)*radius)+up*(std::cos(a)*radius);
        const float since=t-float(k*set.beatMs);
        const float pop=since>=0.f && since<180.f?1.f-since/180.f:0.f;
        plasma::Vector<4,float> color(.20f,.17f,.13f,.8f);   // a beat still to come
        float size=k%4==0?.07f:.055f;
        switch(set.judged[k]) {
        case Great: color={1.f,.84f,.36f,1.f};size+=.035f*(1.f+pop);break;
        case Good: color={.86f,.80f,.58f,1.f};size+=.02f*(1.f+pop);break;
        case Missed: color={.33f,.12f,.10f,.75f};break;
        default:
            if(std::abs(since)<GoodMs)color={.55f,.48f,.34f,.95f};
            break;
        }
        cube(offset,size,color,float(k)*40.f+t*.05f);
    }
    // The spark that runs round the ring and reaches each cube on its beat.
    const float a=turn*6.2831853f;
    cube(right*(std::sin(a)*radius)+up*(std::cos(a)*radius),.05f,{1.f,.97f,.85f,1.f},t*.4f);
}
bool ownEcho(const GameController &g,int id,float x,float y,float z) {
    if(!g.m_player || (id!=LuteNote && id!=DrumBeat && id!=wollay::FieldReedNote))return false;
    if(!set.active && nowMs()-set.endedAt>250)return false;
    const auto &p=g.m_player->m_entityData.position;
    const float dx=x-float(p[0]),dy=y-float(p[1]),dz=z-float(p[2]);
    return dx*dx+dy*dy+dz*dz<2.5f*2.5f;
}
void heardPage(GameController &g,int reply,int first,int second) {
    if(!g.m_player) return;
    Record *r=record(*g.m_player);
    if(!r || r->stories.size()>=131072) return;
    // The same named world and the same numbered memorial can belong to two different hosts.
    const std::string home=(g.m_connected?"/server/"+g.m_serverAddress:"/local/"+g.m_worldName);
    std::uint64_t key=14695981039346656037ull;
    auto add=[&](unsigned char c){key=(key^c)*1099511628211ull;};
    for(unsigned char c:home) add(c);
    for(int value:{g.m_world.getSeed(),reply,first,second})
        for(unsigned shift=0;shift<32;shift+=8) add(static_cast<unsigned char>(unsigned(value)>>shift));
    auto it=std::lower_bound(r->stories.begin(),r->stories.end(),key);
    if(it!=r->stories.end() && *it==key) return;
    r->stories.insert(it,key);
    if(r->myths!=UINT_MAX) ++r->myths;
    r->dirty=true;
}
void lesson(GameController &g,const Creature &teacher) {
    if(!g.m_player || wollay::wardRole(teacher)!=wollay::Keeper)return;
    Record *r=record(*g.m_player);
    if(!r)return;
    const auto &p=g.m_player->m_entityData.position;
    const int here=region(g.m_world,int(p[0]),int(p[1]));
    if(!(r->songs&(1u<<here)) || r->lastSong!=here){r->songs|=1u<<here;r->lastSong=static_cast<unsigned char>(here);r->dirty=true;}
}
bool greet(GameController &g,Creature &c) {
    Creature *p=g.m_player;
    if(!p || !g.m_world.m_livingGeography || c.m_entityData.hostilityType!=HostilityFriendlyNpc || !humanoid(c.m_entityData.race))return false;
    Record *r=record(*p);
    if(!r)return false;
    const int t=r->title<TitleCount?r->title:NoTitle;
    if(t==NoTitle)return false; // 2.2.222g: the oath alone draws no remark
    enterVisit(g);
    auto &spoken=visit.greetings;
    auto &lastAny=visit.lastGreeting;
    const long long now=nowMs();
    auto it=spoken.find(c.m_id);
    if((it!=spoken.end() && it->second==g.m_world.m_day) || now-lastAny<240000)return false; // overheard: rare
    const unsigned key=(unsigned(c.m_id)*2654435761u)^(unsigned(g.m_world.m_day)*40503u);
    spoken[c.m_id]=g.m_world.m_day;
    if(key%3u!=0u)return false;
    lastAny=now;
    static const wchar_t *const lines[TitleCount][3]={
        {L"",L"",L""},
        {L"You've the look of someone who knows where the big ones sleep. Any luck at the water?",
         L"An angler, they say. My uncle swears the river pike grow a hand longer every time he tells it.",
         L"Folk say you can read a lake's mood from the rings on it. Is that so?"},
        {L"You're the one who's walked half the map, aren't you? What's past the far ridge?",
         L"Wayfinder, they call you. Did you ever find where the old road ends?",
         L"If you're heading out again, the passes are kinder in the morning."},
        {L"You smell of cave water. Been down in the deep places again?",
         L"Don't tell me what's down there. I'd never sleep.",
         L"A delver! Mind the dark doesn't follow you up the stairs."},
        {L"They say you write down the old stories. My grandmother had one about a whale that swam in the sky.",
         L"Myth-keeper! Is it true about the fox whose tail burns at night?",
         L"There's a tale about the stones on the hill. Ask the old folk; they won't tell me."},
        {L"You're the player folk talk about! Will you play tonight?",
         L"Not every day a real musician walks in. It's been quiet without music.",
         L"Bring your instrument round the inn this evening. We'll fill the benches."}};
    std::wstring line;
    if(t!=NoTitle)line=lines[t][(key>>3)%3u];
    // 2.2.222g (the player: "SO many people have said this to me. It's long, and doesn't feel like it adds
    // anything"): townsfolk no longer remark on the long oath (it was every sworn character's only
    // greeting, so a new one heard it from everyone). A title's own greeting is said as it is.
    if(line.empty())return false;
    return g.speakNearby(c.m_id,line,true);
}
// 2.2.222g (the player: "sometimes when you leave the guild or a building, there's a small chance that 1
// (ONLY 1) npc will tell you to keep safe out there!"): as the traveler steps out from under a
// building's roof, one time in five the nearest townsperson within nine blocks says so. One speaker,
// one short line, and not again for three minutes.
void farewell(GameController &g) {
    Creature *p=g.m_player;
    if(!p || !g.m_world.m_livingGeography || p->m_entityData.hp<=0)return;
    static bool wasInside=false;
    static long long last=-1000000;
    const auto &at=p->m_entityData.position;
    const int x=int(at[0]),y=int(at[1]),z=int(at[2]);
    bool inside=false;
    for(int h=z+2;h<=z+14;++h) {
        const Block &b=g.m_world.getBlock(x,y,h,nullptr);
        if(b.isSolid()) { inside=b.blockType()==BlockBuilding; break; }
    }
    const bool left=wasInside && !inside;
    wasInside=inside;
    const long long now=nowMs();
    if(!left || now-last<180000 || rand()%5!=0)return;
    Creature *speaker=nullptr;
    float closest=9.f*9.f;
    for(const auto &entry:g.m_world.m_creatures) {
        Creature *c=entry.second;
        if(!c || c==p || c->m_entityData.hp<=0 || c->m_entityData.hostilityType!=HostilityFriendlyNpc || !humanoid(c->m_entityData.race))continue;
        const float d=plasma::Vector<3,float>(c->m_entityData.position-at).squaredLength();
        if(d<closest) { closest=d; speaker=c; }
    }
    if(!speaker)return;
    static const wchar_t *const lines[3]={L"Keep safe out there!",L"Safe roads out there!",L"Mind how you go out there!"};
    if(g.speakNearby(speaker->m_id,lines[(unsigned(now)>>4)%3u],true))last=now;
}
std::wstring epitaph(const Creature &marker) {
    const auto &e=marker.m_entityData;
    const int mark=e.specialization;
    if(!(mark&0x10))return {};
    std::wstring name;
    for(unsigned char ch:e.name){if(!ch)break;name+=wchar_t(ch);}
    const int t=mark&7;
    std::wstring line=std::wstring((e.questZone[1]&legacy::FloatingMarker)?L"Inked on the float's tag":L"Carved on the stone")+
        L": Here rests "+name;
    if(t>NoTitle && t<TitleCount)line+=std::wstring(L", the ")+titleName(t);
    line+=L".";
    line+=(mark&8)?L" Sworn to a mortal journey from the first day.":L" Sworn to a mortal journey.";
    return line;
}
#endif
} }

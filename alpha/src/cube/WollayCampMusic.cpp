#include "Nova.h"
#include "cube/GameController.h"
#include "cube/VigilRuntime.h"
#include "cube/WickRuntime.h"
#include "cube/TravelWays.h"
#include "cube/AdaptiveMusic.h"
#include "cube/DeepFloors.h"
#include "cube/MusicScore.h"
#include "cube/NightRoster.h"
#include "cube/QuestScenarios.h"
#include "cube/RareElites.h"
#include "cube/SettlementTier.h"
#include "cube/WollayAtlas.h"
#include "cube/WollayCrown.h"
#include <algorithm>
#include <iterator>
#include "cube/Audio.h"
#include "cube/TownDepths.h"
#include "cube/WollayLegends.h"
#include "cube/WorldBlocks.h"
#include "cube/WorldDimensions.h"
#include "cube/ImpactGallery.h"
#include "cube/WollayOldVoices.h"
#include "cube/AncientLayers.h"
#include <array>
#include <chrono>
#include <filesystem>
#include <future>
#include <memory>
#include <fstream>
#include <utility>
#include "plasma/Node.h"
#include "cube/CreatureIds.h"
#include "cube/TravelCamp.h"
#include "cube/CampfireRest.h" // 2.2.39: seated by a fire, the camp context
#include "cube/WollayMarket.h"
#include "cube/WollayLands.h"
#include "cube/WollaySky.h"
#include "cube/WollayEcology.h"
#include "cube/WollayCampMusic.h"
#include "cube/Abyss.h" // 2.2.39: the Abyss wears the soundtrack down (AdaptiveMusic Cue::decay)
#include "cube/EndlessTower.h" // 2.2.40: the Endless Tower floors' music
#include "cube/WeatherBeds.h"
#include "cube/Waterfalls.h"
#include "cube/FieldSound.h"
#include "cube/SeaCountry.h"
#include "cube/ReefFauna.h"
#include "cube/Tidewatch.h"
#include "cube/StormWeather.h"
#include <cmath>
#include "cube/MenuBackdrop.h" // 2.2.222g: the field calls keep quiet behind the menus

namespace cube {
#include "FieldAcoustics.inl"
// Rain ambience (2.2.6). Three synthesised seamless loops (RainSynth.h) play
// continuously while it rains: the open-country hiss, the muffled sheltered
// bed and a dark wash that thickens a downpour. Their levels follow the
// rainfall and the shelter test through slow exponential fades (time constant
// 0.9 s, so a change settles in about 2.7 s); nothing restarts, re-pitches or
// re-triggers. A shelter change must hold for 0.6 s before the beds start to
// cross, so walking past trunks and eaves does not flutter the mix.
void GameController::updateRainAudio(int ms)
{
    field_audio::step(*this,ms);
    auto &mix=m_weatherBeds;
    const bool live=m_player && m_world.m_hasMarketWard && m_gameScreen && m_gameScreen->isVisible() &&
                    m_options.soundVolume>0 && m_player->m_entityData.hp>0;
    if(!live){if(mix.active)mix.stop(m_audio);return;}
    if(!mix.start(m_audio,m_world.getSeed()))return;
    mix.prepare(); // At most one stock WAVE is requested per update.
    mix.poll-=ms;
    if(mix.poll<=0) {
        mix.poll=200;
        const auto &p=m_player->m_entityData.position;
        const int x=int(p[0]),y=int(p[1]),z=int(p[2]);
        const auto state=sky::at(m_world.m_generationSeed,m_world.m_day,m_world.m_time);
        const int site=m_world.m_vigil?vigil::where(p):-1;
        float amount=vigil::valid(site)?vigil::weather(*m_world.m_vigil,site):
            sky::rainfall(state,m_world.m_generationSeed,x,y);
        auto *f=m_world.getField(x,y);
        // Under water or deep below ground the rain is out of hearing.
        if((vigil::valid(site) && vigil::vault(site)) ||
           (m_world.m_wick&&wick::where(p)==6) ||
           m_world.getBlock(x,y,z+1,nullptr).blockType()==BlockWater || !f || z+12<f->m_groundZ) amount=0.f;
        const bool roof=ecology::sheltered(m_world,x,y,z);
        const float gain=m_options.soundVolume*.01f;
        const float snow=f?storm::snowShare(f->temperature):0.f;
        mix.weather(amount,snow,roof,200);
        // Very distant thunder beyond the strike cells (StormSky.inl plays the
        // thunder of real strikes): one low peal every three minutes at most,
        // only once a thunder front is well established.
        const int peal=m_world.m_clock/180000;
        unsigned h=wollay::landHash(m_world.m_generationSeed,x/4096+peal,y/4096);
        const int onset=8000+int(h%150000u);
        const int inWindow=m_world.m_clock%180000;
        if(amount>.2f && snow<.5f && state.weather==sky::Weather::Thunder && state.intensity>.5f && peal!=mix.lastThunder &&
           inWindow>=onset && inWindow<onset+2900) {
            mix.lastThunder=peal;
            int roll=m_audio->soundId("weather-thunder.wav");
            if(roll) m_audio->play(roll,gain*(mix.wantsCover?.14f:.22f)*(.75f+.25f*float((h>>8)&3u)/3.f),
                                   float(int((h>>16)%81)-40)*.01f,.82f+float(h&7u)*.012f,false);
        }
    }
    mix.step(ms,m_options.soundVolume*.01f);
}

// Nova plays no unprompted music (2.2.5). Resting at a camp used to start a
// string or reed phrase on its own; the camp now keeps only the fire and the
// weather. The only melodies left are the ones a traveler plays on a reed pipe
// or hears from a musician standing in sight (see GameController::playSound).
constexpr bool CampRestPhrases=false;
void GameController::updateRestMusic(int ms,bool inCombat) {
    using namespace campmusic;
    auto *p=m_player;
    auto inactive=[&](){m_campMusic.advance(ms,false,0,Quiet);};
    if(!CampRestPhrases || !m_world.m_hasMarketWard || !p || !m_gameScreen || !m_gameScreen->isVisible() || inCombat || p->m_entityData.hp<=0 ||
       p->m_entityData.currentAbility!=AbilitySleep || m_options.musicVolume<=0) {inactive();return;}
    const auto &pos=p->m_entityData.position;
    const int x=int(pos[0]),y=int(pos[1]);
    Zone *zone=m_world.zone(x/256,y/256);
    if(!zone || zone->m_travelCampBase<0 || int(zone->m_objects.size())<zone->m_travelCampBase+wollay::CampRoles) {
        inactive();return;
    }
    const auto &slots=zone->m_objects;
    const auto &fire=slots[zone->m_travelCampBase+wollay::Hearth];
    const int revision=wollay::campRevision(fire);
    const bool fireHere=wollay::isTravelCamp(fire) && fire.type==StaticObjectCampfire && wollay::campRole(fire)==wollay::Hearth;
    const float fromFire=plasma::Vector<3,float>(pos-fire.position).squaredLength();
    bool resting=false;
    for(int role:{wollay::FirstBed,wollay::SecondBed}) {
        const auto &bed=slots[zone->m_travelCampBase+role];
        const bool bedHere=wollay::isTravelCamp(bed) && bed.type==StaticObjectSleepingMat && wollay::campRole(bed)==role;
        resting|=bedside(bedHere,fireHere,wollay::campRevision(bed),revision,bed.occupantId==p->m_id,
                         plasma::Vector<3,float>(pos-bed.position).squaredLength()<=9.f,fromFire<=100.f);
    }
    if(!resting) {inactive();return;}
    const int fx=int(fire.position[0]),fy=int(fire.position[1]);
    const bool wet=wollay::wardRaining(m_world.m_generationSeed,m_world.m_day,m_world.m_time,fx,fy);
    const unsigned anchor=wollay::landHash(unsigned(m_world.m_generationSeed)^unsigned(revision),fx,fy);
    auto voice=m_campMusic.advance(ms,true,anchor,weather(wet,ecology::wind(m_world.m_generationSeed,fx,fy,m_world.m_clock)));
    if(voice.weather==Quiet) return;
    const float cameraDistance=std::sqrt(plasma::Vector<3,float>(m_cameraPosition-fire.position).squaredLength());
    if(cameraDistance>=24) return;
    const int id=m_audio->soundId(voice.weather==Rain?"camp-rain-string.wav":"camp-wind-reed.wav");
    if(!id) return;
    float pan=(m_worldViewMatrix*plasma::Vector<3,float>(fire.position))[0]*-.1f;
    m_audio->play(id,voice.gain*(1.f-cameraDistance/24.f)*m_options.musicVolume*.01f,
                  (std::max)(-1.f,(std::min)(1.f,pan)),voice.pitch,false);
}
namespace {
// A fight the traveler can actually see: a living enemy that holds aggro on
// the player, near enough and in the open line of sight.
bool foeInView(World &world,Creature &player)
{
    for(const auto &entry:world.m_creatures) {
        auto *foe=entry.second;
        if(!foe || foe==&player || foe->m_entityData.hp<=0 ||
           foe->m_entityData.hostilityType==HostilityAttackableObject || !foe->m_aggro.count(player.m_id))continue;
        if(world.inRange(player.sightPosition(),foe->sightPosition(),true,28.f))return true;
    }
    return false;
}
}

void GameController::updateFieldMusic(int ms,bool danger)
{
    // Field music is retired entirely (2.2.5). The last remaining theme, the
    // "peril" phrase, still started a streamed .ogg at the first visible enemy
    // of every fight and re-armed after 45 quiet seconds, which in ordinary
    // play meant a tune every few minutes without any musician in sight.
    // Fights keep Alpha's own combat sounds. Any stream left playing from an
    // older build or a mod is stopped here.
    constexpr bool FieldPhrases=false;
    if(!FieldPhrases) {
        m_fieldMusic.reset();
        if(m_audio && m_audio->isMusicPlaying())m_audio->stopMusic();
        return;
    }
    if(!m_player || !m_world.m_hasMarketWard || !m_gameScreen || !m_gameScreen->isVisible() ||
       m_player->m_entityData.hp<=0 || m_options.musicVolume<=0) {
        m_fieldMusic.reset();return;
    }
    if(!m_fieldMusic.listen(ms,m_world.getSeed()) || m_player->m_entityData.currentAbility==AbilitySleep ||
       m_audio->isMusicPlaying())return;
    // Field music scores only a fight the traveler can see, and only once per
    // engagement. Ordinary walking, towns, banks, rain, caves, legends and night
    // skies keep their own ambient sound: a melodic phrase without a visible
    // cause (the former meadow/hearth/water/rain/hollow themes and the
    // rare-sighting "wonder" phrase) read as an arbitrary cue.
    static bool greeted=false;
    static unsigned long long calmFrom=0;
    const unsigned long long nowTick=GetTickCount64();
    if(!danger || !foeInView(m_world,*m_player)) {
        if(!calmFrom)calmFrom=nowTick;
        // Forty-five quiet seconds end the engagement.
        if(greeted && nowTick-calmFrom>=45000ull)greeted=false;
        return;
    }
    calmFrom=0;
    if(greeted)return;
    const auto &p=m_player->m_entityData.position;
    const int x=int(p[0]),y=int(p[1]),z=int(p[2]);
    const auto theme=fieldmusic::Theme::Peril;
    if(!m_fieldMusic.available(theme))return;
    const unsigned region=wollay::landHash(m_world.m_generationSeed,x/2048,y/2048);
    const bool alternate=((unsigned(m_fieldMusic.phrase)+region)&1u)!=0;
    const std::string path=std::string(GetFileAttributesA("nova/content")!=INVALID_FILE_ATTRIBUTES?"nova/content/lantern-vale/music/":"mods/lantern-vale/music/")+fieldmusic::stem(theme)+(alternate?"-b.ogg":"-a.ogg");
    if(m_audio->playMusic(path,"",false)) {
        greeted=true;
        m_fieldMusic.heard(theme,region);
        static const wchar_t *survey=_wgetenv(L"NOVA_FIELD_SURVEY");
        if(survey && *survey) {
            std::ofstream record(std::filesystem::path(std::wstring(survey)+L".field-music.tsv"),std::ios::app);
            record.seekp(0,std::ios::end);
            if(record.tellp()==0)record<<"tick_ms\tworld\tx\ty\tz\ttrack\train\trare\tdanger\n";
            record<<GetTickCount64()<<'\t'<<m_world.getSeed()<<'\t'<<x<<'\t'<<y<<'\t'<<z<<'\t'<<path<<'\t'<<0<<'\t'<<0<<'\t'<<danger<<'\n';
        }
    }
}

// ---------------------------------------------------------------------------------------------
// The adaptive soundtrack (2.2.12). The player, after 2.2.11: an adventure track per biome that, when a
// fight starts, keeps playing but shifts into a more intense version, and further for a boss; its
// own songs for towns of each biome and for the underground floor themes. This replaces 2.2.5's
// silence (above); the retired field and camp phrases stay retired. MusicScore.h holds the rules,
// AdaptiveMusic the stem mixer; this samples the world, four times a second, and cues the mixer
// every frame. 2.2.14: the start and creation screens cue the "menu" chain, and the mixer holds the last
// cue (it no longer fades out when cues stop; an empty track is the explicit silence).
namespace {
const char *const StemNames[3]={"explore","combat","boss"};
float abyssWear=0.f; // 2.2.39: the wear the Abyss puts on the music where the traveler stands (sampled with the context)
const char *biomeWord(int country) {
    switch(country) {
    case night::Desert:return "desert";
    case night::Jungle:return "jungle";
    case night::Cold:return "cold";
    case night::Savanna:return "savanna";
    case night::Dead:return "deadlands";
    case night::Marsh:return "swamp";
    case night::Spore:return "mushroom";
    default:return "meadow";
    }
}
const char *tierWord(wollay::settlement::Tier tier) {
    switch(tier) {
    case wollay::settlement::HamletTier:return "hamlet";
    case wollay::settlement::VillageTier:return "village";
    case wollay::settlement::TownTier:return "town";
    case wollay::settlement::CityTier:return "city";
    default:return "seat";
    }
}
std::string landWord(World &w,int x,int y,Zone *zone,bool loaded) {
    const auto land=wollay::landAt(w.m_generationSeed,x,y,w.m_compactSettlements,w.m_livingGeography);
    if(w.m_livingGeography && w.m_marketTerritories>=7) {
        switch(wollay::wildBiome(land)) {
        case wollay::Frostbloom:return "frostbloom";
        case wollay::Emberpine:return "emberpine";
        default:break;
        }
    }
    float heat,wet,fire;
    if(loaded) {
        Field *column=w.getField(x,y,zone);
        heat=w.terrainTemperature(x,y,zone);wet=w.terrainHumidity(x,y,zone);
        fire=column?column->firelands:w.blendedFirelands(x,y);
    } else {
        heat=w.blendedTemperature(x,y);wet=w.blendedHumidity(x,y);fire=w.blendedFirelands(x,y);
    }
    return biomeWord(night::countryOf(int(land.biome),heat,wet,fire));
}
// Open sea: an ocean region, deep water under the traveler (or under the hull he stands on).
bool atSea(World &w,int x,int y,Zone *zone) {
    // 2.2.12: living worlds have their own seas (SeaCountry.h), so deep water at sea level is enough there.
    if(!zone || (!w.m_livingGeography && w.oceanShare(x,y)<.35f))return false;
    return w.getBlock(x,y,0,zone).blockType()==BlockWater && w.getBlock(x,y,-6,zone).blockType()==BlockWater;
}
// 0: no fight; 1: a hostile creature engaged with the traveler within reach; 2: one of them is a boss
// (Alpha's boss races and tinted creatures, an elite group's leader, a legendary beast, a floor keeper, a
// guild scenario's named boss).
// 2.2.14 (the player: after killing the enemies "it took a while for the music to return to normal"): the
// client never clears m_aggro. A creature keeps the entry from its first exchanged blow until it dies,
// and Alpha's alert (World::onAttack) gives every enemy within 8 blocks of a struck target one too, so
// a foe that gave up, or a bystander that never fought, held the battle music for as long as it stayed
// within 44 blocks. A linked foe (aggro either way, or the opponent of a blow) now counts only while the
// fight is live: within 10 blocks, or its health fell, or the traveler's did, in the last 6 seconds. A
// dead foe drops out at once, so the last kill starts the (3 s) linger at once.
struct Engagement {
    float hp=0.f;
    unsigned long long active=0;
};
void traceScore(const std::string &line);
std::map<long long,Engagement> engagements;
float travelerHp=-1.f;
void forgetEngagements() {engagements.clear();travelerHp=-1.f;}
int threatTo(World &w,Creature &player) {
    // 2.2.15 (the player: "music still slow to transition back after a fight"; measured in game, 2.2.14: last kill
    // -> explore fully back 13.1 s): the pack mates Alpha's alert links to the traveler stood within
    // 10 blocks without fighting, and nearness alone kept the fight live. Now a linked foe counts while
    // blows are exchanged (its health or the traveler's fell) or while it targets the traveler within
    // 12 blocks, for 3 s after the last of these (was 6 s for any linked foe within 10 blocks).
    constexpr unsigned long long LiveMs=3000;
    const unsigned long long now=GetTickCount64();
    const float hp=player.m_entityData.hp;
    const bool hurt=travelerHp>=0.f && hp<travelerHp-.01f;
    travelerHp=hp;
    std::map<long long,Engagement> seen;
    int threat=0;
    for(const auto &entry:w.m_creatures) {
        Creature *foe=entry.second;
        if(!foe || foe==&player || foe->m_entityData.hp<=0)continue;
        const int side=foe->m_entityData.hostilityType;
        if(side==HostilityAttackableObject || side==HostilityPlayer || side==HostilityPet)continue;
        const bool linked=foe->m_aggro.count(player.m_id) || player.m_aggro.count(foe->m_id) ||
                          player.m_opponentId==foe->m_id || foe->m_opponentId==player.m_id;
        if(!linked)continue;
        const float d2=plasma::Vector<3,float>(foe->m_entityData.position-player.m_entityData.position).squaredLength();
        Engagement e;
        auto was=engagements.find(foe->m_id);
        if(was==engagements.end())e.active=now;      // a new link is a blow just exchanged
        else {
            e=was->second;
            if(foe->m_entityData.hp<e.hp-.01f)e.active=now;
        }
        e.hp=foe->m_entityData.hp;
        const bool targets=foe->m_entityData.focusId==player.m_id || foe->m_opponentId==player.m_id;
        if((targets && d2<=12.f*12.f) || (hurt && targets && d2<=44.f*44.f))e.active=now;
        seen[foe->m_id]=e;
        if(d2>44.f*44.f || now-e.active>LiveMs)continue;
        const int tag=foe->m_entityData.questZone[2];
        const bool boss=foe->isBoss() || (foe->m_entityData.appearance.appearanceFlags&(1<<AppearanceFlagTinted)) ||
                        elites::legend(tag) || (elites::elite(tag) && elites::leader(tag)) ||
                        town_depths::townSentinel(tag) || (quests::actor(tag) && quests::roleOf(tag)==quests::Boss);
        threat=(std::max)(threat,boss?2:1);
    }
    // 2.2.15: NOVA_MUSIC_TRACE marks each engaged foe that died (the start of the return to explore).
    for(const auto &was:engagements)
        if(!seen.count(was.first)) {
            auto found=w.m_creatures.find(was.first);
            if(found!=w.m_creatures.end() && found->second && found->second->m_entityData.hp<=0)
                traceScore("kill\t"+std::to_string(was.first));
        }
    engagements.swap(seen);
    return threat;
}
// Patch 765: which music folders hold which stems, read once per world by a worker. Each first question
// about a folder, and each track change's three stems, used to ask the drive on the game thread, and a
// cold drive answered a frame up to half a second late; the scan answers them from memory once it is done
// (until then, and for a name it did not see, the drive is asked as before).
struct MusicScan { std::map<std::string,std::array<bool,3>> folders; };
std::shared_future<std::shared_ptr<const MusicScan>> &musicScan() {
    static std::shared_future<std::shared_ptr<const MusicScan>> scan;
    return scan;
}
std::string musicKey(std::string folder) {
    for(char &c:folder) { if(c=='\\') c='/'; else if(c>='A' && c<='Z') c=char(c-'A'+'a'); }
    return folder;
}
void startMusicScan() {
    auto &running=musicScan(); // one still running is kept (dropping it would wait for it here)
    if(running.valid() && running.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return;
    try {
        musicScan()=std::async(std::launch::async,[] {
            auto scan=std::make_shared<MusicScan>();
            std::error_code error;
            const auto root=nova::asset("music");
            for(std::filesystem::recursive_directory_iterator it(root,error),end;!error && it!=end;it.increment(error)) {
                std::error_code each;
                if(!it->is_directory(each)) continue;
                std::array<bool,3> stems{};
                for(int s=0;s<3;++s) stems[size_t(s)]=std::filesystem::is_regular_file(it->path()/(std::string(StemNames[s])+".ogg"),each);
                const auto name=std::filesystem::relative(it->path(),root,each).generic_string();
                if(!each && !name.empty()) scan->folders[musicKey(name)]=stems;
            }
            return std::shared_ptr<const MusicScan>(scan);
        }).share();
    } catch(...) { musicScan()=std::shared_future<std::shared_ptr<const MusicScan>>(); }
}
const std::array<bool,3> *scannedStems(const std::string &folder) {
    auto &scan=musicScan();
    if(!scan.valid() || scan.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return nullptr;
    const auto &done=scan.get();
    if(!done) return nullptr;
    auto found=done->folders.find(musicKey(folder));
    return found==done->folders.end()?nullptr:&found->second;
}
bool musicFile(std::map<std::string,bool> &cache,const std::string &folder) {
    auto found=cache.find(folder);
    if(found!=cache.end())return found->second;
    if(const auto *stems=scannedStems(folder)) return cache[folder]=(*stems)[0];
    std::error_code error;
    const bool there=std::filesystem::is_regular_file(nova::asset("music/"+folder+"/explore.ogg"),error);
    cache[folder]=there;
    return there;
}
// Register the regional day/night arrangements at ordinary town and
// overworld precedence. Explicit contexts (including silence), tier-specific
// town music, guild halls, capitals, deep floors and camps keep their order.
void regionalMusic(soundtrack::Manifest &score) {
    struct RegionMusic { const char *name,*climate; };
    constexpr RegionMusic regions[]={{"frostbloom","cold"},{"emberpine","savanna"}};
    for(const auto &region:regions)for(bool night:{false,true}) {
        const std::string suffix=night?"/night":"";
        for(const std::string prefix:{"guild/","camp/"}) {
            auto source=score.contexts.find(prefix+region.climate+suffix);
            if(source!=score.contexts.end())
                score.contexts.emplace(prefix+region.name+suffix,source->second);
        }
        for(const std::string prefix:{"overworld/","town/"}) {
            const auto key=prefix+region.name+suffix;
            if(score.contexts.count(key))continue;
            const auto base=prefix+region.climate+suffix;
            const auto source=score.contexts.find(base);
            if(source!=score.contexts.end() && source->second.empty())continue;
            const auto id=std::string("vg/")+region.name+(prefix=="town/"?"-town":"")+(night?"-night":"");
            score.tracks.emplace(id,score.track(source==score.contexts.end()?base:source->second.front()));
            score.contexts[key]={id};
        }
    }
}
const char *regionalBattle(const std::string &name,int intensity) {
    if(intensity!=soundtrack::Combat)return nullptr;
    if(name=="vg/frostbloom" || name=="vg/frostbloom-town")return "vg/frostbloom-fight";
    if(name=="vg/frostbloom-night" || name=="vg/frostbloom-town-night")return "vg/frostbloom-fight-night";
    if(name=="vg/emberpine" || name=="vg/emberpine-town")return "vg/emberpine-fight";
    if(name=="vg/emberpine-night" || name=="vg/emberpine-town-night")return "vg/emberpine-fight-night";
    return nullptr;
}
bool regionalRecording(const std::string &name) {
    return regionalBattle(name,soundtrack::Combat)!=nullptr;
}
// The native pair loops combat and boss on a single clock. Each new fight
// recording has its own length, so crossfade it as one full-length deck.
// The mixer remembers the outgoing music's position so a town tune can
// resume after the fight. A boss still uses the native boss stem or
// the named encounter's own score, with neither recording cut or padded.
AdaptiveMusic::Track regionalBattleTrack(const char *id,const std::wstring &path,float gain) {
    AdaptiveMusic::Track track;
    track.id=id;
    track.stems[0]=path;
    track.gain=gain;
    track.lockstep=1;
    return track;
}
// Cache results, including misses, only as long as this world's manifest.
// Encounter selection runs each frame; resolving the audio path must not.
std::map<std::string,std::wstring> &cuePaths() {
    static std::map<std::string,std::wstring> paths;
    return paths;
}
const std::wstring &recording(const std::string &name) {
    auto slot=cuePaths().try_emplace(name);
    auto &cached=slot.first->second;
    if(!slot.second)return cached;
    const std::filesystem::path file(name+".ogg");
    std::error_code ec;
    for(const auto &path:{nova::asset(file),
            std::filesystem::path("nova/content/lantern-vale/assets")/file,
            std::filesystem::path("mods/lantern-vale/assets")/file})
        if(std::filesystem::is_regular_file(path,ec)){cached=path.wstring();break;}
    return cached;
}
void traceScore(const std::string &line) {
    static const wchar_t *path=_wgetenv(L"NOVA_MUSIC_TRACE");
    if(!path || !*path)return;
    std::ofstream out(std::filesystem::path(path),std::ios::app);
    out<<GetTickCount64()<<'\t'<<line<<'\n';
}
}

// The track for a context: the first key of its fallback chain that the manifest names (a manifest
// entry with an empty list is a deliberate silence) or that has a folder of its own. A key listing
// several tracks plays the next on each new visit; the track already playing is kept when it is one
// of the key's tracks (a day/night or border change that lands on the same music does not reshuffle).
std::string GameController::scoreTrack(const soundtrack::Context &context)
{
    for(const auto &key:soundtrack::candidates(context)) {
        auto listed=m_score.manifest.contexts.find(key);
        if(listed!=m_score.manifest.contexts.end()) {
            if(listed->second.empty())return std::string();
            std::vector<std::string> ready;
            for(const auto &name:listed->second)
                if(musicFile(m_score.folders,m_score.manifest.track(name).folder) ||
                   (regionalRecording(name) && !recording(name).empty()))ready.push_back(name);
            if(ready.empty())continue;
            if(std::find(ready.begin(),ready.end(),m_score.track)!=ready.end())return m_score.track;
            int &visit=m_score.visits[key];
            return ready[size_t(visit++)%ready.size()];
        }
        if(musicFile(m_score.folders,key))return key;
    }
    return std::string();
}

void GameController::updateScore(int ms)
{
    AdaptiveMusic *mixer=m_audio?m_audio->adaptiveMusic():nullptr;
    if(!mixer)return;
    // 2.2.14: the mixer holds the last cue until it gets another (it no longer fades out when cues stop),
    // so every state below sends one. While a world loads or the field is not yet presented, the cue
    // already playing is held, so nothing fades or restarts across the wait.
    static AdaptiveMusic::Cue held;
    static bool haveHeld=false;
    const bool waiting=m_waitNode->isVisible() || worldChangePending() ||
                       (m_connected && m_player && !m_fieldPresented.load());
    if(waiting) {
        if(haveHeld) {
            held.volume=(std::max)(0.f,(std::min)(1.f,m_options.musicVolume*.01f));
            mixer->cue(held);
        }
        return;
    }
    // The manifest is read on each new world (the menu's backdrop world too), so a composer's new files
    // are heard on the next load.
    if(!m_score.loaded || m_score.seed!=m_world.getSeed()) {
        m_score.loaded=true;m_score.seed=m_world.getSeed();
        m_score.manifest=soundtrack::Manifest();m_score.folders.clear();m_score.visits.clear();
        m_score.selector.reset();m_score.heat.reset();m_score.track.clear();m_score.cued=AdaptiveMusic::Track();
        m_score.sampled={};m_score.poll=0;m_score.threat=0;
        forgetEngagements();
        cuePaths().clear();
        startMusicScan(); // patch 765
        std::ifstream file(nova::asset("music/manifest.json"),std::ios::binary);
        if(file) {
            const std::string text((std::istreambuf_iterator<char>(file)),std::istreambuf_iterator<char>());
            std::string error;
            if(!m_score.manifest.parse(text,error)) {
                m_score.manifest=soundtrack::Manifest();
                OutputDebugStringA(("[nova music] music/manifest.json: "+error+"\n").c_str());
                traceScore("manifest\t"+error);
            }
        }
        regionalMusic(m_score.manifest);
    }
    // The cued track's resolved stems.
    auto resolve=[&](int intensity=soundtrack::Explore) {
        if(m_score.track.empty()) return AdaptiveMusic::Track();
        const auto info=m_score.manifest.track(m_score.track);
        if(const auto *fight=regionalBattle(m_score.track,intensity)) {
            const auto &path=recording(fight);
            if(!path.empty()) {
                if(m_score.cued.id!=fight) {
                    m_score.cued=regionalBattleTrack(fight,path,info.gain);
                    traceScore(std::string("track\tregional combat\t")+fight);
                }
                return m_score.cued;
            }
        }
        const bool regional=regionalRecording(m_score.track);
        const auto &id=regional?m_score.track:info.folder;
        if(m_score.cued.id!=id) {
            AdaptiveMusic::Track t;
            t.id=id;
            const auto *scanned=scannedStems(info.folder); // patch 765: known without asking the drive
            for(int s=0;s<3;++s) {
                const auto file=nova::asset("music/"+info.folder+"/"+StemNames[s]+".ogg");
                std::error_code error;
                if(scanned?(*scanned)[size_t(s)]:std::filesystem::is_regular_file(file,error))t.stems[s]=file.wstring();
            }
            const soundtrack::Clock *clocks[2]={&info.explore,&info.battle};
            for(int g=0;g<2;++g) {
                t.timing[g].bpm=clocks[g]->bpm;t.timing[g].beatsPerBar=clocks[g]->beatsPerBar;t.timing[g].firstBeat=clocks[g]->firstBeat;
                t.timing[g].loopStart=clocks[g]->loopStart;t.timing[g].loopEnd=clocks[g]->loopEnd;
            }
            t.lockstep=info.lockstep;t.gain=info.gain;t.sync=info.sync;
            if(regional) {
                auto theme=recording(id);
                if(theme.empty())traceScore("missing\tregion\t"+id);
                else {
                    t.stems[0]=std::move(theme);
                    t.timing[0]={};
                    t.lockstep=0;
                    t.sync.clear();
                }
            }
            m_score.cued=t;
        }
        return m_score.cued;
    };
    auto send=[&](AdaptiveMusic::Cue &cue) {
        cue.fadeUp=m_score.manifest.fadeUp;cue.fadeDown=m_score.manifest.fadeDown;cue.battleReturn=m_score.manifest.battleReturn;
        cue.crossfade=m_score.manifest.crossfade;
        if(const auto *fight=regionalBattle(m_score.track,soundtrack::Combat)) {
            if(cue.track.id==fight) {
                // Intensity affects both decks. Leave the outgoing regional
                // tune on its first stem while the complete fight cue fades in.
                cue.intensity=soundtrack::Explore;
                cue.crossfade=cue.fadeUp;
            } else if(haveHeld && held.track.id==fight)cue.crossfade=cue.battleReturn;
        }
        mixer->cue(cue);
        held=cue;haveHeld=true;
    };
    // 2.2.14 (the player: "music doesn't play during character or world creation"): the title screen (its
    // backdrop world), the character and world lists and both creation screens play the "menu" chain
    // (menu -> overworld/meadow -> overworld) without a break between them. A world's first frame starts
    // its own selection afresh and crossfades from it.
    const bool menu=!m_player || !m_gameScreen->isVisible() || m_startScreen->isVisible() ||
                    m_characterListScreen->isVisible() || m_characterCreationScreen->isVisible() ||
                    m_worldListScreen->isVisible() || m_worldCreationScreen->isVisible() || m_connectScreen->isVisible() ||
                    (m_world.getName().empty() && !m_connected);
    // An encounter may temporarily replace the field score. A traveler
    // exploring the ruins or a distant party member keeps normal music.
    const char *encounter=nullptr;
    if(!menu && (m_world.m_vigil||m_world.m_wick)) {
        const auto *listener=m_world.m_vigil?vigil::watchTarget(*this):nullptr;
        if(!listener)listener=m_player;
        // Both scores reject out-of-district listeners. A world can carry
        // either ledger without changing its ordinary overworld music.
        if(m_world.m_vigil)encounter=vigil::music(m_world,*listener);
        if(!encounter&&m_world.m_wick)encounter=wick::music(m_world,*listener);
    }
    std::string id;
    const std::wstring *encounterStem=nullptr;
    if(encounter && *encounter) {
        id=std::string("vg/")+encounter;
        encounterStem=&recording(id);
        if(encounterStem->empty())encounterStem=&recording("vg/bronze");
    }
    // A partial asset install keeps the current town or combat arrangement.
    const bool wickField=!menu&&m_world.m_wick&&wick::standalone();
    if(wickField&&(!encounterStem||encounterStem->empty())) {
        // Preserve the original valley's quiet exploration. The same
        // districts in an ordinary world keep the host biome's score.
        if(m_score.track!="vg/") {
            m_score.selector.reset();m_score.heat.reset();m_score.sampled={};
            m_score.poll=0;m_score.threat=0;forgetEngagements();
            m_score.track="vg/";m_score.cued=AdaptiveMusic::Track();
            traceScore("track\twick\t(silence)");
        }
        AdaptiveMusic::Cue quiet;
        quiet.crossfade=.55f;
        quiet.volume=std::clamp(m_options.musicVolume*.01f,0.f,1.f);
        mixer->cue(quiet);held=quiet;haveHeld=true;
        return;
    }
    if(encounterStem && !encounterStem->empty()) {
        if(m_score.track!=id || m_score.cued.id!=id) {
            // Force an immediate field resample after victory or withdrawal,
            // even when the pre-fight biome and post-fight biome are the same.
            m_score.selector.reset();m_score.heat.reset();m_score.sampled={};
            m_score.poll=0;m_score.threat=0;
            forgetEngagements();
            m_score.track=id;
            m_score.cued=AdaptiveMusic::Track();
            m_score.cued.id=id;
            if(recording(id).empty())traceScore("missing\tvigil\t"+id);
            m_score.cued.stems[0]=*encounterStem;
            traceScore("track\tvigil\t"+id);
        }
        AdaptiveMusic::Cue cue;
        cue.crossfade=.55f;
        float volume=std::clamp(m_options.musicVolume*.01f,0.f,1.f);
        if(m_gameMenuOpen || m_mapOpen)volume*=m_score.manifest.menuGain;
        cue.volume=volume;
        cue.track=m_score.cued;
        mixer->cue(cue);held=cue;haveHeld=true;
        return;
    }
    if(menu) {
        soundtrack::Context c;
        c.kind=soundtrack::Menu;
        const std::string track=scoreTrack(c);
        if(track!=m_score.track) {
            m_score.track=track;
            traceScore("track\tmenu\t"+(track.empty()?std::string("(silence)"):track));
        }
        if(m_score.selector.started){m_score.selector.reset();m_score.heat.reset();m_score.threat=0;forgetEngagements();}
        m_score.sampled=soundtrack::Context();m_score.poll=0;
        AdaptiveMusic::Cue cue;
        cue.track=resolve();
        cue.intensity=soundtrack::Explore;
        cue.volume=(std::max)(0.f,(std::min)(1.f,m_options.musicVolume*.01f));
        send(cue);
        return;
    }
    auto &p=*m_player;
    const auto &pos=p.m_entityData.position;
    m_score.poll-=ms;
    if(m_score.poll<=0) {
        m_score.poll=250;
        m_score.threat=p.m_entityData.hp>0?threatTo(m_world,p):0;
        const int x=int(pos[0]),y=int(pos[1]),z=int(std::floor(double(pos[2].raw)/65536.));
        Zone *zone=m_world.zone(x/BlocksPerZone,y/BlocksPerZone);
        soundtrack::Context c;
        const int hour=int(m_world.getTime()/World::MillisecondsPerHour)%24;
        const bool townStair=town_depths::onTownStair(m_world,pos);
        bool below=false;
        abyssWear=0.f;
        if(m_world.m_livingGeography) {
            int look=-1,tier=0;
            if(zone && town_depths::inScarChamber(zone,pos)) {
                c.kind=soundtrack::Deep;c.scar=true;below=true;
                // 2.2.39: below the Hush the score wears thin with the layer and with the traveler's weight.
                const std::int64_t landing=zone->m_scarBasin>0?(zone->m_scarInstance?zone->m_scarInstance:zone->m_scarBasin):0;
                if(wollay::abyss::world(m_world) && landing>=wollay::abyss::Start)
                    abyssWear=wollay::abyss::musicDecay(wollay::abyss::layerOf(landing),wollay::abyss::viewStage());
            } else if(endless_tower::floorMusic(m_world,pos,look,tier)) {
                // 2.2.40: an Endless Tower floor plays its biome's deep theme (EndlessTower.h).
                c.kind=soundtrack::Deep;c.deepTier=tier;below=true;
                if(look>=0)c.theme=soundtrack::slug(deep_floors::themes[look].name);
            } else if(!townStair && town_depths::floorMusic(m_world,pos,look,tier)) {
                c.kind=soundtrack::Deep;c.deepTier=tier;below=true;
                if(look>=0)c.theme=soundtrack::slug(deep_floors::themes[look].name);
            }
        }
        if(!below) {
            c.kind=soundtrack::Overworld;
            c.night=hour>=20 || hour<5;
            c.biome=atSea(m_world,x,y,zone)?"ocean":landWord(m_world,x,y,zone,zone!=nullptr);
            // A town: a settlement record's walls (with a wider margin to leave than to enter).
            const bool wasTown=m_score.sampled.kind==soundtrack::Town;
            const int rx=x/BlocksPerSceneryRecord,ry=y/BlocksPerSceneryRecord;
            for(int dy=-1;dy<=1 && c.kind==soundtrack::Overworld;++dy)for(int dx=-1;dx<=1 && c.kind==soundtrack::Overworld;++dx) {
                Region::Record *r=m_world.getRecord(rx+dx,ry+dy);
                if(!r || r->kind!=Region::Record::SceneryCity)continue;
                const int cx=int(r->center[0]),cy=int(r->center[1]);
                const auto plan=wollay::townPlan(r->seed,cx,cy,r->radius,m_world.m_livingGeography);
                const int reach=plan.extent+(wasTown?40:12);
                if((std::max)(std::abs(x-cx),std::abs(y-cy))>reach)continue;
                // 2.2.14 (the player: "in the dungeon it still plays the happy village music"): the town's
                // footprint reaches straight down over its floors and the town test has no height. A
                // traveler more than 24 blocks under the town's grade is below, never in the town: on the
                // floor whose slab is nearest (an open shaft over him, or a column not loaded yet, leaves
                // the floor test above on the surface), else on the first tier.
                if(m_world.m_livingGeography && zone && zone->m_depthTownX==cx && zone->m_depthTownY==cy &&
                   !townStair && z<zone->m_depthGrade-24) {
                    int look=-1,tier=0;
                    c=soundtrack::Context();
                    c.kind=soundtrack::Deep;below=true;
                    if(town_depths::floorMusicBelow(m_world,pos,look,tier)) {
                        c.deepTier=tier;
                        if(look>=0)c.theme=soundtrack::slug(deep_floors::themes[look].name);
                    }
                    break;
                }
                c.kind=soundtrack::Town;
                wollay::settlement::Tier tier=wollay::settlement::tierOf(plan);
                if(!wollay::settlement::tiered(plan))
                    tier=plan.size==wollay::Village?wollay::settlement::VillageTier:plan.size==wollay::TradingVillage?
                         wollay::settlement::TownTier:plan.size==wollay::City?wollay::settlement::CityTier:wollay::settlement::SeatTier;
                c.tier=tierWord(tier);
                c.biome=landWord(m_world,cx,cy,m_world.zone(cx/BlocksPerZone,cy/BlocksPerZone),false);
                // Patch 739: a grand capital's own music, and the palace's on the castle grounds (the citadel's
                // precinct, with a wider margin to leave than to enter).
                if(wollay::grandCapital(plan)) {
                    c.capital=true;
                    const auto column=wollay::streetAt(plan,x,y);
                    const auto yard=wollay::grandPrecinct(wollay::PrecinctCitadel);
                    const int margin=m_score.sampled.castle?10:-2;
                    c.castle=column.u>=yard.u0-margin && column.u<=yard.u1+margin && column.v>=yard.v0-margin && column.v<=yard.v1+margin;
                }
            }
            if(!below) {
                if(c.kind!=soundtrack::Town && m_world.m_livingGeography && wollay::crownCivicGround(x,y)) {
                    c.kind=soundtrack::Town;c.tier="seat";
                }
                c.interior=m_world.m_livingGeography && wollay::underRoof(m_world,x,y,z);
                // 2.2.226: under the Adventurers' Guild hall's roof, the hall's own music (MusicScore.h guild).
                if(c.kind==soundtrack::Town && c.interior) {
                    for(int dy=-1;dy<=1 && !c.guild;++dy)for(int dx=-1;dx<=1 && !c.guild;++dx) {
                        Region::Record *r=m_world.getRecord(rx+dx,ry+dy);
                        if(!r || r->kind!=Region::Record::SceneryCity)continue;
                        const auto plan=wollay::townPlan(r->seed,int(r->center[0]),int(r->center[1]),r->radius,true);
                        if(!wollay::organic::active(plan))continue;
                        const auto column=wollay::streetAt(plan,x,y);
                        c.guild=wollay::guildHallColumn(plan,column.u,column.v,0);
                    }
                }
                if(c.castle)c.interior=false; // the palace's band is as loud in the throne room as in the yard
            }
        }
        // 2.2.39 (ancients): inside an old people's opened hall, or under a delving hall's roof, the deep
        // music plays under that people's theme (AncientLayers.h: deep/theme/ancient-*, else deep/tier0).
        if(c.kind==soundtrack::Overworld && m_world.m_livingGeography) {
            std::string theme;
            if(ancients::music(m_world,pos,theme)) {c=soundtrack::Context();c.kind=soundtrack::Deep;c.theme=theme;}
        }
        // 2.2.39 (campfire rest): seated by a campfire with no fight on, the land's music gives way to the
        // camp context (CampfireRest.h); the selector's town-change hold keeps a brief sit from flickering it.
        if(c.kind==soundtrack::Overworld && campfire::seated() && m_score.threat==0)c.kind=soundtrack::Camp;
        m_score.sampled=c;
    }
    const int level=m_score.heat.update(ms,m_score.threat,int(m_score.manifest.linger*1000.f));
    soundtrack::Context choice=m_score.sampled;
    choice.interior=false;
    if(m_score.selector.update(ms,choice,level>soundtrack::Explore)) {
        const std::string track=scoreTrack(m_score.selector.current);
        if(track!=m_score.track) {
            m_score.track=track;
            const auto keys=soundtrack::candidates(m_score.selector.current);
            traceScore("track\t"+(keys.empty()?std::string("-"):keys.front())+'\t'+(track.empty()?std::string("(silence)"):track));
        }
    }
    static int tracedLevel=-1;
    if(level!=tracedLevel){tracedLevel=level;traceScore("intensity\t"+std::string(StemNames[level]));}

    AdaptiveMusic::Cue cue;
    cue.track=resolve(level);
    cue.intensity=level;
    float duck=1.f;
    if(m_gameMenuOpen || m_mapOpen)duck=(std::min)(duck,m_score.manifest.menuGain);
    if(m_score.sampled.interior)duck=(std::min)(duck,m_score.manifest.interiorGain);
    if(p.m_entityData.currentAbility==AbilitySleep)duck=(std::min)(duck,.6f);
    // 2.2.39: without a camp arrangement of its own (a manifest "camp..." context), the land's track plays on
    // by the fire, softer.
    if(m_score.selector.current.kind==soundtrack::Camp) {
        static std::string checked;static bool arranged=false;
        if(checked!=m_score.track) {
            checked=m_score.track;arranged=m_score.track.compare(0,4,"camp")==0;
            for(const auto &entry:m_score.manifest.contexts)
                if(entry.first.compare(0,4,"camp")==0 &&
                   std::find(entry.second.begin(),entry.second.end(),m_score.track)!=entry.second.end())arranged=true;
        }
        if(!arranged)duck=(std::min)(duck,.55f);
    }
    cue.volume=(std::max)(0.f,(std::min)(1.f,m_options.musicVolume*.01f))*duck;
    cue.decay=abyssWear;
    send(cue);
}

}


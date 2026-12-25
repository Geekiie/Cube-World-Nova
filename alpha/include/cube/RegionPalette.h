#pragma once
// Regional light character for the open country and the town depths. The
// renderer grades Alpha's climate sky (World::lighting) toward a palette for
// the land family under the traveler: frosted highland, dunes, jungle, coast,
// woodland and the Nova lands. Each land cell also has a quiet mood of
// its own (golden, silver, misted or rose) and about one land in 40 is a fey
// country with a teal-violet night. The values are multipliers near 1 and
// small offsets: an ordinary meadow keeps Alpha's sky exactly. The land
// cells blend through the same warped borders and 384-block shoulders as the
// ash country, so a traveler never crosses a hard colour seam.
// Everything here is a pure function of the world seed and position; only
// the client's render reads it.
#include "cube/WollayLands.h"
#include <algorithm>
#include <cmath>

namespace cube::palette {
enum Family { Meadow, Woodland, Frost, Dunes, Jungle, Coast, Savanna, Marsh, Mushroom, Ash, BloomVale, PineReach, FamilyCount };
enum Mood { Plain, Golden, Silver, Misted, Rose, Fey };

// All fields are floats so the blend can treat an Air as a flat array.
struct Air {
    float sky[3];     // day multiplier on the three sky colours
    float horizon[3]; // day offset on the low sky
    float dusk[3];    // offset at sunset (a cooler copy at sunrise)
    float night[3];   // night multiplier on the sky, luminance kept
    float front[3];   // sun and moon light
    float back[3];    // bounce from the far side
    float fog[3];     // fog and the terrain's ambient
    float moon[3];    // diffuse night sky return
    float grade[3];   // material grade on everything drawn
    float haze;       // view-distance multiplier, at most 1
    float flora;      // share of open-air flowers that glow at night
    float motes;      // ambient mote rate
};
constexpr int AirFloats=sizeof(Air)/sizeof(float);
static_assert(sizeof(Air)==AirFloats*sizeof(float),"Air must stay a flat float record");

constexpr Air identity() {
    return {{1,1,1},{0,0,0},{0,0,0},{1,1,1},{1,1,1},{1,1,1},{1,1,1},{1,1,1},{1,1,1},1.f,0.f,0.f};
}
inline const Air &family(int f) {
    static const Air table[FamilyCount]={
        // Meadow: Alpha's own sky with a slightly warmer evening.
        {{1,1,1},{0,0,0},{.05f,.02f,-.01f},{1,1,1},{1,1,1},{1,1,1},{1,1,1},{1,1,1},{1,1,1},1.f,0.f,0.f},
        // Woodland: green bounce under the leaves, a little closer haze.
        {{.97f,1.f,.98f},{-.02f,.02f,0},{.04f,.03f,0},{.97f,1.03f,1.f},{.98f,1.f,.95f},{.95f,1.03f,.97f},
         {.94f,1.02f,.95f},{.95f,1.05f,1.f},{.98f,1.01f,.97f},.95f,.015f,.15f},
        // Frost: crisp blue air, violet alpenglow and a brighter snow night.
        {{.94f,1.f,1.06f},{.04f,.05f,.07f},{.06f,0,.06f},{.95f,1.f,1.10f},{.98f,1.f,1.05f},{.94f,.99f,1.08f},
         {.96f,1.f,1.07f},{.97f,1.04f,1.14f},{.98f,.99f,1.03f},.97f,0.f,.45f},
        // Dunes: bleached sky, amber haze and long copper sunsets.
        {{1.05f,1.f,.90f},{.05f,.03f,-.03f},{.12f,.04f,-.04f},{1.03f,.99f,.96f},{1.04f,1.f,.90f},{1.05f,.98f,.88f},
         {1.08f,1.f,.86f},{1.08f,1.f,.90f},{1.03f,1.f,.95f},1.f,0.f,.30f},
        // Jungle: humid teal air, green bounce, close haze and glowing undergrowth.
        {{.96f,1.02f,.97f},{-.02f,.04f,.02f},{.06f,.05f,-.02f},{.95f,1.05f,1.f},{.97f,1.02f,.94f},{.92f,1.06f,.98f},
         {.90f,1.04f,.96f},{.92f,1.08f,1.f},{.97f,1.02f,.97f},.88f,.06f,.35f},
        // Coast: salt-white horizon and a silver moon on the water.
        {{.98f,1.f,1.03f},{.03f,.05f,.06f},{.08f,.03f,.02f},{1.f,1.f,1.04f},{1.02f,1.02f,1.f},{.97f,1.01f,1.05f},
         {.98f,1.03f,1.06f},{1.f,1.02f,1.06f},{1.f,1.f,1.01f},1.f,0.f,.45f},
        // Savanna: gold grass light and the longest orange evenings.
        {{1.04f,1.f,.92f},{.06f,.04f,-.02f},{.14f,.05f,-.03f},{1.02f,.98f,1.f},{1.05f,1.f,.90f},{1.03f,.99f,.90f},
         {1.07f,1.01f,.88f},{1.05f,1.f,.94f},{1.03f,1.01f,.94f},.97f,0.f,.35f},
        // Marsh: olive murk, thick fog and a greenish moon over the reeds.
        {{.93f,.99f,.90f},{-.02f,.03f,-.03f},{.04f,.05f,-.02f},{.92f,1.06f,.96f},{.92f,.98f,.86f},{.88f,1.02f,.86f},
         {.86f,1.f,.82f},{.90f,1.08f,.95f},{.95f,1.f,.92f},.80f,.10f,.50f},
        // Mushroom woods: violet-teal sky, magenta dusk and luminous caps at night.
        {{1.f,.96f,1.06f},{.03f,-.01f,.05f},{.08f,-.01f,.10f},{1.06f,.94f,1.12f},{1.f,.96f,1.04f},{1.04f,.94f,1.08f},
         {1.03f,.92f,1.08f},{1.06f,.92f,1.12f},{1.f,.97f,1.03f},.86f,.20f,.80f},
        // Ash: the ash-country branch of render owns this sky; only drifting flakes here.
        {{1,1,1},{0,0,0},{0,0,0},{1,1,1},{1,1,1},{1,1,1},{1,1,1},{1,1,1},{1,1,1},1.f,0.f,.25f},
        // Frostbloom: pink light on high snow, blue shadows and soft fog
        // returning a little moonlight underneath the frosted boughs.
        {{.94f,.99f,1.07f},{.05f,.06f,.11f},{.12f,.025f,.09f},{.92f,1.01f,1.14f},
         {1.02f,.98f,1.04f},{.88f,1.f,1.13f},{.96f,1.f,1.09f},{.98f,1.08f,1.18f},{.98f,.99f,1.045f},.90f,.07f,.82f},
        // Emberpine: honey-coloured rim, warm soil and blue-green shade.
        {{1.015f,.98f,.95f},{.085f,.025f,-.025f},{.15f,.035f,-.025f},{.97f,.985f,1.075f},
         {1.07f,.99f,.91f},{.96f,.97f,1.015f},{1.07f,.965f,.92f},{1.035f,.97f,1.015f},{1.035f,.99f,.955f},.92f,.04f,.68f},
    };
    return table[(std::max)(0,(std::min)(FamilyCount-1,f))];
}
// The colour of a glowing flower or of a drifting mote, by family.
struct Tone { float r,g,b; };
inline Tone floraTone(int f,unsigned pick) {
    switch(f) {
    case Mushroom: return (pick&1)?Tone{.78f,.52f,1.f}:Tone{.42f,.95f,.92f};
    case BloomVale: return pick&1?Tone{.62f,.89f,1.f}:Tone{.98f,.72f,.88f};
    case PineReach: return pick&1?Tone{1.f,.61f,.26f}:Tone{1.f,.86f,.46f};
    case Marsh: return {.62f,.98f,.66f};
    case Jungle: return (pick&1)?Tone{.48f,1.f,.78f}:Tone{.92f,.98f,.52f};
    default: return {.60f,.95f,.82f};
    }
}

inline Mood mood(unsigned key) {
    if((key>>24)%40u==23u)return Fey;
    switch((key>>27)&7u) {
    case 4: return Golden;
    case 5: return Silver;
    case 6: return Misted;
    case 7: return Rose;
    default: return Plain;
    }
}
inline void scale3(float *v,float a,float b,float c,float k) {
    v[0]*=1.f+(a-1.f)*k;v[1]*=1.f+(b-1.f)*k;v[2]*=1.f+(c-1.f)*k;
}
inline void add3(float *v,float a,float b,float c,float k) { v[0]+=a*k;v[1]+=b*k;v[2]+=c*k; }
inline Air moodAir(Air a,Mood m,float k) {
    switch(m) {
    case Golden:
        add3(a.dusk,.05f,.02f,-.01f,k);scale3(a.grade,1.015f,1.f,.98f,k);scale3(a.front,1.02f,1.f,.97f,k);break;
    case Silver:
        scale3(a.sky,.97f,1.f,1.04f,k);scale3(a.fog,.97f,1.f,1.04f,k);
        scale3(a.moon,1.03f,1.04f,1.07f,k);scale3(a.grade,.99f,1.f,1.015f,k);break;
    case Misted:
        a.haze*=1.f-.10f*k;add3(a.horizon,.03f,.03f,.03f,k);break;
    case Rose:
        add3(a.dusk,.06f,-.01f,.04f,k);scale3(a.night,1.03f,.98f,1.04f,k);break;
    case Fey:
        scale3(a.night,.98f,1.04f,1.12f,k);add3(a.dusk,.03f,-.02f,.08f,k);scale3(a.back,.98f,1.02f,1.06f,k);
        scale3(a.moon,.96f,1.06f,1.10f,k);a.flora+=.08f*k;a.motes+=.5f*k;break;
    default: break;
    }
    return a;
}

// Climate shares from Alpha's own fields at a position: the remainder is meadow.
struct Climate { float temperature,humidity,ocean,fire; };
inline void climateShares(const Climate &c,float share[FamilyCount]) {
    for(int i=0;i<FamilyCount;++i)share[i]=0.f;
    auto clamp01=[](float v){return (std::max)(0.f,(std::min)(1.f,v));};
    auto smooth=[&](float v){v=clamp01(v);return v*v*(3.f-2.f*v);};
    const float frost=smooth((.30f-c.temperature)/.18f);
    float dunes=0.f,jungle=0.f;
    if(c.temperature>.6f && c.humidity<.4f)dunes=clamp01(1.6f*(1.f-c.humidity/.4f)*((c.temperature-.6f)/.4f));
    if(c.temperature>.3f && c.humidity>.6f)
        jungle=clamp01(1.5f*(std::min)(1.f,(c.temperature-.3f)/.7f*4.f)*((c.humidity-.6f)/.4f)*(1.f-c.ocean));
    const float coast=clamp01(.8f*c.ocean)*(1.f-frost);
    const float wood=smooth((c.humidity-.45f)/.2f)*(1.f-jungle)*(1.f-frost)*(1.f-coast);
    share[Frost]=frost;share[Dunes]=dunes*(1.f-frost);share[Jungle]=jungle*(1.f-frost);
    share[Coast]=coast;share[Woodland]=wood;
    float total=0.f;
    for(int i=Woodland;i<=Coast;++i)total+=share[i];
    if(total>1.f)for(int i=Woodland;i<=Coast;++i)share[i]/=total;
    // Alpha's red fire-land sky stays its own.
    const float keep=1.f-clamp01(c.fire);
    total=0.f;
    for(int i=Woodland;i<=Coast;++i){share[i]*=keep;total+=share[i];}
    share[Meadow]=1.f-total;
}

// The four land cells around a position and their weights, using the same
// warp and shoulder as wollay::ashHorizon.
struct Cells { wollay::Land land[4]; float weight[4]; int count; };
inline Cells cellsAt(int seed,int x,int y,bool compact,bool living) {
    Cells out{};
    out.land[0]=wollay::landAt(seed,x,y,compact,living);out.weight[0]=1.f;out.count=1;
    if(out.land[0].organic) {
        // Revision 7: the countries mixed at this column (BiomeCountries.inl), over the same
        // 384-block shoulder; each keeps its own biome and key (its mood).
        const wollay::Land here=out.land[0];
        float w[3];
        wollay::countryWeights(here,384.f,w);
        out.count=0;
        for(int i=0;i<here.mixCount;++i) {
            if(w[i]<=0.f)continue;
            wollay::Land l=here;
            l.biome=here.mixBiome[i];l.key=here.mixKey[i];l.country=here.mixKey[i];
            l.mixWild[0]=here.mixWild[i];
            out.land[out.count]=l;out.weight[out.count++]=w[i];
        }
        if(!out.count){out.land[0]=here;out.land[0].key=here.country;out.weight[0]=1.f;out.count=1;}
        return out;
    }
    if(!living || out.land[0].boundary>=384)return out;
    constexpr int width=BlocksPerSceneryRecord;
    const auto &here=out.land[0];
    const int u=x+wollay::wave(unsigned(y/4)+unsigned(seed))/2-here.x*width;
    const int v=y+wollay::wave(unsigned(x/4)+unsigned(seed)*11u)/2-here.y*width;
    const int ew=u<width/2?-1:1,ns=v<width/2?-1:1;
    auto shoulder=[](int d) {
        float a=(std::min)(1.f,(std::max)(0,d)/384.f);
        return .5f*(1.f-a*a*(3.f-2.f*a));
    };
    const float a=shoulder(ew<0?u:width-u),b=shoulder(ns<0?v:width-v);
    auto cell=[&](int dx,int dy){
        return wollay::landAt(seed,(here.x+dx)*width+width/2,(here.y+dy)*width+width/2,compact,living);
    };
    out.weight[0]=(1.f-a)*(1.f-b);
    if(a>0.f){out.land[out.count]=cell(ew,0);out.weight[out.count++]=a*(1.f-b);}
    if(b>0.f){out.land[out.count]=cell(0,ns);out.weight[out.count++]=(1.f-a)*b;}
    if(a>0.f && b>0.f){out.land[out.count]=cell(ew,ns);out.weight[out.count++]=a*b;}
    return out;
}

struct Grade {
    Air air=identity();
    float share[FamilyCount]={1.f};
    float fey=0.f;
    unsigned key=0; // the main land's key
};
inline Grade at(int seed,int x,int y,bool compact,const Climate &climate) {
    Grade g;
    for(float &s:g.share)s=0.f;
    float *sum=&g.air.sky[0];
    for(int i=0;i<AirFloats;++i)sum[i]=0.f;
    float climateShare[FamilyCount];
    climateShares(climate,climateShare);
    const auto cells=cellsAt(seed,x,y,compact,true);
    g.key=cells.land[0].key;
    for(int c=0;c<cells.count;++c) {
        const auto &land=cells.land[c];
        const float w=cells.weight[c];
        if(w<=0.f)continue;
        const Mood m=land.biome==wollay::DeadLands?Plain:mood(land.key);
        const float moodWeight=land.biome==wollay::Native?1.f:.5f;
        if(m==Fey)g.fey+=w*moodWeight;
        auto accumulate=[&](int f,float share) {
            if(share<=0.f)return;
            const Air a=moodAir(family(f),m,moodWeight);
            const float *from=&a.sky[0];
            for(int i=0;i<AirFloats;++i)sum[i]+=from[i]*share;
            g.share[f]+=share;
        };
        if(wollay::wildBiome(land)!=wollay::NoWildBiome) {
            const int f=wollay::wildBiome(land)==wollay::Frostbloom?BloomVale:PineReach;
            // An open sea or the native volcanic veil keeps its own light.
            const float keep=(std::clamp)((1.f-climate.ocean)*(1.f-climate.fire),0.f,1.f);
            accumulate(f,w*keep);
            for(int k=Meadow;k<=Coast;++k)accumulate(k,w*(1.f-keep)*climateShare[k]);
            continue;
        }
        switch(land.biome) {
        case wollay::Savanna: accumulate(Savanna,w);break;
        case wollay::Swamp: accumulate(Marsh,w);break;
        case wollay::Mushroom: accumulate(Mushroom,w);break;
        case wollay::DeadLands: accumulate(Ash,w);break;
        default: for(int f=Meadow;f<=Coast;++f)accumulate(f,w*climateShare[f]);break;
        }
    }
    float total=0.f;
    for(float s:g.share)total+=s;
    if(total<=0.f){g.air=identity();g.share[Meadow]=1.f;return g;}
    for(int i=0;i<AirFloats;++i)sum[i]/=total;
    for(float &s:g.share)s/=total;
    g.fey/=total;
    g.air.haze=(std::min)(1.f,g.air.haze);
    return g;
}

inline float luminance(const float *c) { return .30f*c[0]+.55f*c[1]+.15f*c[2]; }
// Scale a graded colour back up to at least `floor` of the original's luminance.
inline void keepLuminance(float *graded,float before,float floor) {
    const float after=luminance(graded);
    if(after>.0001f && after<before*floor) {
        const float k=(std::min)(1.3f,before*floor/after);
        graded[0]*=k;graded[1]*=k;graded[2]*=k;
    }
}

// Ancient and magical places tint the air a little near them.
struct Aura { float strength=0.f; float color[3]={0,0,0}; int kind=-1; float x=0,y=0,z=0; };
inline void addAura(Aura &into,float strength,Tone tone,int kind,float x,float y,float z) {
    if(strength<=into.strength)return;
    into.strength=strength;into.color[0]=tone.r;into.color[1]=tone.g;into.color[2]=tone.b;
    into.kind=kind;into.x=x;into.y=y;into.z=z;
}
inline float falloff(float distance,float radius) {
    float t=1.f-distance/radius;
    if(t<=0.f)return 0.f;
    return t*t*(3.f-2.f*t);
}

// Gentle deterministic flame and glass motion (clock in milliseconds).
inline float flicker(unsigned phase,int clock) {
    const float p=float(phase%6283u)*.001f;
    return .92f+.05f*std::sin(clock*.0113f+p)+.03f*std::sin(clock*.0291f+p*1.7f);
}
inline float glassShimmer(unsigned phase,int clock) {
    const float p=float(phase%6283u)*.001f;
    return .97f+.03f*std::sin(clock*.0047f+p);
}
// Underground lamps and landmark lights by gallery theme: crystal shimmer,
// brass lamp flicker, water caustics, a slow root pulse, ember flicker and the
// vault's long breath.
inline float depthBreath(int theme,unsigned phase,int clock) {
    const float p=float(phase%6283u)*.001f;
    switch(theme) {
    case 0: return .90f+.10f*std::sin(clock*.0041f+p)*std::sin(clock*.0013f+p*2.f);
    case 1: return .93f+.04f*std::sin(clock*.017f+p)+.03f*std::sin(clock*.041f+p*1.3f);
    case 2: return .91f+.06f*std::sin(clock*.0023f+p)+.03f*std::sin(clock*.0061f+p*.7f);
    case 3: return .86f+.14f*(.5f+.5f*std::sin(clock*.0009f+p));
    case 4: return .86f+.08f*std::sin(clock*.013f+p)+.06f*std::sin(clock*.029f+p*1.9f);
    case 5: return .92f+.08f*std::sin(clock*.0006f+p);
    default: return 1.f;
    }
}
}

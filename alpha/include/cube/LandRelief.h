#pragma once
// Relief revision (World::m_marketTerritories >= 6). The wild country between
// settlements keeps Alpha's own hills and adds broad, believable landforms on
// top: long broken ridges, low knolls, winding valleys and a few tablelands.
// Everything is a pure function of the world seed and the block column, so
// the client and the host derive identical ground in every zone.
#include "cube/Noise.h"
#include "cube/WollayLands.h"
#include <algorithm>
#include <cmath>

namespace cube { namespace relief {

struct Salt { double ax,ay,bx,by,cx,cy,dx,dy,ex,ey,fx,fy; };
inline Salt saltOf(int seed)
{
    auto h=[seed](int k){return double(wollay::landHash(unsigned(seed)^0x52454c46u,k,0x7e1)%20011u)+.37;};
    return {h(1),h(2),h(3),h(4),h(5),h(6),h(7),h(8),h(9),h(10),h(11),h(12)};
}
// The twelve salts of the last seed asked on this thread (relief samples call this per column).
inline Salt salt(int seed)
{
    thread_local int cachedSeed=0;
    thread_local bool cached=false;
    thread_local Salt value{};
    if(!cached || cachedSeed!=seed){value=saltOf(seed);cachedSeed=seed;cached=true;}
    return value;
}
inline float smooth(float t) { t=std::clamp(t,0.f,1.f); return t*t*(3.f-2.f*t); }

// Revision 7 (polish) worlds: the first country rolls instead of lying flat.
inline bool polished() { return wollay::townRevision()>=7; }
inline float fromStart(int x,int y) { return std::hypot(float(x-wollay::StarterX),float(y-wollay::StarterY)); }
// Cliffs and ledges stay rare around the first town in every revision.
inline float sheltered(int x,int y)
{
    return .4f+.6f*smooth((fromStart(x,y)-700.f)/1900.f);
}
// 1 far from the first town, easing to .4 (.65 from revision 7) around it. The
// starting country rolls gently; the hills grow as the traveller walks out of it.
inline float gentle(int x,int y)
{
    if(polished()) return .65f+.35f*smooth((fromStart(x,y)-550.f)/1500.f);
    return sheltered(x,y);
}

// Broad landscape character, on a scale of a few thousand blocks:
// 0 is open rolling meadow, 1 is ridged upland.
inline float character(const Salt &s,int x,int y)
{
    const float n=noise(s.ax+x*.00035,s.ay+y*.00035);
    return smooth(n*1.35f+.5f)*gentle(x,y);
}
inline float character(int seed,int x,int y) { return character(salt(seed),x,y); }

// Share of Alpha's woodland hummocks (the moisture relief of each column) that
// survives in the wild. Before this revision 16% survived outside hard belts.
inline float share(int seed,int x,int y,float hard)
{
    const float base=.30f+.42f*character(seed,x,y);
    return base+(1.f-base)*hard;
}
// Weight of the native cliff and ledge pass away from roads and rivers.
inline float outcrop(int seed,int x,int y,float hard)
{
    return (std::max)(hard,(.22f+.5f*character(seed,x,y))*sheltered(x,y));
}

// Revision 7 (2.2.9): Alpha's overworld caves. In living worlds the cliff pass worked on the
// calmed ground: a hump kept at 16-72% seldom cleared Alpha's cliff base, and the weight above
// thinned the overhangs that roof a cave, so caves were gone from most of the country. The pass
// now shapes its ledges, overhangs and caves over Alpha's own hump and lays them into the real
// ground the same fraction of the way up from the terrain height (caveDepth): a calmer hill
// holds a shallower cave and ledge in Alpha's places. guard is the share of the pass that
// roads, rivers, towns and Crown works leave the column; base is outcrop() (1 in a hard belt).
// Around the first town caves stay rare outside the hard belts.
inline float caveWeight(int x,int y,float guard,float base) { return guard*(std::max)(base,sheltered(x,y)); }
// 2.2.17 (the player: "Did you add caves back to the overworld? I haven't found any"): the 2.2.9 weight
// counted the river field twice (the plant density under the hump already eases out toward water,
// and guard is the same river term again) and kept the first 2.6 km at Alpha's sheltered 40%, so
// within walking distance of the first town a zone held a cave about a fifth as often as in Alpha
// (notes2216/probes/cave-sea-probe.cpp). The guard now reaches full weight half way out of a bank
// (still nothing under roads, rivers, towns or Crown works: guard 0 there), and the shelter eases
// from 70% at the first town's edge to full 1.4 km out.
inline float caveWeight(int x,int y,float guard,float base,bool revised)
{
    if(!revised) return caveWeight(x,y,guard,base);
    const float open=smooth((guard-.12f)/.38f);
    const float shelter=.7f+.3f*smooth((fromStart(x,y)-500.f)/900.f);
    return open*(std::max)(base,shelter);
}
inline float caveDepth(float z,float height,float alphaRise,float realRise)
{
    const float s=alphaRise>0.f?std::clamp(realRise/alphaRise,0.f,1.f):0.f;
    return height+(z-height)*s;
}
// 2.2.17: a cave keeps at least three quarters of Alpha's headroom. Its floor is laid into the calmer
// ground by the same ratio as before; where Alpha's cave is roofed its roof stays at least two blocks
// thick (the floor is let down instead, never below the terrain), and an open overhang stays open.
// Squeezed by the full ratio, most caves in a hill kept at a third of Alpha's height were under three
// blocks high and were left as rock.
inline void caveSpan(float &top,float &bottom,float height,float alphaRise,float realRise)
{
    const float s=alphaRise>0.f?std::clamp(realRise/alphaRise,0.f,1.f):0.f;
    const float room=(top-bottom)*(std::max)(s,.75f);
    float b=height+(bottom-height)*s, t=b+room;
    const float level=height+realRise;
    if(height+alphaRise>top && t>level-2.f) { t=level-2.f; b=(std::max)(height+1.f,t-room); }
    top=t; bottom=b;
}

// Revision 7: broad, rounded downs (about 400 blocks across, up to ~17 high, slopes
// under 1:4) and low swells in the first 1.3-2.2 km, so the starting country has
// real hills to look over without cliffs or ledges.
inline float downs(const Salt &s,int x,int y)
{
    if(!polished()) return 0.f;
    const float nearby=1.f-smooth((fromStart(x,y)-1300.f)/900.f);
    if(nearby<=0.f) return 0.f;
    const float a=float(noise(s.fx+x*.0024,s.fy+y*.0024));
    const float b=float(noise(s.fy*.7+x*.0061,s.fx*.7+y*.0061));
    return nearby*((std::max)(0.f,a+.15f)*14.f+b*3.f);
}
// Revision 7: narrow brooks wind through the first country (a river-distance field
// like World::riverDistance; under .02 is water about six blocks wide). They rise
// from springs about 1.7-2.4 km out and keep clear of the first town itself.
inline float brook(int seed,int x,int y)
{
    if(!polished()) return 1e4f;
    const float d=fromStart(x,y);
    if(d>2400.f) return 1e4f;
    const Salt s=salt(seed);
    const float n=float(noise(s.ax*.3+x*.0021,s.bx*.3+y*.0021))+.12f*float(noise(s.cx*.3+x*.011,s.dx*.3+y*.011));
    return std::fabs(n)*2.1f+smooth((d-1700.f)/700.f)*.6f+(1.f-smooth((d-260.f)/200.f))*.6f;
}
// Revision 7: plant density gathers into groves (~180 blocks) with open glades
// between them in the first country; elsewhere it is unchanged.
inline float grove(int seed,int x,int y,float density)
{
    if(!polished() || density<=0.f) return density;
    const float nearby=1.f-smooth((fromStart(x,y)-1600.f)/800.f);
    if(nearby<=0.f) return density;
    const Salt s=salt(seed);
    const float g=smooth((float(noise(s.ey*.5+x*.0055,s.ex*.5+y*.0055))+.05f)/.4f);
    return (std::min)(1.f,density*(1.f+nearby*(.45f*g-.55f*(1.f-g))));
}

// Height added to the base terrain. biome/boundary come from wollay::landAt.
// `ground` is the terrain before this relief; valleys bite only on high land so
// no new sea or lake opens.
inline float lift(int seed,int x,int y,float ground,int biome,int boundary,
                  wollay::WildForm habitat=wollay::WildForm::None)
{
    const Salt s=salt(seed);
    const float c=character(s,x,y);
    // Long ridges about 600 blocks apart, broken into separate hills.
    float r=1.f-std::fabs(noise(s.bx+x*.0016,s.by+y*.0016));
    r=r*r*r;
    const float broken=.5f+.5f*(noise(s.bx*.5+x*.0045,s.by*.5+y*.0045)+1.f)*.5f;
    float ridge=r*broken*(8.f+30.f*c*c);
    // Low knolls a couple of hundred blocks across.
    float knoll=noise(s.cx+x*.0042,s.cy+y*.0042)*(3.f+5.f*c);
    // Winding valleys along the zero lines of a slow field.
    const float v=std::fabs(noise(s.dx+x*.00085,s.dy+y*.00085));
    float valley=-(1.f-smooth(v/.11f))*(5.f+12.f*c)*smooth((ground-4.f)/30.f);
    // Occasional tablelands with sloped edges about 70 blocks wide.
    const float m=noise(s.ex+x*.0006,s.ey+y*.0006);
    float mesa=smooth((m-.5f)/.08f)*(6.f+16.f*c);
    float rolling=downs(s,x,y);
    // Each land keeps its own character, blended in from its border.
    const float inland=(std::min)(1.f,boundary/150.f);
    auto mix=[inland](float k){return 1.f+(k-1.f)*inland;};
    switch(biome) {
    case wollay::Swamp:
        ridge*=mix(.15f);knoll*=mix(.35f);valley*=mix(.3f);mesa*=mix(.1f);rolling*=mix(.3f);break;
    case wollay::Savanna:
        ridge*=mix(.55f);mesa*=mix(1.8f);break;
    case wollay::DeadLands:
        ridge*=mix(1.25f);valley*=mix(1.2f);break;
    case wollay::Mushroom:
        knoll*=mix(1.7f);ridge*=mix(.7f);break;
    default:break;
    }
    // Stay within the native relief pass so bank, road, coast and settlement
    // falloff still apply. Both shapes approach zero with zero slope at a seam.
    if(habitat!=wollay::WildForm::None) {
        const auto &look=wollay::wildLook(habitat);
        // A neighbouring scenery record may own a town or monument. Reach
        // our original height and gradient before that record can take over.
        constexpr int last=BlocksPerSceneryRecord-1;
        const int u=x%BlocksPerSceneryRecord,w=y%BlocksPerSceneryRecord;
        const float edge=smooth(inland)*smooth((std::min)({u,w,last-u,last-w})/128.f);
        const float cut=smooth((ground-9.f)/23.f);
        if(look.kind==wollay::Frostbloom) {
            // Broad ice-scoured bowls with low, wind-packed shoulders. Two
            // rounded shelves follow the valley, leaving a gently rolling floor.
            const float floor=1.f-smooth(v/.25f);
            const float lip=smooth((v-.15f)/.12f)*(1.f-smooth((v-.31f)/.14f));
            ridge*=1.f-.28f*floor*edge;
            knoll*=1.f-.48f*floor*edge;
            valley+=edge*(4.f*lip-5.f*floor*cut);
        } else {
            // Thin ribs of dark stone poke through the pine hills. Break the
            // ridgelines with passes following the low-frequency mesa field.
            const float shoulder=smooth((r-.46f)/.46f);
            const float pass=smooth((std::fabs(m)-.04f)/.27f);
            ridge+=edge*pass*broken*(3.f+10.f*shoulder);
            knoll*=1.f+.22f*edge;
        }
        switch(look.form) {
        case wollay::Aspect::Basin:
            valley-=edge*cut*6.f*(1.f-smooth(v/.42f));
            mesa*=1.f-.55f*edge;
            break;
        case wollay::Aspect::Steps: {
            const float shelf=(m+1.f)*3.f;
            const float tread=shelf-std::floor(shelf);
            mesa+=edge*5.f*(smooth((tread-.25f)*2.f)-tread);
            break;
        }
        case wollay::Aspect::Ridge:
            ridge+=edge*broken*9.f*smooth((r-.19f)/.68f);
            break;
        case wollay::Aspect::Crags:
            ridge+=edge*broken*16.f*smooth((r-.48f)/.49f);
            valley-=edge*cut*3.f*(1.f-smooth(v/.26f));
            break;
        default:break;
        }
    }
    return ridge+knoll+valley+mesa+rolling;
}

} }

#pragma once
// Road and street surfaces by country and by rank (2.2.8, revision 7 worlds).
//
// The player (2.2.7): "The roads don't match the biomes ... grass on the road [in snow] ... no fading
// or gradient ... Villages should have actual roads depending on how far on that civilization is."
//
// Every road writer that lays a revision-7 surface asks this header for its colour:
//   - the cart roads between towns (WorldGeneration.cpp, the cartRoad carve), whose rank comes
//     from the towns at either end (OrdinaryRoads.h lay: cobbles near cities, dirt between hamlets);
//   - organic town streets (WollayLandGeneration.cpp buildMarketWard), whose rank comes from the
//     settlement tier (hamlet dirt, village gravel with stone edges, town cobbles, city dressed
//     paving with kerbs and gutters);
//   - the Crown's tracks and stop yards (WollayCrown.cpp buildColumn).
// The ground class comes from the column's own natural top block and climate, so a road in snow
// is packed snow, in desert packed sand, in a swamp mud and boardwalk, and so on.
// Pure integer hashing of world coordinates: deterministic on client and server, no state.
#include "cube/Block.h"
#include "cube/WollayLands.h"
#include <algorithm>

namespace cube::roadsurf {
using Color=plasma::Vector<3,unsigned char>;
enum Ground { Meadow, Forest, Snow, Desert, Swamp, Mountain, Ash, Savanna, Spore, Jungle, GroundCount };
// 0 dirt track, 1 gravel or packed earth, 2 cobbles (sandstone flags in sand country), 3 dressed paving.
enum Rank { Dirt=0, Gravel=1, Cobble=2, Dressed=3 };

// top: the column's natural top block type (BlockSnow, BlockSand ...), or -1 when unknown.
inline Ground classify(int top,float temperature,float humidity,float firelands,int biome)
{
    if(biome==wollay::DeadLands || firelands>.4f) return Ash;
    if(top==BlockSnow) return Snow;
    if(biome==wollay::Swamp) return Swamp;
    if(biome==wollay::Mushroom) return Spore;
    if(biome==wollay::Savanna) return Savanna;
    if((top<0 || top==BlockRock) && temperature<.3f) return Snow;
    if(top==BlockSand || (humidity<.2f && temperature>.75f)) return Desert;
    if(top==BlockRock) return Mountain;
    if(temperature>.7f && humidity>.6f) return Jungle;
    if(humidity>.55f) return Forest;
    return Meadow;
}

namespace detail {
// 2.2.9 (the player: "Some roads are really faint and hard to see"): every palette keeps a CIE76
// distance of at least ~20 from its country's own ground (tintSurface / Alpha terrainBlock):
// packed grey-brown slush in snow, darker packed earth in sand and on bare rock, brown mud in
// a swamp, pale bone ash in the dead lands and pale trodden mycelium in spore country, where
// the 2.2.8 colours sat within 3-15 of the ground (notes229/bridges.md has the table).
inline const Color &dirt(Ground g) {
    static const Color c[GroundCount]={{128,104,72},{108,88,62},{150,140,128},{156,122,84},{140,108,70},
        {112,104,92},{210,202,188},{146,94,58},{206,198,184},{92,72,50}};
    return c[g];
}
// Wheel ruts: darker, wetter; in snow grey-brown slush.
inline const Color &rut(Ground g) {
    static const Color c[GroundCount]={{98,80,56},{84,68,48},{118,108,96},{132,102,70},{96,74,48},
        {92,86,76},{168,160,148},{120,76,46},{170,160,150},{70,54,38}};
    return c[g];
}
inline const Color &gravel(Ground g) {
    static const Color c[GroundCount]={{146,138,118},{134,128,110},{140,140,144},{172,146,108},{150,134,104},
        {128,124,116},{196,190,180},{164,128,96},{196,190,182},{122,114,94}};
    return c[g];
}
inline const Color &stone(Ground g) {
    static const Color c[GroundCount]={{150,146,136},{140,140,130},{132,134,140},{172,146,106},{118,122,108},
        {116,112,104},{200,194,184},{180,142,104},{190,184,176},{126,132,114}};
    return c[g];
}
inline Color shade(const Color &c,int d) {
    return Color(static_cast<unsigned char>(std::clamp(int(c[0])+d,0,255)),
                 static_cast<unsigned char>(std::clamp(int(c[1])+d,0,255)),
                 static_cast<unsigned char>(std::clamp(int(c[2])+d,0,255)));
}
// share: 0..100 of b.
inline Color mix(const Color &a,const Color &b,int share) {
    share=std::clamp(share,0,100);
    return Color(static_cast<unsigned char>((int(a[0])*(100-share)+int(b[0])*share)/100),
                 static_cast<unsigned char>((int(a[1])*(100-share)+int(b[1])*share)/100),
                 static_cast<unsigned char>((int(a[2])*(100-share)+int(b[2])*share)/100));
}
inline int jitter(unsigned h,int span) { return int(h%unsigned(2*span+1))-span; }
inline bool vegetated(Ground g) { return g==Meadow || g==Forest || g==Jungle || g==Savanna || g==Spore; }
}

// The stone a settlement of this ground paves with (district hues blend into it).
inline Color paver(Ground g) { return detail::stone(g); }
inline Color soil(Ground g) { return detail::dirt(g); }

// One column of road surface.
//   across: 0 on the centre line, 1 at the edge. half: the travelled half-width in blocks.
//   footpath: a trodden path (thin, faint, no ruts). kerbs: streets lay stone edges / kerbs and
//   gutters. local: the natural ground colour here (the colour the edges blend into).
//   along: blocks along the way when known (boardwalk planks run across it), else -1.
//   stoneHue: when non-null, the stone of rank 2..3 surfaces (town districts).
inline Color tread(Ground g,int rank,bool footpath,bool kerbs,float across,float half,int x,int y,unsigned seed,
                   const Color &local,int along=-1,const Color *stoneHue=nullptr)
{
    using namespace detail;
    const unsigned h=wollay::landHash(seed^0x5afe7u,x,y);
    const unsigned patch=wollay::landHash(seed^0x9e11u,x>>2,y>>2);
    const unsigned fleck=wollay::landHash(seed^0x3c1du,x>>1,y>>1);
    const int grain=jitter(h,4);
    const float a=std::clamp(across,0.f,1.f);
    const float r=a*half;
    const Color stoneBase=stoneHue?*stoneHue:stone(g);
    if(footpath) {
        // A trodden path: a solid line of soil through the local cover, softer at the edges.
        Color c=mix(local,dirt(g),84-int(a*34.f)+jitter(patch,8));
        if(h%29u==0) c=shade(gravel(g),jitter(h>>8,6));
        return shade(c,grain);
    }
    // Boardwalk across soft swamp ground: planks laid across the way, with gaps.
    if(g==Swamp && rank<=Gravel && (patch%100u)<(rank==Gravel?55u:35u)) {
        const int p=along>=0?along:(x+y);
        const Color plank(static_cast<unsigned char>(124+(p%4)*3),static_cast<unsigned char>(96+(p%4)*2),66);
        if(a>.9f) return mix(plank,local,45);
        return shade(p%3==2?Color(78,60,42):plank,grain);
    }
    // Two wheel ruts a cart's gauge apart; broken where a patch lost them.
    const float rutAt=(std::min)(half-1.2f,1.8f);
    const bool rutted=!kerbs && half>=2.5f && r>rutAt-.6f && r<rutAt+.6f && (patch%5u)!=0;
    Color c;
    switch(rank) {
    case Dirt: default: {
        c=dirt(g);
        if(vegetated(g) && half>=3.f && r<.9f && (patch%3u)==0) c=mix(c,local,30);  // a grassy crown
        if(rutted) c=rut(g);
        else if(h%31u==0) c=shade(gravel(g),jitter(h>>8,8));                      // a pebble
        c=mix(c,local,jitter(fleck,4)+4);                                         // mottling
        // A solid core; only the outer fifth wears raggedly into the ground.
        if(a>.8f) c=mix(c,local,int((a-.8f)/.2f*60.f)+jitter(h>>4,12));
        return shade(c,grain);
    }
    case Gravel: {
        if(g==Snow) {
            // Packed snow over gravel: the ruts show the stones.
            c=dirt(Snow);
            if(rutted) c=mix(rut(Snow),gravel(Snow),45);
        } else {
            c=mix(gravel(g),dirt(g),30+jitter(patch,20));
            if(h%7u==0) c=shade(stoneBase,jitter(h>>8,10));
            if(rutted) c=mix(c,rut(g),45);
        }
        if(kerbs && a>.8f) {
            // Stone edging along a village street.
            c=shade(stoneBase,jitter(h>>6,8)-(h%4u==0?10:0));
            return c;
        }
        if(a>.84f) c=mix(c,local,int((a-.84f)/.16f*50.f)+jitter(h>>4,10));
        return shade(c,grain);
    }
    case Cobble: {
        if(g==Desert) {
            // Big sandstone flags with sand in the joints.
            const int jx=x+((y/3)&1)*2;
            const bool joint=(jx&3)==0 || y%3==0;
            const unsigned flag=wollay::landHash(seed^0x51a6u,jx>>2,y/3);
            c=shade(stoneBase,jitter(flag,9)+(joint?-12:0));
        } else {
            const bool joint=h%5u==0;
            c=shade(stoneBase,jitter(h,12));
            if(joint) c=g==Snow?Color(214,218,224):shade(stoneBase,-18);           // snow lies in the joints
        }
        if(kerbs && a>.86f) return shade(stoneBase,-16+jitter(h>>5,5));           // a sett kerb
        if(!kerbs && a>.8f) {
            // A cart road's cobbles give way to gravel, then the verge.
            c=mix(c,mix(gravel(g),local,35),int((a-.8f)/.2f*80.f)+jitter(h>>4,15));
        }
        if(g==Snow && a>.75f && (fleck&1u)) c=mix(c,local,45);
        return c;
    }
    case Dressed: {
        const int jx=x+((y/2)&1)*3;
        const bool joint=jx%5==0 || y%3==0;
        const Color dressed=shade(stoneBase,16);
        c=shade(dressed,jitter(h,4)+(joint?-11:0));
        if(g==Snow && joint && (h&1u)) c=Color(214,218,224);
        if(kerbs) {
            if(a>.88f) return shade(dressed,22+jitter(h>>5,3));                   // a dressed kerb
            if(a>.74f) return shade(stoneBase,-28+jitter(h>>5,4));                // the gutter
        } else if(a>.85f) c=mix(c,gravel(g),55);
        return c;
    }
    }
    return c;
}

// The verge outside a road: out 0 at the road edge to 1 at the end of the worn band.
// Mixes the road's soil into the natural ground with a noisy, worn edge and the odd stone.
inline Color verge(Ground g,int rank,float out,int x,int y,unsigned seed,const Color &local,bool footpath=false)
{
    using namespace detail;
    const unsigned h=wollay::landHash(seed^0x7e26u,x,y);
    const unsigned patch=wollay::landHash(seed^0x2b5u,x>>1,y>>1);
    const float o=std::clamp(out,0.f,1.f);
    if(h%37u==0 && o<.8f && !footpath) return shade(rank>=Cobble?stone(g):gravel(g),jitter(h>>8,9));
    int wear=int((1.f-o)*(1.f-o)*(footpath?40.f:66.f))+jitter(patch,22)-(rank>=Cobble?12:0);
    if(wear<=0) return local;
    return mix(local,rank>=Gravel && h%3u==0?gravel(g):dirt(g),(std::min)(wear,78));
}
// The width of the worn verge band beyond a road edge, in blocks.
inline float vergeBand(int rank,bool footpath) { return footpath?1.2f:rank>=Dressed?1.5f:rank>=Cobble?2.f:3.f; }
// A small, smooth wobble of the road's edge (-1..1 blocks), so the width varies along the way.
inline float edgeWobble(int x,int y,unsigned seed)
{
    const int gx=x>>3,gy=y>>3,fx=x&7,fy=y&7;
    auto v=[&](int i,int j){return int(wollay::landHash(seed^0xed9eu,gx+i,gy+j)%201u)-100;};
    const int top=v(0,0)*(8-fx)+v(1,0)*fx,bottom=v(0,1)*(8-fx)+v(1,1)*fx;
    return float(top*(8-fy)+bottom*fy)/6400.f;
}
}

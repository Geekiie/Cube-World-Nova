// Survey natural production spawns in generated wilderness, at their actual saved zone positions.
// This is a long-form scale check. The second argument limits how many eligible zones to generate.
#include "cube/World.h"
#include "cube/Spawn.h"
#include "cube/Fieldcraft.h"
#include "cube/CavernRelief.h"
#include "cube/WollayLands.h"
#if __has_include("cube/FieldHabitats.h")
#include "cube/FieldHabitats.h"
using namespace cube;
using namespace cube::fieldcraft;
static_assert(surfaceHabitat(wollay::DeadLands,BlockRock,.41f,.18f,false,0)==Dryland);
static_assert(surfaceHabitat(wollay::Savanna,BlockGrass,.79f,.72f,false,0)==Dryland);
static_assert(surfaceHabitat(wollay::Mushroom,BlockGrass,.52f,.78f,false,0)==Woodland);
static_assert(surfaceHabitat(wollay::Native,BlockGrass,.83f,.53f,false,3)==Woodland);
static_assert(surfaceHabitat(wollay::Native,BlockRock,.36f,.53f,false,2)==Alpine);
static_assert(surfaceHabitat(wollay::Native,BlockSnow,.28f,.60f,false,0)==Alpine);
static_assert(surfaceHabitat(wollay::Native,BlockGrass,.50f,.64f,true,0)==Wetland);
#endif
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>

int main(int argc,char **argv) {
    if(argc!=1 && argc!=3)return 2;
    const char *extended=std::getenv("NOVA_FIELDCRAFT_SURVEY_ZONES");
    const int seed=argc==3?std::atoi(argv[1]):2015;
    const int limit=argc==3?std::atoi(argv[2]):extended?std::atoi(extended):18;
    if(limit<1 || limit>3000)return 2;
    auto world=std::make_unique<cube::World>(nullptr,false);
    auto &w=*world;
    w.m_spriteManager.loadSprites("");
    w.setup(seed,"wildlife",cube::LayoutSource::TradingHost);
    if(!w.m_database.open(":memory:"))return 3;
    const int cx=cube::wollay::StarterX/256,cy=cube::wollay::StarterY/256;
    std::array<int,40> sightings{};
    const bool fixedExtent=std::getenv("NOVA_FIELDCRAFT_SURVEY_FIXED")!=nullptr;
    int zones=0,unusable=0;
    std::puts("seed\tindex\tspecies\tzx\tzy\tx\ty\tfeet_z\trace\tfloor\tfeet\thead\tland\ttemperature\thumidity\tlevel");
    auto inspect=[&](int zx,int zy) {
        if(zones>=limit || cube::caverns::hash(w.m_generationSeed,zx,zy)%4!=0)return;
        ++zones;w.generateZone(zx,zy);auto *zone=w.zone(zx,zy);
        if(!zone)return;
        for(const auto *s:zone->m_spawns) {
            if(!s)continue;
            int n=cube::fieldcraft::kind(s->questZone);
            if(n<60 || n>=100 || (s->questZone[2]&~255)!=cube::fieldcraft::Wild)continue;
            const int x=int(s->position[0]),y=int(s->position[1]),z=int(s->position[2]);
            auto *field=w.getField(x,y,zone);if(!field)continue;
            const auto land=cube::wollay::landAt(w.m_generationSeed,x,y,w.m_compactSettlements,w.m_livingGeography);
            const auto floor=w.getBlock(x,y,z-1,zone),feet=w.getBlock(x,y,z,zone),head=w.getBlock(x,y,z+1,zone);
            std::printf("%d\t%d\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%.4f\t%.4f\t%d\n",
                seed,n,cube::fieldcraft::species[n].name,zx,zy,x,y,z,s->race,floor.blockType(),feet.blockType(),
                head.blockType(),int(land.biome),field->temperature,field->humidity,s->level);
            if(!floor.isSolid() || feet.isSolid() || head.isSolid() || s->race!=cube::fieldcraft::species[n].rig) {
                std::fprintf(stderr,"unusable native spawn at %d %d %d, index %d\n",x,y,z,n);
                ++unusable;
            }
            ++sightings[n-60];
        }
        w.removeZone(zx,zy);
        std::fflush(stdout);
    };
    for(int radius=0;zones<limit && radius<130;++radius) {
        for(int i=-radius;i<=radius;++i) {
            inspect(cx+i,cy-radius);
            if(radius)inspect(cx+i,cy+radius);
        }
        for(int j=1-radius;j<radius;++j) {
            inspect(cx-radius,cy+j);inspect(cx+radius,cy+j);
        }
        if(!fixedExtent && *std::min_element(sightings.begin(),sightings.end())>0)break;
    }
    std::fprintf(stderr,"Generated %d eligible zones. Distinct surface species: %d of 40.\n",zones,
        int(std::count_if(sightings.begin(),sightings.end(),[](int seen){return seen>0;})));
    if(*std::max_element(sightings.begin(),sightings.end())==0)return 4;
    return unusable?1:0;
}

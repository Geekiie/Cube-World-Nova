#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "cube/ParticleIds.h"

namespace cube::guardian_substance {
enum Grain {Facet, Rivet, Foam, Splinter, Coal, Ink, Chalk, Pollen, Gravel, Copper, Number};
enum {First=0x6740,Last=First+Number,Closing=Last,Imprint=Last+1};
struct Shape {float x,y,z;int life,mode;bool glowing;};
constexpr Shape shapes[]={
    {.46f,.53f,2.5f,580,ParticleLitCube,true}, {1.35f,1.35f,.51f,650,ParticleLitCube,false},
    {.56f,.65f,2.7f,550,ParticleLitCube,true}, {.48f,.61f,3.2f,810,ParticleLitCube,false},
    {.67f,.82f,1.75f,570,ParticleLitCube,true}, {1.9f,.52f,.32f,720,ParticleLeaf,true},
    {1.7f,.71f,.64f,710,ParticleLitCube,false}, {.91f,1.04f,.82f,910,ParticleLeaf,true},
    {1.32f,.94f,1.06f,780,ParticleLitCube,false}, {.37f,.44f,3.7f,490,ParticleLitCube,true}
};
struct Stroke {
    Grain grain; unsigned char color[3];float weight,kick,rise,tangent;
};
inline Stroke stroke(int biome,int work,int court,bool giant,bool echo) {
    constexpr Stroke mine[]={
        {Facet,{126,196,227},.36f,3.f,2.9f,.72f},{Rivet,{228,167,83},.42f,2.9f,3.6f,.65f},
        {Foam,{133,220,207},.40f,3.6f,3.3f,1.25f},{Splinter,{161,194,103},.38f,2.8f,2.4f,.56f},
        {Coal,{244,134,64},.41f,3.1f,2.6f,1.14f},{Ink,{170,155,222},.42f,1.6f,1.75f,1.50f}
    };
    constexpr Stroke trades[]={
        {Rivet,{194,146,81},.41f,3.4f,2.5f,1.68f},{Foam,{166,224,208},.40f,4.4f,3.2f,1.60f},
        {Facet,{132,213,230},.32f,3.5f,4.1f,.55f},{Coal,{242,124,57},.36f,4.8f,1.65f,.16f},
        {Chalk,{207,192,154},.44f,1.55f,2.70f,2.85f},{Facet,{172,169,232},.30f,4.4f,2.f,1.40f},
        {Splinter,{162,191,104},.41f,2.50f,3.7f,.49f},{Copper,{222,177,99},.35f,4.15f,2.6f,1.83f},
        {Foam,{135,197,200},.46f,2.85f,3.6f,2.2f},{Coal,{232,150,94},.45f,3.5f,3.6f,.85f}
    };
    constexpr Stroke lower[]={
        {Facet,{154,202,215},.35f,3.1f,3.5f,1.2f},{Rivet,{219,173,104},.43f,2.3f,4.3f,.5f},
        {Foam,{129,198,179},.42f,2.3f,3.5f,2.0f},{Pollen,{229,195,103},.32f,2.5f,2.7f,.83f},
        {Coal,{234,142,77},.36f,3.8f,1.8f,.44f},{Ink,{180,158,209},.43f,2.6f,1.4f,1.35f},
        {Facet,{166,217,226},.41f,1.9f,4.0f,1.9f},{Copper,{206,169,105},.42f,2.8f,3.3f,2.05f},
        {Foam,{133,206,209},.40f,2.6f,3.5f,1.65f},{Splinter,{180,181,112},.41f,4.2f,1.7f,.75f},
        {Coal,{228,154,90},.37f,3.5f,2.75f,1.2f},{Chalk,{195,187,156},.40f,3.4f,2.1f,.39f}
    };
    if(echo)return {Chalk,{159,203,220},.39f,2.5f,1.7f,1.28f};
    if(giant)return {Gravel,{197,173,130},.58f,3.25f,4.2f,1.4f};
    if(court>=0 && court<12)return lower[court];
    if(work>=0 && work<10)return trades[work];
    return mine[std::clamp(biome,0,5)];
}
struct Mark {int along,side;unsigned rank;};
// Spread witnesses across the real contact region. A different cell in each
// sector samples the terrain rather than piling the effects at scan start.
template<class Covers> std::array<Mark,15> contactFloor(int beat,int phase,Covers covers) {
    std::array<Mark,15> out{};
    for(auto &mark:out)mark.rank=~0u;
    for(int a=-16;a<=16;a+=2)for(int b=-16;b<=16;b+=2) {
        if(!covers(float(a),float(b)))continue;
        unsigned seed=unsigned(a+17)*0x9e3779b9u ^ unsigned(b+17)*0x85ebca6bu ^ unsigned(beat+phase*5)*0x27d4eb2du;
        seed^=seed>>16;seed*=0x7feb352du;seed^=seed>>15;
        int sector=(a+16)/7+5*((b+16)/12);
        if(seed<out[sector].rank)out[sector]={a,b,seed};
    }
    return out;
}
}

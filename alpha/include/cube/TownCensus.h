#pragma once
// 2.2.11 town census (the player, 2.2.10: "There should be set npc's in the village that always exist ...
// Each npc should have their own purpose, job, things they do, housing, etc. The npc should be
// generated based on that info so they visually match what their purpose is"; "Someone talked to me
// like they were an old lady, but they were a young male elf").
//
// The people of a revision-7 town are its fixed spawns: one household per house lot (placeHousehold,
// living in that house, working at its counter, its door, its field or on its errands) and the ward's
// named residents (spawnWardResidents). This header is the record each of them is generated from and
// spoken for: sex (from the forename, so a name always matches the body), age band and job. It is a
// pure function of the creature id, its tag and its name, so the host (looks, gear) and every client
// (what they say, how they move) read the same person without any new replicated field.
#include "cube/RaceIds.h"
#include <cstring>

namespace cube::wollay::census {

enum Age { Young, Adult, Elder };
enum Job {
    Folk, Farmer, Fisher, Weaver, Cooper, Baker, Ostler, Shopkeeper, Smith, Innkeeper, Guard, Scout,
    Hauler, Mender, Merchant, Wayfarer, Porter, Lampwright, Apprentice, JobCount
};
struct Person { int job=Folk, age=Adult; bool female=false; bool valid=false; };

// Forenames used by the households (WardCounterMemory.inl buyerName), the regional wards
// (WardFamilies.h wardKinName) and the old ward's fixed residents. 1 = a woman's name.
inline int nameSex(const char *name) {
    struct Entry { const char *name; bool female; };
    static const Entry names[]={
        {"Alwen",1},{"Bera",1},{"Cael",0},{"Della",1},{"Enna",1},{"Farin",0},{"Garo",0},{"Hildi",1},
        {"Iven",0},{"Jessa",1},{"Kavi",0},{"Lotte",1},{"Mina",1},{"Noll",0},{"Ossa",1},{"Perran",0},
        {"Runa",1},{"Sella",1},{"Toren",0},{"Una",1},{"Venn",0},{"Willa",1},{"Yorin",0},{"Zeri",1},
        {"Arlo",0},{"Brana",1},{"Cora",1},{"Daro",0},{"Evin",0},{"Fia",1},{"Gilda",1},{"Harn",0},
        {"Iona",1},{"Jori",0},{"Kelda",1},{"Linn",1},{"Marae",1},{"Niva",1},{"Orla",1},{"Pella",1},
        {"Rado",0},{"Suma",1},{"Tilda",1},{"Ulli",0},{"Vara",1},{"Wren",1},{"Yara",1},{"Zenn",0},
        {"Astri",1},{"Borin",0},{"Ceris",1},{"Deni",1},{"Edda",1},{"Fennel",0},{"Gera",1},{"Hesta",1},
        {"Ilse",1},{"Jolan",0},{"Kest",0},{"Lenda",1},{"Miro",0},{"Nessa",1},{"Odo",0},{"Pola",1},
        {"Eda",1},{"Oren",0},{"Fen",0},{"Onno",0},{"Siv",1},{"Nyra",1},{"Asta",1},{"Rami",0},
        {"Bren",0},{"Leni",1},
        {"Elsa",1},{"Korren",0},{"Orrin",0},{"Merrit",0},{"Helvi",1},{"Alo",0},{"Mara",1},{"Tavi",1},
        {"Fenn",0},{"Neri",1},{"Lio",0},{"Pip",0}};
    if(!name || !name[0]) return -1;
    size_t n=0;
    while(n<16 && name[n] && name[n]!=' ') ++n;
    for(const auto &e:names)
        if(std::strlen(e.name)==n && std::strncmp(e.name,name,n)==0) return e.female?1:0;
    return -1;
}
inline bool femaleRace(int race) {
    switch(race) {
    case RaceElfFemale: case RaceHumanFemale: case RaceGoblinFemale: case RaceLizardmanFemale:
    case RaceDwarfFemale: case RaceOrcFemale: case RaceFrogmanFemale: case RaceUndeadFemale: return true;
    default: return false;
    }
}
// The same people (species), with the sex their name gives them. Non-humanoid races are kept.
inline int raceForName(int race,const char *name) {
    const int sex=nameSex(name);
    if(sex<0) return race;
    const bool f=sex==1;
    switch(race) {
    case RaceElfMale: case RaceElfFemale: return f?RaceElfFemale:RaceElfMale;
    case RaceHumanMale: case RaceHumanFemale: return f?RaceHumanFemale:RaceHumanMale;
    case RaceGoblinMale: case RaceGoblinFemale: return f?RaceGoblinFemale:RaceGoblinMale;
    case RaceLizardmanMale: case RaceLizardmanFemale: return f?RaceLizardmanFemale:RaceLizardmanMale;
    case RaceDwarfMale: case RaceDwarfFemale: return f?RaceDwarfFemale:RaceDwarfMale;
    case RaceOrcMale: case RaceOrcFemale: return f?RaceOrcFemale:RaceOrcMale;
    case RaceFrogmanMale: case RaceFrogmanFemale: return f?RaceFrogmanFemale:RaceFrogmanMale;
    default: return race;
    }
}
// Age band: a pure hash of the world seed and the creature id, held inside what the job allows
// (an apprentice is young; a keeper, a smith, a guard or an innkeeper is grown).
inline int ageOf(unsigned worldSeed,long long id,int job) {
    unsigned h=unsigned(id)^unsigned(id>>32)*0x9e3779b9u^worldSeed*0x85ebca6bu^0x41474531u;
    h^=h>>15;h*=0x2c1b3c6du;h^=h>>12;h*=0x297a2d39u;h^=h>>15;
    const unsigned roll=h%100u;
    if(job==Apprentice) return Young;
    if(job==Shopkeeper || job==Smith || job==Innkeeper || job==Guard || job==Merchant)
        return roll<26u?Elder:Adult;
    if(job==Scout || job==Porter || job==Hauler) return roll<34u?Young:Adult;
    return roll<28u?Young:roll<78u?Adult:Elder;
}

// Spoken lines may carry a voice constraint prefix "[..]" (ResidentChat.inl and householdLine):
//   y young only, a grown only (not young, not elder), e elder only,
//   Y not young, E not elder, f a woman, m a man.
// fits() says whether the line can come from this person and moves text past the prefix.
inline bool fits(const wchar_t *&text,const Person &p) {
    if(!text || text[0]!=L'[') return true;
    const wchar_t *c=text+1;
    bool ok=true;
    for(;*c && *c!=L']';++c) {
        switch(*c) {
        case L'y': ok=ok && p.age==Young; break;
        case L'a': ok=ok && p.age==Adult; break;
        case L'e': ok=ok && p.age==Elder; break;
        case L'Y': ok=ok && p.age!=Young; break;
        case L'E': ok=ok && p.age!=Elder; break;
        case L'f': ok=ok && p.female; break;
        case L'm': ok=ok && !p.female; break;
        default: break;
        }
    }
    text=*c?c+1:c;
    return ok || !p.valid;
}
// The first line from start (wrapping) that suits the speaker, its prefix removed; an
// unconstrained line always suits, so pools keep at least one.
inline const wchar_t *pick(const wchar_t *const *lines,unsigned count,unsigned start,const Person &p) {
    for(unsigned i=0;i<count;++i) {
        const wchar_t *t=lines[(start+i)%count];
        if(fits(t,p)) return t;
    }
    const wchar_t *t=lines[start%count];
    fits(t,p);
    return t;
}
// The chat voices (WollayResidents.h ChatVoiceKind order: cheerful, gruff, shy, nosy, worried,
// boastful, wry, kindly) a person can speak in: no gruff or wry youngsters, no shy or boastful
// elders, and the "dear"/"love" kindly voice only from an elder or a grown woman.
inline bool voiceFits(int voice,const Person &p) {
    if(!p.valid) return true;
    switch(voice) {
    case 1: case 6: return p.age!=Young;
    case 2: case 5: return p.age!=Elder;
    case 7: return p.age==Elder || (p.age==Adult && p.female);
    default: return true;
    }
}
}

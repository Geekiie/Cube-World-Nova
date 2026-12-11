#pragma once
namespace cube::cave_life {
enum Growth {NurseLog,Flowstone,ShelfFungus,StoneFan,ReedBed,CrystalSpray,BoneBed,Clinker,CoralBed,Rubble};
enum Drift {Pollen,Drips,Fireflies,Spores,Grit,Embers,BrineMist,Frost,Silk,DryLeaves};
struct Place {int look;Growth growth;Drift drift;};
inline const Place *of(int look) {
    static constexpr Place places[]={
        {0,NurseLog,Fireflies},{4,Flowstone,Drips},{8,ReedBed,Fireflies},{9,ShelfFungus,Spores},
        {10,StoneFan,Drips},{11,ShelfFungus,Drips},{12,ReedBed,Fireflies},{13,BoneBed,DryLeaves},
        {17,Rubble,Drips},{18,ReedBed,BrineMist},{24,NurseLog,Grit},{25,Flowstone,Grit},
        {26,ShelfFungus,Pollen},{27,CrystalSpray,BrineMist},{28,Flowstone,Drips},{33,NurseLog,Pollen},
        {34,CrystalSpray,Drips},{35,BoneBed,Grit},{44,Clinker,Embers},{45,CrystalSpray,Frost},
        {47,CoralBed,BrineMist},{49,ShelfFungus,Spores},{52,Rubble,Grit},{53,StoneFan,Grit},
        {64,CoralBed,BrineMist},{65,ReedBed,Fireflies},{67,Rubble,DryLeaves},{68,BoneBed,Grit},
        {71,ShelfFungus,Silk},{72,NurseLog,Pollen},{76,CrystalSpray,Grit},{77,Clinker,Embers},
        {78,BoneBed,Grit},{81,BoneBed,Grit},{85,Rubble,DryLeaves},{87,StoneFan,Grit},
        {95,CrystalSpray,Frost},{96,CoralBed,BrineMist},{98,Clinker,Grit},{99,NurseLog,Fireflies}
    };
    for(const auto &p:places)if(p.look==look)return &p;
    return nullptr;
}
}

namespace route_land=caverns::landscape;
route_land::Vault vaultAt(const Zone &z,int f) {
    const auto &g=route_land::grid(relief(z,f),false);
    return route_land::expeditionVault(g,sign(f),nullptr,pitchOf(z));
}
#include "ExpeditionStone.inl"
void vaultPanels(Zone &z,int f,const route_land::Vault &v,int phase,ServerUpdates *out) {
    const auto &g=galleries[z.m_depthPlan.themes[f]];
    for(int x=-4;x<=4;++x)for(int h=1;h<=7;++h)
        edit(z,z.m_depthTownX+v.x+x,z.m_depthTownY+v.y,base(z,f)+v.h+h,doorLeaf(x,h,phase,g),out);
}
void startVault(Zone &z,int f,ServerUpdates *out) {
    const auto v=vaultAt(z,f);
    if(!v.valid || z.m_depthTrimmed || (z.m_depthTownY+v.y)/256!=z.m_position[1] ||
       (z.m_depthTownX+v.x+4)/256<z.m_position[0] || (z.m_depthTownX+v.x-4)/256>z.m_position[0])return;
    if(!out){vaultPanels(z,f,v,4,nullptr);z.m_openingVaults&=~(1u<<f);return;}
    z.m_vaultPhase[f]=0;z.m_vaultClock[f]=0;z.m_openingVaults|=1u<<f;
}
void tickVaults(Zone &z,unsigned now,ServerUpdates &out) {
    for(int f=0;f<z.m_depthPlan.count;++f)if(z.m_openingVaults&(1u<<f)) {
        unsigned &last=z.m_vaultClock[f];
        if(!last){last=now;continue;}
        if(now-last<950u)continue;
        last=now;
        const auto v=vaultAt(z,f);
        const int phase=++z.m_vaultPhase[f];vaultPanels(z,f,v,phase,&out);
        if(owns(z,z.m_depthTownX+v.x,z.m_depthTownY+v.y)) {
            ServerUpdates::SoundPacket scrape;
            scrape.position={float(z.m_depthTownX+v.x),float(z.m_depthTownY+v.y),float(base(z,f)+v.h+3)};
            scrape.sound=SoundSlamGround;scrape.pitch=.46f+.04f*phase;scrape.volume=.64f;
            out.sounds.push_back(scrape);
        }
        if(phase>=4)z.m_openingVaults&=~(1u<<f);
    }
}
constexpr int VaultChest=12,ReturnWinch=13,VaultLamp=14,DenStone=15;
const route_land::RouteFooting *kitGround(const route_land::Grid &g,int reach) {
    const int i=route_land::fieldKitIndex(g,reach);
    return i>=0?&g.legs[reach].turns[i]:nullptr;
}
void syncJourney(Zone &z,const Ledger &s,ServerUpdates *out) {
    const bool initial=!z.m_depthLedgerReady;
    for(int f=0;f<z.m_depthPlan.count;++f) {
        const int stage=std::min(10,int(s.stage[f]&15));
        const bool prepared=kitPrepared(s.stage[f],stage);
        const bool clear=(s.clear&(1<<f))!=0;
        if(!initial && z.m_fieldKitHistory[f]==s.stage[f] && bool(z.m_depthCleared&(1<<f))==clear)continue;
        if(z.m_cavernLandscape && !z.m_depthTrimmed) {
            const auto v=vaultAt(z,f);
            if(v.valid)for(int i=0;i<5;++i) {
                const bool lit=clear || stage>=2*(i+1);
                edit(z,z.m_depthTownX+v.x+2*i-4,z.m_depthTownY+v.y,base(z,f)+v.h+8,
                     stone(lit?Color(115,218,187):Color(84,101,100),lit?13:BlockBuilding),out);
            }
        }
        z.m_fieldKitHistory[f]=s.stage[f];
        if(prepared)z.m_journeyPrepared|=1u<<f;else z.m_journeyPrepared&=~(1u<<f);
        z.m_journeyStage[f]=static_cast<unsigned char>(stage);
        for(int i=0;i<int(z.m_objects.size());++i) {
            auto &o=z.m_objects[i];
            if(!expeditionFixture(o.unused38) || ((o.unused38>>8)&15)!=f || (o.unused38&255)==VaultChest || (o.unused38&255)==Waystone)continue;
            const auto state=static_cast<unsigned char>(fixtureSignal(o.unused38&255,s.stage[f],clear));
            if(o.active==state)continue;
            o.active=state;
            o.transitionTime=0;
            if(out)out->objects.push_back(ServerUpdates::ZoneObjectPacket({z.m_position[0],z.m_position[1],i},o));
            z.m_modified=true;
        }
    }
}

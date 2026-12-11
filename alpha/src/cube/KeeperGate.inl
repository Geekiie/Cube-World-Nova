// Patch 712 (the player, 2026-12-07: "I explored the entire first floor of the dungeon, and I can't find the boss";
// "If this is supposed to be the gate to go down to the next floor, it looks like shit. I was imagining really
// cool, insanely massive custom modeled stone double doors that open when you kill the boss"; "I found the stairs
// down to the next floor. It was back by the entrance ... I dont even know when it opened").
//
// The keeper's doors of a linked floor (GrandStair.inl link_stair, CavernLandscape.inl): a pair of carved stone
// leaves, twenty-one wide, twenty-eight high and three thick, in the far wall of the keeper's arena, the only
// way on. Behind them lies the door hall (on the last floor the treasury), and from it the two stairs down to
// the next floor. They are terrain: carveFloors stands them closed, and when the floor's keeper falls the ring
// cut across both leaves lights in the floor's own colour, and then the leaves grind apart into the jambs a
// column at a time (the vault's phase fields of the zone carry the motion; the expedition vault does not exist
// on a linked floor). The edits are recorded, so the doors stay open over a deepen and for a later traveler.
// Included in town_depths after ExpeditionVault.inl.
void burst(ServerUpdates &out,const Point &p,Color color,int count,int sound,float pitch,float spread);
namespace keeper_gate {
namespace K=caverns::link_stair;
constexpr int Lit=1,Slides=K::DoorHalf+1,Open=Lit+Slides;
inline Color blend(Color a,Color b,float t) {
    Color c;
    for(int i=0;i<3;++i)c[i]=static_cast<unsigned char>(std::clamp(int(std::lround(float(a[i])+(float(b[i])-float(a[i]))*t)),0,255));
    return c;
}
inline Color shade(Color c,float k) {
    for(int i=0;i<3;++i)c[i]=static_cast<unsigned char>(std::clamp(int(std::lround(float(c[i])*k)),0,255));
    return c;
}
// The ring and the sign inside it, by a leaf's own column from the seam (0 at the seam) and height.
inline bool rune(int o,int h) {
    const float dx=float(o)+.5f,dy=float(h)-14.5f,d2=dx*dx+dy*dy;
    if(d2>=22.f && d2<37.f)return true;                       // the ring
    if(o==0 && h>=11 && h<=18)return true;                    // the stem, two wide across the seam
    if((o==1 && (h==12 || h==17)) || (o==2 && (h==13 || h==16)))return true;   // its barbs
    return o==8 && (h==14 || h==15);                          // a stud either side
}
// One block of the doors. a: across the opening (-DoorHalf..DoorHalf); h: 1..DoorTall over the threshold;
// layer: 0 the hall's face, 1 the core, 2 the arena's face; phase: 0 shut, Lit the ring alight, then one
// column open a phase until Open.
inline Block leaf(const Gallery &g,int a,int h,int layer,int phase,unsigned seed) {
    const bool left=a<=0;
    const int s=left?-a:a-1,width=left?K::DoorHalf+1:K::DoorHalf;
    const int o=s-(phase>Lit?phase-Lit:0);
    if(o<0)return air();
    const Color body=blend(g.wall,Color(176,170,160),.58f),trim=shade(body,.62f),iron=Color(70,68,78),
                bronze=Color(196,160,92),groove=shade(body,.8f);
    if(layer==1)return stone(shade(body,.7f),BlockBuilding);
    if(rune(o,h))return phase>=Lit?stone(g.glow,13):stone(shade(blend(g.glow,body,.72f),.62f),BlockBuilding);
    if(h<=1 || h>=K::DoorTall || o>=width-1)return stone(trim,BlockBuilding);
    if(h==6 || h==7 || h==22 || h==23)
        return stone((o%3==1 && (h==6 || h==23))?bronze:iron,BlockBuilding);
    if(o==0)return stone(trim,BlockBuilding);
    const float dx=float(o)+.5f,dy=float(h)-14.5f;
    if(dx*dx+dy*dy<22.f)return stone(shade(body,.88f),BlockBuilding);   // the sunk field inside the ring
    if(o==4 || o==7)return stone(groove,BlockBuilding);
    return stone(variation(body,caverns::hash(seed,o*2+(left?0:1),h),5),BlockBuilding);
}
}
// A linked floor's gate: gateW is how far along the floor's own stair the row w=0 of the link lies (link_stair
// counts w back toward the stair from there, the way the floor below counts along its own).
GateSite gateSite(const Zone &z,int f) {
    GateSite s;
    if(!linked(z) || f<0 || f>=z.m_depthPlan.count)return s;
    const auto &G=caverns::landscape::grid(relief(z,f),false);
    if(!G.linked)return s;
    s.valid=true;s.below=G.below;
    s.gateW=stairAlong(z,f,G.lairY)+G.lairR+keeper_gate::K::ArenaGap;
    return s;
}
int gateRow(const Zone &z,int f,const GateSite &s,int w) {return stairRow(z,f,s.gateW-w);}
// What carveFloors stands at a column of a linked floor's gate and halls (a across, w the link's row): the shut
// leaves, the lintel and jambs on the hall's side, the passage's ribs and lamps, and the lamps of the door hall,
// the two stairs down and the turning hall under them.
void keeperGateColumn(Field &field,int bed,const Gallery &g,unsigned seed,int a,int w,bool below) {
    namespace K=keeper_gate::K;
    using keeper_gate::blend;using keeper_gate::shade;
    const int aa=std::abs(a);
    const Color body=blend(g.wall,Color(176,170,160),.58f),trim=shade(body,.62f),pale=shade(body,1.12f);
    auto solidAt=[&](int h){const int i=h-field.m_baseZ;return i>=0 && i<field.m_size && field.m_blocks[i].isSolid();};
    if(K::doorRow(w) && aa<=K::DoorHalf) {
        support(field,bed-1,bed+K::DoorTall+6);
        put(field,bed,stone((aa%4==0 || w==K::DoorNear+1)?trim:pale,BlockBuilding));
        for(int h=1;h<=K::DoorTall;++h)put(field,bed+h,keeper_gate::leaf(g,a,h,w-K::DoorNear,0,seed));
        for(int h=K::DoorTall+1;h<=K::DoorTall+5;++h)put(field,bed+h,stone(h==K::DoorTall+1?trim:body,BlockBuilding));
    }
    // The hall's side of the wall the doors stand in: jambs, a lintel and a cornice, and a lit keystone.
    if(w==K::DoorNear && aa<=K::DoorHalf+4) {
        support(field,bed-1,bed+K::HallTall);
        if(aa>K::DoorHalf)for(int h=1;h<K::HallTall;++h) {
            const bool cap=h==K::DoorTall+1 || h==1 || h==K::DoorTall+4;
            put(field,bed+h,stone(aa==K::DoorHalf+4?trim:cap?trim:(aa==K::DoorHalf+2 && h%7==4)?g.vein:pale,BlockBuilding));
        }
        for(int h=K::DoorTall+1;h<=K::DoorTall+4;++h) {
            const bool key=aa<=1 && h>=K::DoorTall+2 && h<=K::DoorTall+3;
            put(field,bed+h,key?stone(g.glow,13):stone((h==K::DoorTall+1 || h==K::DoorTall+4)?trim:(aa%5==3?g.vein:pale),BlockBuilding));
        }
    }
    // The passage out of the arena: a rib of trim every fourth row, and lamps in its walls.
    if(w>=K::DoorNear+K::DoorThick && w<=K::ArenaGap+9) {
        if(aa==K::DoorHalf+1 && (w==K::DoorNear+K::DoorThick || (w-K::DoorNear)%6==0))
            for(int h=1;h<=K::DoorTall;++h)if(solidAt(bed+h))
                put(field,bed+h,(w!=K::DoorNear+K::DoorThick && (h==6 || h==17))?stone(g.glow,13):stone(trim,BlockBuilding));
    }
    // The lamps of the door hall and the turning hall, and of the two stairs between them.
    if(aa==K::LegOut+1) {
        if(w>K::LegTop && w<K::DoorNear && (w-K::LegTop)%5==3)
            for(const int h:{6,19})if(solidAt(bed+h))put(field,bed+h,stone(g.glow,13));
        if(below && w>K::TurnNear+K::FootRows && w<=K::LegTop && w%6==0) {
            const int h=bed+K::legRise(w)-caverns::landPitch+6;
            if(solidAt(h))put(field,h,stone({246,190,104},13));
        }
        if(below && w>=K::TurnFar && w<=K::TurnNear+K::FootRows && (w-K::TurnFar)%5==2) {
            const int h=bed+K::LegLevel-caverns::landPitch+6;
            if(solidAt(h))put(field,h,stone({246,190,104},13));
        }
    }
    if(below && w==K::TurnFar-1 && aa<=K::LegOut && aa%6==3) {
        const int h=bed+K::LegLevel-caverns::landPitch+6;
        if(solidAt(h))put(field,h,stone({246,190,104},13));
    }
}
bool gateInZone(const Zone &z,int f,const GateSite &s) {
    namespace K=keeper_gate::K;
    for(int k=0;k<K::DoorThick;++k)for(const int a:{-K::DoorHalf,K::DoorHalf})
        if(owns(z,ax(z,f,a),z.m_depthTownY+gateRow(z,f,s,K::DoorNear+k)))return true;
    return false;
}
void gatePanels(Zone &z,int f,const GateSite &s,int phase,ServerUpdates *out) {
    namespace K=keeper_gate::K;
    const auto plan=relief(z,f);
    const auto &g=paletteOf(plan);
    for(int k=0;k<K::DoorThick;++k) {
        const int wy=z.m_depthTownY+gateRow(z,f,s,K::DoorNear+k);
        for(int a=-K::DoorHalf;a<=K::DoorHalf;++a) {
            const int wx=ax(z,f,a);
            if(!owns(z,wx,wy))continue;
            for(int h=1;h<=K::DoorTall;++h)edit(z,wx,wy,base(z,f)+h,keeper_gate::leaf(g,a,h,k,phase,plan.seed),out);
        }
    }
}
// The keeper has fallen: with no one to see it the doors simply stand open; otherwise the opening starts.
void startGate(Zone &z,int f,ServerUpdates *out) {
    const auto s=gateSite(z,f);
    if(!s.valid || z.m_depthTrimmed || !gateInZone(z,f,s))return;
    if(!out){gatePanels(z,f,s,keeper_gate::Open,nullptr);z.m_openingVaults&=~(1u<<f);return;}
    z.m_vaultPhase[f]=0;z.m_vaultClock[f]=0;z.m_openingVaults|=1u<<f;
}
void tickGates(Zone &z,unsigned now,ServerUpdates &out) {
    namespace K=keeper_gate::K;
    for(int f=0;f<z.m_depthPlan.count;++f)if(z.m_openingVaults&(1u<<f)) {
        const auto s=gateSite(z,f);
        if(!s.valid){z.m_openingVaults&=~(1u<<f);continue;}
        unsigned &last=z.m_vaultClock[f];
        const int was=z.m_vaultPhase[f];
        if(last && now-last<(was<=keeper_gate::Lit?1700u:300u))continue;
        last=now?now:1u;
        const int phase=++z.m_vaultPhase[f];
        gatePanels(z,f,s,phase,&out);
        const int cx=ax(z,f,0),cy=z.m_depthTownY+gateRow(z,f,s,K::DoorNear+1);
        if(owns(z,cx,cy)) {
            const Point at(Fixed(cx)+.5f,Fixed(cy)+.5f,Fixed(base(z,f)+12));
            const auto &g=paletteOf(relief(z,f));
            if(phase==keeper_gate::Lit)burst(out,at,g.glow,26,SoundMagic02,.5f,5.f);
            else {
                ServerUpdates::SoundPacket scrape;
                scrape.position=plasma::Vector<3,float>(at);
                scrape.sound=phase==keeper_gate::Lit+1 || phase>=keeper_gate::Open?SoundGate:SoundSlamGround;
                scrape.pitch=phase>=keeper_gate::Open?.55f:.38f+.02f*float(phase);scrape.volume=phase>=keeper_gate::Open?1.f:.7f;
                if(phase%2==0 || phase>=keeper_gate::Open)out.sounds.push_back(scrape);
                // Dust from the threshold as the leaves drag.
                ServerUpdates::ParticlePacket dust;
                dust.position=Point(Fixed(cx)+.5f,Fixed(cy)+.5f,Fixed(base(z,f)+2));
                dust.acceleration={0,0,.6f};dust.color={.74f,.70f,.62f,.7f};
                dust.count=phase>=keeper_gate::Open?30:9;dust.size=.26f;dust.type=ParticleGlow;dust.spread=float(K::DoorHalf);
                out.particles.push_back(dust);
            }
        }
        if(phase>=keeper_gate::Open)z.m_openingVaults&=~(1u<<f);
    }
}
// The floors whose waystones are awake (Waystones.inl): the first always, the others by the ledger's spare bytes.
unsigned waystoneMask(const Ledger &s) {return 1u|unsigned(s.reserved[0])|(unsigned(s.reserved[1])<<8);}
void syncWaystones(Zone &z,const Ledger &s,ServerUpdates *out) {
    if(!linked(z))return;
    const unsigned mask=waystoneMask(s);
    for(int i=0;i<int(z.m_objects.size());++i) {
        auto &o=z.m_objects[i];
        if(!expeditionFixture(o.unused38) || (o.unused38&255)!=Waystone)continue;
        const unsigned char state=(mask>>((o.unused38>>8)&15))&1u;
        if(o.active==state)continue;
        o.active=state;o.transitionTime=0;
        if(out)out->objects.push_back(ServerUpdates::ZoneObjectPacket({z.m_position[0],z.m_position[1],i},o));
        z.m_modified=true;
    }
}

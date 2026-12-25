// The linked floor's sliding door occupies normal, solid terrain. The host
// removes only the strips the leaves have vacated. Their meshes are independent
// of the terrain batch so remeshing can never skip the visible movement.
namespace keeper_gate {
namespace K=caverns::link_stair;
static_assert(K::DoorHalf==shutter::Half && K::DoorTall==shutter::Height && K::DoorThick==shutter::Layers);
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
// The two leaves divide the odd opening at the seam between columns 0 and 1.
inline Color tile(const Gallery &g,int a,int h,int layer,unsigned seed) {
    const bool left=a<=0;
    const int o=left?-a:a-1,width=left?K::DoorHalf+1:K::DoorHalf;
    const Color body=blend(g.wall,Color(176,170,160),.58f),trim=shade(body,.62f),iron=Color(70,68,78),
                bronze=Color(196,160,92),groove=shade(body,.8f);
    if(layer==1)return shade(body,.7f);
    if(rune(o,h))return g.glow;
    if(h<=1 || h>=K::DoorTall || o>=width-1)return trim;
    if(h==6 || h==7 || h==22 || h==23)return (o%3==1 && (h==6 || h==23))?bronze:iron;
    if(o==0)return trim;
    const float dx=float(o)+.5f,dy=float(h)-14.5f;
    if(dx*dx+dy*dy<22.f)return shade(body,.88f);
    if(o==4 || o==7)return groove;
    return variation(body,caverns::hash(seed,o*2+(left?0:1),h),5);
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
        for(int h=1;h<=K::DoorTall;++h)
            put(field,bed+h,stone(keeper_gate::tile(g,a,h,w-K::DoorNear,seed),shutter::Panel));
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
// A strip is persisted just once, at the moment it becomes passable. The
// permanent clear bit wins even if the session ended part way through a slide.
void retract(Zone &z,int f,int begin,int end,ServerUpdates *out) {
    namespace K=keeper_gate::K;
    const int cy=z.m_keeperRows[f];
    if(!cy)return;
    for(int i=begin;i<end;++i)for(int a:{-i,i+1}) {
        if(a>K::DoorHalf)continue;
        const int wx=ax(z,f,a);
        for(int wy=cy-1;wy<=cy+1;++wy) {
            if(!owns(z,wx,wy))continue;
            const int day=out && end<shutter::Travel?shutter::CollisionOnly:-1;
            for(int h=1;h<=K::DoorTall;++h)edit(z,wx,wy,base(z,f)+h,air(),out,day);
        }
    }
}
void startGate(Zone &z,int f,ServerUpdates *out) {
    if(!z.m_keeperRows[f] || z.m_depthTrimmed)return;
    if(!out) {
        retract(z,f,0,shutter::Travel,nullptr);
        z.m_openingVaults&=~(1u<<f);
        return;
    }
    z.m_vaultPhase[f]=0;z.m_vaultClock[f]=0;z.m_openingVaults|=1u<<f;
}
void tickGates(Zone &z,unsigned now,ServerUpdates &out) {
    for(int f=0;f<z.m_depthPlan.count;++f)if(z.m_openingVaults&(1u<<f)) {
        const int cx=z.m_depthTownX,cy=z.m_keeperRows[f],bed=base(z,f);
        if(!cy || z.m_depthTrimmed){z.m_openingVaults&=~(1u<<f);continue;}
        const bool centre=owns(z,cx,cy);
        unsigned &start=z.m_vaultClock[f];
        auto &phase=z.m_vaultPhase[f];
        auto sound=[&](int id,float pitch,float volume,int height) {
            ServerUpdates::SoundPacket scrape;
            scrape.position={float(cx)+.5f,float(cy)+.5f,float(bed+height)};
            scrape.sound=id;scrape.pitch=pitch;scrape.volume=volume;
            out.sounds.push_back(scrape);
        };
        if(!phase) {
            start=now;phase=1;
            if(centre) {
                // A solid seam block cues the light on guests. Its regular
                // block update is also part of a mid-animation zone snapshot.
                const auto &g=paletteOf(relief(z,f));
                edit(z,cx,cy,bed+1,stone(g.glow,shutter::Wake),&out,shutter::CollisionOnly);
                sound(SoundMagic02,.54f,.72f,13);
            }
        }
        const int was=phase-1,opened=shutter::cleared(now-start);
        if(opened<=was)continue;
        retract(z,f,was,opened,&out);
        phase=static_cast<unsigned char>(1+opened);
        if(centre) {
            if(!was)sound(SoundGate,.48f,.85f,5);
            if(opened==shutter::Travel)sound(SoundSlamGround,.58f,.58f,2);
            // A few chips roll from the two shoes onto the arena threshold.
            // No glowing cloud centred behind the gate or repeated explosions.
            const auto &g=paletteOf(relief(z,f));
            for(int d:{-1,1}) {
                const int a=d<0?1-opened:std::min(shutter::Half,opened);
                ServerUpdates::ParticlePacket grit;
                grit.position={Fixed(ax(z,f,a))+.5f,Fixed(cy+(northOf(z,f)?-2:2))+.5f,Fixed(bed+1)+.22f};
                grit.acceleration={d*sign(f)*.42f,0.f,.7f};
                grit.color={g.wall[0]/510.f+.31f,g.wall[1]/510.f+.28f,g.wall[2]/510.f+.26f,.82f};
                grit.count=opened==shutter::Travel?5:2;grit.size=.115f;grit.type=ParticleLitCube;grit.spread=.46f;
                out.particles.push_back(grit);
            }
        }
        if(opened==shutter::Travel)z.m_openingVaults&=~(1u<<f);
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

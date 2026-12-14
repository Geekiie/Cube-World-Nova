// 2.2.224 points of interest on designed floors (CavernPoi.inl, notes2222x\poi-framework.md): their fixtures as zone
// objects, the puzzles, keys and locked chests, the doors a solved puzzle removes for good, and the place a traveler
// stands in. Included in town_depths after ExpeditionFixtures.inl; furnishWorksites ends with furnishPois, so these
// objects are the last of the fixed tail (Serializer.cpp walks back over them first).
//
// An object's tag: PoiMark | floor<<12 | site<<8 | its index in the floor grid's poiFixtures. unused17c: look<<8 | def,
// unused180: kind<<8 | arg (the text index of a part, read or key; a chest's tier). Both are set where the object is
// made, on the host and on every client alike (the grid is a pure function of the plan).
// The floor's state (per world, town and floor, in the world database): the solved sites and the keys taken. A
// puzzle's progress is its parts' own active state (saved with the zone as every object's is).
namespace dungeon_poi {
namespace L=caverns::landscape;
namespace P=caverns::landscape::poi;
// Patch 712: up to 32 sites a floor (version 2: eight bytes); a version 1 record (four bytes, eight sites) is read as it was.
struct State {unsigned char version=2,keys=0,spare0=0,spare1=0;unsigned solved=0;};
std::string stateKey(const Zone &z,int f) {
    return "nova/dungeon-poi/v1/"+std::to_string(z.m_depthTownX)+"/"+std::to_string(z.m_depthTownY)+"/"+std::to_string(f);
}
bool readState(World &w,const Zone &z,int f,State &s) {
    s=State{};
    if(w.m_client || !w.m_database.isOpen())return false;
    BytesIO raw;bool found=false;
    if(!w.m_database.readOptional(stateKey(z,f),raw,found))return false;
    if(found && raw.size()==int(sizeof(State)))std::memcpy(&s,raw.data(),sizeof(State));
    else if(found && raw.size()==4) {
        unsigned char old[4];std::memcpy(old,raw.data(),4);
        if(old[0]==1){s.solved=old[1];s.keys=old[2];}
    }
    if(s.version!=2)s=State{};
    return true;
}
bool saveState(World &w,const Zone &z,int f,const State &s) {
    return w.m_database.write(stateKey(z,f),reinterpret_cast<const char*>(&s),sizeof(State));
}
int floorOfTag(int tag){return (tag>>12)&15;}
int siteOfTag(int tag){return ((tag>>8)&15)|(int(unsigned(tag>>16)-unsigned(PoiMark>>16))<<4);}
int tagOf(int f,int site,int k){return (PoiMark+((site>>4)<<16))|(f<<12)|((site&15)<<8)|k;}
bool partKind(int kind){return kind==P::FixPart || kind==P::FixPlate;}
int fixtureOfTag(int tag){return tag&255;}
// The object's size for its kind (an Alpha object keeps its own model; this is its hit box).
plasma::Vector<3,float> sizeOf(int type) {
    switch(type) {
    case StaticObjectChest:return {3.f,2.f,2.f};
    case StaticObjectLever:return {2.f,2.f,2.f};
    case StaticObjectRuneStone:return {1.25f,1.25f,2.f};
    case StaticObjectCorpse:return {2.2f,1.2f,.9f};
    case StaticObjectSleepingMat:return {2.f,1.2f,.4f};
    case P::PlateObject:return {2.4f,2.4f,.45f};
    default:return {1.4f,1.4f,1.6f};
    }
}
// A chest's prize: tier 0 a small find, 1 a good one (blue from the third floor), 2 a great one (blue; purple from
// the fourth floor) with a second find.
void stock(Zone &z,int f,Zone::Object &chest,int tier,unsigned key) {
    chest.inventory.m_inventoryTabs.resize(5);
    const int theme=z.m_depthPlan.themes[f];
    const int level=(std::max)(1,int(z.cell.level))+3*f+1+tier;
    Item prize=fieldcraft::expeditionPrize(theme,int(key),level);
    prize.rarity=static_cast<unsigned char>(tier==0?ItemRarityGreen:tier==1?(f>=2?ItemRarityBlue:ItemRarityGreen):
                                            (f>=3?ItemRarityPurple:ItemRarityBlue));
    chest.inventory.add(prize);
    if(tier>=2) {
        Item second=fieldcraft::expeditionPrize(theme,int(key>>7),level);
        second.rarity=ItemRarityBlue;chest.inventory.add(second);
    }
}
// This floor's objects of one site (every zone of the town: a large site may cross a zone's edge).
template<class F> void siteObjects(World &w,const Zone &z,int f,int site,F fn) {
    sections(w,z.m_depthTownX,z.m_depthTownY,[&](Zone &s){
        for(int i=0;i<int(s.m_objects.size());++i){const int t=s.m_objects[i].unused38;
            if(poiFixture(t) && floorOfTag(t)==f && siteOfTag(t)==site)fn(s,i);}
    });
}
// The site's doors, opened for good in the zone `s` (each zone opens what it holds; the edits are recorded).
// Save the solved bit first, then retract the live geometry a layer at
// a time. Only world coordinates survive a tick, never streamed Zone pointers.
void lower(World &w,const Zone &z,int f,int site,ServerUpdates &out) {
    const auto &G=L::grid(relief(z,f),false);
    const unsigned now=unsigned(w.getClock());
    run::Door gate{z.m_depthTownX,z.m_depthTownY,f,site,now};
    for(const auto &q:G.poiVoxels) {
        if(!(q.type&P::DoorBit) || q.site!=site)continue;
        gate.blocks.push_back({ax(z,f,G.x0+q.cell%G.w),z.m_depthTownY+G.y0+q.cell/G.w,base(z,f)+q.h});
    }
    if(gate.blocks.empty())return;
    gate.prepare();
    const auto &first=gate.blocks.front();
    ServerUpdates::SoundPacket sound;
    sound.position={float(first[0]),float(first[1]),float(first[2])};
    sound.sound=SoundGate;sound.volume=.75f;sound.pitch=.85f;
    out.sounds.push_back(sound);
    run::state(w,w.m_name,w.m_generationSeed,now).doors.push_back(std::move(gate));
}
void motion(World &w,run::State &state,unsigned now,ServerUpdates &out) {
    auto &doors=state.doors;
    for(auto i=doors.begin();i!=doors.end();) {
        auto &d=*i;
        const int phase=d.position(now);
        if(phase>d.phase) {
            int dust=0;
            for(const auto &b:d.blocks) {
                const int layer=1+d.high-b[d.axis];
                if(layer<=d.phase || layer>phase)continue;
                Zone *s=w.zone(b[0]/256,b[1]/256);
                if(!s || s->m_depthTownX!=d.x || s->m_depthTownY!=d.y || s->m_depthTrimmed)continue;
                edit(*s,b[0],b[1],b[2],air(),&out);
                if(++dust<=3) {
                    ServerUpdates::ParticlePacket bits;
                    bits.position={Fixed(b[0])+.5f,Fixed(b[1])+.5f,Fixed(b[2])+.25f};
                    bits.color={.65f,.57f,.45f,.68f};bits.type=ParticleLitCube;
                    bits.count=4;bits.size=.10f;bits.spread=.45f;bits.acceleration={0.f,0.f,-2.f};
                    out.particles.push_back(bits);
                }
            }
            d.phase=phase;
        }
        if(d.phase==d.steps())i=doors.erase(i);
        else ++i;
    }
}

void openDoors(Zone &s,int f,int site,ServerUpdates *out) {
    if(!s.m_cavernLandscape || f<0 || f>=s.m_depthPlan.count)return;
    const auto p=relief(s,f);
    const auto &G=L::grid(p,false);
    for(const auto &q:G.poiVoxels) {
        if(!(q.type&P::DoorBit) || q.site!=site)continue;
        const int x=G.x0+q.cell%G.w,y=G.y0+q.cell/G.w;
        const int wx=ax(s,f,x),wy=s.m_depthTownY+y;
        if(owns(s,wx,wy))edit(s,wx,wy,base(s,f)+q.h,air(),out);
    }
}
}

void furnishPois(World &w,Zone &z) {
    namespace L=caverns::landscape;
    if(!z.m_cavernLandscape || z.m_depthTownX<0)return;
    for(int f=0;f<z.m_depthPlan.count && f<16;++f) {
        const auto p=relief(z,f);
        if(p.look<0 || !floor_design::of(p.look))continue;
        const auto &G=L::grid(p,false);
        if(G.pois.empty() || G.poiFixtures.empty())continue;
        dungeon_poi::State state;
        const bool known=dungeon_poi::readState(w,z,f,state);
        for(std::size_t k=0;k<G.poiFixtures.size() && k<256;++k) {
            const auto &q=G.poiFixtures[k];
            if(q.site>=G.pois.size() || q.site>31)continue;
            // Leave fixture indices intact for already solved sites and their chest seeds.
            if(q.kind==L::poi::FixRead && q.object==StaticObjectRuneStone)continue;
            if(q.kind==L::poi::FixScenery && ((q.object>=StaticObjectVase1 && q.object<=StaticObjectVase9) ||
                (q.object>=StaticObjectFlowerBox1 && q.object<=StaticObjectFlowerBox3)))continue;
            const int wx=ax(z,f,q.x),wy=z.m_depthTownY+q.y;
            if(!owns(z,wx,wy))continue;
            const auto &site=G.pois[q.site];
            // Patch 747: a rune stone or artifact that only stood in for scenery, to describe it, is not made (nor a
            // stone stool, which a dungeon place draws as a tread plate); real furniture stays, with nothing to press.
            if(q.kind==L::poi::FixScenery && (q.object==StaticObjectRuneStone || q.object==StaticObjectArtifact ||
                                              q.object==L::poi::PlateObject))continue;
            Zone::Object o;
            o.type=q.kind==L::poi::FixChest?int(StaticObjectChest):int(q.object);
            o.position={Fixed(wx)+.5f,Fixed(wy)+.5f,Fixed(base(z,f)+q.z)};
            o.size=dungeon_poi::sizeOf(o.type);
            const int rot=q.rot&3;
            o.rotation=sign(f)<0 && (rot&1)?rot^2:rot;   // the odd floors are mirrored across x
            o.unused38=dungeon_poi::tagOf(f,q.site,int(k));
            o.unused17c=(G.look<<8)|site.def;
            o.unused180=(q.kind<<8)|q.arg;
            o.unused184=q.slot;
            o.active=StaticObjectInactive;
            if(q.kind==L::poi::FixChest) {
                o.active=StaticObjectStockedChest;
                dungeon_poi::stock(z,f,o,q.arg,caverns::hash(p.seed,q.x,q.y)^unsigned(k)*0x9e37u);
                seatChest(w,z,o);   // patch 700: out of the blocks round it
            } else if(known) {
                if(dungeon_poi::partKind(q.kind) && ((state.solved>>q.site)&1))o.active=StaticObjectActive;
                if(q.kind==L::poi::FixKey && ((state.keys>>(q.slot&7))&1))o.active=StaticObjectActive;   // taken
            }
            z.m_objects.push_back(o);
        }
        if(known && state.solved)
            for(int s=0;s<int(G.pois.size()) && s<32;++s)if((state.solved>>s)&1)dungeon_poi::openDoors(z,f,s,nullptr);
    }
}

bool offersPoiAction(const Zone &z,int index) {
    const auto &o=z.m_objects[index];
    const int kind=(o.unused180>>8)&255;
    if(kind==caverns::landscape::poi::FixKey)return o.active!=StaticObjectActive;
    if(kind==caverns::landscape::poi::FixPlate)return false;   // woken by standing on it
    if(kind==caverns::landscape::poi::FixScenery)return false; // patch 747: furniture of the scene, nothing to press
    return true;
}
std::wstring poiPrompt(const Zone &z,int index) {
    namespace P=caverns::landscape::poi;
    const auto &o=z.m_objects[index];
    const int kind=(o.unused180>>8)&255,arg=o.unused180&255;
    if(kind==P::FixChest)return o.active==StaticObjectStockedChest?L"Open the chest":L"Empty chest";
    const P::Def *d=P::def((o.unused17c>>8)&255,o.unused17c&255);
    if(d && d->texts)return d->texts[arg];
    return kind==P::FixPart?L"Touch the stone":L"Examine";
}
bool operatePoi(World &w,Zone &z,Creature &player,int index,ServerUpdates &out) {
    namespace L=caverns::landscape;namespace P=caverns::landscape::poi;
    auto &o=z.m_objects[index];
    const int tag=o.unused38;
    const int f=dungeon_poi::floorOfTag(tag),siteIndex=dungeon_poi::siteOfTag(tag),k=dungeon_poi::fixtureOfTag(tag);
    if(w.m_client || player.m_entityData.hp<=0.f || player.m_entityData.hostilityType!=HostilityPlayer || f>=z.m_depthPlan.count)
        return true;
    const auto p=relief(z,f);
    const auto &G=L::grid(p,false);
    if(k>=int(G.poiFixtures.size()) || siteIndex>=int(G.pois.size()))return true;
    const auto &q=G.poiFixtures[std::size_t(k)];
    const P::Def *d=P::def(G.look,G.pois[std::size_t(siteIndex)].def);
    if(!d)return true;
    dungeon_poi::State state;
    if(!dungeon_poi::readState(w,z,f,state))return q.kind!=P::FixChest || (q.slot&(P::Locked|P::KeyLocked|P::Guarded))==0;   // no record: only a plain chest opens
    const P::Puzzle &puzzle=d->puzzle;
    const bool solvedBefore=(state.solved>>siteIndex)&1;
    const int look=G.look,def=G.pois[std::size_t(siteIndex)].def;
    // A line shown after the traveler interacts: a text of the def (>= 0) or PoiLine (< 0). Patch 747: words read off
    // a thing (`written`) stand over that thing; the cue carries its height in tenths (GameController's PoiPage).
    auto say=[&](int line,bool written=false) {
        ServerUpdates::ScarPassage cue{};
        cue.reply=PoiPage;cue.player=player.m_id;cue.worldSeed=w.getSeed();cue.position=o.position;
        cue.layer=look;cue.move=def;cue.archiveDone=line;
        if(written)cue.discoveries=unsigned(std::clamp(int(float(o.size[2])*10.f+.5f),1,80));
        out.scarPassages.push_back(cue);
    };
    const auto &t=deep_floors::themes[std::clamp(look,0,deep_floors::Count-1)];
    const Color shine(t.vein[0],t.vein[1],t.vein[2]);
    auto setPart=[&](Zone &s,int i,bool on) {
        auto &part=s.m_objects[i];
        part.active=on?StaticObjectActive:StaticObjectInactive;part.transitionTime=0;
        out.objects.push_back(ServerUpdates::ZoneObjectPacket({s.m_position[0],s.m_position[1],i},part));
        s.m_modified=true;
    };
    auto solve=[&]() {
        state.solved|=1u<<siteIndex;
        if(!dungeon_poi::saveState(w,z,f,state))return false;
        dungeon_poi::siteObjects(w,z,f,siteIndex,[&](Zone &s,int i){
            if(dungeon_poi::partKind((s.m_objects[i].unused180>>8)&255) && s.m_objects[i].active!=StaticObjectActive)setPart(s,i,true);});
        dungeon_poi::lower(w,z,f,siteIndex,out);
        burst(out,o.position,shine,14,SoundMagic02,1.25f,1.4f);
        if(puzzle.solved)say(PoiSolved);
        return true;
    };
    const bool keyHeld=puzzle.key>=0 && ((state.keys>>(puzzle.key&7))&1);
    switch(q.kind) {
    case P::FixRead:
        say(q.arg+1,true);
        burst(out,o.position,shine,3,SoundMagic02,.9f,.5f);
        return true;
    case P::FixKey: {
        const int slot=q.slot&7;
        if((state.keys>>slot)&1){o.active=StaticObjectActive;return true;}
        state.keys|=static_cast<unsigned char>(1u<<slot);
        if(!dungeon_poi::saveState(w,z,f,state))return true;
        setPart(z,index,true);
        say(q.arg+1);
        burst(out,o.position,shine,8,SoundPickup,1.1f,.7f);
        return true;
    }
    case P::FixChest: {
        if(o.active!=StaticObjectStockedChest)return false;   // the native chest (empty)
        // Patch 712: a guarded chest stays shut while a foe lives within its site. Once won it stays won.
        if((q.slot&P::Guarded) && !solvedBefore) {
            const auto &site=G.pois[std::size_t(siteIndex)];
            const float sx=float(ax(z,f,site.x))+.5f,sy=float(z.m_depthTownY+site.y)+.5f,reach=float(site.r+6);
            bool alive=false;
            for(const auto &entry:w.m_creatures) {
                const Creature *c=entry.second;
                if(!c || c->m_entityData.hostilityType!=HostilityEnemy || c->m_entityData.hp<=0.f)continue;
                const float dx=float(c->m_entityData.position[0])-sx,dy=float(c->m_entityData.position[1])-sy;
                const float dz=float(c->m_entityData.position[2])-float(o.position[2]);
                if(dx*dx+dy*dy<=reach*reach && std::abs(dz)<14.f){alive=true;break;}
            }
            if(alive) {
                say(PoiGuarded);
                burst(out,o.position,Color(200,70,50),4,SoundLever,.6f,.5f);
                return true;
            }
            state.solved|=1u<<siteIndex;
            if(!dungeon_poi::saveState(w,z,f,state))return true;
            dungeon_poi::lower(w,z,f,siteIndex,out);
            burst(out,o.position,shine,10,SoundMagic02,1.1f,1.2f);
            return false;
        }
        // A locked site with no puzzle of its own opens to its key.
        if(!solvedBefore && puzzle.kind==P::PuzzleNone && keyHeld)solve();
        const bool solved=(state.solved>>siteIndex)&1;
        const bool puzzleLock=(q.slot&P::Locked)!=0,keyLock=(q.slot&P::KeyLocked)!=0;
        const bool open=(!puzzleLock || solved) && (!keyLock || keyHeld || solved);
        if(open) {
            for(const auto &door:run::state(w,w.m_name,w.m_generationSeed,unsigned(w.getClock())).doors)
                if(door.x==z.m_depthTownX && door.y==z.m_depthTownY && door.f==f && door.site==siteIndex)return true;
            return false; // the native loot transaction
        }
        say(keyLock && !puzzleLock?PoiNeedsKey:puzzle.clue?PoiClue:PoiLocked);
        burst(out,o.position,Color(180,90,60),3,SoundLever,.6f,.4f);
        return true;
    }
    case P::FixPart: case P::FixPlate: break;
    default: return true;
    }
    // ---- a puzzle part ----
    if(solvedBefore){if(puzzle.solved)say(PoiSolved);return true;}
    if(puzzle.kind==P::PuzzleNone) {
        if(puzzle.key>=0 && keyHeld){setPart(z,index,true);solve();return true;}
        say(puzzle.key>=0?PoiNeedsKey:puzzle.clue?PoiClue:PoiLocked);
        return true;
    }
    // The site's parts (by slot), across the town's zones.
    struct Part {Zone *s;int i;int slot;};
    std::vector<Part> parts;
    dungeon_poi::siteObjects(w,z,f,siteIndex,[&](Zone &s,int i){
        if(dungeon_poi::partKind((s.m_objects[i].unused180>>8)&255))parts.push_back({&s,i,s.m_objects[i].unused184&255});});
    int total=0;
    for(const auto &fx:G.poiFixtures)if(fx.site==siteIndex && dungeon_poi::partKind(fx.kind))++total;
    if(puzzle.parts>0)total=(std::min)(total,int(puzzle.parts));
    auto lit=[&](){int n=0;for(const auto &a:parts)if(a.s->m_objects[a.i].active==StaticObjectActive)++n;return n;};
    auto reset=[&](){for(const auto &a:parts)if(a.s->m_objects[a.i].active!=StaticObjectInactive)setPart(*a.s,a.i,false);};
    const int slot=q.slot;
    if(o.active==StaticObjectActive)return true;   // already set: nothing more until the rest are
    const int before=lit();
    if(puzzle.kind==P::PuzzleOrder) {
        const int length=puzzle.order?int(std::strlen(puzzle.order)):0;
        const int want=before<length?puzzle.order[before]-'0':-1;
        if(slot!=want) {
            reset();say(PoiWrong);
            burst(out,o.position,Color(150,80,70),4,SoundLever,.55f,.5f);
            return true;
        }
        setPart(z,index,true);
        burst(out,o.position,shine,5,SoundLever,.8f+.1f*before,.6f);
        if(before+1>=length)solve();
        else if(before==0 && puzzle.clue)say(PoiClue);
        return true;
    }
    if(puzzle.kind==P::PuzzleTimed) {
        // Every part within `seconds` of the first: a part set longer ago has gone out again.
        bool lapsed=false;
        for(const auto &a:parts){const auto &b=a.s->m_objects[a.i];
            if(b.active==StaticObjectActive && b.transitionTime>int(puzzle.seconds)*1000)lapsed=true;}
        if(lapsed){reset();say(PoiLapsed);}
    }
    setPart(z,index,true);
    burst(out,o.position,shine,5,SoundLever,.85f,.6f);
    const int now=lit();
    if(now>=total && total>0)solve();
    else if(now==1 && puzzle.clue)say(PoiClue);
    return true;
}
// Patch 712: a tread plate wakes under a traveler who steps onto it (TownDepths step()).
void treadPlates(World &w,Zone &z,Creature &c,int f,ServerUpdates &out) {
    static std::map<long long,std::array<int,3>> last;
    const auto &p=c.m_entityData.position;
    const std::array<int,3> cell{int(p[0]),int(p[1]),int(p[2])};
    auto &was=last[c.m_id];
    if(was==cell)return;
    was=cell;
    for(int i=0;i<int(z.m_objects.size());++i) {
        const auto &o=z.m_objects[i];
        if(!poiFixture(o.unused38) || o.active==StaticObjectActive || ((o.unused180>>8)&255)!=caverns::landscape::poi::FixPlate ||
           dungeon_poi::floorOfTag(o.unused38)!=f)continue;
        const float dx=float(p[0]-o.position[0]),dy=float(p[1]-o.position[1]),dz=float(p[2]-o.position[2]);
        if(std::abs(dx)>1.3f || std::abs(dy)>1.3f || dz<-.6f || dz>2.2f)continue;
        operatePoi(w,z,c,i,out);
        return;
    }
}
// The point of interest at a position (the place shown on arrival and its Field guide line).
bool poiPlace(World &w,int px,int py,int pz,int &look,int &def,const char *&key,const char *&guide,const wchar_t *&name) {
    namespace L=caverns::landscape;
    const Point position(Fixed(px)+.5f,Fixed(py)+.5f,Fixed(pz));
    auto *z=w.zone(int(position[0])/256,int(position[1])/256);
    if(!z || !z->m_cavernLandscape || z->m_depthTownX<0)return false;
    const int f=elevationFloor(*z,position);
    if(f<0 || f>=z->m_depthPlan.count)return false;
    const auto p=relief(*z,f);
    if(!p.landscape || p.look<0)return false;
    const auto &G=L::grid(p,false);
    if(G.pois.empty())return false;
    const int u=(int(position[0])-z->m_depthTownX)*sign(f),v=int(position[1])-z->m_depthTownY;
    const int k=L::poi::siteAt(G,u,v);
    if(k<0)return false;
    const L::poi::Def *d=L::poi::def(G.look,G.pois[std::size_t(k)].def);
    if(!d)return false;
    look=G.look;def=G.pois[std::size_t(k)].def;key=d->key;guide=d->guide;name=d->name;
    return true;
}
// The line a PoiPage reply names (GameController speaks it after the traveler interacts).
std::wstring poiLine(int look,int def,int line) {
    namespace P=caverns::landscape::poi;
    const P::Def *d=P::def(look,def);
    if(!d)return {};
    switch(line) {
    case PoiClue:return d->puzzle.clue?d->puzzle.clue:L"";
    case PoiSolved:return d->puzzle.solved?d->puzzle.solved:L"Something gives way with a long grinding sigh.";
    case PoiLocked:return L"It won't open. Something here holds it shut.";
    case PoiNeedsKey:return L"It's locked fast. There must be a key somewhere on this floor.";
    case PoiWrong:return L"Everything falls quiet again. That was not the way.";
    case PoiLapsed:return L"The first ones have gone dark again. Too slow.";
    case PoiGuarded:return L"Its keepers still stand. It will not open while they live.";
    default:break;
    }
    if(line>=0 && d->texts)return d->texts[line];
    return {};
}

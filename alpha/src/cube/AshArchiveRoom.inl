// Included in WollayScar's private namespace so the chambers use the host's
// existing passage, persistence, native furniture, and terrain operations.
Block archiveBlock(ash::Material m,int wing,int x,int y,int h) {
    constexpr unsigned char walls[][3]={{117,105,87},{76,98,103},{95,81,79},{92,87,77},
        {80,89,65},{96,83,79},{84,82,104},{106,83,70},{87,78,93}};
    // Floor, glazed tile, lamp glass and structural trim are quarried locally.
    static const Color paving[]={{157,133,104},{91,125,133},{121,104,97},{126,112,92},
        {114,126,86},{134,108,91},{103,113,138},{142,112,86},{126,116,136}};
    static const Color glazed[]={{200,166,108},{118,178,174},{175,123,95},{169,146,94},
        {157,165,105},{197,152,108},{145,159,197},{190,144,91},{177,155,181}};
    static const Color flame[]={{240,191,120},{144,208,215},{244,153,99},{243,186,110},
        {178,215,128},{246,183,116},{161,192,238},{240,173,103},{212,185,227}};
    Color c(walls[wing][0],walls[wing][1],walls[wing][2]);
    const int pattern=((x+117)/5+(y+91)/3+h/3)%4;
    int type=BlockBuilding|(1<<BlockFlagInterior);
    switch(m) {
    case ash::Air: c={119,0,0}; type=BlockAir|(1<<BlockFlagInterior); break;
    case ash::Water: c={65,122,144}; type=BlockWater|(1<<BlockFlagInterior)|(1<<BlockFlagUnderwater); break;
    case ash::Paving: {
        const int row=(y+90)/4,stone=(x+110+3*(row%2))/7;
        const int shade=((row*5+stone*3)%5)*2;
        c=paving[wing];
        for(int i=0;i<3;++i)c[i]=static_cast<unsigned char>(c[i]-shade);
        break;
    }
    case ash::Inlay: c=glazed[wing];break;
    case ash::Light: c=flame[wing];type=13|(1<<BlockFlagInterior);break;
    case ash::Trim: c={151,126,91};break;
    case ash::Door: case ash::Metal: c={105,115,111};break;
    case ash::Paper: c={168,145,98};break;
    case ash::Wood: c={99,75,60};break;
    default: break;
    }
    if(m!=ash::Air && m!=ash::Water)
        for(int i=0;i<3;++i) c[i]=static_cast<unsigned char>(c[i]+pattern*3);
    return Block(c,static_cast<unsigned char>(type));
}
void archiveSector(World &w,Zone &z,const CrownPlan &crown,int slot) {
    const auto p=ash::plan(crown.key,-slot);
    const int cx=z.m_position[0]*256+128,cy=z.m_position[1]*256+128;
    int bed=z.m_fields[0].m_baseZ;
    for(int y=-83;y<=83;++y) for(int x=-105;x<=105;++x)
        bed=std::min(bed,z.m_fields[(y+128)*256+128+x].m_baseZ);
    bed-=42;
    if(const auto *r=w.getRecord(cx/2048,cy/2048))
        if(r->kind==Region::Record::SceneryCity && std::abs(cx-int(r->center[0]))<176 &&
           std::abs(cy-int(r->center[1]))<145)
            bed=std::min(bed,int(r->height)-caverns::pitch*16-50);
    constexpr int palette[]={1,2,5,4,3,1,0,4,5};
    z.m_scarBed=bed; z.m_scarBiome=palette[p.wing]; z.m_scarKey=crown.key;
    z.m_scarBasin=slot; z.m_scarPhase=scarPhase(w.m_day,w.m_time);
    // Dress the exposed rock around each gallery as well as its floor. The
    // solid boundary keeps the original collision silhouette and roof intact.
    for(int y=-83;y<=83;++y) for(int x=-105;x<=105;++x) {
        const auto c=ash::column(p,x,y);
        if(!c.open) {
            int lo=80,hi=-1;
            constexpr WardPoint around[]={{-1,0},{1,0},{0,-1},{0,1}};
            for(auto q:around) {
                const auto face=ash::column(p,x+q.u,y+q.v);
                if(face.open) {lo=std::min(lo,face.floor);hi=std::max(hi,face.roof);}
            }
            if(hi<=lo)continue;
            auto &f=z.m_fields[(128+y)*256+128+x];
            // The host samples terrain below a field as implicit rock. Give
            // that rock explicit voxels only where a gallery exposes its face.
            int grow=f.m_baseZ-(bed+lo);
            if(grow>0) {
                f.resize(f.m_size+grow,grow);
                std::fill(f.m_blocks,f.m_blocks+grow,archiveBlock(ash::Stone,p.wing,x,y,0));
            }
            const int end=std::min(hi,f.m_baseZ+f.m_size-1-bed);
            for(int h=lo;h<=end;++h) {
                const int rise=h-lo;
                auto material=ash::Stone;
                if(rise==1 || h==hi-2)material=ash::Trim;
                else if(rise==5 && (x+y+190)%16<3)material=ash::Inlay;
                f.m_blocks[bed+h-f.m_baseZ]=archiveBlock(material,p.wing,x,y,h);
            }
            continue;
        }
        auto &field=z.m_fields[(128+y)*256+128+x];
        int grow=field.m_baseZ-(bed+c.floor-1);
        if(grow>0) {
            field.resize(field.m_size+grow,grow);
            std::fill(field.m_blocks,field.m_blocks+grow,archiveBlock(ash::Stone,p.wing,x,y,0));
        }
        for(int h=c.floor;h<=c.roof;++h)
            field.m_blocks[bed+h-field.m_baseZ]=archiveBlock(ash::fill(p,c,x,y,h,z.m_scarPhase),p.wing,x,y,h);
    }
    auto height=[&](WardPoint q) {return bed+ash::column(p,q.u,q.v).floor;};
    auto point=[&](WardPoint q){return WardPoint{cx+q.u,cy+q.v};};
    auto fitted=[&](WardPoint q,S role,int sprite){station(z,point(q),height(q),role,sprite);};
    auto furnish=[&](WardPoint q,int sprite,int angle){
        Zone::Object o; o.type=sprite;o.position=at(point(q),height(q)+1);
        o.size={1.5f,1.5f,2.f};o.rotation=float(angle);z.m_objects.push_back(o);
    };
    fitted({-92,0},S::Exit,StaticObjectLever);
    fitted({-83,4},S::Back,StaticObjectStatue);
    fitted({-74,1},S::Inscription,StaticObjectDesktop);
    fitted({92,0},S::Deeper,StaticObjectLever);
    fitted(ash::cache(p),S::Hidden,StaticObjectOpenCrate);
    constexpr int presses[]={StaticObjectStoneTable,StaticObjectLever,StaticObjectDesktop};
    fitted(ash::press(p),static_cast<S>(int(S::Watermark)+p.sector/2),presses[p.sector/2]);
    auto support=[&](WardPoint q,int h,ash::Material material) {
        const auto c=ash::column(p,q.u,q.v);
        if(!c.open || h<=c.floor || h>=c.roof)return;
        auto &field=z.m_fields[(128+q.v)*256+128+q.u];
        field.m_blocks[bed+h-field.m_baseZ]=archiveBlock(material,p.wing,q.u,q.v,h);
    };
    auto hangLamp=[&](WardPoint q,int h,float scale) {
        Zone::Plant lamp;
        lamp.position=at(point(q),h);
        lamp.type=PlantLantern02;lamp.rotation=0;lamp.scale=scale;lamp.flags=1<<PlantFlagEmissive;
        lamp.daylight=255.f;
        static const plasma::Vector<3,float> glass[]={{.98f,.76f,.45f},{.54f,.86f,.94f},
            {.98f,.65f,.40f},{.93f,.74f,.49f},{.70f,.88f,.53f},{.96f,.76f,.53f},
            {.65f,.77f,.99f},{.97f,.69f,.44f},{.83f,.69f,.93f}};
        lamp.color=glass[p.wing];z.m_plants.push_back(lamp);
    };
    for(int i=1;i<=4;++i) for(int side:{-1,1}) {
        WardPoint q=ash::orient(p,ash::nodes[i],side<0?p.upper[i]:p.lower[i]);
        hangLamp({q.u+3,q.v},height({q.u+3,q.v})+4,.10f);
        WardPoint stem{q.u+3,q.v};
        int footing=ash::column(p,stem.u,stem.v).floor;
        for(int h=1;h<=3;++h)support(stem,footing+h,h==2?ash::Inlay:ash::Metal);
        int sign=(q.v<0?-1:1);
        WardPoint alcove{q.u+5,q.v+sign*7};
        constexpr int props[]={StaticObjectShelf2,StaticObjectBarrel,StaticObjectCastleShelf2,StaticObjectFurnace,
            StaticObjectFlowerBox1,StaticObjectWorkbench,StaticObjectStoneShelf2,StaticObjectAnvil,StaticObjectStoneTable};
        auto c=ash::column(p,alcove.u,alcove.v);
        if(c.open && !c.wet && !c.masonry && std::abs(alcove.u-ash::press(p).u)+std::abs(alcove.v-ash::press(p).v)>5)
            furnish(alcove,props[p.wing],side<0?180:0);
    }
    // Flush colored tiles lead through the nave and up to its moving shutter.
    // Recessed glass lamps on short posts leave the central seven blocks clear.
    for(int x : {-70,-35,35,70}) {
        for(int y : {-5,5}) {
            const int floor=ash::column(p,x,y).floor;
            support({x,y},floor+1,ash::Metal);
            support({x,y},floor+2,ash::Light);
            support({x,y},floor+3,ash::Trim);
        }
    }
    if(p.sector==ash::Sectors-1) {
        // Four short bronze lamp standards mark the corners of the keeper's
        // court. Keep both gallery entrances and the fighting circle clear.
        for(int dx:{-13,13}) for(int v:{-11,11}) {
            WardPoint q{ash::CounterweightX+dx,v};
            const int floor=ash::column(p,q.u,q.v).floor;
            for(int h=1;h<6;++h)support(q,floor+h,h==1 || h==5?ash::Trim:ash::Metal);
            hangLamp(q,bed+floor+6,.14f);
        }
    }
    if(p.sector==0 || slot==-ash::Rooms) {
        furnish({-94,6},StaticObjectSleepingMat,90);furnish({-88,-8},StaticObjectCampfire,0);
        furnish({-93,-4},StaticObjectBench,90);
    }
    constexpr int sentries[]={RaceSkeleton,RaceSpitter,RaceFrightener,RaceInsectGuard,RacePlantCreature,
        RaceRockling,RaceSpectrino,RaceFireBeetle,RaceSkeleton};
    constexpr int guardians[]={RaceTroll,RaceSeaCrab,RaceLich,RaceGolem,RaceDevourer,
        RaceMinotaur,RaceDjinn,RaceEmberGolem,RaceRuneGiant};
    const char *names[]={"Warden of Petitions","Master of the Weir","Cinder Librarian","The Boiler Tender","Keeper of Cuttings",
        "The Typefounder","Keeper of the Pitch","The Bell Caster","Witness of the Last Name"};
    auto spawn=[&](WardPoint q,bool guardian,int index) {
        auto *s=new Spawn;
        s->position=at(point(q),height(q)+1);s->hostilityType=HostilityEnemy;
        s->level=8+(-slot-1)*2/3;s->spawnRadius=guardian?36.f:25.f;
        s->race=guardian?guardians[p.wing]:sentries[p.wing];s->rarity=guardian?2:0;
        s->questZone={slot,palette[p.wing],guardian?ScarGuardian:ScarDenizen};
        if(guardian) s->setName(names[p.wing]);
        else fieldcraft::identify(*s,rarity::pickSpecies(palette[p.wing],caverns::hash(p.key,index,p.wing)));
        z.m_spawns.push_back(s);
    };
    for(int i=1;i<=4;++i) {
        spawn(ash::orient(p,ash::nodes[i],p.upper[i]),false,2*i);
        if(p.sector>0 || i%2==0) spawn(ash::orient(p,ash::nodes[i],p.lower[i]),false,2*i+1);
    }
    if(p.sector==ash::Sectors-1) {
        // A pair of amber counterweights above the keeper identifies the final
        // lift from either aisle. All the existing furniture keeps its save index.
        for(int side : {-1,1}) {
            for(int y=11;y<=13;++y) for(int x=ash::CounterweightX-1;x<=ash::CounterweightX+1;++x) {
                const auto c=ash::column(p,x,side*y);
                auto &field=z.m_fields[(128+side*y)*256+128+x];
                for(int h=c.roof-7;h<c.roof;++h) {
                    const bool chain=h>c.roof-5;
                    if (chain && (x!=ash::CounterweightX || y!=12)) continue;
                    auto metal=(h==c.roof-6)?ash::Light:ash::Metal;
                    field.m_blocks[bed+h-field.m_baseZ]=archiveBlock(metal,p.wing,x,side*y,h);
                }
            }
        }
        if(slot==foundry::sector) {
            // Append beyond the original folio, lifts and secret. The casting
            // hangs over the marked plinth, above both gallery approaches.
            z.m_typefoundry.first=int(z.m_objects.size());
            for(int i=0;i<4;++i) {
                WardPoint q{foundry::x(i),foundry::y(i)};
                Zone::Object casting;
                casting.type=StaticObjectStoneTable;casting.unused38=ScarMark|int(S::Counterweight);
                casting.position=at(point(q),height(q)+1);casting.rotation=i%2;
                casting.size={2.f,2.f,14.f};casting.active=foundry::Waiting+1;
                z.m_objects.push_back(casting);
                const auto cell=ash::column(p,q.u,q.v);
                for(int h=cell.floor+14;h<cell.roof;++h)support(q,h,h%4==0?ash::Trim:ash::Metal);
                for(int dx=-2;dx<=2;++dx)for(int dy=-2;dy<=2;++dy)if(std::abs(dx)+std::abs(dy)<=2)
                    support({q.u+dx,q.v+dy},cell.roof-1,ash::Metal);
            }
        }
        if(slot==bellcasting::Sector) {
            z.m_archiveApparatus.first=int(z.m_objects.size());
            for(int i=0;i<2;++i) {
                const int outside=i?1:-1;
                WardPoint rim{bellcasting::x(i),bellcasting::y(i)};
                fitted(rim,i?S::AltoMould:S::TenorMould,StaticObjectAnvil);
                z.m_objects.back().rotation=i?0:2;
                // The shell behind the striking block is built up in visible
                // courses. A wax face with two dark eye holes sits in its mouth.
                const int mx=rim.u,my=rim.v+outside*3;
                const int floor=ash::column(p,mx,my).floor;
                const int crown=i?5:6;
                for(int h=1;h<=crown;++h) {
                    const int radius=h<3?3:h<crown?2:1;
                    for(int a=-radius;a<=radius;++a)for(int b=-radius;b<=radius;++b) {
                        const int ring=std::max(std::abs(a),std::abs(b));
                        if(ring!=radius || std::abs(a)+std::abs(b)>radius*2-1)continue;
                        if(b*outside<0 && std::abs(a)<=1 && h<=3)continue;
                        support({mx+a,my+b},floor+h,h==1 || h==crown?ash::Trim:ash::Metal);
                    }
                }
                for(int a=-1;a<=1;++a)for(int h=1;h<=4;++h) {
                    if(h==3 && a)continue;
                    support({mx+a,my},floor+h,h==1?ash::Trim:ash::Paper);
                }
                hangLamp({mx,my+outside},bed+floor+crown+1,.10f);
            }
            // A low stone cistern behind the wheel leaves its court-facing
            // rim and both side approaches clear for a second traveler.
            const int wx=bellcasting::x(bellcasting::Trough),wy=bellcasting::y(bellcasting::Trough);
            fitted({wx,wy},S::QuenchWheel,StaticObjectLever);
            const int floor=ash::courtFloor(p);
            for(int dx=-5;dx<=-2;++dx)for(int dy=-2;dy<=2;++dy) {
                const bool lip=dx==-5 || dx==-2 || std::abs(dy)==2;
                support({wx+dx,wy+dy},ash::column(p,wx+dx,wy+dy).floor+1,lip?ash::Trim:ash::Water);
            }
            hangLamp({wx-4,wy},bed+floor+3,.08f);
        }
        if(slot==pitchcourt::Sector) {
            z.m_archiveApparatus.first=int(z.m_objects.size());
            for(int side=0;side<2;++side) {
                WardPoint handle{pitchcourt::x(side),pitchcourt::y(side)};
                fitted(handle,side?S::TrebleStop:S::BassStop,StaticObjectLever);
                auto &stop=z.m_objects.back();stop.rotation=side?2:0;
                const int outside=side?1:-1;
                // Each bank has three recording-organ pipes, a common wind chest,
                // a glazed lip and an open front facing the lever and the court.
                for(int tube=0;tube<3;++tube) {
                    const int x=handle.u+(tube-1)*3,y=handle.v+outside*3;
                    const int floor=ash::column(p,x,y).floor;
                    const int top=(side?5:7)+tube*2;
                    for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy) {
                        WardPoint foot{x+dx,y+dy};
                        for(int h=1;h<=top;++h) {
                            bool core=dx==0 && dy==0;
                            bool lip=dx==0 && dy==-outside && (h==3 || h==4);
                            if((core && h>2) || lip)continue;
                            auto material=(h==top || h==2)?ash::Trim:h==5 && dy==-outside?ash::Light:ash::Metal;
                            support(foot,floor+h,material);
                        }
                    }
                    hangLamp({x,y-outside},bed+floor+5,side?.075f:.10f);
                }
            }
        }
        if(slot==-ash::Rooms) {
            // Append after every old reading, mat and lift. Three different
            // bindings rest beside the nave and its two balcony entrances.
            z.m_archiveApparatus.first=int(z.m_objects.size());
            for(int i=0;i<3;++i) {
                const auto stand=ash::nameStand(i);
                fitted(stand,static_cast<S>(int(S::WaterLedger)+i),StaticObjectStoneTable);
                auto &lectern=z.m_objects.back();lectern.rotation=i==1?2:0;
                const int side=stand.v<0?-1:1;
                const WardPoint leaf{stand.u,stand.v+side*3};
                const int h=ash::column(p,leaf.u,leaf.v).floor;
                // Two pale folios open around a raised binding, backed by a
                // bracket and a different maker's mark on each spine.
                for(int x=-2;x<=2;++x) {
                    support({leaf.u+x,leaf.v},h+1,ash::Trim);
                    support({leaf.u+x,leaf.v},h+2,ash::Paper);
                    support({leaf.u+x,leaf.v+side},h+2+(x!=0),x==0?ash::Metal:ash::Paper);
                }
                for(int t=0;t<=i;++t)support({leaf.u-1+t,leaf.v+2*side},h+2,ash::Inlay);
                support({leaf.u,leaf.v+3*side},h+3,ash::Metal);
                hangLamp({leaf.u,leaf.v+3*side},bed+h+4,.09f);
            }
        }
        spawn({ash::CounterweightX,0},true,10);
        syncGuardian(w,z);
    }
    else z.m_scarGate=2;
}
void archiveShutter(World &w,Zone &z) {
    int desired=scarPhase(w.m_day,w.m_time);
    if(desired==z.m_scarPhase) return;
    const auto p=ash::plan(z.m_scarKey,-z.m_scarBasin);
    const int cx=z.m_position[0]*256+128,cy=z.m_position[1]*256+128;
    if(desired) for(const auto &entry:w.m_creatures) {
        const auto *actor=entry.second;if(!actor || actor->m_entityData.hp<=0)continue;
        const auto &pos=actor->m_entityData.position;
        if(std::abs(int(pos[0])-cx)<4 && std::abs(int(pos[1])-cy)<9 &&
            int(pos[2])>z.m_scarBed-1 && int(pos[2])<z.m_scarBed+21) return;
    }
    for(int y=-5;y<=5;++y) {
        const auto c=ash::column(p,0,y);
        for(int h=c.floor+1;h<=c.floor+8;++h) {
            auto block=archiveBlock(ash::fill(p,c,0,y,h,desired),p.wing,0,y,h);
            w.setBlock(cx,cy+y,z.m_scarBed+h,block,&z);
        }
    }
    z.m_scarPhase=desired;
}

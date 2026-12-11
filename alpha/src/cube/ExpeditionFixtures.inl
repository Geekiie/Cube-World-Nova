// All additions follow the complete pre-486 fixed-object prefix.
void furnishExpedition(World &w,Zone &z) {
    if(linked(z)){furnishLinked(w,z);return;}   // patch 712 (Waystones.inl)
    for(int f=0;f<z.m_depthPlan.count;++f) {
        const auto p=relief(z,f);
        const auto &g=route_land::grid(p,false);
        const auto v=route_land::expeditionVault(g,sign(f),nullptr,pitchOf(z));
        if(!v.valid)continue;
        auto add=[&](int slot,int type,int x,int y,int h,float width,float depth,float tall) -> Zone::Object* {
            const int wx=z.m_depthTownX+x,wy=z.m_depthTownY+y;
            if(!owns(z,wx,wy))return nullptr;
            Zone::Object o;o.type=type;o.rotation=v.dir<0?2:0;o.size={width,depth,tall};
            o.active=fixtureSignal(slot,z.m_fieldKitHistory[f],(z.m_depthCleared&(1<<f))!=0);
            o.unused38=ExpeditionMark|(f<<8)|slot;
            o.position={Fixed(wx)+.5f,Fixed(wy)+.5f,Fixed(base(z,f)+h+1)};
            z.m_objects.push_back(o);
            if(slot!=VaultChest && !z.m_journeySignalIndex[f])z.m_journeySignalIndex[f]=int(z.m_objects.size());
            return &z.m_objects.back();
        };
        for(const auto &s:g.journey)if(const auto *kit=kitGround(g,s.kind)) {
            const int type=s.kind==2?StaticObjectLever:s.kind==5?StaticObjectSack:StaticObjectRuneStone;
            add(32+s.kind,type,sign(f)*kit->x,kit->y,kit->h,s.kind==2?2.f:1.3f,s.kind==2?2.f:1.3f,s.kind==8?2.4f:s.kind==2?2.f:1.6f);
        }
        for(const auto &s:g.journey)
            add(s.kind,StaticObjectFireStreetLight,sign(f)*s.x,s.y,g.at(s.x,s.y).ground,2.25f,2.25f,1.25f);
        if(auto *o=add(VaultChest,StaticObjectChest,v.x-4,v.y+v.dir*7,v.h,3.f,2.f,2.f)) {
            const int level=std::max(1,int(z.cell.level))+3*f+2;
            const auto key=caverns::hash(p.seed,v.x,v.y);
            o->active=StaticObjectStockedChest;o->inventory.m_inventoryTabs.resize(5);
            Item coat;coat.category=ItemCategoryChest;coat.id=0;
            static constexpr int cloth[]={ItemMaterialIron,ItemMaterialLinen,ItemMaterialCotton};
            coat.material=static_cast<unsigned char>(cloth[key%3u]);coat.level=static_cast<short>(level);
            coat.rarity=f+1==z.m_depthPlan.count?ItemRarityYellow:ItemRarityPurple;
            coat.modifier=int((key>>8)%1000u);o->inventory.add(coat);
            Item ring;ring.category=ItemCategoryRing;ring.id=0;ring.material=ItemMaterialSilver;
            ring.rarity=ItemRarityPurple;ring.modifier=int(key%1000u);ring.level=coat.level;o->inventory.add(ring);
            // An unopened vault also pays its spirit on floors cleared in earlier releases.
            Item cube;cube.category=ItemCategoryMaterial;cube.id=MaterialItemSpirit;
            cube.material=static_cast<unsigned char>(ItemMaterialFireSpirit+((key>>10)%4u));
            cube.rarity=ItemRarityBlue;cube.level=coat.level;o->inventory.add(cube);
        }
        add(DenStone,StaticObjectRuneStone,v.x+4,v.y-v.dir*5,v.h,1.25f,1.25f,2.f);
        add(f+1==z.m_depthPlan.count?ReturnWinch:VaultLamp,
            f+1==z.m_depthPlan.count?StaticObjectLever:StaticObjectFireStreetLight,
            v.x-4,v.y+v.dir*12,v.h,1.3f,1.3f,3.f);
    }
}
std::wstring expeditionPrompt(const Zone &z,int i) {
    const auto &o=z.m_objects[i];
    const int role=o.unused38&255;
    if(role==Waystone)return waystonePrompt(o);
    if(role==VaultChest)return o.active==StaticObjectStockedChest?L"Open the keeper's expedition chest":L"Empty expedition chest";
    const int stage=(o.active>>1)&15;
    if(role==DenStone)return L"Read the inscription at the keeper's door";
    if(role==ReturnWinch)return (o.active&127)>=96?L"Take the counterweight lift to the town":L"The lift is locked behind the keeper";
    if(role==VaultLamp)return L"Follow the lit stair to the next land";
    if(role>=32) {
        if(!expeditionCanUse(o.unused38,o.active))return L"Field station secured";
        return role==34?L"Raise the counterweight to feed the signal":role==37?L"Collect lamp oil from the abandoned stores":L"Sound the first stone and follow its echo";
    }
    if(fireBurning(o.unused38,o.active))return L"Read the route beside the burning signal";
    const int floor=(o.unused38>>8)&15;
    if(stage==role && needsFieldKit(role) && !(o.active&1) && floor<z.m_depthPlan.count &&
       kitGround(route_land::grid(relief(z,floor),false),role))
        return role==2?L"Raise the counterweight along the trail":role==5?L"Recover the oil from the supply sack":L"Sound the approach stone first";
    if(stage<role)return L"Read the survey route on the cold hearth";
    return L"Secure the reach and light its signal";
}
bool operateExpedition(World &w,Zone &z,Creature &player,int index,ServerUpdates &out) {
    const auto &o=z.m_objects[index];
    const int f=(o.unused38>>8)&15,role=o.unused38&255;
    if(w.m_client || !z.m_depthLedgerReady || player.m_entityData.hostilityType!=HostilityPlayer ||
       player.m_entityData.hp<=0.f || f>=z.m_depthPlan.count || (f && !(z.m_depthCleared&(1<<(f-1)))))return true;
    auto tell=[&](ExpeditionNotice message) {
        ServerUpdates::ScarPassage cue{};
        cue.reply=ExpeditionNoticePage;cue.player=player.m_id;cue.worldSeed=w.getSeed();
        cue.position=o.position;cue.move=message;cue.layer=role;cue.depth=z.m_journeyStage[f];
        cue.discoveries=(z.m_depthCleared&(1<<f))!=0;out.scarPassages.push_back(cue);
        if(message==TrailDirection)
            burst(out,o.position,Color(87,177,161),5,SoundMagic02,.84f,.88f);
    };
    if(role==Waystone){touchWaystone(w,z,player,index,out);return true;}
    if(role==VaultChest) {
        if(!(z.m_depthCleared&(1<<f))){tell(VaultSealed);return true;}
        if(z.m_openingVaults&(1u<<f)){tell(VaultOpening);return true;}
        return false; // hand the open chest to the native inventory transaction
    }
    if(role==VaultLamp){tell((z.m_depthCleared&(1<<f))?VaultOpening:VaultSealed);return true;}
    if(role==DenStone){tell(TrailDirection);return true;}
    if(role==ReturnWinch) {
        if(f+1!=z.m_depthPlan.count || !(z.m_depthCleared&(1<<f)))return true;
        ServerUpdates::ScarPassage cue{};
        cue.worldSeed=w.getSeed();cue.player=player.m_id;cue.reply=ExpeditionReturnPage;
        // At the lip of the actual grand stair (clear of the descending treads).
        const int lip=caverns::grand_stair::yAt(mine_country::northernTown(z.m_depthTownY),caverns::grand_stair::Head);
        cue.position={Fixed(z.m_depthTownX)+.5f,Fixed(z.m_depthTownY+lip)+.5f,Fixed(z.m_depthGrade+1)};
        out.scarPassages.push_back(cue);player.m_entityData.position=cue.position;
        player.m_entityData.velocity={0.f,0.f,0.f};player.m_entityData.acceleration={0.f,0.f,0.f};
        player.m_fallStartHeight=float(cue.position[2]);
        return true;
    }
    if(role>=32) {
        const int reach=role-32;
        Ledger state;
        if(!needsFieldKit(reach) || !readLedger(w,z.m_depthTownX,z.m_depthTownY,state))return true;
        if((state.clear&(1<<f)) || (state.stage[f]&15)>reach || kitPrepared(state.stage[f],reach)) {
            if(o.type==StaticObjectRuneStone)tell(TrailDirection);
            return true;
        }
        state.stage[f]=prepareKit(state.stage[f],reach);
        if(!saveLedger(w,z.m_depthTownX,z.m_depthTownY,state))return true;
        tell(reach==2?CounterweightSet:reach==5?OilCached:StoneSounded);
        burst(out,o.position,Color(202,181,107),8,reach==2?SoundLever:reach==5?SoundPickup:SoundMagic02,.78f,.65f);
        sections(w,z.m_depthTownX,z.m_depthTownY,[&](Zone &s){apply(s,state,&out);});return true;
    }
    if(role!=z.m_journeyStage[f] || (z.m_depthCleared&(1<<f))){tell(TrailDirection);return true;}
    const auto &grid=route_land::grid(relief(z,f),false);
    if(kitGround(grid,role) && !(z.m_journeyPrepared&(1u<<f))) {
        tell(role==2?FirstCounterweight:role==5?FirstOil:FirstStone);return true;
    }
    // A defender keeps its home slot even after being drawn away. Cleared native
    // spawn timers survive a save or disconnection. An unmaterializable slot's
    // normal pool retry also permits access to an otherwise empty reach.
    for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx) {
        const Zone *owner=w.zone(z.m_position[0]+dx,z.m_position[1]+dy);
        if(!owner)continue;
        for(const auto *s:owner->m_spawns) {
            if(!s || s->spawnRadius!=float(80+role) || !marked(s->questZone[2]) || roleOf(s->questZone[2])!=Wanderer ||
               floorOf(s->questZone[2])!=f || s->questZone[0]!=z.m_depthTownX || s->questZone[1]!=z.m_depthTownY)continue;
            const auto *guard=w.creatureByID(s->creatureId);
            if(guard && guard->m_entityData.hp>0 && !guard->m_entityData.ownerId && guard->m_entityData.hostilityType==HostilityEnemy) {
                tell(DefendersRemain);return true;
            }
        }
    }
    for(const auto &entry:w.m_creatures) {
        const auto *c=entry.second;if(!c)continue;
        const auto &e=c->m_entityData;const auto &home=e.questZone;
        if(e.hp<=0 || e.ownerId || e.hostilityType!=HostilityEnemy || home[0]!=z.m_depthTownX || home[1]!=z.m_depthTownY ||
           !marked(home[2]) || floorOf(home[2])!=f || roleOf(home[2])!=Wanderer)continue;
        if(w.inRange(e.position,o.position,false,30.f)) {
            tell(DefendersRemain);return true;
        }
    }
    Ledger ledger;
    if(!readLedger(w,z.m_depthTownX,z.m_depthTownY,ledger) || (ledger.stage[f]&15)!=role)return true;
    ledger.stage[f]=nextSignal(ledger.stage[f]);
    if(!saveLedger(w,z.m_depthTownX,z.m_depthTownY,ledger))return true;
    tell(role==9?KeeperCalled:SignalLit);
    burst(out,o.position,Color(247,193,95),8,SoundMagic02,.85f+.025f*role,1.25f);
    sections(w,z.m_depthTownX,z.m_depthTownY,[&](Zone &s){apply(s,ledger,&out);});
    return true;
}
bool journeyWay(World &w,const Point &viewer,JourneyWay &way) {
    const Zone *z=w.zone(int(viewer[0])/256,int(viewer[1])/256);
    if(!z || !z->m_cavernLandscape || z->m_depthTrimmed)return false;
    const int f=elevationFloor(*z,viewer);
    if(f<0 || f>=z->m_depthPlan.count)return false;
    const auto g=route_land::cachedGrid(relief(*z,f),false);
    if(!g || g->journey.empty())return false;
    way.count=int(g->journey.size());way.last=f+1==z->m_depthPlan.count;
    int signal=signalByte(z->m_journeyStage[f],(z->m_depthCleared&(1<<f))!=0,(z->m_journeyPrepared&(1u<<f))!=0);
    if(w.m_client) {
        sections(w,z->m_depthTownX,z->m_depthTownY,[&](Zone &s) {
            const int slot=s.m_journeySignalIndex[f]-1;
            if(slot<0 || slot>=int(s.m_objects.size()))return;
            const auto &o=s.m_objects[slot];
            if(expeditionFixture(o.unused38) && ((o.unused38>>8)&15)==f)
                signal=std::max(signal,int(o.active&127));
        });
    }
    way.cleared=signal>=96;way.step=std::min(way.count,(signal>>1)&15);
    int x=g->lairX,y=g->lairY,h=g->at(x,y).ground;
    if(way.cleared) {
        const auto v=route_land::expeditionVault(*g,sign(f),nullptr,pitchOf(*z));x=sign(f)*v.x;y=v.y;h=v.h;
    } else if(way.step<way.count) {
        const auto &s=g->journey[way.step];x=s.x;y=s.y;h=g->at(x,y).ground;
        if(!(signal&1))if(const auto *kit=kitGround(*g,way.step)){x=kit->x;y=kit->y;h=kit->h;}
    }
    way.target={Fixed(ax(*z,f,x))+.5f,Fixed(z->m_depthTownY+y)+.5f,Fixed(base(*z,f)+h+1)};
    way.trail=way.target;
    if(!way.cleared && way.step<int(g->legs.size())) {
        const auto &turns=g->legs[way.step].turns;
        int nearest=-1,best=INT_MAX;
        const int vx=(int(viewer[0])-z->m_depthTownX)*sign(f),vy=int(viewer[1])-z->m_depthTownY;
        for(int i=0;i<int(turns.size());++i) {
            const int dx=turns[i].x-vx,dy=turns[i].y-vy,dist=dx*dx+dy*dy;
            if(dist<=best){nearest=i;best=dist;}
        }
        if(nearest>=0) {
            const int kit=route_land::fieldKitIndex(*g,way.step);
            const int end=!(signal&1) && kit>=0?kit:int(turns.size())-1;
            const auto &t=turns[std::min(end,nearest+(best<35*35?2:0))];
            way.trail={Fixed(ax(*z,f,t.x))+.5f,Fixed(z->m_depthTownY+t.y)+.5f,Fixed(base(*z,f)+t.h+1)};
        }
    }
    return true;
}

// Server-side visit boundaries span every floor and all streamed sections
// below a town. Persistent gate, waystone, puzzle and treasury records survive.
namespace run {
void refresh(Zone &z,ServerUpdates &out,std::set<Zone*> &changed) {
    const int end=std::min(int(z.m_spawns.size()),z.m_depthFixedFirst+z.m_depthFixedCount);
    for(int i=z.m_depthFixedFirst;i<end;++i) {
        auto *s=z.m_spawns[i];
        if(!s || (!combatActor(s->questZone[2]) && s->hostilityType!=HostilityAttackableObject))continue;
        if(s->respawnTimeRemaining>0) {
            s->respawnTimeRemaining=0;
            s->deathDay=0;
            z.m_modified=true;
        }
    }
    for(auto &item:z.m_items) {
        if(item.hiddenTimeRemaining<=0 || item.flags!=(1<<ZoneItemFlagGeneratedMaterial) ||
           item.position[2]>=Fixed(z.m_depthGrade-8) || elevationFloor(z,item.position)<0)continue;
        item.hiddenTimeRemaining=0;
        changed.insert(&z);
    }
    // Refill ordinary POI chests. Keyed, puzzle and end-of-floor rewards
    // remain tied to their permanent unlocks.
    for(int k=0;k<int(z.m_objects.size());++k) {
        auto &o=z.m_objects[k];
        if(o.type!=StaticObjectChest || o.active==StaticObjectStockedChest || !poiFixture(o.unused38)
           || o.unused184!=0)continue;
        const int f=dungeon_poi::floorOfTag(o.unused38);
        if(f>=z.m_depthPlan.count)continue;
        if(std::any_of(o.inventory.m_inventoryTabs.begin(),o.inventory.m_inventoryTabs.end(),[](const auto &tab){
            return std::any_of(tab.begin(),tab.end(),[](const auto &s){return s.quantity>0;});
        }))continue;
        o.inventory.m_inventoryTabs.clear();
        dungeon_poi::stock(z,f,o,o.unused180&255,caverns::hash(relief(z,f).seed,int(o.position[0]),int(o.position[1])));
        o.active=StaticObjectStockedChest;o.transitionTime=0;
        z.m_modified=true;
        out.objects.push_back(ServerUpdates::ZoneObjectPacket({z.m_position[0],z.m_position[1],k},o));
    }
}
}

void updateRuns(World &w,const std::list<Creature*> &players,ServerUpdates &out,std::set<Zone*> &changed) {
    const unsigned now=unsigned(w.getClock());
    auto &s=run::state(w,w.m_name,w.m_generationSeed,now);
    dungeon_poi::motion(w,s,now,out);
    if(now-s.checked<200u)return;
    s.checked=now;
    std::set<run::Town> here;
    for(const auto *p:players) {
        if(!p)continue;
        const auto &at=p->m_entityData.position;
        auto *z=w.zone(int(at[0])/256,int(at[1])/256);
        if(!z || !z->m_cavernLandscape || z->m_depthTownX<0 || at[2]>=Fixed(z->m_depthGrade-8))continue;
        if(!z->m_depthTrimmed && elevationFloor(*z,at)<0)continue;
        here.insert({z->m_depthTownX,z->m_depthTownY});
    }
    s.visits.observe(now,here);
    for(auto t:here) {
        auto &visited=s.visits.active[t].sections;
        sections(w,t[0],t[1],[&](Zone &z){
            if(!z.m_cavernLandscape || !z.m_depthLedgerReady || z.m_depthTrimmed || !z.m_fields)return;
            if(visited.insert({z.m_position[0],z.m_position[1]}).second)run::refresh(z,out,changed);
        });
    }
}

// A job reserves a small stand on the walkable verge beyond the stairs.
// Every copy of the same order checks the same positions. A picked stem
// counts as planted, so polling the journal cannot create an endless supply.
void supplyOrder(World &w,int cx,int cy,int f,int subject,int amount,ServerUpdates &out,bool fresh) {
    if(w.m_client || !w.m_livingGeography || f<0 || f>=MaxFloors || amount<=0 ||
       subject<guild::galleryMaterial(0,0) || subject>=guild::FirstGather+guild::GatherCount)return;
    Zone *ref=w.zone(cx/256,cy/256);
    if(!ref || ref->m_depthTownX!=cx || ref->m_depthTownY!=cy) {
        ref=nullptr;
        sections(w,cx,cy,[&](Zone &z){if(!ref)ref=&z;});
    }
    if(!ref || f>=ref->m_depthPlan.count)return;
    const bool grand=ref->m_cavernLandscape && (!f || linked(*ref));
    const int side=subject%2?1:-1;
    std::set<Zone*> dirty;
    for(int n=0;n<96 && amount>0;++n) {
        const int x=grand?side*(4+(n/12)%4)*(n>=48?-1:1):-33+(n%12)*2;
        const int y=grand?stairRow(*ref,f,caverns::grand_stair::Foot+6+2*((n*5)%12)):13+2*(n/12);
        const int wx=ax(*ref,f,x),wy=cy+y;
        Zone *z=w.zone(wx/256,wy/256);
        if(!z || z->m_depthTownX!=cx || z->m_depthTownY!=cy || z->m_depthTrimmed || !z->m_fields ||
           f>=z->m_depthPlan.count)continue;
        // Use the carved ground, including raised or cut landing verges.
        const int foot=base(*z,f)+surface(*z,f,x,y)+1;
        if(!w.getBlock(wx,wy,foot-1,z).isSolid() || w.getBlock(wx,wy,foot,z).blockType()!=BlockAir ||
           w.getBlock(wx,wy,foot+1,z).blockType()!=BlockAir || w.getBlock(wx,wy,foot+2,z).blockType()!=BlockAir)continue;
        bool blocked=false;
        for(const auto &o:z->m_objects) {
            if(std::abs(int(o.position[2])-foot)>3)continue;
            const float half=.75f+.5f*std::max(o.size[0],o.size[1]);
            if(std::abs(float(o.position[0]-Fixed(wx))-.5f)<half &&
               std::abs(float(o.position[1]-Fixed(wy))-.5f)<half){blocked=true;break;}
        }
        if(blocked)continue;
        for(auto &d:z->m_items) {
            if(int(d.position[0])!=wx || int(d.position[1])!=wy || std::abs(int(d.position[2])-foot)>1 ||
               !(d.flags&(1<<ZoneItemFlagGeneratedMaterial)))continue;
            if(d.item.category==ItemCategoryMaterial && d.item.id==subject) {
                if(fresh && d.hiddenTimeRemaining>0){d.hiddenTimeRemaining=0;dirty.insert(z);}
                --amount;
            }
            blocked=true;break;
        }
        if(blocked)continue;
        const int index=subject-guild::galleryMaterial(0,0);
        guild::harvest(w,*z,wx,wy,foot,index/2,index%2);
        dirty.insert(z);
        --amount;
    }
    for(auto *z:dirty){z->m_modified=true;out.items.emplace_back(*z);}
}

// Included in town_depths after the terrain, actor and damage helpers.
namespace worksites {
enum Practice { Gather, Sluice, Chime, Brake, Tripwire, Dispensary };
struct Site {
    int look;
    Practice practice;
    const wchar_t *name, *first, *second;
};
constexpr Site sites[] = {
    {0,Gather,L"The root nursery",L"Loosen the seed tray",L"Collect the root slips"},
    {4,Chime,L"The dripstone sounding",L"Tap the low stone",L"Tap the high stone"},
    {8,Dispensary,L"The firefly watch",L"Gather lantern moss",L"Dress the watchkeeper's cuts"},
    {9,Gather,L"The spore beds",L"Uncover the gills",L"Catch the falling spores"},
    {10,Sluice,L"The lime cistern",L"Open the feeder",L"Lift the settling screen"},
    {11,Gather,L"The silken creel",L"Loosen the silk line",L"Lift the glowworm creel"},
    {12,Brake,L"The buried winch",L"Set the drum brake",L"Catch the chain"},
    {13,Sluice,L"The amber tapping house",L"Open the resin tap",L"Lift the amber strainer"},
    {17,Brake,L"The flywheel pit",L"Catch the near brake",L"Catch the far brake"},
    {18,Sluice,L"The tide gauge",L"Flood the float well",L"Lift the gauge arm"},
    {24,Tripwire,L"The goblin pay chest",L"Pin the tripwire",L"Unhook the rattle"},
    {25,Chime,L"The echo roost",L"Sound the low bell",L"Answer on the high bell"},
    {26,Gather,L"The brood comb",L"Lift the wax cover",L"Draw the sealed comb"},
    {27,Sluice,L"The brine pans",L"Draw the brine",L"Lift the salt rake"},
    {28,Brake,L"The ferryman's capstan",L"Pin the drum",L"Take up the towline"},
    {33,Dispensary,L"The thorn cutter's shelter",L"Crush the poultice root",L"Bind the thorn wounds"},
    {34,Chime,L"The split geode",L"Strike the bass facet",L"Strike the treble facet"},
    {35,Tripwire,L"The bellringer's tomb",L"Pin the coffin spring",L"Unhook the bell rope"},
    {44,Sluice,L"The basalt pour",L"Open the cooling sluice",L"Lift the casting tray"},
    {45,Dispensary,L"The ice rescue cache",L"Unpack the dry wrapping",L"Warm the rescue bed"},
    {47,Sluice,L"The drowned lock",L"Raise the inlet paddle",L"Raise the spill paddle"},
    {49,Chime,L"The gilled choir",L"Brush the low gills",L"Brush the high gills"},
    {52,Brake,L"The last shift's hoist",L"Set the hoist pawl",L"Set the track brake"},
    {53,Chime,L"The glass harmonics bench",L"Sound the long glass",L"Sound the short glass"},
    {64,Gather,L"The reef nursery",L"Lift the nursery basket",L"Collect the coral buds"},
    {65,Dispensary,L"The marsh apothecary",L"Crush the marshwort",L"Steep the fever draught"},
    {67,Brake,L"The king's stone sled",L"Brace the first runner",L"Brace the second runner"},
    {68,Tripwire,L"The maze toll",L"Catch the floor trigger",L"Disengage the horn catch"},
    {71,Tripwire,L"The silk snare",L"Pin the tension line",L"Lift the cocoon sling"},
    {72,Gather,L"The star seed bed",L"Open the dark cloche",L"Lift the star seeds"},
    {76,Chime,L"The choir loft",L"Strike the low prism",L"Strike the high prism"},
    {77,Sluice,L"The obsidian moulds",L"Flood the quenching bed",L"Lift the cooled mould"},
    {78,Tripwire,L"The undertaker's strongbox",L"Pin the bone latch",L"Unhook the burial wire"},
    {81,Gather,L"The fossil jacket",L"Loosen the plaster collar",L"Lift the rib impression"},
    {85,Tripwire,L"The court silver",L"Pin the needle catch",L"Unhook the silver chain"},
    {87,Chime,L"The reading carrel",L"Sound the lower register",L"Sound the upper register"},
    {95,Brake,L"The rime gate winch",L"Set the port brake",L"Set the chain brake"},
    {96,Sluice,L"The diving bell",L"Open the bell vent",L"Lift the ballast tray"},
    {98,Gather,L"The impact sieve",L"Loosen the sieve",L"Gather the iron grains"},
    {99,Dispensary,L"The root surgeon's bed",L"Cut a strip of rootbark",L"Bind the graft"}
};
static_assert(sizeof(sites)/sizeof(*sites) == deep_floors::KeptCount);
constexpr Site fieldHospital{-1,Dispensary,L"The missing expedition's cache",L"Sort the clean dressings",L"Prepare the field medicine"};
constexpr Site surveyBell{-1,Chime,L"The surveyors' echo station",L"Ring the low sounding bell",L"Ring the high sounding bell"};

int profile(int look) {
    for(int i=0;i<deep_floors::KeptCount;++i) if(sites[i].look==look)return i;
    return -1;
}
const Site &description(int tag) {
    const int i=(tag>>4)&63;
    if((tag&4)!=0)return sites[i].practice==Dispensary?surveyBell:fieldHospital;
    return sites[i];
}
struct Equipment { int first, second, voice; };
constexpr Equipment tools[] = {
    {StaticObjectOpenCrate,StaticObjectSack,SoundPickup},
    {StaticObjectLever,StaticObjectBarrel,SoundWatersplash},
    {StaticObjectVase7,StaticObjectVase2,SoundMagic02},
    {StaticObjectLever,StaticObjectLever,SoundLever},
    {StaticObjectLever,StaticObjectCrate,SoundSpikeTrap},
    {StaticObjectSack,StaticObjectBedTable,SoundUpgrade2}
};
const char *specialist(Practice p) {
    static const char *names[]={"Field Collector","Sluice Keeper","Cave Sounder","Winch Tender","Trap Scout","Cave Medic"};
    return names[p];
}
const char *floorSpecialist(int look) {
    const int i=profile(look);
    return i>=0?specialist(sites[i].practice):"Survey Scout";
}
const wchar_t *advice(const char *name) {
    static const wchar_t *words[]={
        L"I leave the cover loose when I collect a sample. If you lift it first you can reach the good stuff in the tray.",
        L"Last time I lifted the screen too soon I came away with a handful of sludge. Open the feed and give it a couple of seconds.",
        L"I tune those two by ear. Sound the low one first. When the high one answers, the little latch drops.",
        L"I can run between the two brakes before the first one slips. If you miss it, just wind the first one up again.",
        L"See that wire tied off beside the chest? Pin the far end before you put a hand near the catch. It took a piece out of my glove.",
        L"I've been working out of our supply case. Lay out the clean material first and I'll have something ready to treat you with."};
    for(int n=Gather;n<=Dispensary;++n)if(std::strncmp(name,specialist(Practice(n)),16)==0)return words[n];
    return nullptr;
}
// Last fixed objects in this zone. Walk outward from the original chest in the painted field,
// allowing a single-block step, and reserve a clear footprint and an approach for each handle.
bool seatTools(const Zone &z, int chest, Point (&seats)[2], float &span) {
    const Point &anchor=z.m_objects[chest].position;
    const int wx=int(anchor[0]), wy=int(anchor[1]), gz=int(anchor[2]);
    constexpr int radius=8,width=radius*2+1;
    const auto *owner=&z.m_objects[chest];
    std::vector<const Zone::Object *> nearby;
    for(const auto &obj:z.m_objects) {
        const float extent=(std::max)(obj.size[0],obj.size[1])*.5f+1.f;
        if(&obj!=owner && std::abs(float(obj.position[0]-anchor[0]))<=radius+extent &&
           std::abs(float(obj.position[1]-anchor[1]))<=radius+extent)
            nearby.push_back(&obj);
    }
    auto clear=[&](int x,int y,int h) {
        if(!owns(z,x,y))return false;
        const Field &field=z.m_fields[(y&255)*256+(x&255)];
        const int k=h-field.m_baseZ;
        if(k<1 || k+2>=field.m_size || field.m_blocks[k].blockType()!=BlockAir ||
           field.m_blocks[k+1].isSolid() || field.m_blocks[k+2].isSolid())return false;
        for(const auto *obj:nearby) {
            const float extent=(std::max)(obj->size[0],obj->size[1])*.5f+.32f;
            if(std::abs(float(obj->position[0]-Fixed(x))-.5f)<extent &&
               std::abs(float(obj->position[1]-Fixed(y))-.5f)<extent &&
               float(obj->position[2]-Fixed(h))<3.f && float(obj->position[2]-Fixed(h))+obj->size[2]>0.f)return false;
        }
        return true;
    };
    auto walk=[&](int x,int y,int h) {
        if(!clear(x,y,h))return false;
        const Field &field=z.m_fields[(y&255)*256+(x&255)];
        return field.m_blocks[h-field.m_baseZ-1].isSolid();
    };
    if(!walk(wx,wy,gz))return false;
    struct Cell { int x,y,h; };
    Cell queue[width*width];int count=1;
    int visited[width][width]={}; // queue index plus one, so a neighbor retains its actual elevation
    queue[0]={0,0,gz};visited[radius][radius]=1;
    static constexpr int sides[][2]={{-1,0},{1,0},{0,-1},{0,1}};
    for(int i=0;i<count;++i) {
        const Cell cell=queue[i];
        for(const auto &d:sides) {
            const int dx=cell.x+d[0],dy=cell.y+d[1];
            if(std::abs(dx)>radius || std::abs(dy)>radius || visited[dx+radius][dy+radius])continue;
            for(int h=cell.h+1;h>=cell.h-1;--h) {
                if(!walk(wx+dx,wy+dy,h))continue;
                visited[dx+radius][dy+radius]=count+1;
                queue[count++]={dx,dy,h};
                break;
            }
        }
    }
    auto canReachBoth=[&](int first,int second) {
        // Both fittings become solid. Approach each one along a route that crosses neither,
        // including when the two hand tools share a narrow ledge.
        int route[width*width]={};bool reached[width*width]={};
        int length=1;reached[0]=true;bool atFirst=false,atSecond=false;
        for(int k=0;k<length;++k) {
            const Cell &c=queue[route[k]];
            for(const auto &d:sides) {
                const int dx=c.x+d[0],dy=c.y+d[1];
                if(std::abs(dx)>radius || std::abs(dy)>radius)continue;
                const int j=visited[dx+radius][dy+radius]-1;
                if(j<0 || std::abs(c.h-queue[j].h)>1)continue;
                if(j==first)atFirst=true;
                else if(j==second)atSecond=true;
                else if(!reached[j]){reached[j]=true;route[length++]=j;}
            }
            if(atFirst && atSecond)return true;
        }
        return false;
    };
    // Full benches occupy parts of the eight surrounding columns. On a steep ledge or zone
    // boundary use a one-column hand tool instead, keeping its original Alpha silhouette.
    for(bool compact:{false,true}) {
        std::vector<int> candidates;
        span=compact?.90f:1.45f;
        for(int i=0;i<count;++i) {
            const Cell &cell=queue[i];
            const int x=wx+cell.x,y=wy+cell.y;
            if(cell.x*cell.x+cell.y*cell.y<(compact?9:16))continue;
            Point p={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(cell.h)};
            bool fits=true;
            if(compact) {
                int approaches=0;
                for(const auto &d:sides) {
                    const int dx=cell.x+d[0],dy=cell.y+d[1];
                    if(std::abs(dx)>radius || std::abs(dy)>radius)continue;
                    const int next=visited[dx+radius][dy+radius];
                    if(next && std::abs(cell.h-queue[next-1].h)<=1)++approaches;
                }
                fits=approaches>=2;
            } else {
                for(int dy=-1;fits && dy<=1;++dy)for(int dx=-1;dx<=1;++dx)
                    if(!clear(x+dx,y+dy,cell.h)){fits=false;break;}
            }
            if(!fits)continue;
            for(int first:candidates) {
                const Cell &a=queue[first];
                const int dx=cell.x-a.x,dy=cell.y-a.y;
                if(dx*dx+dy*dy<(compact?16:25) || !canReachBoth(first,i))continue;
                seats[0]={Fixed(wx+a.x)+.5f,Fixed(wy+a.y)+.5f,Fixed(a.h)};
                seats[1]=p;
                return true;
            }
            candidates.push_back(i);
        }
    }
    return false;
}

// Link fields are generated locally and retained when ObjectState packets update active/transition.
// Check both ends before dereferencing, so a stale link can never toggle another piece of furniture.
bool links(const Zone &z,int index,int &chest,int &first) {
    const auto &used=z.m_objects[index];
    const int part=used.unused38&3,tag=used.unused38&~3,size=int(z.m_objects.size());
    chest=part?used.linkedObjectIndex:index;
    if(chest<0 || chest>=size)return false;
    const auto &cache=z.m_objects[chest];
    first=cache.linkedObjectIndex;
    if(cache.type!=StaticObjectChest || cache.unused38!=tag || first<0 || first>=size-1 ||
       (part && index!=first+part-1))return false;
    const auto &kit=tools[description(tag).practice];
    const auto &a=z.m_objects[first],&b=z.m_objects[first+1];
    return a.type==kit.first && b.type==kit.second && a.linkedObjectIndex==chest && b.linkedObjectIndex==chest &&
           a.unused38==tag+1 && b.unused38==tag+2;
}
}

void furnishWorksites(World &world,Zone &z) {
    if(!world.m_livingGeography || world.m_marketTerritories<7 || !z.m_cavernLandscape || z.m_depthTownX<0)return;
    namespace L=caverns::landscape;
    for(int floor=0;floor<z.m_depthPlan.count;++floor) {
        const int profile=worksites::profile(lookOf(z,floor));
        if(profile<0)continue;
        const auto rock=relief(z,floor);
        const auto &g=L::grid(rock,false);
        int placed=0,firstX=0,firstY=0;
        for(const auto &q:g.spots) {
            // Select the same pair across zone boundaries. Hidden bomb rooms retain their own reward.
            if(q.kind!=L::Cache || (q.owner&0x80) || (placed && std::hypot(double(q.x-firstX),double(q.y-firstY))<72.))continue;
            const int wx=ax(z,floor,q.x),wy=z.m_depthTownY+q.y;
            if(placed==0){firstX=q.x;firstY=q.y;}
            const int tag=WorksiteMark|(profile<<4)|(placed<<2);
            ++placed;
            if(owns(z,wx,wy)) {
                const int gz=base(z,floor)+g.at(q.x,q.y).ground+1;
                // The ground finishing pass can seat a three-block cache on a nearby ledge.
                // Match its original floor, then use the actual finished chest height for the walk.
                int chest=-1,best=9;
                for(int i=0;i<int(z.m_objects.size());++i) {
                    const auto &o=z.m_objects[i];
                    if(o.type!=StaticObjectChest || o.unused38 || o.active!=StaticObjectStockedChest ||
                       int(o.position[0])!=wx || int(o.position[1])!=wy)continue;
                    const int delta=std::abs(int(o.position[2])-gz);
                    if(delta<best){chest=i;best=delta;}
                }
                if(chest>=0) {
                    Point seats[2];float span;
                    if(worksites::seatTools(z,chest,seats,span)) {
                        const auto &kit=worksites::tools[worksites::description(tag).practice];
                        z.m_objects[chest].unused38=tag;
                        z.m_objects[chest].linkedObjectIndex=int(z.m_objects.size());
                        for(int j=0;j<2;++j) {
                            Zone::Object control;
                            control.position=seats[j];control.type=j?kit.second:kit.first;
                            control.size={span,span,span};control.rotation=j?2:0;
                            control.active=StaticObjectInactive;control.unused38=tag+j+1;
                            control.linkedObjectIndex=chest;z.m_objects.push_back(control);
                        }
                    }
                }
            }
            if(placed==2)break;
        }
        // Extra sealed rooms introduced in 2.2.21 come after the full historic fixed prefix.
        // Their local prize uses the room hash, leaving subsequent generation's rand() stream alone.
        for(const auto &q:g.spots) {
            if(q.kind!=L::BonusCache)continue;
            const int wx=ax(z,floor,q.x),wy=z.m_depthTownY+q.y;
            if(!owns(z,wx,wy))continue;
            Zone::Object chest;
            chest.type=StaticObjectChest;chest.active=StaticObjectStockedChest;chest.unused38=BonusCacheMark;
            chest.position={Fixed(wx)+.5f,Fixed(wy)+.5f,Fixed(base(z,floor)+g.at(q.x,q.y).ground+1)};
            chest.size={3.f,2.f,2.f};
            const unsigned key=caverns::hash(rock.seed,q.x,q.y);
            chest.rotation=int(key%4u);
            Item prize=fieldcraft::expeditionPrize(z.m_depthPlan.themes[floor],int(key),
                (std::max)(1,int(z.cell.level))+3*floor+1);
            prize.rarity=floor<3?ItemRarityBlue:ItemRarityPurple;
            chest.inventory.m_inventoryTabs.resize(5);
            chest.inventory.add(prize);
            z.m_objects.push_back(chest);
        }
    }
    furnishExpedition(world,z);
    furnishPois(world,z);   // 2.2.224: the points of interest's fixtures (DungeonPoi.inl), the tail's last
}

bool offersWorksiteAction(const Zone &z,int index) {
    if(index<0 || index>=int(z.m_objects.size()))return false;
    const auto &item=z.m_objects[index];
    if(poiFixture(item.unused38))return offersPoiAction(z,index);
    const int part=item.unused38&3;
    int cache,first;
    if(!worksites::links(z,index,cache,first))return !part && item.type==StaticObjectChest && item.active==StaticObjectStockedChest;
    if(!part)return z.m_objects[cache].active==StaticObjectStockedChest;
    if(z.m_objects[cache].active!=StaticObjectStockedChest)return false;
    if(!item.active)return true;
    return worksites::description(item.unused38).practice==worksites::Brake && !z.m_objects[first+(part==1?1:0)].active;
}
std::wstring worksitePrompt(World &world,int zx,int zy,int index) {
    auto *zone=world.zone(zx,zy);
    if(!zone || index<0 || index>=int(zone->m_objects.size()))return {};
    const auto &o=zone->m_objects[index];
    if(expeditionFixture(o.unused38))return expeditionPrompt(*zone,index);
    if(poiFixture(o.unused38))return poiPrompt(*zone,index);
    if(!worksite(o.unused38))return {};
    const int part=o.unused38&3;
    const auto &site=worksites::description(o.unused38);
    int cache,first;
    if(!worksites::links(*zone,index,cache,first))return part?L"":L"Open chest";
    const auto &chest=zone->m_objects[cache];
    const auto &a=zone->m_objects[first],&b=zone->m_objects[first+1];
    if(chest.active!=StaticObjectStockedChest)return std::wstring(site.name)+L" (searched)";
    if(part==0) {
        if(a.active && b.active)return std::wstring(L"Open ")+site.name;
        static const wchar_t *clues[]={L"Cover first, then tray",L"Open the feed and let it settle",
            L"Low note before high",L"Catch both brakes before one slips",L"A taut wire runs to the latch",L"Lay out the supplies first"};
        return std::wstring(site.name)+L" - "+clues[site.practice];
    }
    if(a.active && b.active)return L"The catch is open";
    if(part==2 && a.active && site.practice==worksites::Sluice && a.transitionTime<1800)return L"Let the flow settle";
    return part==1?site.first:site.second;
}

bool operateWorksite(World &w,Zone &z,Creature &player,int index,ServerUpdates &out,std::set<Zone*> &changed) {
    auto &o=z.m_objects[index];
    if(expeditionFixture(o.unused38))return operateExpedition(w,z,player,index,out);
    if(poiFixture(o.unused38))return operatePoi(w,z,player,index,out);
    if(!worksite(o.unused38))return false;
    if(w.m_client || player.m_entityData.hp<=0 || player.m_entityData.hostilityType!=HostilityPlayer)return true;
    const int part=o.unused38&3;
    int cache,first;
    if(!worksites::links(z,index,cache,first))return part!=0 || o.type!=StaticObjectChest;
    auto &chest=z.m_objects[cache];
    auto &a=z.m_objects[first],&b=z.m_objects[first+1];
    const auto practice=worksites::description(o.unused38).practice;
    const auto &kit=worksites::tools[practice];
    // Only the normal stocked-chest handler dispenses loot. Repeated interactions are harmless.
    if(chest.active!=StaticObjectStockedChest)return true;
    if(a.active && b.active)return part!=0;
    auto set=[&](int i,bool value) {
        auto &handle=z.m_objects[i];handle.active=value?StaticObjectActive:StaticObjectInactive;
        handle.transitionTime=0;
        out.objects.push_back(ServerUpdates::ZoneObjectPacket({z.m_position[0],z.m_position[1],i},handle));
        z.m_modified=true;
    };
    auto cue=[&](float pitch,int count) {
        const auto &t=deep_floors::themes[worksites::sites[(o.unused38>>4)&63].look];
        burst(out,o.position,Color(t.vein[0],t.vein[1],t.vein[2]),count,kit.voice,pitch,.55f);
    };
    if(practice==worksites::Brake && (a.active || b.active) &&
       (a.active?a.transitionTime:b.transitionTime)>10000) {
        if(a.active)set(first,false);
        if(b.active)set(first+1,false);
    }
    auto report=[&](ExpeditionNotice notice) {
        ServerUpdates::ScarPassage cue{};cue.position=o.position;cue.reply=ExpeditionNoticePage;cue.move=notice;
        cue.worldSeed=w.getSeed();cue.player=player.m_id;out.scarPassages.push_back(cue);
    };
    if(!part) {
        report(WorkLocked);
        if(practice==worksites::Tripwire && !a.active && chest.transitionTime>2200) {
            hurt(w,player,-1,.055f,150,out,changed);chest.transitionTime=0;
        }
        cue(.59f,3);return true;
    }
    if(part==2 && practice!=worksites::Brake && (!a.active || (practice==worksites::Sluice && a.transitionTime<1800))) {
        report(a.active?WorkSettling:WorkWait);cue(.62f,2);return true;
    }
    if(!o.active || practice==worksites::Brake)set(first+part-1,true);
    const bool done=a.active && b.active;
    report(done?WorkReady:WorkHalf);
    cue(done?1.30f:part==1?.78f:1.05f,done?10:4);
    if(done && practice==worksites::Dispensary) {
        // One shared treatment when prepared. The ordinary chest still contains the party's supplies.
        Point medicine=o.position;medicine[2]+=Fixed(1);
        for(const auto &entry:w.m_creatures) {
            Creature *c=entry.second;
            if(!c || c->m_entityData.hp<=0.f)continue;
            const bool wounded=marked(c->m_entityData.questZone[2]) && roleOf(c->m_entityData.questZone[2])==Wounded;
            if(c->m_entityData.hostilityType!=HostilityPlayer && !wounded)continue;
            const float full=c->maxHP();
            if(c->m_entityData.hp>=full || !w.inRange(medicine,c->sightPosition(),false,8.f))continue;
            HitPacket heal;
            heal.targetId=c->m_id;heal.attackerId=c->m_id;heal.position=c->m_entityData.position;
            heal.damage=-(std::min)(full-c->m_entityData.hp,full*.30f);
            w.applyHit(heal,&out,&changed); // Remote travelers own their HP, as in ordinary healing.
        }
    }
    return true;
}

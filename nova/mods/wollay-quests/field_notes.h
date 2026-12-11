// The authority names a world once. The owning character keeps the book when they
// reconnect, and different servers using the same terrain seed get separate books.
int fieldRealm(lua_State *L)
{
    auto *w=world(L);
    if (!w || w->m_client || !w->m_database.isOpen() || w->getName().empty()) return 0;
    const std::string key="nova/living-world/chronicle-world";
    cube::BytesIO saved;
    bool found=false;
    if (!w->m_database.readOptional(key,saved,found)) return luaL_error(L,"Could not read Chronicle world identity");
    if (!found) {
        std::random_device random;
        const char digits[]="0123456789abcdef";
        std::string id;
        for (int part=0;part<4;++part) {
            auto bits=random();
            for (int i=0;i<8;++i,bits>>=4) id+=digits[bits&15];
        }
        if (!w->m_database.insertIfMissing(key,id.data(),int(id.size())) ||
            !w->m_database.readOptional(key,saved,found) || !found)
            return luaL_error(L,"Could not save Chronicle world identity");
    }
    if (saved.size()!=32 || std::string(saved.data(),32).find_first_not_of("0123456789abcdef")!=std::string::npos)
        return luaL_error(L,"Invalid Chronicle world identity");
    lua_pushlstring(L,saved.data(),32);
    return 1;
}

#ifndef CUBE_SERVER
int bondOrigins(lua_State *L)
{
    auto *g=static_cast<cube::GameController *>(lua_touserdata(L,1));
    unsigned realm[4],owner[4];
    if (!g || !g->m_player || !cube::wollay::originWords(luaL_checkstring(L,2),realm) ||
        !cube::wollay::originWords(luaL_checkstring(L,3),owner)) return 0;
    lua_newtable(L);
    int count=0;
    auto read=[&](const cube::Item &item) {
        if (!cube::wollay::carriesOrigin(item,realm,owner)) return;
        const auto *origin=item.spirits+cube::wollay::OriginSlot;
        lua_createtable(L,0,6);
        lua_pushliteral(L,"bond"); lua_setfield(L,-2,"record");
        lua_pushinteger(L,int(cube::wollay::slimeForm(item))); lua_setfield(L,-2,"layer");
        const char *fields[]={"px","py","pz","day"};
        for (int i=0;i<4;++i) { lua_pushinteger(L,origin[i+1].level); lua_setfield(L,-2,fields[i]); }
        lua_rawseti(L,-2,++count);
    };
    read(g->m_player->m_entityData.equipment.pet);
    for (const auto &tab:g->m_player->m_inventory.m_inventoryTabs)
        for (const auto &stack:tab) if (stack.quantity>0) read(stack.item);
    return 1;
}
int fieldStore(lua_State *L)
{
    auto *g=static_cast<cube::GameController *>(lua_touserdata(L,1));
    if (!g || !g->m_player || !g->m_charactersDatabase.isOpen()) return 0;
    const std::string realm=luaL_checkstring(L,2), identity=luaL_checkstring(L,3), page=luaL_checkstring(L,4);
    auto validToken=[](const std::string &s) {
        return s.size()==32 && s.find_first_not_of("0123456789abcdef")==std::string::npos;
    };
    if (!validToken(realm) || !validToken(identity) || page.empty() || page.size()>40 ||
        page.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-")!=std::string::npos)
        return luaL_error(L,"Malformed Chronicle page identity");
    const std::string key="nova/chronicle/"+identity+"/"+realm+"/"+page;
    if (lua_gettop(L)==4) {
        cube::BytesIO bytes;
        bool found=false;
        if (!g->m_charactersDatabase.readOptional(key,bytes,found)) return luaL_error(L,"Could not read Chronicle page");
        if (!found) return 0;
        if (bytes.size()>4*1024*1024) return luaL_error(L,"Oversized Chronicle page");
        lua_pushlstring(L,bytes.size()?bytes.data():"",bytes.size());
        return 1;
    }
    size_t size=0;
    const char *body=luaL_checklstring(L,5,&size);
    if (size>4*1024*1024 || !g->m_charactersDatabase.write(key,body,int(size)))
        return luaL_error(L,"Could not save Chronicle page");
    lua_pushboolean(L,1);
    return 1;
}

// Translate only a key delivered by the game's focused journal editor.
int noteCharacter(lua_State *L)
{
    const int key=arg(L,1);
    BYTE state[256]{};
    if (key<0x20 || key>0xfe || !GetKeyboardState(state)) return 0;
    if ((state[VK_CONTROL]&0x80) && !(state[VK_RMENU]&0x80)) return 0;
    HKL layout=GetKeyboardLayout(0);
    wchar_t chars[8]{};
    int count=ToUnicodeEx(key,MapVirtualKeyExW(key,MAPVK_VK_TO_VSC,layout),state,chars,8,4,layout);
    if (count<=0 || chars[0]<L' ') return 0;
    auto typed=utf8(std::wstring(chars,count));
    lua_pushlstring(L,typed.data(),typed.size());
    return 1;
}

int fieldSpeciesName(lua_State *L)
{
    auto *w=world(L);
    const auto race=luaL_checkinteger(L,2);
    if (!w || race<0 || race>254) return 0;
    auto name=utf8(w->m_speech.getForm(w->creatureKey(int(race)),L"singular"));
    if (name.empty()) return 0;
    lua_pushlstring(L,name.data(),name.size());
    return 1;
}

int stowForReading(lua_State *L)
{
    auto *g=static_cast<cube::GameController *>(lua_touserdata(L,1));
    if (!g || !g->m_player) return 0;
    // Use the same handoff at the fire, the counter, the map and the bag.
    // Closing the sale panel lets the normal merchant update release the seller.
    for (auto *panel : {g->m_inventoryNode,g->m_craftingNode,g->m_blueprintNode,g->m_tradePanel,
                        g->m_enchantPanel,g->m_adaptionPanel,g->m_voxelPanel,g->m_systemPanel,g->m_helpNode}) {
        if (panel && panel->isVisible()) panel->setVisible(false);
    }
    g->m_mapOpen=false;
    g->m_equipmentOpen=false;
    g->m_skillsOpen=false;
    g->m_gameMenuOpen=false;
    g->m_craftingProgress=-1.f;
    return 0;
}

int bookPose(lua_State *L)
{
    auto *g=static_cast<cube::GameController *>(lua_touserdata(L,1));
    if(!g || !g->m_player)return 0;
    auto &reader=g->m_player->m_entityData;
    const bool held=lua_toboolean(L,2) && reader.hp>0;
    const bool turning=held && lua_toboolean(L,3);
    const bool changed=bool(reader.binaryToggles.readingChronicle)!=held;
    reader.binaryToggles.readingChronicle=held;
    if(g->m_audio && ((held && changed) || turning)) {
        const int sample=g->m_audio->soundId(turning?"hornbound-leaf.wav":"hornbound-binding.wav");
        if(sample)g->m_audio->play(sample,g->m_options.soundVolume*.01f*(turning?.32f:.38f),0.f,1.f,false);
    }
    return 0;
}

int packNotebook(lua_State *L)
{
    auto *g=static_cast<cube::GameController *>(lua_touserdata(L,1));
    if (!g || !g->m_player) return 0;
    unsigned hash=2166136261u;
    for (unsigned char c:std::string("wollay-quests:wayfarers-chronicle")) hash=(hash^c)*16777619u;
    auto &pack=g->m_player->m_inventory;
    auto holdsBook=[hash](const cube::ItemStack &stack) {
        return stack.quantity>0 && stack.item.category==cube::ItemCategoryConsumable &&
               stack.item.id==255 && unsigned(stack.item.modifier)==hash;
    };
    if (holdsBook(pack.m_cursor)) return 0;
    for (const auto &tab:pack.m_inventoryTabs)
        for (const auto &stack:tab) if (holdsBook(stack)) return 0;
    cube::Item book;
    book.category=cube::ItemCategoryConsumable;
    book.id=255;
    book.modifier=hash;
    pack.add(book);
    return 0;
}

// Only the optional survey of a known mark prints coordinates. The chart and
// online players continue to exchange and persist their existing world positions.
int fieldCoordinates(lua_State *L)
{
#ifdef NOVA_SIGNED_SURVEY_COORDINATES
    auto *game=static_cast<cube::GameController *>(lua_touserdata(L,1));
    if (!game || !game->m_player || !game->m_world.m_livingGeography) return 0;
    const lua_Integer x=luaL_checkinteger(L,2), y=luaL_checkinteger(L,3);
    if (x<0 || y<0 || x>=cube::BlocksPerWorld || y>=cube::BlocksPerWorld) return 0;
    lua_pushinteger(L,cube::surveyCoordinate(int(x)));
    lua_pushinteger(L,cube::surveyCoordinate(int(y)));
    return 2;
#else
    return 0;
#endif
}

#include "field_portrait.h"

int fieldSurvey(lua_State *L)
{
    using namespace cube;
    auto *g=static_cast<GameController *>(lua_touserdata(L,1));
    if (!g || !g->m_player || g->m_player->m_entityData.hp<=0) return 0;
    auto &w=g->m_world;
    const auto &walker=g->m_player->m_entityData;
    const int x=int(walker.position[0]),y=int(walker.position[1]),z=int(walker.position[2]);
    auto *zone=w.zone(x/256,y/256);
    if (x<0 || y<0 || !zone) return 0;
    lua_createtable(L,0,5);
    auto number=[&](const char *key,int value) { lua_pushinteger(L,value); lua_setfield(L,-2,key); };
    number("x",x); number("y",y); number("z",z); number("day",w.m_day);
    const int hour=w.m_time/wollay::MarketHour;
    lua_createtable(L,8,0);
    int count=0,seenStory=0,seenNode=0;
    std::string storySubject;
    int seenHeadModel=-1;
    auto add=[&](const std::string &key,const std::string &name,int flags,int best=0,const std::string &sighting={},
                 const std::string &portrait={},bool sitting=false) {
        lua_createtable(L,sitting?7:portrait.empty()?4:6,0);
        lua_pushlstring(L,key.data(),key.size());lua_rawseti(L,-2,1);
        lua_pushlstring(L,name.data(),name.size());lua_rawseti(L,-2,2);
        append(L,3,flags);append(L,4,best);
        if (!sighting.empty()) { lua_pushlstring(L,sighting.data(),sighting.size());lua_rawseti(L,-2,5); }
        if (!portrait.empty()) { lua_pushlstring(L,portrait.data(),portrait.size());lua_rawseti(L,-2,6); }
        if (sitting) { lua_pushboolean(L,true);lua_rawseti(L,-2,7); }
        lua_rawseti(L,-2,++count);
    };
    const int feet=int(walker.position[2]-Fixed(walker.appearance.size[2]*.5f));
    appendLocalDiscoveries(*g,*zone,add);
#ifdef NOVA_HERD_TRAIL
    const herd_tracks::Mark *track=nullptr;
    int nearest=26;
    const auto eye=g->m_player->sightPosition();
    for(int zy=(std::max)(0,y-5)/256;zy<=(y+5)/256;++zy)
        for(int zx=(std::max)(0,x-5)/256;zx<=(x+5)/256;++zx) {
            const auto *neighbor=w.zone(zx,zy);
            if(!neighbor)continue;
            int candidate=nearest;
            const auto *step=herd_tracks::nearest(neighbor->m_herdTracks,x,y,feet,unsigned(w.getClock()),candidate);
            if(step && w.interactionLine(eye,{Fixed(step->x)+.5f,Fixed(step->y)+.5f,Fixed(step->z)+.08f},8.f)) {
                track=step;nearest=candidate;
            }
        }
    if(track) {
        static const char *const bearings[]={"north","northeast","east","southeast","south","southwest","west","northwest"};
        const bool deer=track->species==herd_tracks::Deer;
        const std::string title=std::string(deer?"Red deer tracks, ":"Wild horse tracks, ")+bearings[track->direction];
        add(deer?"wildlife-hoof-deer":"wildlife-hoof-horse",title,3,0);
    }
#endif
#ifdef NOVA_LANDMARK_DETAILS
    if(zone->m_landmark>=0) {
        auto camera=g->m_worldViewMatrix;
        using Vec=plasma::Vector<3,float>;
        const Vec eye(float(walker.position[0]-Fixed(x)),float(walker.position[1]-Fixed(y)),
                      float(walker.position[2]-Fixed(z))+.30f*walker.appearance.size[2]);
        if(camera.invert()) {
            int trace=0;Vec contact(0,0,0);
            const bool studied=landmark_details::study(*zone,x,y,z,eye,camera.transformDirection(Vec(0,0,1)),
                [&](int wx,int wy,int wz){return w.getBlock(wx,wy,wz,nullptr);},&trace,&contact);
            const plasma::Vector<3,Fixed> base{Fixed(x),Fixed(y),Fixed(z)};
            if((studied || trace) && w.interactionLine(base+plasma::Vector<3,Fixed>(eye),base+plasma::Vector<3,Fixed>(contact),13.f)) {
                if(studied) {
                    static const char *const names[]={"The Elder Tree","The Stair to Nowhere","The Hanging Keep","The Long Span","The Bone Field"};
                    add("landmark-wonder-"+std::to_string(zone->m_landmark),names[zone->m_landmark],3,1);
                }
#ifdef NOVA_FOSSIL_SHORE
                if(trace==fossil_shore::Broad)add("fossil-broad-stride","Broad three-toed prints",3);
                if(trace==fossil_shore::Small)add("fossil-little-stride","The smaller trackway",3);
                if(trace==fossil_shore::Ripple)add("fossil-ripple-bed","Ripples in the siltstone",3);
#endif
            }
        }
    }
#endif
    // A character's saved position is the center of its collision body.
    // Read the support at the soles, including short races and wading travelers.
    auto &column=zone->m_fields[(y%256)*256+x%256];
#ifdef NOVA_GALLERY_RUBBINGS
    if(zone->m_cavernLandscape && zone->m_depthPlan.count && ceiling(column)>feet+2) {
        auto eyeToWorld=g->m_worldViewMatrix;
        if(eyeToWorld.invert()) {
            using Vec=plasma::Vector<3,float>;
            const int k=gallery_fossils::rubbing(float(walker.position[0]-Fixed(x)),float(walker.position[1]-Fixed(y)),
                float(walker.position[2]-Fixed(z))+.30f*walker.appearance.size[2],
                eyeToWorld.transformDirection(Vec(0,0,1)),
                [&](int dx,int dy,int dz){return w.getBlock(x+dx,y+dy,z+dz,nullptr);});
            static const char *const keys[]={"fossil-shell","fossil-trilobite","fossil-crinoid"};
            static const char *const names[]={"Chambered shell","Trilobite shield","Crinoid crown"};
            if(k>=0) add(keys[k],names[k],3);
        }
    }
#endif
#ifdef NOVA_TIDEWATCH_DESK
    if(const int depth=tidewatch::deskDepth(w,*zone,x,y,z))
        add("landmark-tidewatch","Tidewatch diving station",3,depth);
#endif
    const auto ground=w.getBlock(x,y,feet-1,zone).blockType();
    const auto here=w.getBlock(x,y,feet,zone).blockType();
    int routeKind=ground==BlockRoad ? 1 : (here==BlockWater || ground==BlockWater) ? 2 : 0;
    auto land=wollay::landAt(w.m_generationSeed,x,y,w.m_compactSettlements,w.m_livingGeography);
    auto *rec=w.getRecord(x/2048,y/2048);
    // A region's finite field survey records its four seasons, a charted route,
    // the five skies, and only the inhabited ward and named biome actually planned here.
    const bool ward=rec && rec->kind==Region::Record::SceneryCity && w.m_hasMarketWard &&
        wollay::townSize(rec->radius)!=wollay::Village;
    if (ceiling(column)<=z+1) {
        auto stars=cube::stars::bell(w.m_generationSeed,w.m_day,w.m_time,x,y,w.m_livingGeography);
        if (stars.visible && !g->m_mapOpen) {
            auto view=g->m_worldViewMatrix;
            view.translate(plasma::Vector<3,float>(g->m_cameraPosition));
            auto direction=view*cube::stars::point(stars,0);
            if (direction[2]>0) {
                auto screen=g->m_projectionMatrix*direction;
                if (std::abs(screen[0])<.70f && std::abs(screen[1])<.70f)
                    add("stars-bell","The bell of five stars",1);
            }
        }
        const auto s=sky::at(w.m_generationSeed,w.m_day,w.m_time);
        if (!g->m_player->m_ecoCovered && sky::snowfall(s,w.m_generationSeed,x,y,column.temperature))
            add("weather-flurry","Morning snowfall",1);
        const char *seasons[]={"Spring","Summer","Autumn","Winter"};
        add("season-"+std::to_string(int(s.season)),seasons[int(s.season)],1);
        const char *skies[]={"Clear sky","Thunderstorm","Blood moon","Morning mist","Aurora","Meteor sky"};
        if (s.weather!=sky::Weather::Fair && s.intensity>=.25f)
            add("sky-"+std::to_string(int(s.weather)),skies[int(s.weather)],1);
        const auto sign=omen::window(w.m_generationSeed,w.m_day,w.m_time);
        if (sign.kind==omen::Eclipse && sign.strength>=.30f)
            add("omen-eclipse","Darkness at noon",1);
    }
    // The ferry can sail beyond its pier, and a returning passenger can still
    // draw it after the moon has set. Use the replicated hull and rider list.
    for (const auto &entry:w.m_airships) {
        const auto *ship=entry.second;
        if (!ship || ship->unused08!=omen::SpectralHull) continue;
        const bool aboard=ship->riders.count(g->m_player->m_id)!=0;
        auto eye=walker.position;
        eye[2]+=Fixed(1.f);
        auto mast=ship->currentPosition;
        mast[2]+=Fixed(3.f);
        const auto ray=plasma::Vector<3,float>(mast-eye);
        const auto distance=ray.squaredLength();
        if (!aboard && distance>36.f*36.f) continue;
        const int steps=static_cast<int>(std::ceil(std::sqrt(distance)*2.f));
        bool clear=true;
        for (int i=1;!aboard && clear && i<steps;++i) {
            const auto point=eye+plasma::Vector<3,Fixed>(ray*(float(i)/steps));
            clear=!w.getBlock(point[0],point[1],point[2],nullptr).isSolid();
        }
        if (aboard || clear) {
            add("omen-3","A pale ship",aboard ? 3 : 1);
            break;
        }
    }
    const auto &portent=zone->m_omen;
    if (portent.kind!=omen::Quiet) {
        const auto signs=omen::window(w.m_generationSeed,w.m_day,w.m_time);
        const char *names[]={"","The Veil crossing","Stair beneath a sky fracture","A pale ship",
            "The wandering flowers","The Hollow Moon tide","The World Tree in bloom"};
        bool seen=signs.kind==portent.kind && std::abs(x-portent.x)<=35 && std::abs(y-portent.y)<=35 &&
            std::abs(z-portent.z)<34 && signs.strength>=.3f;
        if (portent.kind==omen::Flowers) {
            seen=false;
            if (signs.kind==omen::Flowers) for (const auto &cell:portent.cells)
                if (std::abs(x-cell.x)<9 && std::abs(y-cell.y)<9 && std::abs(z-cell.z)<6 &&
                    w.getBlock(cell.x,cell.y,cell.z,zone).color==cell.changed.color) {seen=true;break;}
        }
        if (portent.kind==omen::Hollow) {
            const int along=(x-portent.x)*portent.stepX+(y-portent.y)*portent.stepY;
            const int side=(y-portent.y)*portent.stepX-(x-portent.x)*portent.stepY;
            const auto cell=w.getBlock(x,y,int(std::floor(float(walker.position[2])+.3f)),zone);
            if (along>=5 && along<=11 && std::abs(side)<=3 && walker.position[2]<Fixed(0) &&
                cell.isInterior() && cell.blockType()==BlockAir) {
                add("omen-5",names[int(omen::Hollow)],3);
            } else if (seen) add("omen-5",names[int(omen::Hollow)],1);
        } else if(seen && portent.kind==omen::Fracture) {
            const int along=x-portent.x,side=y-portent.y,above=z-portent.z;
            const bool aloft=along>=22 && along<=27 && side>=-3 && side<=2 &&
                above>=25 && above<=28 && (walker.flags&(1<<CreatureFlagOnGround)) &&
                w.getBlock(x,y,portent.z+24,zone).blockType()==BlockRock;
            add("omen-2",names[int(omen::Fracture)],aloft?3:1);
        } else if (seen && portent.kind!=omen::Phantom)
            add("omen-"+std::to_string(int(portent.kind)),names[int(portent.kind)],1);
    }
    int chamber=heights::roomAt(x%256);
    if (zone->m_deepLane && chamber>=0 && std::abs(y-zone->m_deepLane)<=heights::roomWidth(x%256) &&
        std::abs(z-heights::tunnelFloor(zone->m_deepFloor,x%256))<15) {
        const char *areas[]={"Lantern fungus forest","The crystal galleries","An underground lake","The buried foundry"};
        add("cavern-"+std::to_string(chamber),areas[chamber],1);
    }
    if (zone->m_skyFloor) for (const auto &s:heights::islands) {
        int dx=x%256-s.u,dy=y%256-s.v;
        if (dx*dx+dy*dy<=s.r*s.r && std::abs(z-zone->m_skyFloor-s.h)<8) {
            add("landmark-sky","Islands above the clouds",1);break;
        }
    }
    // Carry the sight line across streaming seams. A sealed door or cavern wall
    // should not let a survey record the occupation of the room behind it.
    auto sketchObjects=[&](const Zone &nearby) {
      for (const auto &object:nearby.m_objects) {
        if(!wollay::isTravelCamp(object) && !voices::marked(object.unused38) &&
           !wollay::roadOffice(object.unused38) && !wollay::scarTagged(object.unused38))continue;
        if (plasma::Vector<3,float>(object.position-walker.position).squaredLength()>36.f) continue;
        auto eye=walker.position;
        eye[2]+=Fixed(.35f*walker.appearance.size[2]);
        const auto cameraDistance=plasma::Vector<3,float>(object.position-g->m_cameraPosition).length();
        if(!w.canTouch(eye,object,7.5f) || !w.canTouch(g->m_cameraPosition,object,cameraDistance+3.f))continue;
#ifdef NOVA_CAMP_JOURNEY_FURNISHINGS
        if(wollay::isTravelCamp(object) && wollay::campRole(object)==wollay::Tent) {
            const char *names[]={"Ash snowshoes","Desert waterskin and shade cloth","A plaited spare lead","The guide's road pennant"};
            for(int i=0;i<4;++i)
                if(object.occupantId&(1<<i))add("souvenir-canvas-"+std::to_string(i),names[i],3);
        }
#endif
        if (wollay::isTravelCamp(object) && wollay::campRole(object)==wollay::Hearth)
            add("camp-hearth","A traveler's hearth",1);
        if (voices::marked(object.unused38) && (object.unused38&255)==voices::Tablet) {
            const unsigned culture=(unsigned(object.unused38)>>8)&7;
            const char *structures[]={"Relay gantries","The caern's stone lintels",
                "The meridian observatory","The sealwrights' sunken hall"};
            if (culture<voices::Grove) add("architecture-"+std::to_string(culture),structures[culture],1);
        }
        if (wollay::roadOffice(object.unused38) && (object.unused38&255)==wollay::Council) {
            const int view=int(object.occupantId),stage=view&7;
            const char *stages[]={"Road camp","Hamlet","Trading village","Fortified town","Castle city","Regional seat"};
            if (stage<=5) {
                std::string place=std::to_string((object.unused38>>8)&1);
                add("settlement-"+place+"-"+std::to_string(stage),stages[stage],1);
                if (view&8) add("settlement-work-"+place,"Builders at the council",1);
                if (view&16) add("trade-safe-"+place,"The freight road reopened",1);
                if (view&32) add("trade-rescue-"+place,"Word of the caravan rescue",1);
            }
        }
        if (wollay::scarTagged(object.unused38)) {
            auto mark=wollay::ScarStation(object.unused38&255);
            if (mark==wollay::ScarStation::Hidden) add("archive-secret","A hidden chamber",1);
            if (mark==wollay::ScarStation::Mouth) add("archive-mouth","The World's Scar",1);
        }
      }
    };
    if(!g->m_mapOpen) {
        for(int zx=(std::max)(0,x-6)/256;zx<=(std::min)(BlocksPerWorld-1,x+6)/256;++zx)
            for(int zy=(std::max)(0,y-6)/256;zy<=(std::min)(BlocksPerWorld-1,y+6)/256;++zy)
                if(const auto *nearby=w.zone(zx,zy))sketchObjects(*nearby);
    }
    if (!routeKind && ceiling(column)>z+5 && (ground==BlockRock || ground==BlockGround)) routeKind=3;
    // A safe crossing is a way over real water the traveler found on foot:
    // a firm shallow bed with deeper water beside it (a ford), or a road
    // carried over water below (a bridge).
    if (routeKind==2 && ground!=BlockWater && ground!=BlockAir && here==BlockWater) {
        static const int sides[][2]={{-4,0},{4,0},{0,-4},{0,4}};
        for (const auto &d:sides)
            if (w.getBlock(x+d[0],y+d[1],feet-1,nullptr).blockType()==BlockWater &&
                w.getBlock(x+d[0],y+d[1],feet-2,nullptr).blockType()==BlockWater) { routeKind=4;break; }
    } else if (routeKind==1) {
        for (int drop=2;drop<=7;++drop)
            if (w.getBlock(x,y,feet-drop,zone).blockType()==BlockWater) { routeKind=4;break; }
    }
    const char *routes[]={"Trail","Road","Waterway","Underground passage","Safe crossing"};
    std::string passage="path-"+std::to_string(routeKind)+"-"+std::to_string(x/64)+"-"+std::to_string(y/64);
    if (routeKind==3) passage+="-"+std::to_string(int(std::floor(z/16.0)));
    add(passage,routes[routeKind],1);
    if (ground==BlockSnow) add("weather-snow","Snow underfoot",1);
    if (land.biome!=wollay::Native)
        add("biome-"+std::to_string(int(land.biome)),utf8(wollay::biomeName(land.biome)),1);
    if (rec && rec->kind==Region::Record::SceneryCity && w.m_hasMarketWard) {
        auto town=wollay::townPlan(rec->seed,int(rec->center[0]),int(rec->center[1]),rec->radius);
        auto local=wollay::wardLocal(town,x,y);
        auto besideSite=[&](wollay::WardPoint p,int radius) {
            const int dx=local.u-p.u,dy=local.v-p.v;
            return std::abs(dx)<=radius && std::abs(dy)<=radius &&
                std::abs(z-wollay::wardFloor(town,int(rec->height),p))<=6;
        };
        if (town.compact || town.size!=wollay::Village) {
            if (besideSite(wollay::wardInn,5)) add("place-inn","The market inn",1);
            if (besideSite(wollay::wardForge,4)) add("place-forge","The smith's workshop",1);
            if (besideSite(wollay::wardBell(town),9)) {
                auto source="ward-bell-"+std::to_string(town.cx)+"-"+std::to_string(town.cy);
                if (town.cx==int(w.m_spawnPoint[0]) && town.cy==int(w.m_spawnPoint[1])) source+="/starter";
                add("place-bell","Bell between uneven piers",1,0,source);
            }
            if (wollay::wardQuarter(local) && wollay::wardRaining(w.m_generationSeed,w.m_day,w.m_time,x,y))
                add("weather-shower","Rain in the market",1);
        }
    }
    constexpr const char *schoolNames[angling::SchoolCount]={"Storm Fish","Lantern Koi","Abyss Fish","Sky Fish",
        "Tide Leviathan","Silver Perch","Deepwater Char"};
    // A field sketch surveys the sight line of the ordinary camera. An actor
    // behind a wall, outside the frame or too far away cannot unlock a page.
    if (!g->m_mapOpen) {
        Creature *subject=nullptr;
        float best=1.0f, distance=0.f;
        for (auto &entry:w.m_creatures) {
            auto *c=entry.second;
            if (!c || c==g->m_player || c->m_entityData.hp<=0 || c->m_entityData.hostilityType==HostilityPlayer) continue;
            const auto delta=plasma::Vector<3,float>(c->m_entityData.position-walker.position);
            const float d=delta.squaredLength();
            const int kind=legends::kind(*c);
            // Moonwake is visible only on the far horizon, beyond the actor survey.
            if (kind==legends::Whale) continue;
            const bool giant=kind>=0 && kind!=legends::Fox;
            const float reach=giant?250.f:40.f;
            if (d>reach*reach) continue;
            const auto sitter=c->sightPosition();
            auto pos=sitter;
            pos[0]+=g->m_drawOriginX;pos[1]+=g->m_drawOriginY;
            auto v=g->m_viewMatrix*plasma::Vector<3,float>(pos);
            if (v[2]<=0) continue;
            v=g->m_projectionMatrix*v;
            const float score=v[0]*v[0]+v[1]*v[1]*0.4f+.0032f*d/(reach*reach);
            if (std::abs(v[0])>.29f || std::abs(v[1])>.42f || score>=best) continue;
            auto eye=walker.position;
            eye[2]+=Fixed(walker.appearance.size[2]*.35f);
            const float fromCamera=plasma::Vector<3,float>(sitter-g->m_cameraPosition).length();
            if(w.interactionLine(eye,sitter,reach+2.f) &&
               w.interactionLine(g->m_cameraPosition,sitter,fromCamera+.1f)) {
                subject=c;best=score;distance=d;
            }
        }
        if (subject) {
            const auto &e=subject->m_entityData;
            const int known=legends::kind(*subject);
            const int specimen=fieldcraft::kind(e.questZone);
            const int school=angling::schoolKind(e.questZone[2]);
            const auto memorial=legacy::memorial(*subject);
            const bool keepsWatch=legacy::witness(e.questZone[2]);
            const float recognition=(known>=0 && known!=legends::Fox?18.f:10.f);
            const int flags=1 | (distance<=recognition*recognition ? 2:0) | (e.currentAbility==AbilityEat ? 4:0) |
                (e.currentAbility==AbilitySleep ? 8:0) | ((hour>=20 || hour<6) ? 16:0) |
                (e.velocity[0]*e.velocity[0]+e.velocity[1]*e.velocity[1]>.05f ? 32:0);
            std::string name=utf8(w.m_speech.getForm(w.creatureKey(e.race),L"singular"));
            std::string key="creature-"+std::to_string(e.race);
            if (e.name[0]) {
                key="traveler-"+std::to_string(e.race)+"-";
                const char hex[]="0123456789abcdef";
                for (unsigned char c:e.name) { if (!c) break; key+=hex[c>>4]; key+=hex[c&15]; }
                name.assign(e.name,strnlen(e.name,sizeof(e.name)));
            }
            auto wild=ecology::role(e.questZone[2]);
            const auto state=ecology::state(e.questZone[2]);
            const bool disguised=ecology::mimic(wild) && state!=ecology::Revealed;
            bool rookOrVisitor=wild==ecology::Rook;
#ifdef NOVA_ROOST_VISITORS
            rookOrVisitor=rookOrVisitor || ecology::roostSpirit(wild);
#endif
            const bool storied=tagged(e.questZone[2]);
            const bool nativePlant=e.race>=RaceBush && e.race<=RaceThornTree;
            const bool nativeOre=e.race>=RaceGoldDeposit && e.race<=RaceIceCrystalDeposit;
            const bool furnishing=e.race>=RaceScarecrow && e.race<=RaceBomb;
            if(storied && !disguised) {
                seenStory=(e.questZone[2]>>8)&255;
                seenNode=e.questZone[2]&255;
                storySubject=key;
                seenHeadModel=e.appearance.headModel;
            }
            if (wild==ecology::Rook) add("wildlife-rook","The Listening Rook",flags);
            if (school>=0) {
                add("shoal-"+std::to_string(angling::catchId(school)),schoolNames[school],flags);
#ifdef NOVA_REEF_STUDIES
            } else if (int resident=reef::kind(e.questZone[2]); resident>=0) {
                add("reef-"+std::to_string(resident),reef::animals[resident].name,flags);
#endif
            } else if (specimen>=0) {
                int marks=flags;
                // Abilities replicate to visiting clients as well as the local
                // authority. A drawing of a quiet animal cannot reveal its attack.
                constexpr int signature[]={AbilityMonsterCharge,AbilityShellBlock,AbilityAmbush,AbilityRetreat,AbilityStomp,
                    AbilityForwardRoll,AbilityDashLeft,AbilityWaterSplash,AbilityDashRight,AbilityQuake};
                if (distance<=100.f && (subject->m_fieldcraftTime>0 || e.currentAbility==signature[specimen%10]))
                    marks|=128;
                add("species-"+std::to_string(specimen),fieldcraft::species[specimen].name,marks);
            } else if (!storied && !disguised && (nativePlant || nativeOre) && !name.empty()) {
                const bool pear=e.questZone[2]==sky::SandFlower && e.race==RaceCactus;
                const bool quartz=e.questZone[2]==omen::TideQuartz && e.race==RaceIceCrystalDeposit;
                const auto entry=pear?"plant-spring-pear":quartz?"mineral-moonwash":(nativePlant?"plant-":"mineral-")+std::to_string(e.race);
                add(entry,pear?"Flowering prickly pear":quartz?"Moonwash crystal":name,flags,0,{},
                    fieldPortrait(w,e.appearance,(flags&2)!=0));
            } else if (known<0 && !disguised && !rookOrVisitor && !keepsWatch && (!furnishing || storied) &&
                       memorial==legacy::Regular && !name.empty()) {
                const bool sitting=e.race>=RaceElfMale && e.race<=RaceUndeadFemale &&
                    e.race!=RaceBullterrier && e.appearance.headModel>=0;
                add(key,name,flags,0,{},fieldPortrait(w,e.appearance,(flags&2)!=0,sitting?&e:nullptr),sitting);
            }
            if (distance<=100 && !disguised) {
                if (e.race>=RaceGreenSlime && e.race<=RaceBlueSlime) {
                    const char *colors[]={"Green","Pink","Yellow","Blue"};
                    add("variant-slime-"+std::to_string(e.race),std::string(colors[e.race-RaceGreenSlime])+" slime",flags);
                }
            }
#ifdef NOVA_ROOST_VISITORS
            if(ecology::roostSpirit(wild) && distance<=22.f*22.f) {
                const bool hart=wild==ecology::LanternHart;
                add(hart?"spirit-lantern-hart":"spirit-briar-moth",hart?"The Lantern Hart":"The Briar Moth",flags);
            } else
#endif
            if (wild!=ecology::None && distance<=100) {
                const char *roles[]={"","Hare","Wolf","Ranger","Raider","Fawn","Rook","Camp mimic","Door mimic",
                    "Hollow pollard","False merchant","Walking croft","Giltjaw coffer","Lantern hart","Briar moth",
                    "Hoard mimic","Stair mimic"};
                const char *actions[]={"resting","sleeping","fleeing","hunting","mature","trusting","unmasked","blighted"};
                // A disguised mimic must give itself away before the book can name it.
                if (!disguised)
                    add("habit-"+std::to_string(wild)+"-"+std::to_string(state),
                        std::string(roles[int(wild)])+", "+actions[int(state)],flags);
            }
            // 2.2.39: an unmasked mimic seen close earns its kind a page: the tells it gave away
            // while it waited (phenomena_plates.lua "mimic-0" .. "mimic-7").
            if (ecology::mimic(wild) && !disguised && distance<=144.f) {
                const char *maws[]={"The Canvas Maw","The Lintel Maw","The Hollow Pollard","The Toll Collector",
                    "The Walking Croft","The Giltjaw Coffer","The Hoard Maw","The Stair Maw"};
                add("mimic-"+std::to_string(ecology::mawIndex(wild)),maws[ecology::mawIndex(wild)],flags);
            }
            if (wollay::pilgrim(e.questZone[2]) && distance<=100 && !name.empty() &&
                unsigned(e.questZone[0])==traveler::stamp(g->m_player->m_legacySeal.data()))
                add("meeting-"+std::to_string(e.questZone[2]&255),name,3);
            if(guild::actor(e.questZone[2]) && distance<=100) {
                int view=(e.questZone[2]>>8)&63;
                if(view&guild::Watch) add("reputation-watch","A watch on the guild lane",3);
                if(view&guild::Stores) add("reputation-stores","The guild's provision stores",3);
                if(view&guild::Aid) add("reputation-aid","A public herb cupboard",3);
                if(view&guild::Maps) add("reputation-maps","Survey sheets at the guild",3);
                if((view&3)==3) add("reputation-colors","Colors over the guild door",3);
            }
            if(keepsWatch && distance<=100 && !name.empty()) {
                // The animal is in front of the traveler. The wayfarer's lamp at the
                // inn belongs to a different observation, even for the same life.
                add("memory-animalwatch-"+std::to_string(1+e.questZone[0]),
                    name+" at the memorial",flags,e.race+1);
            }
            if (memorial==legacy::Dead || memorial==legacy::Retired)
                add((memorial==legacy::Dead?"grave-":"mentor-")+key,name,flags);
            if (known>=0) {
                const char *legends[]={"Sky whale","Walking castle turtle","Night-trail spirit fox",
                    "Mountain black dragon","Sleeping woodland titan","Ocean serpent"};
                auto sighting=std::to_string(known)+"-"+std::to_string(e.questZone[0])+"-"+std::to_string(e.questZone[1]);
                add("legend-"+std::to_string(known),legends[known],flags,0,"saw-"+sighting);
            }
            if (e.hostilityType==HostilityPet && distance<=100 && wollay::slimeRace(e.race)) {
                auto *owner=w.creatureByID(e.ownerId);
                if (owner && owner->m_entityData.equipment.pet.id==e.race) {
                    auto form=wollay::slimeForm(owner->m_entityData.equipment.pet);
                    if (form!=wollay::SlimeForm::Young)
                        add("companion-"+std::to_string(int(form)),utf8(wollay::slimeName(form)),flags);
                }
            }
        }
    }
    const auto life=legacy::memories(*g->m_player);
    struct Memory {int flag;const char *key,*label;};
    const Memory memories[]={{legacy::Rescued,"rescue","Carried back alive"},{legacy::LastStand,"stand","A last stand"},
        {legacy::Inherited,"ribbon","Inherited journey ribbon"},{legacy::Parted,"parting","A companion's parting"},
        {legacy::Mentored,"mentor","A retired traveler's counsel"}};
    for(const auto &m:memories) if(life&m.flag) add(std::string("memory-")+m.key,m.label,1);
    std::array<bool,fieldcraft::ItemCount> held{};
    const auto &equipment=walker.equipment;
    auto fieldItem=[&](const Item &item) {
        const int star=sky::relicIndex(item);
        if (star>=0) {
            add("starfall-"+std::to_string(star),utf8(sky::relicName(item)),3);
            return true;
        }
        int n=fieldcraft::itemIndex(item);
        if(n<0) return false;
        if(held[n]) return true;
        held[n]=true;
        const char *family=n<fieldcraft::Count?"specimen-":n<fieldcraft::FirstPattern?"herb-":"handwork-";
        add(family+std::to_string(n),utf8(fieldcraft::name(item)),3);
        return true;
    };
    for(const auto *worn:{&equipment.neck,&equipment.shoulder,&equipment.chest,&equipment.hands,&equipment.feet,
                          &equipment.weaponLeft,&equipment.weaponRight,&equipment.ringLeft,&equipment.ringRight}) fieldItem(*worn);
    for (const auto &tab:g->m_player->m_inventory.m_inventoryTabs) for (const auto &stack:tab) {
        const auto &item=stack.item;
        if (stack.quantity<=0) continue;
        if (fieldItem(item)) continue;
        const int caught=angling::caughtSpecies(item.id);
        if (item.category==ItemCategoryMaterial && caught>=0 && item.modifier>0)
            add("catch-"+std::to_string(item.id),schoolNames[caught],3,item.modifier);
        else if (item.category==ItemCategoryConsumable && angling::dishId(item.id))
            add("dish-fish-"+std::to_string(item.id-angling::FirstDish),utf8(angling::dishName(item.id-angling::FirstDish)),3);
        else if (wollay::blossomTea(item)) add("tea-moonblossom","Moonblossom orchard tea",3);
        else if (wollay::campTea(item) || wollay::campTool(item,wollay::ReedPipe))
            add((wollay::campTea(item)?"tea-":"instrument-")+std::to_string(item.id),utf8(wollay::campGoods(item)),1);
        else if (const wchar_t *relic=voices::artifactName(item))
            add("artifact-"+std::to_string(item.modifier&7),utf8(relic),1);
        else if (const wchar_t *name=wollay::goodsName(item))
            add("collection-"+std::to_string(item.category)+"-"+std::to_string(item.id)+"-"+std::to_string(item.material),utf8(name),1);
    }
    if(g->m_player->m_playerData) for(const auto &recipe:g->m_player->m_playerData->knownFormulas) {
        int n=fieldcraft::itemIndex(recipe);
        if(n<fieldcraft::FirstPattern) continue;
        int first=n<fieldcraft::Pairs?n-fieldcraft::FirstPattern:(n-fieldcraft::Pairs)*2;
        if(held[n] || held[first] || (n>=fieldcraft::Pairs && held[first+1]))
            add("pattern-"+std::to_string(n),utf8(fieldcraft::name(recipe)),3);
    }
    lua_setfield(L,-2,"facts");
    if (seenStory) {
        number("seenStory",seenStory); number("seenNode",seenNode); number("seenHeadModel",seenHeadModel);
        lua_pushlstring(L,storySubject.data(),storySubject.size()); lua_setfield(L,-2,"storySubject");
    }
    // Use the center of the whole survey region for its biome requirement.
    // A biome boundary may run through this region, and extra sightings are always kept.
    const auto middle=wollay::landAt(w.m_generationSeed,(x/2048)*2048+1024,(y/2048)*2048+1024,w.m_compactSettlements,w.m_livingGeography);
    const auto crown=wollay::crownPlan(w.m_generationSeed,w.m_livingGeography);
    auto inRegion=[&](wollay::WardPoint site) { return site.u/2048==x/2048 && site.v/2048==y/2048; };
    int scope=(ward?1:0)|(int(middle.biome)<<1);
    if (w.m_hasMarketWard) {
        if (inRegion(local::spot(crown,0,0))) scope|=512;
        for (int k=voices::Engine;k<voices::Grove;++k)
            if (inRegion(voices::site(crown,k,5,-6))) scope|=1<<(10+k);
        if (inRegion(wollay::scarMouth(crown))) scope|=1<<14;
    }
    number("scope",scope);
    return 1;
}
#endif

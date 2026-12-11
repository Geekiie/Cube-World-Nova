// Release goods only where this particular road meets an accessible, existing
// patch of shoulder. The old saved-object prefix was already restored here.
namespace {
bool fitShoulder(World &w,Zone &z,const Sample &sample,int alongSide,Point &place) {
    const int baseX=z.m_position[0]*256,baseY=z.m_position[1]*256;
    for(int offset:{6,8,10,12,-6,-8,-10,-12}) {
        const int x=sample.x+int(std::lround(sample.sideX*offset*alongSide));
        const int y=sample.y+int(std::lround(sample.sideY*offset*alongSide));
        if(x-baseX<5 || y-baseY<5 || x-baseX>=251 || y-baseY>=251)continue;
        const int ground=z.m_fields[x-baseX+(y-baseY)*256].getBaseZ()+
                         z.m_fields[x-baseX+(y-baseY)*256].size()-1;
        if(ground<1 || std::abs(ground-sample.z)>2)continue;
        bool fits=true;
        for(int j=-1;j<=1 && fits;++j)for(int i=-2;i<=2 && fits;++i) {
            if(z.roadParcel(x+i,y+j)){fits=false;break;}
            const auto t=w.getBlock(x+i,y+j,ground,&z).blockType();
            fits=(t==BlockGrass || t==BlockGround || t==BlockSand || t==BlockRock || t==BlockSnow) &&
                w.getBlock(x+i,y+j,ground+1,&z).blockType()==BlockAir &&
                w.getBlock(x+i,y+j,ground+2,&z).blockType()==BlockAir &&
                w.getBlock(x+i,y+j,ground+3,&z).blockType()==BlockAir;
        }
        if(!fits)continue;
        // Follow the short approach from the rut outwards. No cliffs, hedges
        // or steps over a door: both the attendant and a visitor can get here.
        int last=sample.z;
        for(int i=0;i<=std::abs(offset) && fits;++i) {
            const int ox=sample.x+int(std::lround(sample.sideX*i*(offset>0?1:-1)*alongSide));
            const int oy=sample.y+int(std::lround(sample.sideY*i*(offset>0?1:-1)*alongSide));
            if(ox<baseX || oy<baseY || ox>=baseX+256 || oy>=baseY+256){fits=false;break;}
            const auto &f=z.m_fields[ox-baseX+(oy-baseY)*256];int top=f.getBaseZ()+f.size()-1;
            const auto t=w.getBlock(ox,oy,top,&z).blockType();
            if(std::abs(top-last)>1 || top<1 || (t!=BlockRoad && t!=BlockRock && t!=BlockGround &&
               t!=BlockSand && t!=BlockSnow && t!=BlockGrass))fits=false;
            last=top;
        }
        for(const auto &obj:z.m_objects) {
            if(std::abs(int(obj.position[2])-ground)<5 &&
               std::abs(int(obj.position[0])-x)<4+obj.size[0]*.5f &&
               std::abs(int(obj.position[1])-y)<3+obj.size[1]*.5f){fits=false;break;}
        }
        if(fits){place={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(ground+1)};return true;}
    }
    return false;
}
}
#include "CountryRemains.inl"
namespace {
struct Loads {int day=-1,remaining=0;};
std::string loadKey(const Road &r){return "nova/road-receiver/1/"+std::to_string(r.identity);}
bool readLoads(World &w,const Road &r,Loads &state) {
    BytesIO row;bool found=false;
    if(!w.m_database.readOptional(loadKey(r),row,found))return false;
    if(!found)return true;
    if(row.size()!=sizeof(state))return false;
    row.read(&state,sizeof(state));return state.day>=0 && state.remaining>=0 && state.remaining<=4;
}
bool deposit(World &w,Zone &z,const Fixture &site,const Road &road,Creature &carrier,ServerUpdates &out) {
    Loads state;
    if(!readLoads(w,road,state))return false;
    if(state.day==w.m_day)return true;
    state.day=w.m_day;state.remaining=2+int(road.salt%3);
    SurveyBook notes;
    if(fieldTrip(road) && surveyBook(w,road,notes) && notes.returned>=0)
        state.remaining=(std::min)(4,state.remaining+1);
    if(!w.m_database.write(loadKey(road),reinterpret_cast<const char*>(&state),sizeof(state)))return false;
    auto &table=z.m_objects[site.index];table.occupantId=state.remaining;
    out.objects.emplace_back(plasma::Vector<3,int>(z.m_position[0],z.m_position[1],site.index),table);
    ServerUpdates::SoundPacket set;set.sound=SoundCraft;set.pitch=.78f;set.volume=.23f;set.position=table.position;
    out.sounds.push_back(set);carrier.m_entityData.acceleration={0,0,0};return true;
}
const Fixture *station(Zone &z,const Road &r,int tag) {
    for(const auto &s:z.m_countryPlaces)if(s.route==r.identity && z.m_objects[s.index].unused38==tag)return &s;
    return nullptr;
}
void placeObject(Zone &z,const Road &r,int tag,float mile,const Point &where,int face) {
    Zone::Object obj;obj.type=StaticObjectTable;obj.position=where;obj.unused38=tag;
    obj.size={3.2f,1.65f,1.75f};obj.rotation=face;obj.active=StaticObjectInactive;
    int index=int(z.m_objects.size());
    if(z.m_countryFirstObject<0)z.m_countryFirstObject=index;
    z.m_objects.push_back(obj);z.m_countryPlaces.push_back({index,r.identity,mile});
}
bool fitAt(World &w,Zone &z,const Road &r,int tag,float mile) {
    const auto origin=pointAt(r,mile);
    if(origin.x/256!=z.m_position[0] || origin.y/256!=z.m_position[1])return false;
    for(int d:{0,4,-4,8,-8,12,-12,17,-17,23,-23}) {
        const float distance=std::clamp(mile+d,0.f,r.length);
        const auto s=pointAt(r,distance);
        Point stand;
        if(!fitShoulder(w,z,s,(r.salt&4)?1:-1,stand))continue;
        const int face=std::abs(s.sideY)>std::abs(s.sideX)?0:1;
        const int fittedTag=relic(tag)?nature(w,z,stand):tag;
        placeObject(z,r,fittedTag,distance,stand,face);
        if(relic(fittedTag))z.m_objects.back().size={4.0f,2.25f,fittedTag==TollBeam?2.05f:1.50f};
        return true;
    }
    return false;
}
bool sampleTrade(World &w,Zone &z,Creature &p,const Zone::Object &table,const Road &r,Loads &state,int biome) {
    if(state.remaining<=0)return false;
    auto items=z.m_items;
    for(auto &drop:items) {
        if(drop.flags || drop.hiddenTimeRemaining || drop.dropDay<0 ||
           drop.item.category!=ItemCategoryMaterial || drop.item.id!=MaterialItemMushroom ||
           !drop.availableTo(p.m_id,p.m_entityData.name) ||
           plasma::Vector<3,float>(drop.position-table.position).squaredLength()>16 ||
           plasma::Vector<3,float>(drop.position-p.m_entityData.position).squaredLength()>16 ||
           !w.interactionLine(p.sightPosition(),drop.position+Point(0,0,.18f),5.f,&table))continue;
        const auto lot=wollay::tradingCargo(wollay::Biome(biome))[2];drop.item=Item();
        drop.item.category=ItemCategoryMaterial;drop.item.id=static_cast<unsigned char>(lot.item);
        drop.item.material=static_cast<unsigned char>(lot.material);drop.item.level=1;
        auto next=state;--next.remaining;const bool modified=z.m_modified;z.m_modified=true;
        items.swap(z.m_items);
        auto undo=[&]{items.swap(z.m_items);z.m_modified=modified;};
        try {
            BytesIO row,zone;row.write(&next,sizeof(next));Serializer(&zone).saveZone(&z);
            const auto key="zone"+std::to_string(z.m_position[0])+"_"+std::to_string(z.m_position[1]);
            if(!w.m_database.writePair(loadKey(r),row,key,zone)){undo();return false;}
        }catch(...){undo();throw;}
        state=next;return true;
    }
    return false;
}
}
void planFittings(World &w,Zone &z) {
    const int prefix=int(z.m_objects.size());
    for(const auto &r:z.m_countryRoads) {
        if(fieldTrip(*r))fitAt(w,z,*r,HaulStone,surveyMile(*r));
        fitAt(w,z,*r,Receiver,r->length-29.f);
    }
    if(z.m_countryPlaces.empty())return;
    for(auto &site:z.m_countryPlaces)site.index-=prefix;
    z.m_countryFittings.assign(z.m_objects.begin()+prefix,z.m_objects.end());
    z.m_objects.resize(prefix);z.m_countryFirstObject=-1;
}
void furnish(World &w,Zone &z) {
    if(z.m_countryFittings.empty())return;
    // Choose the same untouched landscape on host and peer before the world
    // restores edited terrain. Append after the complete historic object list.
    z.m_countryFirstObject=int(z.m_objects.size());
    for(auto &site:z.m_countryPlaces) {
        auto &obj=z.m_countryFittings[site.index];
        if(!w.m_client && obj.unused38==Receiver)for(const auto &r:z.m_countryRoads) {
            if(r->identity==site.route){Loads state;if(readLoads(w,*r,state))obj.occupantId=state.remaining;break;}
        }
        site.index+=z.m_countryFirstObject;
    }
    z.m_objects.insert(z.m_objects.end(),z.m_countryFittings.begin(),z.m_countryFittings.end());
    z.m_countryFittings.clear();
}
void use(World &w,Zone &z,Creature &p,int index,bool copy,ServerUpdates &out) {
    if(w.m_client || index<0 || index>=int(z.m_objects.size()) ||
       p.m_entityData.hp<=0 || p.m_entityData.hostilityType!=HostilityPlayer)return;
    // 2.2.9: in revision-7 living worlds the carrier's table and the roadside workings are
    // scenery. The carrier still unloads at the table (deposit) and the road survey party still
    // studies the workings, but the traveler's mushroom-for-a-sample swap and the rubbing are
    // gone, and the reticle no longer offers either (GameController hover pass).
    if(w.m_livingGeography && w.m_marketTerritories>=7)return;
    auto &o=z.m_objects[index];
    Point face=o.position;face[2]+=1.f;
    if(!w.canTouch(p.sightPosition(),o,5.f))return;
    for(const auto &site:z.m_countryPlaces) {
        if(site.index!=index)continue;
        for(const auto &r:z.m_countryRoads)if(r->identity==site.route) {
            if(relic(o.unused38)){readRelic(w,z,p,*r,o,copy,out);return;}
            Loads state;if(!readLoads(w,*r,state))return;
            const int biome=int(wollay::landAt(w.m_generationSeed,r->ax,r->ay,true,true).biome);
            const bool traded=sampleTrade(w,z,p,o,*r,state,biome);
            if(traded) {
                o.occupantId=state.remaining;out.items.emplace_back(z);
                out.objects.emplace_back(plasma::Vector<3,int>(z.m_position[0],z.m_position[1],index),o);
                ServerUpdates::SoundPacket sound;sound.sound=SoundCraft;sound.position=face;sound.volume=.22f;
                sound.pitch=1.15f;out.sounds.push_back(sound);
            }
            ServerUpdates::ScarPassage line{};line.player=p.m_id;line.worldSeed=w.getSeed();line.reply=Receipt;
            line.position=o.position;line.deepest=r->firstSeed;line.move=traded?1:0;line.depth=state.day;
            SurveyBook survey;
            line.anchor=fieldTrip(*r) && surveyBook(w,*r,survey)?survey.returned:-1;
            line.layer=biome;line.discoveries=unsigned(state.remaining);out.scarPassages.push_back(line);return;
        }
    }
}

// The signed courts buy two daily road suppers from an actual arriving glass cart.
// The shared food, last consignment, saved pickup and personal receipt have one authority.
struct Wayboard { int version=1,portions=0;int64_t lastCart=-1; };
std::string pantryKey(int site){return "nova/pilgrim/accord-pantry/v1/"+std::to_string(site);}
bool readBoard(Database &db,int site,Wayboard &b) {
    BytesIO blob;bool found=false;
    if(!db.readOptional(pantryKey(site),blob,found))return false;
    if(!found)return true;
    if(blob.size()!=sizeof(b))return false;
    blob.read(&b,sizeof(b));return b.version==1 && b.portions>=0 && b.portions<=4 && b.lastCart>=-1;
}
bool saveBoard(Database &db,int site,const Wayboard &b) {
    return db.write(pantryKey(site),reinterpret_cast<const char*>(&b),sizeof(b));
}
bool signedShelter(const RoadMemory &s) {
    return s.safe && s.rescued && s.town[0].stage==5 && s.town[1].stage==5 &&
        (s.town[0].deeds&Charter) && (s.town[1].deeds&Charter);
}
void benchView(Zone &z,int index,int portions,ServerUpdates &out) {
    auto &bench=z.m_objects[index];
    const int display=1+portions;
    if(bench.occupantId==display)return;
    bench.occupantId=display;
    out.objects.emplace_back(plasma::Vector<3,int>(z.m_position[0],z.m_position[1],index),bench);
}
void bringSupper(World &w,Zone &z,ServerUpdates &out) {
    if(z.m_accordBench<0 || w.m_client || !ready(w) || !signedShelter(w.m_journey.memory))return;
    const auto minute=now(w);const unsigned clock=unsigned(w.m_clock);
    if(z.m_accordCheck && int(clock-z.m_accordCheck)<0)return;
    z.m_accordCheck=clock+1200;
    const int site=(z.m_objects[z.m_accordBench].unused38>>8)&1;
    auto &db=w.m_database;
    if(!z.m_accordLoaded){
        Wayboard b;if(!readBoard(db,site,b))return;
        z.m_accordLoaded=true;z.m_accordCart=b.lastCart;z.m_accordPortions=b.portions;
    }
    benchView(z,z.m_accordBench,z.m_accordPortions,out);
    const auto p=crownPlan(w.m_generationSeed,w.m_livingGeography);
    // Only a call the trader actually makes in person fills the bench.
    const auto leg=scheduledLeg(p.key,GlassTrader,minute,w.m_journey.memory);
    if(leg.port!=site || leg.stop<=z.m_accordCart)return;
    auto *trader=w.creatureByID(roadID+GlassTrader);
    if(!trader || trader->m_entityData.hp<=0 || trader->m_opponentId)return;
    const auto call=at(p,routeTarget(p,GlassTrader,minute,w.m_journey.memory));
    if(!withinReach(trader->m_entityData.position,call,7))return;
    auto next=w.m_journey.memory;
    if(next.lastRouteStop!=leg.stop || next.stock<=0)return;
    const int bought=(std::min)({2,4-z.m_accordPortions,next.stock});
    Wayboard b;b.lastCart=leg.stop;b.portions=z.m_accordPortions+bought;next.stock-=bought;
    if(!db.writeAtomically([&]{return db.write(record,reinterpret_cast<const char*>(&next),sizeof(next)) &&
        saveBoard(db,site,b);}))return;
    w.m_journey.memory=next;z.m_accordPortions=b.portions;z.m_accordCart=b.lastCart;
    benchView(z,z.m_accordBench,b.portions,out);
}
void acceptSupper(World &w,Zone &z,Creature &guest,int site,ServerUpdates &out) {
    auto &db=w.m_database;
    const std::string receipt=traveler::key("nova/pilgrim/accord-supper/v1/",guest.m_legacySeal.data());
    if(receipt.empty() || !signedShelter(w.m_journey.memory) || z.m_accordBench<0)return;
    const auto &bench=z.m_objects[z.m_accordBench];
    Wayboard after;
    auto items=z.m_items;
    Zone::ZoneItem bowl;bowl.item.category=ItemCategoryConsumable;
    bowl.item.id=site?ConsumablePumpkinMuffin:ConsumableGinsengSoup;bowl.item.level=1;
    bowl.position=bench.position;bowl.position[0]+=Fixed(.8f);bowl.position[2]+=Fixed(.85f);
    bowl.dropDay=w.m_day;bowl.reservedId=guest.m_id;bowl.reservationMs=35000;
    strncpy_s(bowl.reservedName,guest.m_entityData.name,_TRUNCATE);
    items.push_back(bowl);
    items.swap(z.m_items);
    bool saved=false;
    try {
        BytesIO zone;Serializer(&zone).saveZone(&z);
        const auto zoneKey="zone"+std::to_string(z.m_position[0])+"_"+std::to_string(z.m_position[1]);
        saved=db.writeAtomically([&]{
            BytesIO old;bool found=false;
            if(!db.readOptional(receipt,old,found) || !readBoard(db,site,after) || !after.portions)return false;
            if(found) {
                int previous=-1;if(old.size()!=sizeof(previous))return false;
                old.read(&previous,sizeof(previous));if(previous<0 || previous>=w.m_day)return false;
            }
            --after.portions;
            return saveBoard(db,site,after) && db.write(zoneKey,zone) &&
                db.write(receipt,reinterpret_cast<const char*>(&w.m_day),sizeof(w.m_day));
        });
    }catch(...){items.swap(z.m_items);throw;}
    if(!saved){items.swap(z.m_items);return;}
    z.m_modified=true;z.m_accordLoaded=true;z.m_accordPortions=after.portions;z.m_accordCart=after.lastCart;
    benchView(z,z.m_accordBench,after.portions,out);out.items.emplace_back(z);
}

namespace {
using FarmPoint=plasma::Vector<3,Fixed>;
struct CivicFurrow {FarmPoint row;int crop;bool used;};

// An existing non-rumour resident tends an actual planted row and takes its native harvest home.
// Keep the one ZoneItem in the same authority list throughout the walk and through a cold save.
class RoadsideFieldWork final:public Behavior {
public:
    RoadsideFieldWork(FarmPoint home,FarmPoint door,const CivicFurrow &field,int cx,int cy,int seed)
        :home(home),door(door),row(field.row),crop(field.crop),cx(cx),cy(cy),
         key(0x80000000u|(wollay::landHash(seed,int(door[0]),int(door[1]))&0x7fffffffu)) {}
    Behavior *clone() override{return new RoadsideFieldWork(*this);}
    void schedule(Spawn &s) const {
        constexpr int hour=World::MillisecondsPerHour;
        s.schedule.clear();
        for(int h:{0,7,8,11,13,14,17,19}) {
            Creature::ScheduleEntry e;e.time=h*hour+(h?int(key%31)*(hour/60):0);
            e.position=h==0 || h==19?home:(h==8 || h==14?row:door);
            s.schedule.push_back(e);
        }
    }
    bool Update(Creature *c,World *w,int ms,ServerUpdates *out) override {
        namespace work=wollay::orders;
        if(w->m_client || !out || c->m_opponentId || c->m_entityData.hp<=0)return false;
        elapsed+=ms;
        if(elapsed<420)return true;
        const int dt=elapsed;elapsed=0;
        auto &e=c->m_entityData;
        auto *zone=w->zone(int(row[0])/256,int(row[1])/256);
        if(!zone)return false;
        const int hour=w->m_time/World::MillisecondsPerHour;
        const bool sheltered=hour<7 || hour>=19 || wollay::wardRaining(w->m_generationSeed,w->m_day,w->m_time,cx,cy);
        const int period=hour<12?0:1;
        const bool fieldTime=!sheltered && ((hour>=8 && hour<11) || (hour>=14 && hour<17));
        if(day!=w->m_day || shift!=period){day=w->m_day;shift=period;returned=false;strokes=0;seeking=false;}
        const unsigned carryMask=1u<<ZoneItemFlagCivicCargo;
        Zone::ZoneItem *parcel=nullptr;
        auto ours=[&](const Zone::ZoneItem &i){return (i.flags&carryMask) && i.spawnKey==key;};
        if(cargoIndex>=0 && cargoIndex<int(zone->m_items.size()) && ours(zone->m_items[cargoIndex]))
            parcel=&zone->m_items[cargoIndex];
        else if(checkCargo || cargoIndex>=0) {
            // A cold role or an item-list erase can change the vector index. Locate the saved farm parcel once.
            cargoIndex=-1;checkCargo=false;
            for(size_t i=0;i<zone->m_items.size();++i)if(ours(zone->m_items[i])) {
                cargoIndex=int(i);parcel=&zone->m_items[i];break;
            }
        }
        if(sheltered || !fieldTime)seeking=false;
        const FarmPoint &target=parcel?door:sheltered?home:fieldTime && !returned?(seeking?pickFoot:row):door;
        const bool reached=plasma::Vector<3,float>(target-e.position).squaredLength()<(seeking && !parcel?1.4f*1.4f:2.4f*2.4f);
        int state=parcel?work::WithCrop:sheltered?work::Homeward:
            fieldTime && !returned?work::ToField:reached?work::AtStoop:work::ReturningEmpty;
        if(!reached) {
            if(e.currentAbility==AbilitySit)e.currentAbility=AbilityNone;
            WalkPathBehavior walk(seeking?1.f:1.25f);walk.m_timer=0;walk.m_path.push_back(target);walk.Update(c,w,dt,out);
            // 2.2.17: a crop or a spot the walk gave up on (WalkPathBehavior: no headway): the crop is
            // left for this shift and the hand goes back to the stoop; a spot unseen is stepped onto.
            if(WalkPathBehavior::blocked(c,w,target)) {
                if(seeking && !parcel) {seeking=false;returned=true;}
                else if(WalkPathBehavior::unseen(w,target,28.f)) {e.position=target;e.velocity={0,0,0};c->clearPath();}
            }
        } else e.acceleration={0,0,0};
        if(parcel) {
            const bool inZone=int(e.position[0])/256==int(row[0])/256 && int(e.position[1])/256==int(row[1])/256;
            if(inZone)parcel->position=e.position+FarmPoint(0,0,.55f);
            parcel->reservedId=c->m_id;
            strncpy_s(parcel->reservedName,e.name,_TRUNCATE);
            parcel->reservationMs=60000;
            if(reached) {
                parcel->position=door+FarmPoint(.35f,.12f,.06f);
                parcel->flags&=~carryMask;parcel->reservedId=0;parcel->reservationMs=0;parcel->reservedName[0]=0;
                // Restored generated material keeps its original item, rarity and ordinary pickup behavior.
                parcel->spawnKey=0;parcel->spawnKey=parcel->pickupKey();
                returned=true;state=work::AtStoop;cargoIndex=-1;
                sound(*out,e.position,SoundPickup,.24f);
                zone->m_modified=true;out->items.emplace_back(*zone);parcel=nullptr;
            } else if(w->m_clock/4500!=(w->m_clock-dt)/4500) {
                zone->m_modified=true;out->items.emplace_back(*zone);
            }
        } else if(reached && fieldTime && !returned) {
            state=work::Tending;strokes+=dt;
            if(e.currentAbility==AbilityNone)e.currentAbility=AbilitySit;
            if(strokes/4200!=(strokes-dt)/4200) {
                ServerUpdates::ParticlePacket leaves;leaves.position=e.position;leaves.position[2]+=Fixed(.35f);
                leaves.type=ParticleLeaf;leaves.acceleration={0,.04f,.21f};leaves.spread=.16f;
                leaves.count=2;leaves.size=.075f;leaves.color={.50f,.57f,.29f,1};out->particles.push_back(leaves);
            }
            if(strokes>=14500) {
                const int produce=crop==FarmCropPumpkin?MaterialItemPumpkin:crop==FarmCropPineapple?MaterialItemPineapple:0;
                Zone::ZoneItem *choice=nullptr;float nearest=8.f*8.f;
                for(auto &item:zone->m_items) {
                    if(!produce || item.item.category!=ItemCategoryMaterial || item.item.id!=produce ||
                       !(item.flags&(1<<ZoneItemFlagGeneratedMaterial)) || (item.flags&carryMask) || item.reservationMs>0) continue;
                    const float d=plasma::Vector<3,float>(item.position-e.position).squaredLength();
                    if(d<nearest){nearest=d;choice=&item;}
                }
                if(choice) {
                    // The actual crop must be under the resident's hands. Walk the last few blocks before gathering it.
                    if(nearest>2.25f) {
                        e.currentAbility=AbilityNone;pickFoot=choice->position;seeking=true;c->clearPath();
                    } else {
                        seeking=false;cargoIndex=int(choice-zone->m_items.data());choice->flags|=carryMask;choice->spawnKey=key;choice->reservedId=c->m_id;choice->reservationMs=60000;
                        strncpy_s(choice->reservedName,e.name,_TRUNCATE);
                        choice->position=e.position+FarmPoint(0,0,.55f);parcel=choice;state=work::WithCrop;
                        sound(*out,e.position,SoundPickup,.18f);zone->m_modified=true;out->items.emplace_back(*zone);
                    }
                } else if(strokes>36000) {returned=true;e.currentAbility=AbilityNone;}
            }
        } else if(reached && sheltered && e.currentAbility==AbilityNone)e.currentAbility=AbilitySit;
        e.questZone[2]=work::FieldhandTag|(state<<8)|(parcel?parcel->item.id:0);
        return true;
    }
private:
    static void sound(ServerUpdates &out,const FarmPoint &p,int id,float volume){
        ServerUpdates::SoundPacket s;s.position=p;s.sound=id;s.pitch=.88f;s.volume=volume;out.sounds.push_back(s);
    }
    FarmPoint home,door,row;int crop,cx,cy;unsigned key;
    FarmPoint pickFoot;int elapsed=0,day=-1,shift=-1,strokes=0,cargoIndex=-1;bool returned=false,seeking=false,checkCargo=true;
};
} // namespace

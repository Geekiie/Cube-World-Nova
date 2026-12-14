// Authoritative encounter beats. All drops, hits and warnings use the regular
// server update paths. A cold reload rebuilds transient tells, never saves pointers.
namespace glade {
using Spot=plasma::Vector<3,Fixed>;
using Move=plasma::Vector<3,float>;
using Zones=std::set<Zone *>;
struct Rhythm {
    unsigned seen=0;
    int cool=0,wind=0,cycle=0,quiet=0,lastDay=-1,choir=0;
    int bellDay=-1;
    bool previous=false;
    Spot echo{0,0,0};
    long long focus=0;
    Spot mark{0,0,0},last{0,0,0};
};
struct Book {
    int seed=0;
    unsigned sweep=0;
    const World *world=nullptr;
    std::map<long long,Rhythm> rhythms;
};
static Rhythm &song(World &w,Creature &c) {
    thread_local Book b;
    unsigned now=unsigned(w.m_clock);
    if(b.world!=&w || w.m_generationSeed!=b.seed || now-b.sweep>3600000u){
        b=Book{};b.world=&w;b.seed=w.m_generationSeed;b.sweep=now;
    }
    if(now-b.sweep>15000u){
        b.sweep=now;
        for(auto i=b.rhythms.begin();i!=b.rhythms.end();)
            if(now-i->second.seen>120000u)i=b.rhythms.erase(i);else ++i;
    }
    auto &r=b.rhythms[c.m_id];r.seen=now;
    return r;
}
static void sound(ServerUpdates &out,const Spot &p,int id,float pitch=1,float volume=.48f){
    ServerUpdates::SoundPacket a;
    a.position=Move(p);a.sound=id;a.pitch=pitch;a.volume=volume;out.sounds.push_back(a);
}
static int ground(World &w,Creature &c) {
    auto &e=c.m_entityData;
    if(e.flags&(1<<CreatureFlagInWater))return BlockWater;
    int z=int(e.position[2]-Fixed(e.appearance.size[2]*.5f));
    for(int j=0;j<3;++j){
        int m=w.getBlock(int(e.position[0]),int(e.position[1]),z-j,nullptr).blockType();
        if(m!=BlockAir)return m;
    }
    return BlockAir;
}
static void settle(Creature &c){
    c.m_entityData.questZone[2]&=~Active;c.m_aggro.clear();c.m_hitCounts.clear();c.m_opponentId=0;
}
static void flare(ServerUpdates &out,const Spot &p,bool gold=false){
    tell::motesAt(&out,p,gold?1.f:.45f,gold?.77f:.87f,gold?.26f:1.f,7,.085f,.58f,.9f);
}
// Site work uses normal harvest and drop interactions. The restored wood,
// brass or glass is the persistent receipt, shared by all visitors.
static void work(World &w,Creature &p,const Spot &at,int n,bool placed,ServerUpdates &out,Zones &zones){
    auto *z=w.zone(int(at[0])/256,int(at[1])/256);
    if(!z)return;
    int place=Wild,x=0,y=0;
    for(auto *s:z->m_lateSpawns) {
        if(!s || landmark(s->questZone[2])==Wild)continue;
        x=s->questZone[0];y=s->questZone[1];
        if(std::abs(x-int(at[0]))>34 || std::abs(y-int(at[1]))>34)continue;
        place=landmark(s->questZone[2]);break;
    }
    if(place<0)return;
    auto color=[](int v){return plasma::Vector<3,unsigned char>((v>>16)&255,(v>>8)&255,v&255);};
    auto repair=[&](int u,int v,int finish,int next,int material=BlockBuilding){
        bool done=false;
        for(int h=int(at[2])-9;h<=int(at[2])+9;++h) {
            const auto &old=w.getBlock(x+u,y+v,h,z);
            if(old.blockType()!=BlockBuilding || old.color!=color(finish))continue;
            Zone::CubeChange change{};change.position={x+u,y+v,h};
            change.block=Block(color(next),material);change.day=-1;
            w.setBlock(x+u,y+v,h,change.block,z);
            z->recordBlock(change);z->m_modified=true;out.blocks.push_back(change);done=true;
        }
        return done;
    };
    auto gift=[&](int id){
        w.dropReservedItem(good(id),at,0,1,&zones,&p);
        sound(out,at,SoundCraftProc,1.12f);flare(out,at,true);
    };
    if(placed){
        if(place==Wick){
            if(n==LampPart && repair(-8,5,wickGlass,0xffbf62)){
                for(int v:{-10,18})repair(-8,v,wickGlass,0xffbf62);
                gift(Lantern);
            }
            if(n==Bronze && repair(8,12,emptyYoke,0xe8b350)){
                gift(Stew);sound(out,at,SoundMagic02,.53f);
            }
            if(n==Flour && repair(13,0,shutter,0,BlockAir)){
                for(int v:{-1,1})repair(13,v,shutter,0,BlockAir);
                gift(Tart);gift(Pocket);
            }
            if(n==Chart && repair(-13,19,mailSeal,0xf2d098))gift(Bag);
        }
        if(place==Picnic && n==Pear && repair(-2,1,cache,0xf7dca9))gift(Cup);
        if(place==Inn && (n==Bronze || n==Rope) && repair(0,12,emptyYoke,0xe8b350)){
            sound(out,at,SoundMagic02,.57f);gift(Rattle);
        }
        if(place==Mill && n==Basket && repair(7,4,spindle,0xf3bb58)) {
            sound(out,at,SoundCraft,.68f);gift(Flour);
        }
        if(place==Loom && n==Fiber && repair(0,-9,spindle,0xf4ede0))gift(Hammock);
        if(place==Organ && n==Pipe && repair(0,-3,spindle,0xe0aa47)){
            for(int i=0;i<4;++i)flare(out,at+Spot(0,3+i*2,.7f));
            sound(out,at,SoundBird1,.83f);gift(Lure);
        }
        if(place==Cheese && n==Biscuit && repair(0,6,snag,0,BlockAir)){
            for(int i=-2;i<=2;++i)for(int j=6;j<=9;++j)repair(i,j,snag,0,BlockAir);
            gift(Acorn);
        }
        return;
    }
    if(place==Sleepers && n==Wool && repair(4,0,cache,0xd9d5bb))gift(Pillow);
    if(place==Exchange && n==Curl && repair(0,-5,mailSeal,0xf2d098))gift(Chart);
    if(place==Orchard && n==Curl && repair(0,6,snag,0,BlockAir)) {
        for(int u=-2;u<=2;++u)repair(u,6,snag,0,BlockAir);
        gift(Pear);
    }
    if(place==Mile && n==Ivy && repair(0,-7,snag,0,BlockAir)){
        for(int u:{-1,1})repair(u,-7,snag,0,BlockAir);
        gift(MapCase);
    }
    if((place==Bath || place==Choir) && n==Pipe && repair(0,-7,snag,0,BlockAir)){
        for(int u:{-1,1})repair(u,-7,snag,0,BlockAir);
        gift(place==Bath?Stew:Rattle);
    }
    if(place==Ferry && n==Curl && repair(26,0,sluice,0x28509c,BlockWater)){
        for(int u=16;u<=26;++u)for(int v=-2;v<=2;++v)repair(u,v,sluice,0x28509c,BlockWater);
        sound(out,at,SoundWatersplash);gift(Rudder);
    }
    if((place==Split || place==Garden) && n==StarIron && repair(-2,0,cache,0x746da6))gift(StarIron);
    if((place==Ford || place==Crossing) && n==Moss && repair(4,15,cache,0x75a775))gift(CrownChip);
}
static void found(World &w,Creature &p,const Zone::ZoneItem &item,ServerUpdates &out,Zones &zones){
    const int n=find(item.item);
    if(n<0 || !(item.flags&(1<<ZoneItemFlagGeneratedMaterial)))return;
    const auto point=item.position;
    work(w,p,point,n,false,out,zones);
    auto give=[&](int id){w.dropReservedItem(good(id),point,0.f,1.f,&zones,&p);};
    const auto &eq=p.m_entityData.equipment;
    if(n==Pear && has(p,Basket) && hash(unsigned(p.m_id),w.m_day,int(point[0]))%3==0)give(Pear);
    if(n==Dew && dawn(w.m_time))give(Dew);
    if(n==Glass && find(eq.lamp)==Lantern)give(Glass);
    if(n==Pipe || n==Pod || n==Rope)sound(out,point,SoundMagic02,n==Pipe?1.28f:.69f);
    for(auto &pair:w.m_creatures){
        auto *c=pair.second;
        if(!c || c->m_entityData.hp<=0)continue;
        auto &e=c->m_entityData;
        int k=kind(e.questZone[2]);
        if(k<0 || Move(e.position-point).squaredLength()>(boss(k)?28*28:11*11))continue;
        if((k==Bear && n==Pear)||(k==Crab && n==Rope)||(k==Giant && n==StarIron)||
           (k==Owl && n==Honey)||(k==Sow && n==Berry)){
            e.questZone[2]|=Active;
            c->m_aggro[p.m_id]=4.f;
            sound(out,e.position,SoundSwingSlow2,.7f);flare(out,e.position,true);
        }
        if(k==Crab && n==Pod){settle(*c);song(w,*c).quiet=6000;give(Glass);}
        if((k==Mother && n==Rope) || (k==Guest && n==LampPart) || (k==Antlers && n==Ivy) ||
           (k==Duke && n==Pear) || (k==Starling && n==Chalk)) {
            tell::stagger(*c,2200,&out);flare(out,e.position,true);
            if(k==Antlers){
                if(e.questZone[2]&Active){e.hp=0;e.questZone[2]|=Done;settle(*c);}
                else e.questZone[2]|=Active;
            }
        }
    }
}
// A dropped pear placates a bear. Keep a real inventory item on the ground
// so the reaction never requires a client-only edit of another player's bag.
static void offer(World &w,Creature &p,const Item &i,ServerUpdates &out,Zones &zones){
    int n=find(i);
    if(n<0)return;
    work(w,p,p.m_entityData.position,n,true,out,zones);
    if(n!=Pear && n!=Biscuit && n!=Decoy && n!=Arrows && n!=Ration)return;
    const auto &point=p.m_entityData.position;
    if(n==Arrows) {
        float a=p.m_entityData.rotation[2]*.0174532925f;
        const float x=-std::sin(a),y=std::cos(a);
        for(int k=1;k<=6;++k)flare(out,point+Spot(x*k,y*k,0));
        for(int side:{-1,1})for(int j=1;j<=2;++j)
            flare(out,point+Spot(x*(6-j)+side*y*j,y*(6-j)-side*x*j,0));
        return;
    }
    for(auto &pair:w.m_creatures){
        auto *c=pair.second;if(!c)continue;
        auto &e=c->m_entityData;
        int k=kind(e.questZone[2]);
        if(k<0 || e.hp<=0 || Move(e.position-point).squaredLength()>225)continue;
        bool distract=(n==Pear && (k==Bear || k==Maw || k==Duke || k==Mouse)) ||
                      (n==Biscuit && k==Giant) || (n==Decoy && (k==Wolf || k==Late)) ||
                      (n==Ration && k==OldGulp);
        if(!distract)continue;
        if(k==Bear || k==Giant || k==Wolf)settle(*c);
        song(w,*c).quiet=7200;tell::stagger(*c,1900,&out);
        flare(out,e.position,true);sound(out,e.position,SoundDrink2,.75f);
    }
}
static void travel(World &w,Creature &c,int ms,ServerUpdates &out){
    auto &e=c.m_entityData;
    if(e.hostilityType!=HostilityPlayer || !w.m_livingGeography || e.hp<=0)return;
    const auto &eq=e.equipment;
    if(find(eq.feet)==Diver && (e.flags&(1<<CreatureFlagInWater)) && e.velocity[2]<=0 &&
       (std::abs(e.acceleration[0])+std::abs(e.acceleration[1])>.05f))
        e.velocity[2]=std::min(e.velocity[2],-3.f);
    if(e.velocity[2]<-8.f && e.velocity[2]>-48.f && e.currentAbility!=AbilitySailBoat) {
        int x=int(e.position[0]),y=int(e.position[1]);
        if(at(w.m_generationSeed,x,y)){
            auto *z=w.zone(x/256,y/256);
            if(z)for(auto &d:z->m_items)if(!d.hiddenTimeRemaining && find(d.item)==Fern &&
                Move(d.position-e.position).squaredLength()<12.f){
                e.velocity[2]=4.5f;sound(out,d.position,SoundSwirl,.9f);break;
            }
        }
    }
    if(find(eq.shoulder)==Cape && e.rollTime>0 && e.rollTime<=ms)
        tell::motesAt(&out,e.position,1,.42f,.53f,10,.08f,.75f,.4f);
    if(find(eq.feet)==Clogs && (e.flags&(1<<CreatureFlagOnGround)) &&
       std::abs(e.velocity[0])+std::abs(e.velocity[1])>2.f && w.m_clock/350!=(w.m_clock-ms)/350)
        sound(out,e.position,SoundCraft,1.35f,.12f);
    if(w.m_clock/900!=(w.m_clock-ms)/900 && find(eq.lamp)==Swarm)
        flare(out,e.position+Spot(0,0,1.4f),true);
}
static void restore(Creature &c,const Item &pet) {
    int k=bond(pet);
    if(k>=0 && c.m_entityData.race==guide[k].race)c.m_entityData.questZone={0,0,Mark|k};
}
static void companion(World &w,Creature &c,int k,int ms,ServerUpdates &out,Zones &zones) {
    auto &e=c.m_entityData;
    if(foodFor(k)<0 || !e.ownerId)return;
    auto &r=song(w,c);
    if((r.cool-=ms)>0)return;
    r.cool=800;
    auto *owner=w.creatureByID(e.ownerId);
    if(!owner)return;
    const auto &p=owner->m_entityData.position;
    if(Move(p-e.position).squaredLength()>32*32)return;
    if(k==Sheep && e.velocity[2]<-9){
        e.velocity[2]=-5;flare(out,e.position);
    }
    auto *z=w.zone(int(e.position[0])/256,int(e.position[1])/256);
    if(!z)return;
    if(k==Otter)for(auto *s:z->m_lateSpawns) {
        if(!s || kind(s->questZone[2])!=Pond || Move(s->position-p).squaredLength()>400)continue;
        flare(out,s->position);r.cool=4800;return;
    }
    for(auto &d:z->m_items){
        if(d.hiddenTimeRemaining || !(d.flags&(1<<ZoneItemFlagGeneratedMaterial)))continue;
        int n=find(d.item);
        auto move=Move(d.position-e.position);
        if(n<0 || move.squaredLength()>11*11)continue;
        if(k==Mouse && n>=Curl && n<=Ivy && move.squaredLength()<25.f &&
           Move(d.position-p).squaredLength()>9.f && std::abs(float(d.position[2]-p[2]))<2.f &&
           w.zone(int(p[0])/256,int(p[1])/256)==z) {
            // Move the loose ingredient itself. It retains its harvest flags and respawn rules.
            d.position=p;zones.insert(z);z->m_modified=true;
            flare(out,p,true);r.cool=9000;return;
        }
        if((k==Toad && (n==Pipe || n==Dew)) || (k==Hare && (n==Pear || n==Acorn))) {
            sound(out,e.position,k==Toad?SoundBird3:SoundCraft,k==Toad?1.12f:.84f,.28f);
            flare(out,d.position,true);r.cool=5500;return;
        }
    }
}
static void step(World &w,Creature &c,int ms,ServerUpdates &out,Zones &zones){
    auto &e=c.m_entityData;
    int k=kind(e.questZone[2]);
    if(k<0 || w.m_client || e.hp<=0)return;
    if(e.hostilityType==HostilityPet){companion(w,c,k,ms,out,zones);return;}
    if(e.ownerId)return;
    auto &r=song(w,c);
    r.cool-=ms;r.quiet=std::max(0,r.quiet-ms);
    if(r.wind>0)r.wind=std::max(0,r.wind-ms);
    if(r.cool>0 && !r.focus && !r.choir)return;
    if(r.wind>0)return;
    Creature *p=nullptr;
    float range2=48.f*48.f;
    for(auto &entry:w.m_creatures){
        auto *t=entry.second;
        if(!t || t->m_entityData.hostilityType!=HostilityPlayer || t->m_entityData.hp<=0)continue;
        float d=Move(t->m_entityData.position-e.position).squaredLength();
        if(r.focus && entry.first==r.focus){if(d<range2){range2=d;p=t;}break;}
        if(!r.focus && d<range2){range2=d;p=t;}
    }
    if(!p){r.cool=700;r.focus=0;r.choir=0;return;}
    auto &a=p->m_entityData;
    Move delta(a.position-e.position);
    float distance=std::sqrt(range2);
    auto walk=[&](Move d,float speed,float lift=0.f){
        float f=std::max(.5f,std::hypot(d[0],d[1]));
        e.velocity[0]=speed*d[0]/f;e.velocity[1]=speed*d[1]/f;
        if(lift)e.velocity[2]=lift;
    };
    auto gift=[&](int n){w.dropReservedItem(good(n),e.position,0,1,&zones,p);flare(out,e.position,true);};
    const bool dark=night(w.m_time);
    const bool rain=sky::rainfall(sky::at(w.m_generationSeed,w.m_day,w.m_time),w.m_generationSeed,int(e.position[0]),int(e.position[1]))>.16f;
    const int place=landmark(e.questZone[2]);
    if(place==Tower && k==Bill && dusk(w.m_time) && r.bellDay!=w.m_day){
        r.bellDay=w.m_day;sound(out,e.position,SoundMagic02,.48f,.73f);
        walk(Move(-2,8,0),4.f,8.f);
    }
    if(k>=Pella){
        if(k==Smoker) {
            if(r.cool<=0)tell::motesAt(&out,e.position,.39f,.34f,.31f,4,.24f,.55f,1.9f);
            r.cool=820;return;
        }
        if(dawn(w.m_time) && r.lastDay!=w.m_day && range2<400) {
            r.lastDay=w.m_day;gift(guide[k].gift);
        }
        if(k==Pella && dark)flare(out,e.position+Spot(0,0,1),true);
        if(place==Wick && (rain || (k==Pella && dusk(w.m_time)))) {
            int u=e.questZone[0]-int(e.position[0]),v=e.questZone[1]-int(e.position[1]);
            if(rain && (std::abs(u)>8 || std::abs(v)>1))walk(Move(u,v,0),3.6f);
            else if(!rain && k==Pella){
                int j=(w.m_time/18000)%3;
                walk(Move(u-9,v+(j==0?-10:j==1?5:18),0),2.9f);
            }
        }
        r.cool=2350;return;
    }
    if(k==Toad && (dark || rain || r.choir)) {
        if(r.cool>0)return;
        sound(out,e.position,SoundBird3,1.07f-.19f*r.choir,.24f);
        r.choir=(r.choir+1)%3;r.cool=r.choir?260:10200;
        return;
    }
    if(k<=Crow || (k>=LongHare && k<=Suit)) {
        if(range2<36 && k==Hare)walk(delta,-8,4);
        if(k==Crow && find(a.equipment.shoulder)==Bag && range2<196 && std::hypot(a.velocity[0],a.velocity[1])<.2f)
            walk(delta,range2<3?0.f:3.7f,delta[2]+1.f);
        if(k==Crow && place==Garden && dusk(w.m_time)){
            Spot fall=e.position+Spot(4+r.cycle%8,6,8);
            tell::motesAt(&out,fall,.8f,.83f,1.f,7,.13f,1.f,-3.f);
            ++r.cycle;
        }
        if(k==Mouse && range2<225) {
            Move toward(Fixed(e.questZone[0])-e.position[0],Fixed(e.questZone[1])-e.position[1],0);
            if(place==Picnic)toward[0]+=(r.cycle++/5)%2?8.f:-10.f;
            if(toward.squaredLength()>1.f && toward.squaredLength()<26*26)walk(toward,3.f);
        }
        if(k==Fawn || k==Doe || k==LongHare || k==Bill) {
            if(k==Fawn || k==Bill)sound(out,e.position,k==Bill?SoundCraft:SoundBird2,k==Bill?.86f:1.35f,.26f);
            flare(out,e.position+Spot(0,0,e.appearance.size[2]*.62f),true);
        }
        if(k==Pond || (k==Fawn && dusk(w.m_time))) {
            int u=int(e.position[0])-e.questZone[0],v=int(e.position[1])-e.questZone[1];
            if(std::abs(u)<15 && std::abs(v)<32 && dark)
                walk(Move(5*std::sin(v*.17f)-u,v>22?-4:4,0),2.2f);
        }
        if(k==Doe && range2<324 && range2>16) {
            auto reg=at(w.m_generationSeed,int(e.position[0]),int(e.position[1]));
            walk(Move(float(reg.cx-512-int(e.position[0])),float(reg.cy+512-int(e.position[1])),0),3.8f);
        }
        if(k==LongHare && range2<81){walk(delta,-7,3);++r.cycle;}
        if(k==Snail || k==Moth || k==Bat || k==Crow)flare(out,e.position,k==Moth);
        if(k==Moth && find(a.equipment.lamp)==Swarm && range2<225)
            walk(delta,2.4f,delta[2]+1.4f);
        if(k==Sheep && place==Sleepers && range2<144 && range2>9)walk(delta,2.3f);
        if(r.lastDay!=w.m_day && range2<196 && ((k==LongHare && r.cycle>=3) || k==Otter ||
            (k==Moth && dawn(w.m_time)) || (k==Suit && rain) || (k==Sheep && dawn(w.m_time)) || k==Voyager)){
            r.lastDay=w.m_day;gift(guide[k].gift);
        }
        r.cool=k==Pond?760:k==Fawn?4200:1600;return;
    }
    const bool line=w.inRange(e.position,a.position,false,40.f);
    int mat=ground(w,*p);
    if(k==Wolf || k==Late) {
        if(mat==BlockWater || mat==BlockRock || mat==BlockRoad || mat==BlockBuilding) {
            settle(c);r.quiet=3200;r.focus=0;
        }
    }
    if(k>=Stag && k<=Giant && !(e.questZone[2]&Active) && c.m_aggro.empty()) {
        if((k==Stag || (k==Sow && !(e.questZone[2]&Young)) || k==Owl) && range2<25 && line) {
            if(!r.cycle){tell::bodyMotion(&out,c,tell::Stamp,650);r.cycle=1;r.cool=850;return;}
            e.questZone[2]|=Active;c.m_aggro[p->m_id]=2.f;
        } else {r.cycle=0;r.cool=380;return;}
    }
    if(k==False && !(e.questZone[2]&Active)){
        if(range2>27 || !line){sound(out,e.position,SoundBird2,1.35f,.22f);r.cool=3600;return;}
        e.questZone[2]|=Active;c.m_aggro[p->m_id]=3.f;
        sound(out,e.position,SoundSwingSlow2,.74f);
    }
    if(k==Giant && range2>32 && std::abs(a.velocity[0])+std::abs(a.velocity[1])<.3f)settle(c);
    if(k>=Stag && k<=Giant && range2>196)settle(c);
    if(r.quiet || e.stunTime>0 || !line || range2>900){
        r.focus=0;r.cool=430;
        if(r.quiet){c.m_aggro.clear();c.m_opponentId=0;}
        return;
    }
    if(k==Queen){
        if(e.questZone[2]&Done){r.cool=3000;return;}
        bool live=false;
        for(auto &entry:w.m_creatures)if(auto *s=entry.second;s && kind(s->m_entityData.questZone[2])==Smoker &&
            s->m_entityData.hp>0 && Move(e.position-s->m_entityData.position).squaredLength()<28*28)live=true;
        if(live)r.cycle=1;
        else if(r.cycle<=1 && range2<24*24) {
            gift(Sail);e.questZone[2]|=Done;settle(c);e.hostilityType=HostilityFriendlyNpc;
            e.velocity[2]=8.f;r.cycle=2;
        }
        if(r.cycle==2){r.cool=10000;return;}
    }
    if(c.m_aggro.empty() && !r.focus){
        if((k==Wolf || k==Late) && dark && mat==BlockGrass && range2<400 && !rain)
            c.m_aggro[p->m_id]=2.f;
        else {r.cool=420;return;}
    }
    if(!r.focus){
        if(range2>18*18){r.cool=350;return;}
        r.focus=p->m_id;
        r.wind=k==Guest?1480:k==Mother?1220:k==Knight || boss(k)?1020:680;
        r.mark=a.position;
        if((k==Late || k==Carp) && r.last[2]!=Fixed(0))r.mark=r.last;
        if(k==Guest && r.last[2]!=Fixed(0)){r.echo=r.last;r.previous=true;}
        if((k==Wolf || k==Late) && find(a.equipment.shoulder)==Tracker)
            sound(out,a.position,SoundBird1,.76f,.55f);
        r.last=a.position;
        if(k==Wolf || k==Skater)r.mark+=Spot(a.velocity[0]*.55f,a.velocity[1]*.55f,0);
        if(k==Lynx || k==Owl)r.mark+=Spot(delta[1]*.24f,-delta[0]*.24f,0);
        auto pose=k==Spider?tell::SpinSilk:k==Queen?tell::Beat:k==OldGulp?tell::Gulp:
            k==Jack || k==Mother?tell::Stamp:k==Guest?tell::SweepBody:k==Duke || k==Burr?tell::Roll:
            k==Keeper?tell::Channel:k==Maw?tell::JawSnap:k==Knight?tell::Stab:tell::LeapBody;
        tell::bodyMotion(&out,c,pose,r.wind);
        if(k==Mother || k==Bellman)r.mark=e.position;
        tell::flash(&out,tell::Ring,r.mark,k==Mother?9.f:k==Bellman?6.f:boss(k)?3.7f:2.1f,
                    0,0,.91f,.63f,.38f,.9f,tell::Earth,r.wind);
        if(k==Guest){
            for(int n=0;n<6;n++)flare(out,a.position+Spot(.53f*std::cos(1.047f*n),.53f*std::sin(1.047f*n),2.4f),true);
            if(r.previous)tell::flash(&out,tell::Ring,r.echo,3.7f,0,0,.72f,.5f,.85f,.68f,tell::Earth,r.wind);
        }
        if(k==Shepherd || k==Spider)for(int n=-3;n<=3;n++){
            if(k==Shepherd && n==1)continue;
            flare(out,r.mark+Spot(n*.8f,-1.f,0.f));
        }
        if(k==Starling || k==Duke)tell::flash(&out,tell::Ring,r.mark+Spot(4,0,0),3.f,0,0,.75f,.75f,.93f,.7f,tell::Earth,r.wind);
        if(k==OldGulp){a.velocity[0]-=delta[0]*.68f;a.velocity[1]-=delta[1]*.68f;}
        sound(out,e.position,k==Mother?SoundMagic02:SoundSwirl,.75f,.31f);
        return;
    }
    r.focus=0;r.cool=boss(k)?3600:4600+int(unsigned(c.m_id)%1600);
    if(k==Thief || k==Bandits){
        if(++r.cycle%3==0){tell::stagger(c,1300,&out);flare(out,e.position,true);}
        else {walk(Move(-delta[0]+delta[1]*.5f,-delta[1]-delta[0]*.5f,0),9.f,4);flare(out,e.position,true);}
        return;
    }
    if(k==Keeper || k==Guest)if(find(a.equipment.lamp)==Lantern || find(a.equipment.lamp)==Swarm){
        tell::stagger(c,1200,&out);flare(out,e.position);return;
    }
    const Move run(r.mark-e.position);
    if(k==Sow||k==Stag||k==Burr||k==Wolf||k==Lynx||k==False||k==Jack||k==Hornet||
       k==Owl||k==Skater||k==Carp||k==Duke||k==Antlers||k==Late){
        walk(run,k==Duke?16.f:11.f,k==Carp || k==Jack?8.f:3.8f);
        if(k==Lynx && mat==BlockRock)tell::stagger(c,1400,&out);
        if(k==Jack && ++r.cycle%2==0)tell::stagger(c,1200,&out);
        if(k==Hornet || k==Burr || (k==Carp && mat!=BlockWater)){
            tell::stagger(c,1250,&out);r.quiet=1350;
        }
        flare(out,e.position);return;
    }
    if(k==Mother || k==Bellman)sound(out,e.position,SoundWatersplash,.74f);
    const float reach=k==Mother?9:k==Bellman?6:boss(k)?3.7f:2.1f;
    for(auto &it:w.m_creatures) {
        auto *t=it.second;if(!t)continue;
        auto &b=t->m_entityData;
        if(b.hostilityType!=HostilityPlayer || b.hp<=0)continue;
        Move offset(b.position-r.mark);
        if(k==Guest && r.previous && Move(b.position-r.echo).squaredLength()<offset.squaredLength())
            offset=Move(b.position-r.echo);
        if(k==Starling && Move(b.position-r.mark-Spot(4,0,0)).squaredLength()<offset.squaredLength())
            offset=Move(b.position-r.mark-Spot(4,0,0));
        float rad=std::hypot(offset[0],offset[1]);
        if(rad>reach || std::abs(offset[2])>3.f || !w.inRange(e.position,b.position,false,30.f))continue;
        if((k==Mother || k==Bellman) && (rad<2.6f || !(b.flags&(1<<CreatureFlagOnGround))))continue;
        if(k==Queen || k==Maw){Move push(b.position-e.position);b.velocity[0]+=push[0];b.velocity[1]+=push[1];b.velocity[2]=7;continue;}
        if(k==Spider || k==Shepherd){b.velocity[0]*=.2f;b.velocity[1]*=.2f;}
        w.attackCreature(t,&c,c.attackPower()*(boss(k)?.85f:.66f),false,false,0.f,b.position,
                         Move(offset[0]*.2f,offset[1]*.2f,.35f),&out,&zones,false,AbilityAmbush,nullptr,true);
    }
    flare(out,r.mark,k==Queen);
}
}

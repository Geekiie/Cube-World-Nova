// The inter-zone passages keep their original seven-wide walking surface,
// slope, direction and exits. Work into a bank, never across the through road.
// Longitudinal coordinates are relative to the stop. Positive v points into it.
namespace {
enum class Stop { Drift, Spring, Camp, Colony, Watch };
struct Gallery {
    World &world;
    Zone &zone;
    bool east;
    int ox,oy,first,middle,last;
    int at,side;
    unsigned key;
    Stop kind;

    int x(int u,int v) const {return ox+(east?at+u:128+side*v);}
    int y(int u,int v) const {return oy+(east?128+side*v:at+u);}
    Field &field(int u,int v) const {return zone.m_fields[(y(u,v)-oy)*256+x(u,v)-ox];}
    int grade(int u) const {
        int i=at+u;
        return i<128 ? first+(middle-first)*i/128 : middle+(last-middle)*(i-128)/128;
    }
    int floor(int u,int v) const {
        int room=std::max(0,v-4);
        return grade(u)+std::clamp(grade(0)-grade(u),-room,room);
    }
    int bank(int u) const {
        int radius=kind==Stop::Camp?15:kind==Stop::Watch?13:14;
        int slope=std::max(0,abs(u)-4);
        return std::max(4,radius-slope-int(landHash(key,u/3,1)%3));
    }
    int vault(int u,int v) const {
        int rise=kind==Stop::Colony?8:kind==Stop::Watch?7:5;
        return 6+std::max(0,std::min({rise,14-abs(u),bank(u)-v,3+v}));
    }
    bool clear() const {
        // Test the whole footprint before its first write. No seam into a
        // cavern, cellar, flooded channel, shallow hillside or open shaft.
        for(int u=-14;u<=14;++u) {
            if(abs(grade(u)-grade(0))*2>abs(u)+1) return false;
            for(int v=-4;v<=bank(u);++v) {
                const auto &f=field(u,v);
                const int lo=floor(u,v),hi=lo+vault(u,v)+1;
                if(hi+2>f.m_groundZ+9)return false;
                if(abs(v)<4) {
                    int k=lo-f.m_baseZ;
                    if(k<0 || k+7>=f.m_size || !f.m_blocks[k].isSolid())return false;
                    for(int d=1;d<=6;++d)if(f.m_blocks[k+d].type!=dry.type)return false;
                }
                int begin=abs(v)<4?lo+7:std::min(lo,grade(u));
                if(hi>=f.m_baseZ+f.m_size)return false;
                for(int k=std::max(0,begin-f.m_baseZ);k<=hi-f.m_baseZ;++k) {
                    const Block &b=f.m_blocks[k];
                    const int t=b.blockType();
                    if(t!=BlockRock && t!=BlockGround && t!=BlockSolid && !(abs(v)==4 && t==13))return false;
                    if(t==13 && b.color[0]!=lantern.color[0])return false;
                }
            }
        }
        return true;
    }
    void put(int u,int v,int h,const Block &block) const {
        if(v>bank(u))return;
        auto &f=field(u,v);
        const int k=floor(u,v)+h-f.m_baseZ;
        if(k>=0 && k<f.m_size)f.m_blocks[k]=block;
    }
    void furnish(int u,int v,int type,plasma::Vector<3,float> size) const {
        Zone::Object item;
        item.type=type;item.unused38=0x47416c79;
        item.rotation=east?1:0;item.size=size;
        item.position={Fixed(x(u,v))+.5f,Fixed(y(u,v))+.5f,Fixed(floor(u,v)+1)};
        zone.m_objects.push_back(item);
    }
    void guard(int u,int v,int race) const {
        resident(world,zone,x(u,v),y(u,v),floor(u,v),race,landHash(key,u,v)%18);
        auto *s=zone.m_spawns.back();
        s->spawnRadius=54.f;
        s->rotation=float((east?180:90)+(side<0?180:0));
    }
    void excavate() const {
        const Block oak(Color(108,76,52),BlockTree|inside);
        const Block band(Color(84,81,87),BlockBuilding|inside);
        const Block iron(Color(64,66,76),BlockBuilding|inside);
        const bool cold=kind==Stop::Spring || kind==Stop::Colony;
        const Block glow(cold?Color(99,209,191):Color(255,174,81),13|inside);
        // Open a rough-vaulted shoulder. Change no ore or foothold on the
        // through lane. The floor fans out into a level platform at the back.
        for(int u=-14;u<=14;++u)for(int v=-4;v<=bank(u);++v) {
            int wx=x(u,v),wy=y(u,v),z=floor(u,v),top=vault(u,v);
            bool wall=v==-4 || v==bank(u);
            Column col(zone,wx,wy,std::min(z,grade(u)),z+top+1);
            if(v>=4) {
                for(int k=std::min(grade(u),z);k<=z;++k)col.at(k)=stone(wx,wy,k);
                if(kind==Stop::Camp || kind==Stop::Watch) {
                    if(abs(u)<=6 && v>=6 && !wall)
                        col.at(z)=Block((u+7)%4?Color(132,100,68):Color(110,81,57),BlockBuilding|inside);
                }
            }
            if(!wall)for(int k=(v>=4?1:7);k<=top;++k)col.at(z+k)=dry;
            else if(v>=4)for(int k=1;k<=top;++k)col.at(z+k)=stone(wx,wy,z+k);
            col.at(z+top+1)=roof;
            if(v>=5 && !wall && v==bank(u)-1) {
                unsigned grain=landHash(key,wx,wy);
                for(int h=1;h<=int(grain%3);++h)col.at(z+h)=stone(wx,wy,z+h);
                for(int h=0;h<int((grain>>5)%4);++h)col.at(z+top-h)=stone(wx,wy,z+top-h);
            }
        }
        // Paired ribbed arches. The raised side of each lintel faces the
        // stop. One lamp denotes a natural pocket, two a worked one.
        for(int end:{-1,1}) {
            int u=end*12;
            for(int v=-4;v<=4;++v) {
                const int a=abs(v);
                if(a==4)for(int h=1;h<=6;++h)put(u,v,h,h==1 || h==5?iron:oak);
                put(u,v,6,oak);
                if(a>=3)put(u,v,5,band);
                if(a==3 && (v>0 || !cold))put(u,v,4,glow);
                if(a<=1) {
                    int j=u-end*(2-a);
                    auto &f=field(j,v);auto &bed=f.m_blocks[grade(j)-f.m_baseZ];
                    if(!bed.isDestructible())bed=Block(cold?Color(89,130,134):Color(165,119,74),BlockRock|inside);
                }
            }
        }
        if(kind==Stop::Drift) {
            // A split vein behind the abandoned pit props. Mineable in situ.
            int ore=(key&8)?ore_blocks::Silver:ore_blocks::Iron;
            for(int u=-5;u<=5;++u) {
                int v=bank(u),h=2+(u+6)/5;
                put(u,v,h,ore_blocks::block(ore,u%4==0?2:1));
                if(u%2==0)put(u,v,h-1,ore_blocks::block(ore,0));
                if(abs(u)==5)for(int k=1;k<=6;++k)put(u,7,k,k%5?oak:band);
                put(u,7,6,oak);
            }
            put(0,7,5,iron);put(0,7,4,glow);
            guard(-2,6,RaceMole);
        } else if(kind==Stop::Spring) {
            for(int u=-5;u<=5;++u)for(int v=5;v<=10;++v) {
                int r=u*u+3*(v-8)*(v-8);
                if(r<22 && v+1<bank(u))put(u,v,0,pool);
                if(r>=22 && r<29)put(u,v,0,Block(Color(95,135,131),BlockRock|inside));
            }
            for(int v:{-1,1}) {
                int u=v*4;
                for(int h=1;h<=4;++h)put(u,10,h,h==4?glow:Block(Color(79,126,161),BlockRock|inside));
            }
            guard(-4,4,(key&16)?RaceCrab:RaceBlueSlime);
        } else if(kind==Stop::Colony) {
            for(int u:{-7,-3,2,6}) {
                int v=abs(u)>4?7:9,h=3+int(landHash(key,u,4)%5);
                for(int k=1;k<h;++k)put(u,v,k,Block(Color(141,113,121),BlockTree|inside));
                for(int a=-1;a<=1;++a)for(int b=-1;b<=1;++b) {
                    int k=floor(u,v)+h-floor(u+a,v+b);
                    put(u+a,v+b,k,(a==0 || b==0)?glow:Block(Color(92,148,143),BlockLeaves|inside));
                    if(a*b==0)put(u+a,v+b,k+1,Block(Color(62,119,125),BlockLeaves|inside));
                }
            }
            guard(-3,5,RaceSnoutBeetle);guard(3,5,(key&8)?RaceBat:RaceBarkBeetle);
        } else {
            // Roofed rest bay or a broken sentry post. A real cooking fire
            // and a usable bedroll occupy the flat portion of the platform.
            for(int u=-5;u<=5;++u)for(int v=7;v<=11;++v) {
                if(kind==Stop::Watch && u+v>9)continue;
                if(abs(u)==5 && (v==7 || v==11))for(int h=1;h<=5;++h)put(u,v,h,h==1?band:oak);
                put(u,v,5+(v==9),v%2?oak:band);
            }
            put(-4,7,4,glow);
            if(kind==Stop::Camp) {
                furnish(-2,8,StaticObjectCampfire,{2.4f,2.4f,.5f});
                furnish(2,9,StaticObjectSleepingMat,{1.65f,3.17f,.25f});
            } else {
                guard(-3,7,RaceSkeleton);guard(3,5,(key&16)?RaceZombie:RaceSkeleton);
            }
        }
    }
};

void stops(World &world,Zone &zone,bool east,bool crossing,int middle) {
    int zx=zone.m_position[0],zy=zone.m_position[1],ox=zx*256,oy=zy*256;
    const unsigned seed=landHash(unsigned(world.m_generationSeed)^(east?0x4557u:0x4e53u),zx,zy);
    const int first=trunkLevel(world,ox+(east?0:128),oy+(east?128:0));
    const int last=trunkLevel(world,ox+(east?256:128),oy+(east?128:256));
    constexpr int centers[]={25,87,165,230};
    for(int slot=0;slot<4;++slot) {
        if(crossing && (slot==1 || slot==2 || (!east && slot==0)))continue;
        const unsigned key=landHash(seed,slot,37);
        const int at=centers[slot]+int(key%9)-4;
        const int turn=(int(seed%4)+slot)%4;
        const Stop kind=turn==0 ? Stop::Drift : turn==1 ? ((key&32)?Stop::Spring:Stop::Colony) :
                        turn==2 ? Stop::Camp : Stop::Watch;
        Gallery g{world,zone,east,ox,oy,first,middle,last,at,(key&0x100)?1:-1,key,kind};
        if(!g.clear()) {
            g.side=-g.side;
            if(!g.clear())continue;
        }
        g.excavate();
    }
}
}

void furnishGalleries(World &world,Zone &zone) {
    const int zx=zone.m_position[0],zy=zone.m_position[1];
    const bool east=eastWestGallery(world.m_generationSeed,zy),north=northSouthGallery(world.m_generationSeed,zx);
    const std::size_t first=zone.m_spawns.size();
    if(world.m_livingGeography && world.m_marketTerritories>=7 && (east || north) &&
       zone.m_depthTownX<0 && zone.cell.kind==Region::Cell::StructureNone) {
        int middle=trunkLevel(world,zx*256+128,zy*256+128);
        if(east)stops(world,zone,true,north,middle);
        if(north)stops(world,zone,false,east,middle);
    }
    const std::size_t vault=zone.m_spawns.size();
    if(zone.m_pumpAxisY>=0)furnishReservoir(world,zone);
    for(std::size_t i=first;i<zone.m_spawns.size();++i) {
        auto *s=zone.m_spawns[i];
        const int n=i<vault?int(i-first):128+int(i-vault);
        s->creatureId=0x4741000000000000LL+((long long)zy*GeneratedCreatureZoneRadix+zx)*GeneratedCreatureIndexRadix+n;
        fillAppearance(s->race,s->appearance,nullptr);
        world.equip(s,true);
    }
}

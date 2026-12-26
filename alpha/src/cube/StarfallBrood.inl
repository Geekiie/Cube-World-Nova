// Included by WorldGeneration.cpp inside cube. Use the same world-space
// lattice as glade::surface and glade::relief, not the 256-block plot grid.
namespace glade::hollows {
constexpr int Pitch=184;
inline bool bowl(const Country &moon) {
    if(!moon)return false;
    int dx=moon.dx-235,dy=moon.dy-680;
    // The purple landing scars extend into the district beyond the last
    // high rim. The outermost raised rings can belong to another district.
    return moon.kind==Star || dx*dx+dy*dy<450*450;
}
struct Ossuary {
    World &w;Zone &z;
    int x,y,dx,dy;
    unsigned key;
    int variant;
    static constexpr int Length=28,Width=16;
    bool fragment;
    int bed[Length*2+1][Width*2+1];
    bool reserved[Length*2+1][Width*2+1]={};
    bool footprint(int u,int v) const {
        const int a=std::abs(u),b=std::abs(v);
        if(fragment)return a<=9 && b<=7;
        if(a>27)return false;
        if(a>=23)return b<=8;
        if(a>=21)return b<=(variant==0 && u>0?14:11);
        if(a<=6 && variant==1)return b<=15;
        return b<=14;
    }
    int X(int u,int v)const{return x+dx*u-dy*v;}
    int Y(int u,int v)const{return y+dy*u+dx*v;}
    int &ground(int u,int v){return bed[Length+u][Width+v];}
    bool free() {
        const int ox=z.m_position[0]*256,oy=z.m_position[1]*256;
        const int length=fragment?9:Length,width=fragment?7:Width;
        auto close=[&](const auto &p) {
            int a=int(p[0])-x,b=int(p[1])-y;
            return footprint(dx*a+dy*b,dx*b-dy*a);
        };
        for(const auto &o:z.m_objects)if(close(o.position))return false;
        for(auto *s:z.m_spawns)if(s && close(s->position) && (s->missionResident || s->hostilityType==HostilityFriendlyNpc))return false;
        // Never tunnel into a hill or drain a crater. Reject obstructed
        // footprints before writing anything, including overhanging trees.
        int low=1000000,high=-1000000;
        for(int u=-length;u<=length;++u)for(int v=-width;v<=width;++v) {
            if(!footprint(u,v))continue;
            int px=X(u,v),py=Y(u,v);
            if(px<=ox || px>=ox+255 || py<=oy || py>=oy+255 || z.riverWater(px,py))return false;
            auto &f=z.m_fields[(py-oy)*256+px-ox];
            int h=f.m_size-1;
            while(h>=0 && f.m_blocks[h].blockType()==BlockAir)--h;
            if(h<0 || h+f.m_baseZ<5 || f.m_blocks[h].isInterior())return false;
            int b=f.m_blocks[h].blockType();
            if(b!=BlockGrass && b!=BlockRock && b!=BlockGround && b!=BlockSnow && b!=BlockSand)return false;
            int top=ground(u,v)=h+f.m_baseZ;
            if(std::abs(v)<=11) {
                low=std::min(low,top);high=std::max(high,top);
                if(high-low>18)return false;
            }
            if(v==0 && footprint(u-1,0) && std::abs(top-ground(u-1,0))>1)return false;
        }
        // Keep all existing harvests and wildlife on the same ground.
        auto occupied=[&](const auto &p) {
            if(!close(p))return false;
            const int a=int(p[0])-x,b=int(p[1])-y,u=a*dx+b*dy,v=b*dx-a*dy;
            int h=int(p[2])-ground(u,v);
            if(h<0 || h>18)return false;
            // A single dropped herb doesn't evict an entire nest. Leave
            // that cell and the air immediately above it unchanged.
            reserved[Length+u][Width+v]=true;
            return std::abs(u+(fragment?7:17))<=2 && std::abs(v)<=2;
        };
        for(auto *s:z.m_spawns)if(s && occupied(s->position))return false;
        for(const auto &d:z.m_items)if(occupied(d.position))return false;
        return true;
    }
    void put(int u,int v,int h,int shade,int material=BlockBuilding) {
        if(!footprint(u,v) || h<=ground(u,v))return;
        if(reserved[Length+u][Width+v] && h<=ground(u,v)+4)return;
        if(std::abs(v)<=2 && h<=ground(u,v)+4)return;
        w.setBlock(X(u,v),Y(u,v),h,Block(rgb(shade),material),&z);
    }
    void bone(int u,int v,int h,int radius) {
        for(int i=-radius;i<=radius;++i)for(int j=-radius;j<=radius;++j)for(int k=-radius;k<=radius;++k) {
            if(i*i+j*j+k*k>radius*radius+1)continue;
            int fleck=int(hash(key,u+i,(v+j)*13+h+k)%11)-5;
            int tint=k>0?0xe7dbb9:k<0?0x998779:(i==0 && j==0)?0xc2ab89:0xd2c19f;
            put(u+i,v+j,h+k,tint+fleck*0x10101);
        }
    }
    int glow()const{return variant==0?0xffc268:variant==1?0x7fecdc:0xfe9491;}
    void skeleton() {
        // Reach the high side of a tilting bowl, leaving a walk beneath
        // the spine and open escape gaps between individual rib pairs.
        int ridge=ground(0,0)+13;
        for(int u=-23;u<=25;++u)for(int v=-4;v<=4;++v)ridge=std::max(ridge,ground(u,v)+10);
        const int ribs=variant==0?6:variant==1?5:7;
        for(int u=-25;u<=17;++u) {
            int taper=std::max(0,-16-u);
            int h=ridge-taper*taper/7;
            int v=std::max(0,taper-3)*(key&16?1:-1);
            bone(u,v,h,u%5==0?2:1);
            if(u>=-17 && u%4==0) {
                int blade=variant==1?6-std::abs(u)/5:2;
                for(int k=1;k<=blade;++k)bone(u-k/3,0,h+k,k==1?1:0);
            }
        }
        for(int n=0;n<ribs;++n) {
            const int u=12-n*(variant==1?6:5);
            const int reach=9+std::min(n,ribs-n-1)+int(key%3);
            for(int side:{-1,1}) {
                const bool broken=(n==1 || n==ribs-2) && side==(key&8?1:-1);
                int foot=ground(u-2,side*reach);
                // Sample the curved shoulder densely enough for an unbroken
                // voxel silhouette. The tapered ribs sink into the soil.
                for(int t=0;t<=(broken?19:44);++t) {
                    float a=t*(1.5707963f/44);
                    int j=side*int(std::lround(reach*std::sin(a)));
                    int h=foot+int(std::lround((ridge-foot)*std::cos(a)));
                    bone(u-t/18,j,h,1);
                }
            }
        }
        // A hollow, split jaw. The cheek bones meet the ridge and the
        // upper teeth shorten towards the snout. Keep its mouth passable.
        for(int u=14;u<=25;++u) {
            int span=7-(u-14)/3;
            int roof=ridge-1-(u-14)/3;
            for(int v=-span;v<=span;++v) {
                bool eye=u>=16 && u<=19 && std::abs(v)>=3 && std::abs(v)<=5;
                if(!eye)bone(u,v,roof-std::abs(v)/3,1);
            }
            for(int s:{-1,1}) {
                int v=s*span,bottom=ground(u,v);
                const int tooth=u==21?5:u%3==0?3:1;
                for(int h=roof-span/3;h>roof-span/3-tooth;--h)bone(u,v,h,0);
                for(int h=bottom+1;h<=bottom+2;++h)bone(u,v,h,1);
                if(u==15)for(int h=bottom+1;h<=roof;++h)bone(u,v,h,1);
                if(u==18) {
                    for(int a=3;a<=6;++a)put(u,a*s,roof-3,0x56463e);
                    put(u,4*s,roof-2,glow(),13);
                }
            }
        }
        if(variant!=1)for(int s:{-1,1})for(int t=0;t<=12;++t) {
            int lift=variant==2?t/2:t/3;
            bone(16-t, s*(6+t/2),ridge+lift,t<7?1:0);
        }
    }
    void comb(int u,int v,int layers) {
        // Hollow wax cells with stepped rims. A few have already hatched.
        for(int tier=0;tier<layers;++tier) {
            int x0=u+(tier%2?1:0);
            int base=ground(u,v)+4*tier;
            for(int a=-3;a<=3;++a)for(int b=-3;b<=3;++b) {
                int d=std::max(std::abs(b)*2,std::abs(a)*2+std::abs(b));
                if(d>6)continue;
                int bottom=std::min(base,ground(x0+a,v+b));
                if(tier)bottom=base;
                for(int h=bottom+1;h<=base+4;++h) {
                    if(d<5 && h==base+4 && tier==layers-1)continue;
                    int color=h==base+4?0xba8148:d<5?0x88482f:0x633833;
                    if(d>=5 && h==base+2)color=0x9f5a34;
                    put(x0+a,v+b,h,color);
                }
            }
            if(tier+1==layers && hash(key,u,v)%3!=0) {
                for(int h=3;h<=6;++h)for(int a=-1;a<=1;++a)for(int b=-1;b<=1;++b)
                    if(a*a+b*b<=(h==6?0:1))put(x0+a,v+b,base+h,h==5?glow():0xfad299,h==5?13:BlockBuilding);
            }
        }
    }
    void inhabit(int u,int v,int race,bool matron,int slot) {
        auto *s=new Spawn;
        s->race=race;s->hostilityType=HostilityEnemy;s->spawnRadius=68.f;
        s->position={Fixed(X(u,v))+.5f,Fixed(Y(u,v))+.5f,Fixed(ground(u,v)+1)};
        s->rotation=float(hash(key,u,v)%360);
        s->level=wollay::encounterLevel(w.m_generationSeed,x,y,matron?3u:1u,w.m_compactSettlements,w.m_livingGeography);
        s->creatureId=0x4741000000000000LL+((long long)z.m_position[1]*GeneratedCreatureZoneRadix+z.m_position[0])*GeneratedCreatureIndexRadix+slot;
        fillAppearance(s->race,s->appearance,nullptr);
        w.equip(s,true);
        if(matron) {
            s->setName(variant==0?"Amber Matron":variant==1?"Jade Matron":"Rose Matron");
            s->multipliers.hp*=1.38f;
            auto &a=s->appearance;
            a.size*=1.35f;a.headScale*=1.35f;a.chestScale*=1.35f;a.feetScale*=1.35f;
            a.handsScale*=1.35f;a.wingScale*=1.35f;a.tailScale*=1.35f;
        }
        z.m_spawns.push_back(s);
    }
    void build(int id) {
        if(!fragment) {
            skeleton();
            for(int s:{-1,1}) {
                comb(-10,s*8,2);comb(4,s*8,s>0?3:1);
                if(variant==2)comb(-18,s*7,1);
                if(variant==0)comb(18,s*11,1);
                if(variant==1)comb(-2,s*12,2);
            }
            int insect=variant==0?RaceSnoutBeetle:variant==1?RaceBarkBeetle:RaceFireBeetle;
            inhabit(21,0,insect,false,id);
            inhabit(-10,-2,RaceInsectGuard,true,id+1);
            inhabit(8,-2,variant==0?RaceHornet:insect,false,id+2);
            inhabit(0,2,variant==2?RaceLemonBeetle:RaceHornet,false,id+3);
        } else {
            // Broken section of the same animal on narrow banks: three
            // arches, one intact egg and a small clutch beneath them.
            int ridge=ground(0,0)+8;
            for(int u=-7;u<=7;++u)ridge=std::max(ridge,ground(u,0)+6);
            for(int u=-7;u<=7;++u)bone(u,0,ridge,1);
            for(int u:{-6,0,6})for(int side:{-1,1}) {
                int foot=ground(u,side*6);
                for(int i=0;i<=25;++i) {
                    float a=i*(1.5707963f/25);
                    bone(u,side*int(std::lround(6*std::sin(a))),foot+int(std::lround((ridge-foot)*std::cos(a))),1);
                }
            }
            comb(-3,4,1);comb(3,-4,1);
            inhabit(5,1,RaceSnoutBeetle,false,id);
            inhabit(-2,-1,RaceInsectGuard,true,id+1);
        }
        // The cache sits under the last vertebra, well clear of the jaws.
        int cacheU=fragment?-7:-17;
        Zone::Object chest;
        chest.type=StaticObjectChest;chest.active=StaticObjectStockedChest;
        chest.unused38=0x47416c79; // same append-only save tail as the mine camps
        chest.rotation=dx>0?1:dx<0?3:dy>0?2:0;
        chest.size={3.f,2.f,2.f};
        chest.position={Fixed(X(cacheU,0))+.5f,Fixed(Y(cacheU,0))+.5f,Fixed(ground(cacheU,0)+1)};
        chest.inventory.m_inventoryTabs.resize(5);
        chest.inventory.add(good(StarIron));
        chest.inventory.add(good(variant==0?Pod:variant==1?Silk:Tear));
        if(key%4==0)chest.inventory.add(good(Biscuit));
        z.m_objects.push_back(chest);
    }
};

inline void furnish(World &w,Zone &z) {
    const int ox=z.m_position[0]*256,oy=z.m_position[1]*256;
    if(z.m_depthTownX>=0)return;
    int slot=64;
    for(int cx=(ox+Pitch-1)/Pitch*Pitch;cx<ox+256;cx+=Pitch)
        for(int cy=(oy+Pitch-1)/Pitch*Pitch;cy<oy+256;cy+=Pitch,slot+=4) {
            const auto scar=at(w.m_generationSeed,cx,cy);
            if(!bowl(scar))continue;
            unsigned key=hash(scar.key,cx,cy);
            // Rotate tangentially at a zone edge. Offset within the basin
            // before rejecting a site that shares its centre with a tree.
            constexpr int shifts[][2]={{0,0},{-12,0},{12,0},{0,-12},{0,12},{-11,11},{11,-11},{-11,-11},{11,11}};
            bool placed=false;
            for(bool fragment:{false,true})for(const auto &p:shifts) {
                if(placed)break;
                for(int axis=0;axis<2;++axis) {
                    const int dir=(int(key%4)+axis)%4;
                    int dx=dir==0?1:dir==2?-1:0,dy=dir==1?1:dir==3?-1:0;
                    int length=fragment?9:27,width=fragment?7:15;
                    int maxX=dx?length:width,maxY=dy?length:width;
                    int x=std::clamp(cx+(fragment?2:1)*p[0],ox+maxX+1,ox+254-maxX);
                    int y=std::clamp(cy+(fragment?2:1)*p[1],oy+maxY+1,oy+254-maxY);
                    if((x-cx)*(x-cx)+(y-cy)*(y-cy)>36*36)continue;
                    Ossuary hollow{w,z,x,y,dx,dy,key,int((key>>9)%3),fragment};
                    if(!hollow.free())continue;
                    hollow.build(slot);
                    placed=true;break;
                }
            }
        }
}
}

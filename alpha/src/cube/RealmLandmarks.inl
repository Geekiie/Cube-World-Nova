// Included inside cube::wollay::realms. Coordinates are measured from the
// center of the finished plaza, with course one immediately above its floor.
namespace site_art {
enum Paint : unsigned char {
    Empty,Stone,Shade,Edge,Ore,Light,Beam,Oak,Plank,Roof,Brass,Cloth,
    Bone,Fossil,Wax,Honey,Leaf,Tip,Fruit,Coal,Ember,Glass,Count
};
struct Works {
    World &w;
    Zone &z;
    const Plan &plan;
    const int cx,cy,grade,kind,turn;
    const unsigned site;
    const bool reflected;
    unsigned color[Count]={};
    enum {R=57,Width=R*2+1,High=64};
    // Stage just one byte per course, then write each touched column from
    // its top down. Each Field grows at most once, even on a tall lookout.
    std::vector<unsigned char> solid;
    std::vector<unsigned char> top;
    Works(World &world,Zone &zone,const Plan &p,int k,int x,int y,int g):
        w(world),z(zone),plan(p),cx(x),cy(y),grade(g),kind(k),
        turn(k==3?(p.dx?1:0):int((p.key+unsigned(k)+unsigned(p.style))&3u)),
        site(landHash(p.key,x/256,y/256)),reflected(k!=3 && (site&4u)!=0),
        solid(Width*Width*High),top(Width*Width) {
        const auto &land=deep_floors::themes[std::clamp(p.look,0,deep_floors::Count-1)];
        auto tint=[](const unsigned char *v,unsigned base,int percent) {
            unsigned c=0;
            for(int i=0;i<3;++i) {
                const int a=(base>>(16-8*i))&255;
                c=(c<<8)|unsigned((a*(100-percent)+int(v[i])*percent)/100);
            }
            return c;
        };
        color[Stone]=tint(land.wall,0xa3957e,48);
        color[Shade]=tint(land.wall,0x403a39,45);
        color[Edge]=tint(land.ground,0xdccdb1,30);
        color[Ore]=tint(land.vein,0xb7b795,63);
        color[Light]=tint(land.glow,0xffdfac,74);
        color[Beam]=0x523b30;color[Oak]=0x825535;color[Plank]=0xb48858;
        color[Roof]=tint(land.wall,0x445464,29);color[Brass]=0xc59043;
        static constexpr unsigned flags[]={0x904831,0x486e7d,0x79904d,0xb17840,0x744e69};
        color[Cloth]=flags[(site+unsigned(p.style))%5u];
        color[Bone]=tint(land.tone,0xe5d4a9,15);color[Fossil]=0xae9775;
        color[Wax]=tint(land.vein,0xad5927,28);color[Honey]=0xeaa33c;
        color[Leaf]=tint(land.vein,0x496438,33);color[Tip]=tint(land.vein,0x96b450,28);
        color[Fruit]=(site&1u)?0xb74832:0xee933e;
        color[Coal]=0x373239;color[Ember]=0xffaf54;color[Glass]=0x465769;
    }
    unsigned hash(int x,int y) const {
        return landHash(site^unsigned(kind*137+plan.floor),x,y);
    }
    static int mag(int n) {return n<0?-n:n;}
    static int radius(int x,int y) {return (std::max)(mag(x),mag(y));}
    // Reflect alternate examples across the diagonal, preserving the
    // encounter quadrant and the two guard lanes. Match item facings too.
    int east(int x,int y) const {
        if(reflected)std::swap(x,y);
        return cx+(turn==0?x:turn==1?-y:turn==2?-x:y);
    }
    int north(int x,int y) const {
        if(reflected)std::swap(x,y);
        return cy+(turn==0?y:turn==1?x:turn==2?-y:-x);
    }
    static bool lane(int a) {return mag(a)<=5 || (mag(a)>=14 && mag(a)<=18);}
    void put(int x,int y,int h,Paint paint) {
        if(h<1 || h>High || radius(x,y)>R)return;
        // Keep the roads and two parallel patrol tracks free of trip hazards.
        if(h<=10 && (lane(x) || lane(y)))return;
        const int i=(y+R)*Width+(x+R);
        if(h>top[i])top[i]=static_cast<unsigned char>(h);
        solid[i*High+h-1]=paint;
    }
    void box(int x0,int y0,int h0,int x1,int y1,int h1,Paint paint) {
        for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x)
            for(int h=h0;h<=h1;++h)put(x,y,h,paint);
    }
    void flush() {
        for(int y=-R;y<=R;++y)for(int x=-R;x<=R;++x) {
            const int i=(y+R)*Width+x+R;
            for(int h=top[i];h>0;--h) {
                const int p=solid[i*High+h-1];
                if(!p)continue;
                const unsigned c=color[p];
                plasma::Vector<3,unsigned char> tint((c>>16)&255,(c>>8)&255,c&255);
                w.setBlock(east(x,y),north(x,y),grade+h,Block(tint,p==Light || p==Ember?13:BlockBuilding),&z);
            }
        }
    }
    void object(int x,int y,int base,int type,float wide,float deep,float tall,int angle=0) {
        Zone::Object o;
        o.position={Fixed(east(x,y))+.5f,Fixed(north(x,y))+.5f,Fixed(grade+1+base)};
        o.type=type;o.size={wide,deep,tall};o.rotation=((reflected?3-angle:angle)+turn)&3;
        z.m_objects.push_back(o);
    }
    // These are ordinary saved chests, with a repeatable roll that consumes
    // none of the surrounding zone's random sequence.
    void chest(int x,int y,int base) {
        object(x,y,base,StaticObjectChest,3.f,2.f,2.f);
        auto &o=z.m_objects.back();
        o.active=StaticObjectStockedChest;
        o.inventory.m_inventoryTabs.resize(5);
        const unsigned roll=hash(x,y);
        const auto level=static_cast<short>(std::clamp(plan.level,1,32767));
        Item gift;
        gift.category=(roll&1u)?ItemCategoryRing:ItemCategoryNeck;
        gift.id=0;gift.level=level;
        gift.material=(roll&2u)?ItemMaterialSilver:ItemMaterialGold;
        gift.rarity=(roll%11u==0)?ItemRarityPurple:ItemRarityBlue;
        gift.modifier=int((roll>>5)%1000u);
        o.inventory.add(gift);
        static constexpr int resources[]={MaterialItemCobweb,MaterialItemNugget,MaterialItemHorn,
                                          MaterialItemFeather,MaterialItemNugget,MaterialItemHeartflower};
        Item find;find.category=ItemCategoryMaterial;find.id=static_cast<unsigned char>(resources[kind-4]);
        if(kind==5 || kind==8)find.material=kind==5?ItemMaterialSilver:ItemMaterialIron;
        o.inventory.add(find);
        Item meal;meal.category=ItemCategoryConsumable;meal.level=level;
        meal.id=kind==9?ConsumablePumpkinMuffin:kind==6?ConsumableMushroomSpit:ConsumableGinsengSoup;
        o.inventory.add(meal);
    }
    void light(int x,int y,int base,int height=5) {
        box(x,y,base+1,x,y,base+height-2,Beam);
        put(x,y,base+height-1,Light);put(x,y,base+height,Roof);
    }
    void flag(int x,int y,int base,int dir,int tall) {
        box(x,y,base+1,x,y,base+tall,Beam);
        for(int a=1;a<=7;++a)for(int k=1;k<=4;++k) {
            if(a+k>9)continue;
            put(x+dir*a,y,base+tall-k,a+k==9 || k==4?Brass:Cloth);
        }
        put(x,y,base+tall,Brass);
    }
    void camp(int x,int y) {
        object(x,y,0,StaticObjectCampfire,2.4f,2.4f,.5f);
        object(x-5,y,0,StaticObjectBench,3.f,1.f,1.f,1);
        object(x+6,y-2,0,StaticObjectTent,4.f,4.f,3.f,3);
        object(x-4,y+8,0,StaticObjectTent,4.f,4.f,3.f);
        object(x+1,y+6,0,StaticObjectSack,1.3f,1.3f,1.5f);
        object(x+4,y+7,0,StaticObjectBarrel,1.5f,1.5f,1.7f);
        light(x-6,y-4,0);
    }
    void arch(int x,int y,int half,int height) {
        for(int sign:{-1,1}) {
            const int u=x+sign*half;
            box(u-2,y-2,1,u+2,y+2,2,Shade);
            box(u-1,y-1,3,u+1,y+1,height-1,Stone);
            box(u-2,y-2,height-2,u+2,y+2,height-1,Edge);
            box(u-1,y-2,4,u+1,y-2,6,Shade);
            put(u,y-2,5,Light);
        }
        for(int i=-half;i<=half;++i) {
            const int cut=(std::max)(0,mag(i)-half+5);
            box(x+i,y-1,height-cut,x+i,y+1,height+1,Stone);
            put(x+i,y-1,height-cut,Edge);
        }
        box(x-half-2,y-2,height+2,x+half+2,y+2,height+2,Shade);
    }
    void gate() {
        // Eight splayed piers carry the winding tower. The bells and the
        // vaults turn with the road. The four outer feet and all upper
        // masonry stay in world axes, shared with the Crown above h64.
        for(int y=-48;y<=48;++y)for(int x=-48;x<=48;++x) {
            const int a=mag(x),b=mag(y),across=(std::min)(a,b);
            const float r=std::sqrt(float(x*x+y*y));
            if(r>48.f)continue;
            const float angle=std::atan2(float(y),float(x));
            const float rib=std::abs(std::cos(4.f*angle));
            const int spring=12+int(18.f*rib*rib);
            for(int h=1;h<=High;++h) {
                const int roll=(h+int(angle*7.f)+80)%18;
                const float reach=33.f+3.4f*(1.f-rib)+
                    (h<38?(38-h)*.23f:0.f)+(h<6?2.f:0.f);
                // The stone courses cantilever inward from the arch ring.
                // At h36 the shallow vault closes across the crossing,
                // directly under the first solid course of the shaft.
                if(h>=30 && h<=36 && r<=34.f) {
                    constexpr int soffit[]={30,27,23,18,13,7,0};
                    const int lip=soffit[h-30];
                    if(r>=lip) {
                        put(x,y,h,r<lip+1.5f?(h==36?Light:Edge):h==31 || h==35?Brass:Shade);
                        continue;
                    }
                }
                if(h<spring && (across<7 || rib>.67f))continue;
                if(h<32 && across<8 && h<30-across*across/6)continue;
                if(h<32 && r<19.f)continue;
                if(h>=53 && r>35.f)continue;
                if(h<53 && r>reach+(h==34 || h==38?1.6f:0.f))continue;
                if(h<50 && r<reach-(h<30?12.f:6.f))continue;
                if(h>=54 && r<25.f)continue;
                const bool band=h<=4 || h==34 || h==38 || h==51;
                Paint c=band?Shade:h==5 || h==35 || h==52?Brass:
                    h==spring || rib<.14f || (h>34 && roll<4)?Edge:Stone;
                if(h>37 && h<50 && rib<.07f)c=h==38 || h==49?Brass:Light;
                put(x,y,h,c);
            }
        }
        for(int i=0;i<4;++i) {
            const int side=i<2?-1:1;
            const int lane=(i&1)?-1:1;
            for(int h=1;h<30;++h) {
                int width=h<4?5:h<22?3:4;
                box(side*22-width,lane*22-width,h,side*22+width,lane*22+width,h,
                    h==4 || h==22?Brass:h<4 || h>22?Shade:Stone);
            }
            light(side*22,lane*16,0);
        }
        for(int sign:{-1,1}) {
            const int y=sign*34;
            for(int hand:{-1,1}) {
                const int x=hand*10;
                for(int h=1;h<=38;++h) {
                    const bool band=h<=3 || h==12 || h==25 || h==26 || h>=36;
                    const int w1=band?3:2,d=band?7:6;
                    box(x-w1,y-d,h,x+w1,y+d,h,band?Shade:h<12?Stone:Edge);
                    if(!band) {
                        for(int t:{-1,1}) {
                            box(x-1,y+t*d,h,x+1,y+t*d,h,h>27?Roof:Stone);
                            if(h>=5 && h<=9)put(x,y+t*d,h,h==8?Light:Brass);
                            if(h>27 && h<=34)put(x,y+t*d,h,h==32?Light:Glass);
                        }
                    }
                }
                for(int k=0;k<5;++k)box(x-4+k,y-8+k,39+k,x+4-k,y+8-k,39+k,k?Roof:Beam);
                flag(x,y,43,-hand,9);
            }
            for(int dx=-9;dx<=9;++dx) {
                const int base=29-(dx*dx)/14;
                box(dx,y-4,base,dx,y+4,35,Stone);
                for(int t:{-1,1}) {
                    put(dx,y+4*t,base,Edge);
                    if(dx%3==0)box(dx,y+4*t,base+2,dx,y+4*t,34,Beam);
                }
            }
            box(-10,y-5,36,10,y+5,37,Roof);
            box(-1,y-1,25,1,y+1,29,Beam);
            for(int h=18;h<=25;++h) {
                const int r=h==18?5:h<=20?4:h<=23?3:2;
                for(int dx=-r;dx<=r;++dx)for(int dy=-r;dy<=r;++dy)
                    if(dx*dx+dy*dy<=r*r+1)put(dx,y+dy,h,h==18 || h==24?Brass:Oak);
            }
            box(0,y,15,0,y,17,Brass);put(0,y,15,Light);
        }
        for(int sx:{-1,1})for(int sy:{-1,1}) {
            arch(sx*35,sy*35,9,11);
            for(int i:{-1,1})light(sx*35+i*6,sy*24,0);
        }
    }

    // Octagonal egg shells have a dark seam and soft light behind the
    // raised lip. Large ones have a hollow walk-through chamber.
    void nest(int x,int y,int size,int high,bool open) {
        for(int h=1;h<=high;++h) {
            const int f=2*h-high;
            const int r=open && f<0?size+3*f/high:(std::max)(2,size-(size-2)*f*f/(high*high));
            for(int a=-r;a<=r;++a)for(int b=-r;b<=r;++b) {
                const int dist=(std::max)(radius(a,b),(mag(a)+mag(b))*3/4);
                if(dist>r || (open && (dist<r-2 && h<high-2)))continue;
                if(open && h<=10 && mag(a)<=4-(h>7) && b<0)continue;
                if(open && h<=7 && mag(b)<=2 && a>0)continue;
                const bool vein=(mag(a)*3+mag(b)+h/3)%11==2;
                put(x+a,y+b,h,h%7==0?Shade:vein && h%4==0?Light:vein?Honey:h>=high-2?Edge:Wax);
            }
        }
    }
    void hive() {
        nest(35,35,14,27,true);
        // The chamber mouth continues through the narrower base.
        box(29,28,1,41,42,9,Empty);
        box(31,20,1,39,35,8,Empty);
        box(35,33,1,50,37,7,Empty);
        box(20,33,1,22,37,10,Empty);
        for(int x:{29,41})light(x,38,0,4);
        chest(35,39,0);
        for(int a:{-1,1})for(int b:{-1,1})if(a<0 || b<0) {
            const int x=a*35,y=b*35;
            const unsigned seed=hash(x,y);
            nest(x-6,y+4,7,13+int(seed%7u),false);
            nest(x+7,y+5,5,9+int((seed>>4)%8u),false);
            nest(x+6,y-7,4,8,false);
            for(int k=0;k<3;++k)nest(x-9+k*4,y-7+(k&1)*3,2,4+int((seed>>k)%3u),false);
        }
    }
    void ruins() {
        // A double colonnade with two broken galleries. The steps end
        // before the crosswall, leaving enough room to turn on the dais.
        arch(35,25,10,14);arch(35,45,10,17);
        for(int sign:{-1,1}) {
            const int x=35+10*sign;
            box(x-1,25,14,x+1,45,15,Stone);
            for(int y:{32,38}) {
                box(x-2,y-2,1,x+2,y+2,2,Edge);
                box(x-1,y-1,3,x+1,y+1,14,Stone);
                box(x-2,y-2,12,x+2,y+2,13,Edge);
            }
            for(int i=0;i<5;++i)box(x-1,25+i,16,x+1,25+i,16+(4-i)/2,Leaf);
        }
        for(int j=0;j<4;++j)box(28+j,33+j,j+1,42-j,42,j+1,j==3?Edge:Stone);
        for(int x:{31,39})light(x,41,4,5);
        chest(35,39,4);
        arch(-35,35,11,10);
        for(int sx:{-1,1}) {
            const int x=35*sx;
            for(int i=-2;i<=2;++i) {
                const int a=x+i*6,y=-35+(i*i-2)*4;
                const int rise=4+int(hash(a,y)%14u);
                box(a-2,y-2,1,a+2,y+2,2,Shade);
                box(a-1,y-1,3,a+1,y+1,rise,Stone);
                box(a-1,y,rise+1,a,y+1,rise+2,Edge);
                if(rise>12)box(a,y-2,4,a,y-2,8,Ore);
            }
            for(int i=-5;i<=5;++i) {
                const int y=-35+(i+5)/3;
                box(x+i,y-1,1,x+i,y+1,2+i%2,Stone);
                put(x+i,y-1,1,Leaf);
            }
        }
    }

    // An enormous spine curls over the excavation. Each rib remains
    // embedded in the ground even where it has broken away at the tip.
    void fossils() {
        for(int i=0;i<6;++i) {
            const int y=22+i*4;
            const int rise=11+(std::min)(i,5-i)*2;
            for(int sign:{-1,1}) {
                const int broken=sign<0 && i==1+int(site%3u)?5:rise;
                for(int h=1;h<=broken;++h) {
                    const int reach=11-(h*h*10)/(rise*rise);
                    const int x=35+sign*reach;
                    const int last=35+sign*(11-((h-1)*(h-1)*10)/(rise*rise));
                    box((std::min)(x,last)-1,y,h,(std::max)(x,last)+1,y+1,h,h<3?Fossil:Bone);
                }
            }
            box(33,y,rise,37,y+1,rise+2,Fossil);
            if(i<5) {
                const int next=11+(std::min)(i+1,4-i)*2;
                box(34,y+1,(std::min)(rise,next),36,y+4,(std::max)(rise,next)+1,Bone);
            }
        }
        // Eye sockets, two brow ridges and paired downward curving tusks.
        for(int h=1;h<=13;++h) {
            const int span=h<=4?7:h<=10?9:12-h/2;
            box(35-span,44,h,35+span,49,h,h==2 || h==11?Fossil:Bone);
        }
        for(int sign:{-1,1}) {
            const int x=35+sign*5;
            box(x-2,44,6,x+2,46,9,Shade);
            box(x-1,44,6,x+1,44,8,Empty);
            put(x,45,7,Light);
            for(int n=0;n<5;++n)
                box(x-1,42-n,5-n,x+1,44-n,6-n,n<2?Fossil:Bone);
        }
        box(33,43,1,37,44,4,Shade);
        chest(35,41,0);

        // Basalt shelves over a second dig and its amber mineral pockets.
        for(int sx:{-1,1})for(int sy:{-1,1})if(sx<0 || sy<0) {
            const int x=sx*35,y=sy*35;
            for(int i=-12;i<=12;++i)for(int j=-12;j<=12;++j) {
                const int dist=(std::max)(radius(i,j),(mag(i)+mag(j))*3/4);
                const unsigned rock=hash((x+i+60)/3,(y+j+60)/3);
                if(dist>12)continue;
                if((dist>=9 && (j>=2 || mag(i)>8)) || (sy>0 && j>=4)) {
                    const int low=dist>=9?1:9;
                    const int H=13+int(rock%4u)-(dist-9);
                    box(x+i,y+j,low,x+i,y+j,H,(rock&2u)?Stone:Shade);
                    if(dist==9 && rock%5u==0)put(x+i,y+j,5,Ore);
                }
            }
            for(int i=-2;i<=2;++i) {
                const int a=x+i*2,b=y+6-mag(i);
                const int h=3+int(hash(a,b)%6u);
                box(a-1,b,1,a,b+1,h,Ore);
                put(a,b,h+1,i%2?Light:Edge);
            }
        }
    }

    void watch() {
        // Two flights turn around the lookout's open central well. Both
        // landings have five clear courses above the climber's head.
        for(int x:{25,45})for(int y:{25,45}) {
            box(x-1,y-1,1,x+1,y+1,4,Stone);
            box(x,y,5,x+1,y+1,33,Beam);
            for(int deck:{12,24})for(int b=1;b<=4;++b)
                box(x-b/2,y-b/2,deck-5+b,x+b/2,y+b/2,deck-5+b,Oak);
        }
        for(int floor=0;floor<2;++floor) {
            const int deck=12*(floor+1);
            for(int a=-12;a<=12;++a)for(int b=-12;b<=12;++b) {
                const int r=radius(a,b),u=floor?-a:a,v=floor?-b:b;
                if(u>=-8 && u<=-6 && v>=-1 && v<=4)continue;
                if(!floor && r<=3)continue;
                put(35+a,35+b,deck,r==12?Beam:(a+12)%4?Plank:Oak);
                if(r==12) {
                    put(35+a,35+b,deck+2,Beam);
                    if(a%4==0 && b%4==0)put(35+a,35+b,deck+1,Oak);
                }
                if(r==4 && !floor)put(35+a,35+b,deck+1,Beam);
            }
            for(int step=1;step<=12;++step) {
                const int h=12*floor+step;
                const int y=floor?42-step:28+step;
                const int x=floor?41:27;
                box(x,y,h,x+2,y,h,step%3?Oak:Plank);
                if(step>1)box(x,y,h-1,x+2,y,h-1,Beam);
            }
            for(int x:{24,46})light(x,35,deck,5);
        }
        for(int h=33;h<=41;++h) {
            const int half=14-(h-33)*3/2;
            box(35-half,35-half,h,35+half,35+half,h,h==33?Beam:Roof);
            if(h!=33)box(35-half+1,35-half+1,h,35+half-1,35+half-1,h,Glass);
        }
        flag(35,35,41,(site&8u)?1:-1,8+int(site%5u));
        chest(35,38,24);
        object(31,39,24,StaticObjectCrate,1.6f,1.6f,1.5f);
        // A practice range in the lee of the palisade.
        for(int i=-13;i<=13;++i) {
            const int h=6+int(hash(i,-45)%4u);
            box(35+i,-45,1,35+i,-44,h,i%2?Oak:Beam);
            put(35+i,-45,h+1,Plank);
        }
        for(int x:{26,35,44}) {
            box(x,-40,1,x,-40,7,Beam);
            for(int i=-3;i<=3;++i)for(int j=-3;j<=3;++j) {
                const int d=i*i+j*j;
                if(d<=10)put(x+i,-39,5+j,d<=1 || d>=8?Cloth:Bone);
            }
        }
        for(int y:{24,37+int(site%3u),42}) {
            box(-46,y,1,-44,y,4,Beam);
            box(-26,y,1,-24,y,4,Beam);
            for(int h=3;h<=6;++h)box(-45,y+1,h,-25,y+1,h,h%2?Plank:Oak);
        }
        object(-35,33,0,StaticObjectSaw,3.f,2.f,2.f);
        object(-31,33,0,StaticObjectWorkbench,3.f,2.f,2.f);
        camp(-35,-35);
    }
    void quarry() {
        // A cut face with an intact ramp up the center. Leave the upper
        // shelves flat so the chest and hoist both sit on solid rock.
        for(int a=-14;a<=14;++a)for(int b=-12;b<=13;++b) {
            const int span=b<=-7?10:b<=-1?12:14;
            if(mag(a)>span)continue;
            const int rise=std::clamp(b+10,0,13);
            const int high=mag(a)<=2?rise:rise/4*4+(rise==13?1:0);
            const unsigned grain=hash((a+15)/3,b/3);
            for(int h=1;h<=high;++h) {
                const bool seam=h==6+(a+20)/6 && (grain&1u);
                put(35+a,35+b,h,seam?Ore:mag(a)<=2 && h==high?Edge:h%4?Stone:Shade);
            }
        }
        for(int x:{30,40})light(x,39,13,5);
        chest(35,43,13);
        object(41,44,13,StaticObjectCrate,1.5f,1.5f,1.5f);
        object(43,44,13,StaticObjectBarrel,1.5f,1.5f,1.5f);
        // Gantry, ratchet wheel, chain and suspended ore tray.
        for(int x:{-46,-25})for(int y:{30,40}) {
            box(x-1,y-1,1,x+1,y+1,3,Stone);
            box(x,y,4,x+1,y+1,26,Beam);
            box(x-1,y-1,23,x+2,y+2,24,Plank);
            box(x,30,26,x+1,41,27,Oak);
            for(int h=19;h<=25;++h) {
                const int end=x+(x==-46?1:-1)*(h-18);
                box(end-1,y,h,end+1,y+1,h,Oak);
            }
        }
        for(int y:{30,40})box(-48,y,26,-22,y+1,28,Beam);
        box(-39,29,28,-31,42,29,Oak);
        for(int dx=-5;dx<=5;++dx)for(int dh=-5;dh<=5;++dh) {
            const int r=dx*dx+dh*dh;
            if(r<=29 && (r>=18 || !dx || !dh || mag(dx)==mag(dh)))
                box(-35+dx,33,32+dh,-35+dx,35,32+dh,r>=18?Brass:Beam);
        }
        for(int x:{-39,-31})for(int y:{32,38}) {
            box(x,y,10,x,y,27,Coal);
            put(x,y,14,Brass);
        }
        box(-40,31,9,-30,39,10,Beam);
        for(int x=-39;x<=-31;++x)for(int y=32;y<=38;++y) {
            const int d=radius(x+35,y-35);
            if(d<4)box(x,y,11,x,y,11+int(hash(x,y)%3u),d<2?Ore:Stone);
        }
        for(int y:{31,39})box(-40,y,11,-30,y,12,Oak);
        light(-44,35,0);light(-26,35,0);
        // Ore tram and sorting yard, with a working smelter at the camp.
        for(int y:{-38,-32})box(22,y,1,49,y,1,Coal);
        for(int x=22;x<=49;x+=3)box(x,-39,1,x,-31,1,Beam);
        box(30,-39,2,41,-31,3,Shade);
        box(31,-39,4,40,-31,6,Oak);
        for(int y:{-40,-30})for(int x:{32,39})box(x-1,y,1,x+1,y,3,Coal);
        for(int i=0;i<4;++i)box(32+i*2,-38,7,33+i*2,-32,7+int(hash(i,3)%3u),i%2?Ore:Stone);
        camp(-35,-35);
        object(-44,-27,0,StaticObjectFurnace,3.f,3.f,3.f);
        object(-47,-32,0,StaticObjectAnvil,2.f,2.f,1.5f);
    }
    void fruitTree(int x,int y) {
        const unsigned seed=hash(x,y);
        const int high=8+int(seed%5u);
        box(x-1,y-1,1,x,y,high,Beam);
        for(int sign:{-1,1}) {
            box(x-1,y,high-3,x+1,y,high-2,Oak);
            box(x+sign,y,high-2,x+2*sign,y,high-1,Oak);
            box(x+2*sign,y,high-1,x+2*sign,y,high,Beam);
        }
        for(int k=-2;k<=6;++k)for(int a=-5;a<=5;++a)for(int b=-5;b<=5;++b) {
            const int d=a*a+b*b+(k-2)*(k-2)*2;
            if(d>30+int(seed%4u))continue;
            const bool fruit=d>=23 && k<=2 && hash(x+a,y+b+k)%9u==0;
            put(x+a,y+b,high+k,fruit?Fruit:k>=4 || d>=28?Tip:Leaf);
        }
    }
    void orchard() {
        // A covered cider press. The open front faces the guard path.
        for(int y:{25,35,45}) {
            box(24,y,1,25,y+1,13,Beam);box(45,y,1,46,y+1,13,Beam);
            box(24,y,13,46,y+1,14,Oak);
            for(int i=0;i<5;++i)for(int x:{26+i,44-i})
                box(x-1,y,9+i,x+1,y+1,9+i,Plank);
        }
        for(int a=-13;a<=13;++a) {
            const int h=14+(13-mag(a))/2;
            box(35+a,22,h,35+a,48,h+1,a%4?Roof:Glass);
            if(mag(a)==13)box(35+a,22,h-1,35+a,48,h-1,Beam);
        }
        for(int y:{25,45}) {
            box(35,y,14,35,y,20,Beam);
            for(int h=15;h<=19;++h) {
                const int a=10-(h-15)*2;
                box(35-a,y,h,35+a,y,h,h%2?Plank:Oak);
            }
        }
        for(int a:{26,33})box(a,37,1,a,42,10,Beam);
        box(26,37,10,33,42,11,Oak);
        box(29,39,5,30,40,12,Brass);
        box(27,37,5,32,42,5,Oak);
        box(27,37,1,32,42,3,Plank);
        box(27,37,4,32,42,4,Fruit);
        light(25,31,0,6);light(45,31,0,6);
        object(41,29,0,StaticObjectBarrel,1.5f,1.5f,1.7f);
        object(42,32,0,StaticObjectBarrel,1.5f,1.5f,1.7f);
        object(41,35,0,StaticObjectSack,1.5f,1.5f,1.5f);
        object(30,30,0,StaticObjectWorkbench,3.f,2.f,2.f);
        chest(38,41,0);
        for(int sign:{-1,1}) {
            const int x=sign*35,y=-sign*35;
            for(int a:{-9,8})for(int b:{-9,8})fruitTree(x+a,y+b);
            for(int a=-12;a<=12;++a)if(mag(a)>3) {
                const int h=a%4==0?3:2;
                for(int t:{-1,1})box(x+a,y+t*13,h==3?1:2,x+a,y+t*13,h,Oak);
            }
            object(x+4,y,0,StaticObjectOpenCrate,1.5f,1.5f,1.3f);
            object(x-4,y,0,StaticObjectSack,1.3f,1.3f,1.5f);
        }
        camp(-35,-35);
        fruitTree(-44,-43);
    }
};
} // namespace site_art

void landmark(World &w,Zone &z,const Plan &plan,int kind,int cx,int cy,int grade) {
    if(kind<3 || kind>9)return;
    site_art::Works site(w,z,plan,kind,cx,cy,grade);
    switch(kind) {
    case 3:site.gate();break;
    case 4:site.hive();break;
    case 5:site.ruins();break;
    case 6:site.fossils();break;
    case 7:site.watch();break;
    case 8:site.quarry();break;
    case 9:site.orchard();break;
    }
    site.flush();
}

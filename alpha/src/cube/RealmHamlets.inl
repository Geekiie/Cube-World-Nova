// Private realm parcels. The portal and its four approach roads belong to
// WollayScar. The four shop doors on each side line up with the residents'
// routes even where the landform, roof family or number of floors changes.
namespace hamlet_build {
using Swatch=plasma::Vector<3,unsigned char>;
constexpr unsigned Beam=0x573e33,Oak=0x896046,Board=0xac8159,Stone=0x948b7e;
constexpr unsigned Cream=0xe6dab9,Iron=0x514d48,Sand=0xd0ba94,Gold=0xefbe6d;
enum Trade { Lodge,Supply,Forge,Garden,Armour,Cloth,Oven,Stones,Cottage,Grange };

inline Swatch rgb(unsigned c) {return Swatch((c>>16)&255,(c>>8)&255,c&255);}
inline unsigned wash(unsigned a,unsigned b,int t) {
    const int s=8-t;
    return ((((a&0xff00ff)*s+(b&0xff00ff)*t)>>3)&0xff00ff) |
           ((((a&0xff00)*s+(b&0xff00)*t)>>3)&0xff00);
}
inline unsigned tint(const unsigned char *v) {
    return (unsigned(v[0])<<16)|(unsigned(v[1])<<8)|v[2];
}

struct Village {
    World &w; Zone &zone;
    int cx,cy,grade,kind,radius,style;
    unsigned key,roof,cloth,plaster,stone,leaf,lamp;
    Village(World &world,Zone &z,const Plan &p,int k,int x,int y,int g)
        : w(world),zone(z),cx(x),cy(y),grade(g),kind(k),radius(k==0?101:k==1?72:54),
          style(p.style),key(landHash(p.key^0x4641524du,p.floor,k)) {
        // Materials come from the floor's seam rock and vegetation, tempered
        // with the village's lime wash, slate and unpainted wood.
        static constexpr unsigned tiles[]={0x586b68,0x885846,0x4b7182,0x79844a,0x805147,
                                           0x645e78,0x596777,0x78714d,0x995d48,0x53666e};
        const auto &theme=::cube::deep_floors::themes[p.look];
        roof=wash(tiles[style],tint(theme.wall),2);
        cloth=wash(tint(theme.glow),tint(theme.vein),5);
        plaster=wash(Cream,tint(theme.tone),1);
        stone=wash(Stone,tint(theme.wall),2);
        leaf=wash(0x65894b,tint(theme.vein),3);
        lamp=wash(0xffbf6b,tint(theme.glow),2);
    }

    // Local coordinates until the write. Never touch a neighbouring parcel
    // or place geometry, lamps or objects in either crossing.
    bool owns(int x,int y)const {
        return magnitude(x)>6 && magnitude(y)>6 && magnitude(x)<=radius && magnitude(y)<=radius;
    }
    void block(int x,int y,int h,unsigned c,int type=BlockBuilding)const {
        if(owns(x,y) && c)w.setBlock(cx+x,cy+y,grade+h,Block(rgb(c),static_cast<unsigned char>(type)),&zone);
    }
    void prop(int x,int y,int z,int model,float width,float depth,float high,int rot)const {
        if(!owns(x,y))return;
        Zone::Object o;
        o.type=model;o.rotation=rot&3;o.size={width,depth,high};
        o.position={Fixed(cx+x)+.5f,Fixed(cy+y)+.5f,Fixed(grade+z)};
        if(model==StaticObjectCustomizationBench)o.unused38=::cube::bench::Tag;
        zone.m_objects.push_back(o);
    }
    void plant(int x,int y,float h,int model,float scale,int rotation=0,unsigned flags=0)const {
        if(!owns(x,y))return;
        Zone::Plant p;
        p.type=model;p.position={Fixed(cx+x)+.5f,Fixed(cy+y)+.5f,Fixed(grade)+h};
        p.rotation=float(rotation);p.scale=scale;p.flags=flags;p.daylight=255.f;
        if(flags&(1u<<PlantFlagEmissive)) {
            const auto c=rgb(lamp);
            p.color={c[0]*.003f,c[1]*.0028f,c[2]*.0027f};
        }
        zone.m_plants.push_back(p);
    }
    void light(int x,int y,int h)const {plant(x,y,float(h),PlantLantern02,.074f,0,1u<<PlantFlagEmissive);}

    void streets()const {
        // The side streets are narrower and a little rougher than the two
        // principal axes. Bands of pale setts lead back to the main market.
        for(int x=-radius;x<=radius;++x)for(int y=-radius;y<=radius;++y) {
            if(!owns(x,y))continue;
            const int a=magnitude(x),b=magnitude(y);
            const int gap=nearer(magnitude(a-9),magnitude(b-9));
            const int cross=nearer(magnitude(a-39),magnitude(b-39));
            const int edge=nearer(magnitude(a-69),magnitude(b-69));
            if(gap>2 && cross>2 && (kind!=0 || edge>2))continue;
            const bool trim=gap==2 || cross==2 || (!kind && edge==2);
            block(x,y,0,trim?Sand:((a+(b/3%2)*3)%7==0 || b%3==0?0x9e927e:0xb7aa90),BlockRoad);
        }
    }

    void house(int x,int y,int turn,Trade trade)const {
        // Front rotates -Y, +X, +Y, -X like an Alpha station. Rotating both
        // furniture and columns keeps the door, bed and work face together.
        static constexpr int ux[]={1,0,-1,0},uy[]={0,1,0,-1};
        const auto X=[&](int a,int b){return x+ux[turn]*a+uy[turn]*b;};
        const auto Y=[&](int a,int b){return y+uy[turn]*a-ux[turn]*b;};
        const auto put=[&](int a,int b,int h,unsigned c){block(X(a,b),Y(a,b),h,c);};
        const auto item=[&](int a,int b,int h,int id,float width,float depth,float high,int r=0) {
            prop(X(a,b),Y(a,b),h,id,width,depth,high,turn+r);
        };
        const unsigned s=landHash(key,x,y);
        const bool inn=trade==Lodge,smith=trade==Forge || trade==Armour,cottage=trade==Cottage;
        const int w=inn?11:cottage?8+int(s%3):trade==Grange?10:9+int(s%3);
        const int d=cottage?9:trade==Grange?8:10;
        const int floors=inn?(kind==2?2:3):trade==Grange?1:
            cottage?1+int((s>>7)&1u):2+int(!kind && !smith && ((s>>10)%3==0));
        const int ceiling=1+7*floors;
        const bool hip=style%3==1 || (s&8),frontGable=inn || trade==Grange || (s&4);
        const bool open=smith || trade==Supply || trade==Garden;
        const bool hearth=inn || smith || trade==Oven;
        const unsigned tile=wash(roof,(s&1)?0x8f6856:0x59636b,1+int((s>>4)%3));
        const unsigned lime=wash(plaster,(s&2)?0xc69172:0xa8b6a4,int((s>>7)%3));
        const unsigned fabric=wash(cloth,trade==Oven?0xc66f44:trade==Cloth?0x776999:0x69888e,2);
        for(int a=-w-1;a<=w+1;++a)for(int b=-d-1;b<=d+1;++b) {
            const int ax=magnitude(a),ay=magnitude(b);
            const int sx=(std::max)(0,w+1-ax),sy=(std::max)(0,d+1-ay);
            const bool inside=ax<=w && ay<=d,edge=ax==w || ay==d;
            const int pitch=frontGable?sx:sy;
            const int run=hip && !inn && trade!=Grange?nearer(sx,sy):pitch;
            const int top=ceiling+1+(run*(style%3==2?2:3))/4;
            const int step=((a==-w+1 || a==-w+2) && b>=-3 && b<=3)?4-b:0;
            const bool stack=hearth && a>=4 && a<=5 && b>=-d+1 && b<=-d+2;
            const int cap=stack?ceiling+(smith?13:10):top;
            const int at=ax==w?b+d:a+w,span=ax==w?d*2:w*2;
            const bool post=!at || at==span || at%5==0;
            const unsigned pane=(s+unsigned(at/5)*3)%7<2?lamp:0x627779;
            auto voxel=[&](int z)->unsigned {
                if(stack && z>=ceiling)return z==cap?Iron:z==cap-1?Sand:stone;
                if(z==top)return (!sx || !sy || (!ax && frontGable) || (!ay && !frontGable))?
                    wash(tile,Beam,3):run%3==0?tile+0x050505:tile;
                if(!inside)return 0;
                if(z>ceiling) {
                    if(z==top-1)return Beam;
                    if(!edge)return 0;
                    if(at*2==span || z==ceiling+1 || magnitude(2*at-span)==2*(z-ceiling))return Oak;
                    if(magnitude(2*at-span)<=4 && z<=ceiling+4)return pane;
                    return lime;
                }
                const int level=z>=8?1+(z-8)/7:0;
                const int h=level?z-(1+7*level):z;
                if(edge) {
                    if(!h || h==7)return Beam;
                    if(b==d && ax<=2 && !level && h<=5)return 0;
                    if(b==d && ax==3 && !level)return h==1?Sand:Beam;
                    if(open && b==d && !level && ax>=4 && ax<w-1 && h>=2 && h<=5)return 0;
                    if(post)return h==1 && !level?Sand:Beam;
                    if(at%5==2 || at%5==3) {
                        if(h==2)return level?Oak:Sand;
                        if(h==3 || h==4)return level?pane:0;
                        if(h==5)return Beam;
                    }
                    if(!level && (smith || h<=2))return h==1?Sand:stone;
                    if(h==6 || h==1)return Oak;
                    return lime;
                }
                if(!h) {
                    // The second flight ends one tread earlier. Leave a
                    // solid landing at b=-4 and above the old final tread.
                    if(level<floors && step>=3 && step<=(level==1?7:6))return 0;
                    return (a%5==0 || b==0)?Oak:Board;
                }
                if(level<floors-1 && step && step==h)return Oak;
                if(level && a==-w+3 && b>=-3 && b<=1 && (h==1 || (h==2 && (b==-3 || b==1))))return Beam;
                if(inn && level) {
                    const bool corridor=b==2 && a>=-7;
                    const bool wall=b>=2 && (a==-7 || a==-1 || a==4);
                    if(corridor || wall) {
                        if(corridor && h<=4 && (a==-5 || a==-4 || a==1 || a==2 || a==6 || a==7))return 0;
                        return wall || h==5?Oak:lime;
                    }
                }
                if(!level && hearth && a>=3 && a<=7 && b==-d+1) {
                    if(h==5)return Beam;
                    if(h<=4 && (a==3 || a==7 || h==4))return stone;
                    if(h==1)return Iron;
                    if(h<=3)return 0x554843;
                }
                if(!level && a==w-1 && ay<=4 && trade==Garden && h<=4)
                    return h==1 || h==3?Oak:((b+4)%3==0?leaf:0u);
                if((ax==w-2 && h==6 && ay<d-1 && !step) || (b==0 && h==7 && !step))return Beam;
                return 0;
            };
            for(int z=cap;z>0;--z) {
                const unsigned c=voxel(z);
                if(c)put(a,b,z,c);
            }
            if(inside)put(a,b,0,edge?stone:(a+33+(b+12)/3)%7==0?Oak:Board);
        }

        // The sign, lamp and counters flank a five-wide aisle from the
        // street. No hanging model occupies the shopkeeper's resting spot.
        for(int a=-w;a<=w;++a)for(int j=1;j<=4;++j) {
            const int b=d+j,ax=magnitude(a);
            block(X(a,b),Y(a,b),0,j==4?Sand:0xb5a388,BlockRoad);
            if(j==4 || ax>=w || (cottage && ax>4))continue;
            const int h=j==3?6:7;
            put(a,b,h,inn || cottage || smith?tile:ax%4<2?fabric:Cream);
            if(j==2)put(a,b,6,Beam);
            if(j==3 && ax==(cottage?4:w-2))for(int z=5;z;--z)put(a,b,z,z==1?Sand:Beam);
        }
        if(!cottage && trade!=Grange) {
            static constexpr int signs[]={PlantInnSign,PlantShopSign,PlantSmithySign,PlantShopSign,
                                         PlantArmorShopSign,PlantWeavingmillSign,PlantShopSign,PlantIdentifierSign};
            plant(X(-4,d+2),Y(-4,d+2),4.3f,signs[trade],.09f,(-1-turn)*90);
            put(4,d+1,2,Oak);light(X(4,d+1),Y(4,d+1),3);
        }
        // Ceiling-hung lanterns under a beam. Holders use the familiar
        // lantern sprite with a slightly warmer light in inhabited spaces.
        for(int n=0;n<floors;++n) {
            const int base=n?1+7*n:0;
            put(0,0,base+6,Iron);
            light(X(0,0),Y(0,0),base+5);
        }
        if(inn) {
            for(int n=1;n<floors;++n)for(int a:{-4,1,7}) {
                const int z=2+7*n;
                item(a,7,z,StaticObjectBed,2,3,1,2);
                item(a+2,8,z,StaticObjectBedTable,1,1,1,2);
            }
            item(-5,-4,1,StaticObjectCounter,4,1.1f,1.15f);
            item(5,1,1,StaticObjectTable,3,3,1);
            item(5,4,1,StaticObjectBench,3,1.1f,.8f,2);
            item(5,-2,1,StaticObjectBench,3,1.1f,.8f);
            item(-5,4,1,StaticObjectBarrel,1.4f,1.4f,1.5f);
        } else if(cottage || trade==Grange) {
            item(4,-4,1,trade==Grange?StaticObjectSaw:StaticObjectTable,2.4f,1.5f,1.1f);
            item(-3,3,1,StaticObjectStool,1,1,.8f,1);
            item(4,4,1,trade==Grange?StaticObjectWorkbench:StaticObjectCupboard,2,1,2,2);
            if(floors==1 && cottage)item(-4,-5,1,StaticObjectBed,2,3,1);
        } else {
            item(-5,2,1,StaticObjectCounter,2.85f,1.1f,1.1f);
            if(smith) {
                item(5,-6,1,StaticObjectFurnace,3,3,3);
                item(4,2,1,StaticObjectAnvil,1,1,1);
                item(-5,-4,1,trade==Forge?StaticObjectCustomizationBench:StaticObjectWorkbench,1.8f,1.8f,1.2f);
            } else if(trade==Cloth) {
                item(5,2,1,StaticObjectLoom,2.2f,1.4f,2);
                item(-5,-5,1,StaticObjectSpinningWheel,1.8f,1.8f,2);
            } else {
                item(5,-5,1,trade==Oven?StaticObjectCampfire:StaticObjectShelf1,2.2f,1.2f,2);
                item(5,3,1,trade==Garden?StaticObjectVase3:StaticObjectOpenCrate,1.5f,1.5f,1.4f);
                item(-5,-4,1,trade==Supply?StaticObjectWorkbench:StaticObjectDesktop,2.3f,1.4f,1.1f);
            }
        }
        if(!inn)for(int n=1;n<floors;++n) {
            const int z=2+7*n;
            item(4,5,z,StaticObjectBed,2,3,1,2);
            item(-3,-5,z,StaticObjectShelf1,2.4f,1,2);
        }
    }

    void crop(int x,int y,int r,unsigned salt)const {
        const unsigned s=landHash(key^salt,x,y);
        const int crops[]={PlantWheat,PlantCorn,PlantPumpkinLeaves,PlantBeanTendril,PlantPineappleLeaves};
        const int crop=crops[(s+style)%5];
        const float scale=crop==PlantPumpkinLeaves?.1f:crop==PlantPineappleLeaves?.15f:.18f;
        const unsigned wind=crop==PlantWheat || crop==PlantCorn?1u<<PlantFlagSway:0;
        const bool across=(s&8)!=0;
        for(int u=-r;u<=r;++u)for(int v=-r;v<=r;++v) {
            const int a=across?v:u,b=across?u:v;
            if(magnitude(a)==r || magnitude(b)==r) {
                // Dry stone end walls and pegged rails with a clear stile.
                if(magnitude(a)<2 || magnitude(b)<2)continue;
                if(magnitude(b)==r)block(x+u,y+v,1,stone);
                else block(x+u,y+v,1,Oak);
                if(magnitude(b)==r || (b+r)%4==0)block(x+u,y+v,2,magnitude(a)==r?Beam:Sand);
                continue;
            }
            const bool furrow=(a+r)%3==1;
            block(x+u,y+v,0,furrow?0x634a36:0x856146,BlockGround);
            if(furrow && (b+r)%2==1)plant(x+u,y+v,1,crop,scale,int(landHash(s,a,b)%360),
                                               (1u<<PlantFlagNeedsSupport)|wind);
        }
        prop(x+r-2,y+r-2,1,StaticObjectSack,1.4f,1.2f,1.3f,0);
    }

    // Raised fruiting branches leave a walkable court beneath each tree.
    void tree(int x,int y,int height)const {
        const unsigned s=landHash(key,x,y);
        const unsigned fruit=(s&1)?0xdba554:0xae5137;
        for(int a=-5;a<=5;++a)for(int b=-5;b<=5;++b) {
            const int r=a*a+b*b;
            if(r>25)continue;
            const unsigned noise=landHash(s,a,b);
            for(int z=height+4;z>=1;--z) {
                const bool stem=!a && !b && z<=height;
                const bool branch=(b==0 && magnitude(a)<=2 && z==height-2+magnitude(a)) ||
                                  (a==0 && magnitude(b)<=2 && z==height-1+magnitude(b));
                if(stem || branch)block(x+a,y+b,z,(s&1)?Oak:Beam,BlockTree);
                else if(z>=height-2 && r+2*(z-height-1)*(z-height-1)<=19+int(noise%6)) {
                    const bool ripe=z<=height && r>=9 && (noise+z)%13==0;
                    block(x+a,y+b,z,ripe?fruit:(noise%4==1?wash(leaf,Cream,1):leaf),BlockLeaves);
                }
            }
            if(r>=3 && r<14 && noise%5==0)plant(x+a,y+b,1,PlantFlowers2,.075f,int(noise%360),1u<<PlantFlagSway);
        }
    }

    void well(int x,int y)const {
        for(int a=-4;a<=4;++a)for(int b=-3;b<=3;++b) {
            const int r=a*a+b*b;
            if(r<=15)block(x+a,y+b,0,stone);
            if(r>=5 && r<=12)block(x+a,y+b,1,slab(a,b));
            if(!b && magnitude(a)==3)for(int h=6;h>=2;--h)block(x+a,y,h,h==5?Iron:Oak);
            if(b==0 && magnitude(a)<=3)block(x+a,y,5,Beam);
            if(magnitude(a)<=4 && magnitude(b)<=2)
                block(x+a,y+b,8-magnitude(b),!b?Beam:roof);
        }
        // Water sits flush with the paving and its coping rises one course.
        for(int a=-2;a<=2;++a)for(int b=-2;b<=2;++b)if(a*a+b*b<5)
            block(x+a,y+b,0,0x548b95,BlockWater);
        prop(x+3,y+3,1,StaticObjectVase2,.8f,.8f,1.15f,0);
    }
    unsigned slab(int x,int y)const {return ((x+4*y+14)%3)?stone:Sand;}

    // A mill cap straddles the barn ridge. The axle is continuous back into
    // the cap, with each cloth-covered arm built around a solid oak spar.
    void sails(int x,int y,int toward)const {
        for(int a=-4;a<=4;++a)for(int b=-3;b<=3;++b) {
            const int r=largest(magnitude(a),magnitude(b));
            const int top=24-r;
            for(int h=top;h>=9;--h) {
                const bool wall=magnitude(a)==4 || magnitude(b)==3;
                if(h>=top-1)block(x+a,y+b,h,h==top?roof:Beam);
                else if(wall)block(x+a,y+b,h,h==18 && magnitude(a)==2?lamp:
                    (h%5==0 || magnitude(a)==4?Oak:plaster));
            }
        }
        for(int b=3;b<=11;++b)block(x,y+toward*b,18,Beam);
        for(int side:{-1,1})for(int arm:{-1,1})for(int t=1;t<=8;++t) {
            const int a=arm*t,h=18+side*t;
            const int v=y+toward*11;
            block(x+a,v,h,Oak);
            block(x+a,v,h-side,Oak);
            if(t>=3 && t<8) {
                block(x+a,v,h+side,Cream);
                block(x+a,v,h+side*2,cloth);
            }
        }
        block(x,y+toward*12,18,Iron);
    }

    void lay()const {
        streets();
        for(int i=0;i<4;++i) {
            const int sx=(i&1)?1:-1,sy=(i&2)?1:-1;
            const int turn=sy>0?0:2;
            house(25*sx,25*sy,turn,Trade(i));
            if(kind==2) {
                crop(46*sx,46*sy,5,71);
                tree(23*sx,46*sy,7+int((key>>i)&1));
                if(i==int(key%4))well(46*sx,23*sy);
                else tree(46*sx,23*sy,8);
                continue;
            }
            house(54*sx,25*sy,turn,Trade(4+i));
            house(25*sx,54*sy,sx>0?3:1,Cottage);
            if(i==int((key>>4)%4)) {
                well(53*sx,52*sy);
                tree(62*sx,61*sy,8);
                tree(47*sx,62*sy,6);
            } else crop(54*sx,54*sy,10,43);
            if(kind)continue;
            // Full villages grow out into smallholdings. Only one farm has
            // the high mill; the others have a threshing shed or orchard.
            const bool mill=i==int((key>>8)%4);
            if(mill || ((key>>(i+15))&1u)) {
                house(84*sx,25*sy,turn,Grange);
                if(mill)sails(84*sx,25*sy,-sy);
            } else {
                tree(79*sx,19*sy,7);tree(91*sx,28*sy,10);
                prop(81*sx,30*sy,1,StaticObjectBench,3,1.2f,1,turn);
            }
            crop(84*sx,54*sy,10,109);
            if(((key>>(i+20))&1u))house(25*sx,84*sy,sx>0?3:1,Cottage);
            else crop(25*sx,84*sy,11,161);
            for(int a:{48,60,78,90}) {
                const int b=77+int(landHash(key,a,i)%14);
                tree(a*sx,b*sy,7+int(landHash(key,a,b)%4));
            }
        }
    }
};
} // namespace hamlet_build

void hamlet(World &w,Zone &zone,const Plan &plan,int kind,int cx,int cy,int grade) {
    if(kind<0 || kind>2)return;
    hamlet_build::Village(w,zone,plan,kind,cx,cy,grade).lay();
}

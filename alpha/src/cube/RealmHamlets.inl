// Private realm parcels. The portal and its four approach roads belong to
// WollayScar. Merchants use these same parcel locations and approach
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

// Positions are authored in sectors, not rows. One parcel owns both the
// generated building and the spawn anchor. The low ridge beside the market
// faces either the main street or the cross street, the satellite stalls
// face the highway, and the cottages look back towards the lift.
struct Lot {
    int x,y,turn,rise;
    int X(int a,int b)const {
        return x+(turn==0?a:turn==1?b:turn==2?-a:-b);
    }
    int Y(int a,int b)const {
        return y+(turn==0?-b:turn==1?a:turn==2?b:-a);
    }
};
inline Lot parcel(const Plan &p,int kind,int id) {
    const unsigned seed=dice(p.key^0x197a35u,id,kind);
    const int sx=(id&1)?1:-1,sy=(id&2)?1:-1;
    const int along=kind==2?3:5;
    const int u=(id>=4 && id<8?54:25)+int(seed%along);
    const int v=(id>=8?54:25)+int((seed>>7)%along);
    const bool side=id>=8 || (id<4 && (seed&256));
    const int turn=side?(sx>0?3:1):(sy>0?0:2);
    const int rise=(std::min)(1+int((seed>>11)%6),(side?u:v)-23);
    return {sx*u,sy*v,turn,rise};
}

struct Village {
    World &w; Zone &zone;
    int cx,cy,grade,kind,radius,style;
    unsigned key,roof,cloth,plaster,stone,leaf,lamp;
    const Plan &plan;
    std::vector<unsigned char> levels;
    int lift(int x,int y)const {return levels[(y+128)*256+x+128];}
    Village(World &world,Zone &z,const Plan &p,int k,int x,int y,int g)
        : w(world),zone(z),cx(x),cy(y),grade(g),kind(k),radius(k==0?101:k==1?72:54),
          style(p.style),key(landHash(p.key^0x4641524du,p.floor,k)),plan(p),levels(256*256) {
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
        const auto cover=country::profile(p.floor).cover;
        if(cover==country::Snow)roof=wash(roof,0xdee7eb,6);
        if(cover==country::Amber)leaf=0xc66835;
        if(cover==country::Blossom)leaf=0xe698ab;
        if(cover==country::Straw)leaf=0x909843;
        if(cover==country::Fungus)leaf=0xa87694;
    }

    // Local coordinates until the write. Never touch a neighbouring parcel
    // or place geometry, lamps or objects in either crossing.
    bool owns(int x,int y)const {
        return magnitude(x)>6 && magnitude(y)>6 && magnitude(x)<=radius && magnitude(y)<=radius;
    }
    void block(int x,int y,int h,unsigned c,int type=BlockBuilding)const {
        if(!owns(x,y) || !c)return;
        auto &bound=clearance(x,y);
        bound=static_cast<unsigned char>(largest(bound,h+1));
        w.setBlock(cx+x,cy+y,grade+lift(x,y)+h,Block(rgb(c),static_cast<unsigned char>(type)),&zone);
    }
    void prop(int x,int y,int z,int model,float width,float depth,float high,int rot)const {
        if(!owns(x,y))return;
        auto &bound=clearance(x,y);
        bound=static_cast<unsigned char>(largest(bound,z+int(high)+1));
        Zone::Object o;
        o.type=model;o.rotation=rot&3;o.size={width,depth,high};
        o.position={Fixed(cx+x)+.5f,Fixed(cy+y)+.5f,Fixed(grade+lift(x,y)+z)};
        if(model==StaticObjectCustomizationBench)o.unused38=::cube::bench::Tag;
        zone.m_objects.push_back(o);
    }
    void plant(int x,int y,float h,int model,float scale,int rotation=0,unsigned flags=0)const {
        if(!owns(x,y))return;
        Zone::Plant p;
        p.type=model;p.position={Fixed(cx+x)+.5f,Fixed(cy+y)+.5f,Fixed(grade+lift(x,y))+h};
        p.rotation=float(rotation);p.scale=scale;p.flags=flags;p.daylight=255.f;
        if(flags&(1u<<PlantFlagEmissive)) {
            const auto c=rgb(lamp);
            p.color={c[0]*.003f,c[1]*.0028f,c[2]*.0027f};
        }
        zone.m_plants.push_back(p);
    }
    void light(int x,int y,int h)const {plant(x,y,float(h),PlantLantern02,.074f,0,1u<<PlantFlagEmissive);}

    void terrace() {
        const int lots=kind==2?4:12;
        // Build an apron around each shop, tapering down one block at a
        // time. A neighbour's retaining wall may not lift a shop's floor.
        for(int pass=0;pass<2;++pass)for(int i=0;i<lots;++i) {
            const auto r=parcel(plan,kind,i);
            for(int a=-18;a<=18;++a)for(int b=-17;b<=20;++b) {
                const int dx=(std::max)(0,magnitude(a)-12);
                const int dy=(std::max)(0,(std::max)(b-14,-11-b));
                const int x=r.X(a,b),y=r.Y(a,b);
                const int cut=(std::max)(dx,dy);
                if(!owns(x,y) || cut>=r.rise || (pass && cut))continue;
                if(magnitude(x)<=9 || magnitude(y)<=9)continue;
                auto &height=levels[(y+128)*256+x+128];
                const int z=r.rise-cut;
                if(pass || z>height)height=static_cast<unsigned char>(z);
            }
        }
        for(int x=-radius;x<=radius;++x)for(int y=-radius;y<=radius;++y) {
            const int h=lift(x,y);
            if(!h)continue;
            const bool rim=lift(x+1,y)<h || lift(x-1,y)<h || lift(x,y+1)<h || lift(x,y-1)<h;
            for(int t=h;t>0;--t) {
                const unsigned color=t==h?(rim?wash(stone,Sand,2):wash(leaf,Stone,3)):
                    (t%3?stone:Stone);
                w.setBlock(cx+x,cy+y,grade+t,Block(rgb(color),t==h && !rim?BlockGrass:BlockBuilding),&zone);
            }
            // Spawn and navigation sample the completed ground, including
            // beneath roofs. Do not replace this height with a roof course.
            zone.m_fields[(y+128)*256+x+128].m_groundZ=grade+h;
        }
    }

    void trail(int x0,int y0,int x1,int y1,int width,unsigned seed)const {
        const int dx=x1-x0,dy=y1-y0,n=largest(magnitude(dx),magnitude(dy));
        const int bend=(seed&1?1:-1)*(n>20?4:1);
        for(int k=0;k<=n;++k) {
            const int bow=4*bend*k*(n-k)/(n*n+1);
            const int x=x0+k*dx/largest(n,1)+(magnitude(dx)<magnitude(dy)?bow:0);
            const int y=y0+k*dy/largest(n,1)+(magnitude(dx)>=magnitude(dy)?bow:0);
            for(int u=-width;u<=width;++u)for(int v=-width;v<=width;++v) {
                if(u*u+v*v>width*width)continue;
                const unsigned grain=landHash(seed,x+u,y+v);
                block(x+u,y+v,0,grain%8==0?Sand:grain%5==0?0xa89475:0xbfa884,BlockRoad);
            }
        }
    }
    void streets()const {
        for(int i=0;i<(kind==2?4:12);++i) {
            const auto r=parcel(plan,kind,i);
            const int reach=(r.turn%2?magnitude(r.x):magnitude(r.y))-7;
            // Reserve the approach even at open porches and unroofed courts.
            for(int a=-3;a<=3;++a)for(int b=0;b<=reach;++b)
                clearance(r.X(a,b),r.Y(a,b))=1;
            trail(r.X(0,12),r.Y(0,12),r.X(0,reach),r.Y(0,reach),i<4?3:2,key+i);
        }
        for(int i=0;i<4;++i) {
            const int sx=i&1?1:-1,sy=i&2?1:-1;
            // A bowed gravel walk behind the houses leads to a well,
            // allotments or the mill rather than dividing every block.
            trail(39*sx,7*sy,41*sx,43*sy,1,key+i);
            trail(41*sx,43*sy,7*sx,41*sy,1,key+i+7);
            if(kind!=2)trail(39*sx,40*sy,54*sx,43*sy,1,key+i+5);
            if(kind==0) {
                trail(57*sx,42*sy,83*sx,40*sy,2,key+i);
                trail(81*sx,40*sy,84*sx,8*sy,1,key+i+3);
                trail(8*sx,84*sy,46*sx,71*sy,2,key+i+7);
            }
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
        // A parcel can move without changing the number of lofts or the
        // sequence of persistent bed and workstation slots in that zone.
        auto oldCentre=[](int v){return (v<0?-1:1)*(magnitude(v)>70?84:magnitude(v)>44?54:25);};
        const unsigned s=landHash(key,oldCentre(x),oldCentre(y));
        const bool inn=trade==Lodge,smith=trade==Forge || trade==Armour,cottage=trade==Cottage;
        const int w=inn?11:cottage?8+int(s%3):trade==Grange?10:9+int(s%3);
        const int d=cottage?9:trade==Grange?8:inn?10:8+int((s>>5)%3);
        const int floors=inn?(kind==2?2:3):trade==Grange?1:
            cottage?1+int((s>>7)&1u):2+int(!kind && !smith && ((s>>10)%3==0));
        const int ceiling=1+7*floors;
        const bool open=trade==Forge || trade==Supply || trade==Garden;
        const bool hearth=inn || smith || trade==Oven;
        // Street character comes from the trade and district. A different
        // floor of the same climate can still have a different village.
        const auto cover=country::profile(plan.floor).cover;
        const bool alpine=cover==country::Snow || cover==country::Cedar;
        const bool dry=cover==country::Straw || cover==country::Coal;
        const bool coast=cover==country::Palm || cover==country::Reed;
        const unsigned pattern=landHash(key^0x4c41594fu,x,y);
        const int variant=int((pattern>>8)%3),mirror=pattern&16u?1:-1;
        const bool gallery=inn || trade==Supply || (cottage && floors>1 && variant!=0);
        const bool masonry=trade==Armour || trade==Stones;
        const bool logs=trade==Grange || (cottage && !dry) || (inn && (alpine || kind==2));
        const unsigned material=trade==Garden?leaf:trade==Oven?0xa9563d:smith?Iron:
            trade==Stones?0x486b75:trade==Supply?0x917656:trade==Cloth?0x705976:
            trade==Grange?0xc19555:inn?0x854737:variant?0x606653:0x94603e;
        const unsigned tile=wash(roof,material,cover==country::Snow?2:4+int(s%3));
        const unsigned lime=wash(plaster,trade==Oven?0xeab68d:trade==Garden?0xa8c49a:
            trade==Cloth?0xe4c6cf:masonry?stone:0xa8b6a4,2+int((s>>7)%3));
        const unsigned fabric=wash(cloth,trade==Oven?0xc66f44:trade==Cloth?0x776999:0x69888e,4);
        const unsigned trim=masonry?wash(stone,Iron,3):logs?wash(Oak,Beam,3):Beam;
        const unsigned glass=wash(0x81b2be,cloth,1);
        // Set the loft back from a corner. The shop below supports an
        // accessible deck. Keep both stair landings on the left, the bed
        // at (4,5) and the stock shelf at (-3,-5) under cover.
        const bool stepped=floors>1 && !inn && (trade==Garden || trade==Supply ||
            trade==Forge || trade==Cloth || (cottage && variant==2));
        const bool fore=trade==Garden || trade==Supply || cottage;
        const int cutX=fore?-2:1+variant,cutY=fore?5:2+int(pattern%2);
        const int ventA=mirror*(3+variant),ventB=variant-1;
        const int pitch=alpine?4:dry?2:3;
        for(int a=-w-1;a<=w+1;++a)for(int b=-d-1;b<=d+1;++b) {
            const int ax=magnitude(a),ay=magnitude(b);
            const int sx=(std::max)(0,w+1-ax),sy=(std::max)(0,d+1-ay);
            const bool inside=ax<=w && ay<=d,edge=ax==w || ay==d;
            const int notch=stepped?nearer((fore?-a:a)-cutX,(fore?b:-b)-cutY):-1;
            const bool loftWall=inside && notch<=0 && (edge || notch==0);
            const int hip=nearer(sx,sy),across=magnitude(a-ventA);
            const int drum=largest(across,magnitude(b-ventB));
            const int rack=(a+w+1)%6;
            const int smoke=magnitude(b-1);
            int rise=0;
            bool skylight=false,green=false,fascia=false;
            // The pitch is sampled once per column. Changes of more than
            // one course have a vertical cheek below the tile.
            switch(trade) {
            case Lodge: {
                // Guest wings flank a taller common room. At a roadside
                // lodge the long ridge instead runs over the front gallery.
                const int wing=largest(0,7-magnitude(ax-6));
                const int hall=largest(0,11-magnitude(a-mirror*variant));
                rise=kind==2?largest(sy*pitch/4,wing):largest(wing,nearer(hall+kind,sy+7));
                fascia=ax==6 || a==mirror*variant;
                break;
            }
            case Supply:
                // Overlapping scales around a square grain loft, with an
                // open loading platform facing the market.
                rise=nearer(hip,4)+int(hip>2);
                if(drum<=3)rise=10-drum;
                fascia=drum==3 || hip==3;
                break;
            case Forge:
                // A ventilated cap runs across a low shed behind the flue.
                rise=smoke<=2?8-smoke:largest(0,5-smoke/2);
                fascia=smoke==2 || !smoke;
                break;
            case Garden: {
                // Oak ribs, glazed sloping beds and a planted lower eave.
                const int span=magnitude(ax-5);
                rise=largest(1,6-span)+int(!variant && span<3);
                skylight=span<4 && span && (b+d+1)%4!=0;
                green=span>=4 && (b+d+1)%5!=0;
                fascia=!span;
                break;
            }
            case Armour:
                // A corner watch loft above a stone parapet.
                rise=hip?1:2+int((a+b+40)%4<2);
                if(drum<=4)rise=11-drum;
                fascia=drum==4 || !hip;
                break;
            case Cloth:
                // Three rows of high windows throw light across the looms.
                rise=1+(mirror==1?rack:5-rack);
                skylight=(rack==2 || rack==3) && sy>0;
                fascia=rise==6;
                break;
            case Oven:
                rise=largest(0,(w+1-magnitude(a+4))*pitch/4);
                rise=largest(rise,nearer(5,sy)+int(a>2));
                fascia=a==-4 || a==3;
                break;
            case Stones: {
                // A clipped, eight-sided lantern over a shallow tiled hip.
                const int r=largest(drum,(across+magnitude(b-ventB)+1)*2/3);
                rise=r<=4?12-r:nearer(4,hip);
                fascia=r==4 || r<=1;
                break;
            }
            case Cottage:
                if(variant==0)rise=nearer(sx,sy+2)*pitch/4;
                else if(variant==1)rise=largest(sy*pitch/4,7-across);
                else rise=largest(0,8-magnitude(a-3*mirror)*2/3);
                green=!alpine && !dry && variant==2 && hip>0;
                break;
            case Grange:
                rise=ax<4?8-ax:nearer(4,sx/2);
                fascia=!ax || ax==3;
                break;
            }
            const int top=ceiling+1+rise;
            const int step=((a==-w+1 || a==-w+2) && b>=-3 && b<=3)?4-b:0;
            const bool stack=hearth && a>=4 && a<=(trade==Forge?6:5) && b>=-d+1 && b<=-d+2;
            const int cap=stack?ceiling+(trade==Forge?15:trade==Oven?12:11):top;
            const int at=ax==w?b+d:a+w,span=ax==w?d*2:w*2;
            const bool post=!at || at==span || at%5==0;
            const unsigned pane=(s+unsigned(at/5)*3)%7<2?lamp:0x627779;
            auto voxel=[&](int z)->unsigned {
                if(stack && z>=6)return z==cap?Iron:z==cap-1 || z%6==0?Sand:stone;
                if(z>ceiling) {
                    if(notch>1)return 0;
                    if(z==top) {
                        if(!hip || notch==1 || fascia)return wash(tile,trim,3);
                        if(skylight)return glass;
                        if(green)return wash(leaf,roof,(a+b+32)%3);
                        return rise%3?tile:wash(tile,Cream,1);
                    }
                    const int dz=z-ceiling;
                    // Roof edges, skylight risers, vent walls and towers
                    // are closed on every exposed side, including the rear.
                    if(trade==Forge && smoke==2 && dz>=4 && dz<=6)
                        return (a+w+1)%3?Iron:Oak;
                    if(trade==Cloth && rise==6 && dz>=3 && dz<=5)
                        return (b+d+1)%4 && hip?glass:Beam;
                    if(trade==Stones && dz>=5 && dz<=7)
                        return (across%3 && magnitude(b-ventB)%3)?glass:Gold;
                    if((trade==Supply || trade==Armour) && drum<=4 && dz>=3 && dz<=6)
                        return (dz==4 || dz==5) && (across==1 || magnitude(b-ventB)==1)?pane:
                            trade==Armour?stone:Oak;
                    if(z==top-1)return trim;
                    if(!loftWall) {
                        if(!hip || notch==1)return 0;
                        // Only the raised lanterns and stepped roof
                        // breaks need infill. Leave the main loft hollow.
                        if((trade==Supply || trade==Armour || trade==Stones) && drum<=4)return tile;
                        if(trade==Grange && ax<=3)return Board;
                        return 0;
                    }
                    if(at*2==span || dz==1 || magnitude(2*at-span)==2*dz)return trim;
                    if(magnitude(2*at-span)<=4 && dz<=4)return pane;
                    return masonry?stone:logs?Board:lime;
                }
                const int level=z>=8?1+(z-8)/7:0;
                const int h=level?z-(1+7*level):z;
                if(!inside)return 0;
                if(level && notch>0) {
                    if(level>1)return 0;
                    if(!h)return a%4?Board:Oak;
                    if(gallery && b==d && ax<=1)return 0;
                    if(edge && h<=2)return h==2 || at%4==0?Beam:0u;
                    if(edge && trade==Garden && h==3 && at%4)return leaf;
                    return 0;
                }
                if(level?loftWall:edge) {
                    if(!h || h==7)return trim;
                    if(!level && b==d && ax<=2 && h<=5)return 0;
                    if(!level && b==d && ax==3)return h==1?Sand:trim;
                    if(level && notch==0) {
                        const bool exit=fore?(b==cutY && a>=-5 && a<=-3):
                            (a==cutX && b>=-6 && b<=-4);
                        if(exit && level==1 && h<=5)return 0;
                        if(exit && level>1 && (h==3 || h==4))return glass;
                        return h==1 || h>=6 || edge?trim:lime;
                    }
                    if(level==1 && gallery && b==d && magnitude(a-int(inn))<=1 && h<=5)return 0;
                    // Open arcades turn the corner. Smiths work under a
                    // lintel, suppliers and herbalists behind a low sill.
                    const bool arcade=open && !level &&
                        ((b==d && ax>=4 && ax<w-1) || (ax==w && ay<d-2));
                    if(arcade && (at+1)%6 && h<=5)
                        return h==1 && trade!=Forge?Oak:0u;
                    if(post)return !level && h==1?Sand:trim;
                    if(trade==Garden && h>=2 && h<=5)return glass;
                    if(trade==Cloth && level && h>=2 && h<=5)return (at%5==1)?Oak:glass;
                    if(at%5==2 || at%5==3) {
                        if(h==2)return level?Oak:Sand;
                        if(h==3 || h==4)return level?pane:0;
                        if(h==5)return trim;
                    }
                    if(masonry || (!level && (smith || h<=2)))
                        return h==1?Sand:((at+2*h)%7==0?wash(stone,Sand,2):stone);
                    if(h==6 || h==1)return Oak;
                    if(logs)return h%2?Board:wash(Board,Oak,3);
                    if(coast && h==2)return fabric;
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
            const int extent=cottage?4:trade==Stones?5:trade==Garden?w-2:
                trade==Oven?6:trade==Grange?5:w-1;
            if(j==4 || ax>extent)continue;
            const bool pier=ax==extent && j==3;
            if(pier)for(int z=1;z<=6;++z)put(a,b,z,z==1?Sand:trim);
            if(gallery) {
                // Connect to the first landing. The porch below is open
                // even where an upstairs stair room faces this side.
                put(a,b,8,j==3 || ax==extent?Beam:Board);
                if(j==3 || ax==extent) {
                    if(ax%3==0 || ax==extent)put(a,b,9,Oak);
                    put(a,b,10,trim);
                }
                if(ax==extent || j==1 || j==3)put(a,b,7,trim);
                if(inn && kind!=2) {
                    if(pier)for(int z=11;z<=14;++z)put(a,b,z,trim);
                    put(a,b,16-j/2,ax==extent || j==3?Beam:tile);
                }
            } else if(trade==Garden) {
                if(j==3 || ax%3==0) {
                    put(a,b,7,Oak);
                    if((a+2*j+24)%5<=2)put(a,b,8,leaf);
                }
                if(j==3 && ax>=4 && (a+21)%4==0)put(a,b,6,leaf);
            } else {
                const int h=trade==Stones || cottage?7+(extent-ax)/2:j==3?6:7;
                const bool clothRoof=trade==Cloth || trade==Oven;
                put(a,b,h,clothRoof?((a+18)/2%2?fabric:Cream):smith?trim:tile);
                if(j==2 || (pier && h>=7))put(a,b,h-1,trim);
                if(trade==Cloth && j==3 && ax>=3 && a%2==0)put(a,b,5,fabric);
            }
        }
        // Small trades display a window box or shuttered case either
        // side of the door, while the smith has an open stone apron.
        if(trade==Garden || trade==Cloth || inn)for(int sign:{-1,1}) {
            const int a=sign*6;
            for(int j=-1;j<=1;++j) {
                put(a+j,d+1,1,j?Oak:Beam);
                plant(X(a+j,d+1),Y(a+j,d+1),2.f,inn?PlantCornflower:PlantTulipsColorful,.07f,0,1u<<PlantFlagSway);
            }
        }
        if(!cottage && trade!=Grange) {
            static constexpr int signs[]={PlantInnSign,PlantShopSign,PlantSmithySign,PlantShopSign,
                                         PlantArmorShopSign,PlantWeavingmillSign,PlantShopSign,PlantIdentifierSign};
            plant(X(-4,d+2),Y(-4,d+2),4.3f,signs[trade],.09f,(-1-turn)*90);
            put(4,d+1,1,stone);put(4,d+1,2,Oak);light(X(4,d+1),Y(4,d+1),3);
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
                item(5,4-d,1,StaticObjectFurnace,3,3,3);
                item(4,2,1,StaticObjectAnvil,1,1,1);
                item(-5,-4,1,trade==Forge?StaticObjectCustomizationBench:StaticObjectWorkbench,1.8f,1.8f,1.2f);
            } else if(trade==Cloth) {
                item(5,2,1,StaticObjectLoom,2.2f,1.4f,2);
                item(-5,-5,1,StaticObjectSpinningWheel,1.8f,1.8f,2);
            } else {
                item(5,4-d,1,trade==Oven?StaticObjectCampfire:StaticObjectShelf1,2.2f,1.2f,2);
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

    // Keep rooted trees separate from street life. First mark out the
    // building, path and furniture footprints, then plant in the gaps.
    struct Sapling {int x,y,size;};
    mutable std::vector<Sapling> orchard;
    mutable std::vector<unsigned char> clearances=std::vector<unsigned char>(256*256);
    unsigned char &clearance(int x,int y)const {return clearances[(y+128)*256+x+128];}
    void tree(int x,int y,int size)const {orchard.push_back({x,y,size});}

    void grow(int x,int y,int size)const {
        const unsigned s=landHash(key^0x623cedu,x,y);
        const auto cover=country::profile(plan.floor).cover;
        const bool birch=s%5==0, pear=s%5==1, spreading=s%5==2;
        const int width=birch?2:spreading?5:3+int((s>>6)&1);
        const int high=std::clamp(size,6,14)+2+int((s>>9)%5)+(birch?4:pear?2:0);
        // Reject a trunk on a road, a doorstep, or a terrace edge.
        for(int i=-1;i<=1;++i)for(int j=-1;j<=1;++j) {
            if(!owns(x+i,y+j) || magnitude(x+i)<=9 || magnitude(y+j)<=9 ||
               clearance(x+i,y+j) || lift(x+i,y+j)!=lift(x,y))return;
        }

        static constexpr unsigned shades[]={0x278850,0x3d9b23,0x217943,0x529c31,0x326a29,0x449e4a};
        const unsigned green=shades[(s>>13)%6];
        const unsigned base=plan.floor==1?green:wash(leaf,green,cover==country::Amber ||
            cover==country::Blossom || cover==country::Fungus?0:2);
        const unsigned sun=cover==country::Snow?0xe2e9e5:wash(base,0xefeb7e,3);
        const unsigned lower=wash(base,0x183426,3);
        const unsigned rind=birch?0xdccba7:(s&1)?0x9b6844:0x825237;
        const unsigned fruit=(s&2)?0xe5a23f:0xab4531;
        const int root=lift(x,y);
        // Assemble the fork and offset leaf clusters locally. A column
        // is written from its highest course, so it only grows once.
        constexpr int side=21, reach=10, cap=32;
        std::vector<unsigned> wood(side*side*cap);
        auto cell=[&](int a,int b,int h)->unsigned & {
            return wood[(b+reach)*side*cap+(a+reach)*cap+h];
        };
        constexpr unsigned trunk=0x1000000u;
        auto limb=[&](int a,int b,int h) {
            cell(a,b,h)=trunk|(birch && (h%5==1)?0x685749:
                (landHash(s,a+2*h,b)&3)?rind:wash(rind,Beam,3));
        };
        auto clear=[&](int a,int b,int bottom) {
            const int u=x+a,v=y+b;
            return owns(u,v) && bottom+root-lift(u,v)>largest(4,int(clearance(u,v))-1);
        };
        // The crown of each terminal branch is a distinct stepped oval
        // with darker returns below and its own sun-facing cap.
        auto spray=[&](int u,int v,int z,int span,int depth,unsigned salt) {
            const int ry=largest(2,span-int(salt%2));
            for(int a=-span;a<=span;++a)for(int b=-ry;b<=ry;++b) {
                const int r=100*a*a/(span*span)+100*b*b/(ry*ry);
                const unsigned grain=landHash(salt,a,b);
                const int edge=102+int(grain%13);
                if(r>edge)continue;
                const int i=a+u,j=b+v;
                if(!clear(i,j,z-depth))continue;
                int height=0;
                while(height<depth && r+100*(height+1)*(height+1)/(depth*depth)<=edge)++height;
                for(int k=-height;k<=height;++k) {
                    auto &c=cell(i,j,z+k);
                    if(c)continue;
                    const int light=(k==height?6:k>=0?4:1)+int((grain>>5)%3);
                    const bool ripe=pear && k==-height && r>=40 && (grain>>16)%9==0;
                    c=ripe?fruit:light<4?wash(lower,base,2*light):wash(base,sun,light-3);
                }
            }
        };
        for(int h=1;h<=high;++h) {
            limb(0,0,h);
            if(size>=10 && !birch) {
                if(h<=high-4)limb(1,0,h);
                if(h<=high-6)limb(0,1,h);
                if(h<=high/3)limb(1,1,h);
            }
        }
        static constexpr int dx[]={1,1,0,-1,-1,-1,0,1},dy[]={0,1,1,1,0,-1,-1,-1};
        const int count=birch?3:spreading?6:4;
        for(int i=0;i<count;++i) {
            const unsigned r=landHash(s,i,91);
            const int d=(int((s>>21)&7)+i*3)%8;
            const int length=(birch?2:spreading?5:3)+int(r%2);
            const int start=largest(6,high-5+int((r>>4)%3));
            const int rise=2+int((r>>9)%3);
            int a=0,b=0,h=start;
            bool fits=true;
            for(int t=1;t<=length;++t)
                fits=fits && clear(dx[d]*t,dy[d]*t,start) && clear(dx[d]*t,dy[d]*(t-1),start);
            if(!fits)continue;
            for(int t=1;t<=length;++t) {
                if(dx[d]){a+=dx[d];limb(a,b,h);}
                if(dy[d]){b+=dy[d];limb(a,b,h);}
                while(h<start+rise*t/length)limb(a,b,++h);
            }
            spray(a,b,h,largest(2,width-1),birch?3:2+int((r>>16)%2),r);
        }
        spray(0,0,high,width,pear||birch?5:3,s);
        // An eave can cut straight through a branch tip. Discard leaf
        // islands that lost their connection to the trunk at that cut.
        constexpr unsigned attached=0x2000000u;
        std::vector<int> connected;
        auto visit=[&](int a,int b,int h) {
            if(magnitude(a)>reach || magnitude(b)>reach || h<=0 || h>=cap)return;
            auto &voxel=cell(a,b,h);
            if(!voxel || (voxel&attached))return;
            voxel|=attached;
            connected.push_back(int(&voxel-wood.data()));
        };
        visit(0,0,1);
        for(size_t i=0;i<connected.size();++i) {
            const int addr=connected[i],a=addr/cap%side-reach,b=addr/cap/side-reach,h=addr%cap;
            for(int d:{-1,1}) {
                visit(a+d,b,h);visit(a,b+d,h);visit(a,b,h+d);
            }
        }
        for(int a=-reach;a<=reach;++a)for(int b=-reach;b<=reach;++b) {
            const int u=x+a,v=y+b;
            if(!owns(u,v))continue;
            const bool bare=!clearance(u,v);
            for(int h=cap-1;h>0;--h) {
                const unsigned c=cell(a,b,h);
                if(!(c&attached))continue;
                block(u,v,root+h-lift(u,v),c&0xffffff,(c&trunk)?BlockTree:BlockLeaves);
            }
            const int rr=a*a+b*b;
            if(rr<4 || rr>21 || !bare)continue;
            const unsigned f=landHash(s,a,b);
            if(f%5==0)plant(u,v,1,f&1?PlantGrass2:PlantFlowers2,.075f,int(f%4)*90,
                                (1u<<PlantFlagNeedsSupport)|(1u<<PlantFlagSway));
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

    // A spring and its walking bridge sit clear of every shop approach.
    // This takes the same single saved cargo slot as a normal allotment.
    void spring(int x,int y)const {
        for(int a=-9;a<=9;++a)for(int b=-9;b<=9;++b) {
            const unsigned h=landHash(key,x+a,y+b);
            const int r=a*a+b*b+a*b/2+int(h%9);
            if(r>82)continue;
            if(magnitude(b)<=1 && magnitude(a)<=8) {
                block(x+a,y+b,0,Board);
                if(magnitude(b)==1 && a%4==0)block(x+a,y+b,1,Oak);
            } else if(r<=56) {
                block(x+a,y+b,0,0x5497a1,BlockWater);
                if(h%11==0)plant(x+a,y+b,1,PlantWaterLily01,.072f);
            } else {
                block(x+a,y+b,0,slab(a,b));
                if(h%4==0)plant(x+a,y+b,1,PlantReed,.11f,0,1u<<PlantFlagSway);
            }
        }
        prop(x+9,y+8,1,StaticObjectSack,1.4f,1.2f,1.3f,0);
        tree(x-6,y-7,8);
    }

    // On the maze floor each quarter gets a separate covered walk. Gaps
    // alternate from end to end so the entire route is walkable at grade.
    void arcade(int x,int y)const {
        const int sign=((x<0)==(y<0))?1:-1;
        for(int a=-10;a<=10;++a)for(int b=-10;b<=10;++b) {
            block(x+a,y+b,0,((a+15)/3+(b+15)/3)%2?stone:Sand,BlockRoad);
            const bool wall=(a+10)%5==0 && b*((a%10)?-sign:sign)<6;
            if(wall) {
                for(int z=7;z>=1;--z)block(x+a,y+b,z,b%4==0 || z==7?Beam:z==1?stone:z==5?cloth:plaster);
            }
            if(magnitude(b)<=5) {
                const int t=(a+10)%5;
                block(x+a,y+b,8+nearer(t,5-t),t?roof:Beam);
            }
        }
        light(x-2,y,6);
        prop(x+7,y-8,1,StaticObjectSack,1.4f,1.2f,1.3f,0);
    }
    void garden(int x,int y,unsigned salt)const {
        const auto relief=country::profile(plan.floor).relief;
        if(plan.floor==50)arcade(x,y);
        else if((relief==country::Braids || relief==country::Marsh || relief==country::Atoll ||
                 relief==country::Cascades) && (landHash(key,x,y)&1))spring(x,y);
        else crop(x,y,8+int(landHash(key,x,y)%3),salt);
    }

    void lay() {
        terrace();
        streets();
        for(int i=0;i<4;++i) {
            const int sx=(i&1)?1:-1,sy=(i&2)?1:-1;
            const int turn=sy>0?0:2;
            const auto main=parcel(plan,kind,i);
            house(main.x,main.y,main.turn,Trade(i));
            if(kind==2) {
                crop(46*sx,46*sy,5,71);
                tree(23*sx,46*sy,7+int((key>>i)&1));
                if(i==int(key%4))well(46*sx,23*sy);
                else tree(46*sx,23*sy,8);
                continue;
            }
            const auto stall=parcel(plan,kind,4+i),home=parcel(plan,kind,8+i);
            house(stall.x,stall.y,stall.turn,Trade(4+i));
            house(home.x,home.y,home.turn,Cottage);
            if(i==int((key>>4)%4)) {
                well(53*sx,52*sy);
                tree(62*sx,61*sy,8);
                tree(47*sx,62*sy,6);
            } else garden(54*sx,54*sy,43);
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
            garden(84*sx,54*sy,109);
            if(((key>>(i+20))&1u))house(25*sx,84*sy,sx>0?3:1,Cottage);
            else garden(25*sx,84*sy,161);
            // A fruiting grove and one or two outliers leave a different
            // clearing in each quarter. The heaviest crown marks its centre.
            const unsigned patch=landHash(key^0x87cd1u,sx,sy);
            const int ax=54+int(patch%30),ay=77+int((patch>>8)%13);
            tree(ax*sx,ay*sy,12+int((patch>>22)%3));
            for(int n=0;n<9;++n) {
                const unsigned h=landHash(patch,n,203);
                int u=ax+int(h%31)-15,v=ay+int((h>>8)%23)-11;
                if(n>=7) {u=46+int(h%47);v=72+int((h>>8)%21);}
                if(u>=44 && u<=94 && v>=71 && v<=94)
                    tree(u*sx,v*sy,6+int((h>>17)%6));
            }
        }
        // Try individual shade trees between houses. Clearances were
        // collected as each street, workshop and furnishing was laid.
        for(int i=0;i<4;++i) {
            const int sx=(i&1)?1:-1,sy=(i&2)?1:-1;
            for(int j=0;j<(kind==0?18:kind==1?10:4);++j) {
                const auto h=landHash(key^0xf11cbu,i,j);
                const int span=nearer(radius-17,58);
                tree((12+int(h%span))*sx,(12+int((h>>8)%span))*sy,7+int((h>>18)%5));
            }
        }
        for(const auto &t:orchard)grow(t.x,t.y,t.size);
    }
};
} // namespace hamlet_build

void hamlet(World &w,Zone &zone,const Plan &plan,int kind,int cx,int cy,int grade) {
    if(kind<0 || kind>2)return;
    hamlet_build::Village(w,zone,plan,kind,cx,cy,grade).lay();
}

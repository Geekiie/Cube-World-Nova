// Included by CavernRelief.h inside namespace cube::caverns, after
// undividedTownColumn(). The old cup under every ordinary town was one open
// hall: two rim roads, the camp and the stair landings sat on a single flat
// floor that a traveler took in at a glance. Each habitat now divides that
// hall into districts with its own kind of partition, passes, terraces and
// landmarks. Everything that older saves, actors, lamps, traps and roads
// depend on keeps its original columns. The layout is a pure function of the
// floor plan, so the client and dedicated server carve the same rock.
#define NOVA_CAVERN_DISTRICTS 1
namespace districts {
constexpr int minX=-52,maxX=52,minY=-42,maxY=44;
constexpr int cols=maxX-minX+1,rows=maxY-minY+1;
enum : unsigned char {Wall=1,Kept=2,Face=4,Dressed=8,Pass=16};
enum class Piece {None,Stalk,CapRust,CapOchre,CapViolet,Gill,Lamp,Shard,Glint,Rib,Root,Leaf,Plank,Stone};
struct Landmark {
    int x,y,ground,top,radius,stalk,kind;
    int lx,ly,lz; bool light;
};
struct Layout {
    unsigned seed=0; int theme=-1,form=-1; bool north=false,varied=false,valid=false;
    std::vector<signed char> lift;
    std::vector<unsigned char> flags;
    std::vector<Landmark> marks;
    static int cell(int x,int y) {return (y-minY)*cols+(x-minX);}
};
inline bool inside(int x,int y) {return x>=minX && x<=maxX && y>=minY && y<=maxY;}
inline int square(int a,int b) {return a*a+b*b;}
// Original fixtures, routes and service ground. Nothing here changes grade.
inline bool kept(const Plan &p,const mine_country::Country &land,int x,int y) {
    // The camp's wider approach is not reserved: the outpost itself, the
    // arrival landing and the roads between them are.
    if(std::abs(x)>50 || landing(x,y) || originalShaft(x,y) || station(x,y) || arena(x,y))return true;
    if(box(x,y,-49,36,9,7) || box(x,y,12,40,9,11) || box(x,y,22,42,8,7) || box(x,y,18,0,8,9))return true;
    if(rimDistance(x,y)<=3 || galleryWay(p,x,y)<=4)return true;
    for(int side=0;side<2;++side) {
        const auto lamp=chamberLamp(p.theme,side);
        if(box(x,y,fromWingX(p,lamp.u),lamp.v+p.offset/4,4,4))return true;
    }
    const auto &trap=cavern_traps::crossings[p.theme];
    if(std::abs(x-trap.x)<=trap.radiusX+3 && std::abs(y-trap.y)<=trap.radiusY+3)return true;
    for(const auto &s:mine_light::sockets[p.theme])if(std::abs(x-s.x)+std::abs(y-s.y)<=3)return true;
    if(basin_craft::pathDistance(p.seed,x,y)<=4)return true;
    for(int k=0;k<2;++k){const auto s=basin_craft::site(p.seed,k);if(square(x-s.x,y-s.y)<=11*11)return true;}
    constexpr int steps[][2]={{12,31},{-15,23},{-34,15},{-23,0}};
    for(const auto &s:steps)if(box(x,y,s[0],s[1],2,2))return true;
    for(const auto &m:land.mouths)if(box(x,y,m.x,land.worldY(m.y),5,5))return true;
    return mine_country::column(land,x,y).region!=mine_country::None;
}
// Canopies and lamps never hang over the camp, the stair heads or the trap.
inline bool openSky(const Plan &p,int x,int y) {
    if(landing(x,y) || originalShaft(x,y) || station(x,y) || refugeApproach(x,y) || arena(x,y))return false;
    if(box(x,y,12,40,9,11) || box(x,y,22,42,8,7) || box(x,y,18,0,9,10))return false;
    const auto &trap=cavern_traps::crossings[p.theme];
    if(std::abs(x-trap.x)<=trap.radiusX+3 && std::abs(y-trap.y)<=trap.radiusY+3)return false;
    for(const auto &s:mine_light::sockets[p.theme])if(std::abs(x-s.x)+std::abs(y-s.y)<=3)return false;
    return true;
}
struct Site {float x,y;int lift;};
struct Styling {int across,down;float thickness;int lifts[5];};
// Fault blades, rectilinear halls, curving root walls, grove rims and vault cells.
inline const Styling &styling(int theme) {
    static const Styling styles[6]={
        {5,4,3.4f,{-2,0,2,4,5}}, {6,4,2.4f,{-3,-2,0,0,2}}, {3,3,3.f,{0,0,0,0,0}},
        {5,3,4.4f,{0,2,3,5,6}},  {4,3,3.2f,{-2,0,1,3,4}},  {5,4,3.2f,{-4,-3,0,0,2}}};
    return styles[theme];
}
inline void transform(const Plan &p,float x,float y,float &u,float &v) {
    u=x;v=y;
    if(p.theme==0) {
        // The fault strikes at one of four angles. Distance along the strike
        // counts for less, so each district is a long blade of rock.
        constexpr float c[4]={.94f,.71f,.26f,-.57f},s[4]={.34f,.71f,.97f,.82f};
        const int k=int((p.seed>>7)&3u);
        u=(x*c[k]+y*s[k])*.42f;v=-x*s[k]+y*c[k];
    } else if(p.theme==3) {
        u=x+float(wave(int(y)*2+int(p.seed&31),23))*.55f;
        v=y+float(wave(int(x)*2+int((p.seed>>5)&31),29))*.55f;
    }
}
inline float metric(int theme,float dx,float dy) {
    if(theme==1)return std::max(std::abs(dx),std::abs(dy));
    if(theme==5)return (std::abs(dx)+std::abs(dy))*.74f;
    return std::sqrt(dx*dx+dy*dy);
}
struct Walk {const std::vector<Column> *bed;const std::vector<signed char> *lift;const std::vector<unsigned char> *flags;};
inline bool standing(const Walk &w,int i) {
    const auto &c=(*w.bed)[i];
    if(!c.open || ((*w.flags)[i]&Wall))return false;
    return c.roof-(c.ground+(*w.lift)[i])>=3;
}
inline void reach(const Walk &w,std::vector<unsigned char> &seen) {
    seen.assign(cols*rows,0);
    std::vector<int> queue;
    for(const auto &s:{std::array<int,2>{-49,36},std::array<int,2>{18,0},std::array<int,2>{49,-36}}) {
        const int i=Layout::cell(s[0],s[1]);
        if(standing(w,i) && !seen[i]){seen[i]=1;queue.push_back(i);}
    }
    for(std::size_t head=0;head<queue.size();++head) {
        const int i=queue[head],x=i%cols,y=i/cols;
        const auto &a=(*w.bed)[i];const int ga=a.ground+(*w.lift)[i];
        const int next[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
        for(const auto &d:next) {
            const int nx=x+d[0],ny=y+d[1];
            if(nx<0 || ny<0 || nx>=cols || ny>=rows)continue;
            const int j=ny*cols+nx;
            if(seen[j] || !standing(w,j))continue;
            const auto &b=(*w.bed)[j];const int gb=b.ground+(*w.lift)[j];
            if(gb-ga>2 || std::min(a.roof,b.roof)-std::max(ga,gb)<3)continue;
            seen[j]=1;queue.push_back(j);
        }
    }
}
inline void addMark(Layout &l,const std::vector<Column> &bed,const Plan &p,int x,int y,int radius,int stalk,int kind,int height) {
    if(!inside(x,y) || std::abs(x)>48)return;
    const int i=Layout::cell(x,y);
    if(l.flags[i]&(Wall|Kept) || !bed[i].open)return;
    const int ground=bed[i].ground+l.lift[i];
    if(bed[i].water>ground)return;
    int lowRoof=99;
    for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx) {
        if(square(dx,dy)>radius*radius)continue;
        if(!inside(x+dx,y+dy) || !openSky(p,x+dx,y+dy))return;
        const int j=Layout::cell(x+dx,y+dy);
        // A trunk or stalk keeps a walking margin from protected ground.
        if(square(dx,dy)<=(stalk+1)*(stalk+1) && (l.flags[j]&(Kept|Wall)))return;
        if(bed[j].open)lowRoof=std::min(lowRoof,bed[j].roof);
    }
    for(const auto &m:l.marks)if(square(m.x-x,m.y-y)<(m.radius+radius)*(m.radius+radius)*3/5)return;
    Landmark m{x,y,ground,0,radius,stalk,kind,x,y,0,false};
    switch(p.theme) {
    case 0: // Crystal spire: tip light at the last voxel of its lean.
        m.top=std::min(ground+height,lowRoof-2);
        if(m.top-ground<6)return;
        m.lx=x+(kind%3-1)*(m.top-ground-1)/6;m.lz=m.top-1;m.light=true;
        break;
    case 1: // A fallen wheel stands in its own pit. Hub light at its axle.
        m.top=ground+2*radius;
        if(m.top>=lowRoof-1)return;
        m.lz=ground+radius-1;m.light=true;
        break;
    case 3: // Root pillar to the roof, with a glowing seed band under its crown.
        m.top=lowRoof-4;
        if(m.top-ground<8)return;
        m.lx=x+4;m.lz=m.top;m.light=true;
        break;
    case 4: { // Giant cap. Only the lantern caps carry a true light.
        m.top=std::min(ground+height,lowRoof-5);
        if(m.top-ground<6)return;
        m.lx=x+stalk+1;m.lz=m.top;m.light=kind==2;
        break;}
    default: // A ledger stele with its reading lamp.
        m.top=std::min(ground+height,lowRoof-2);
        if(m.top-ground<5)return;
        m.lz=m.top-1;m.light=true;
        break;
    }
    l.marks.push_back(m);
}
inline void build(Layout &l,const Plan &p) {
    l.seed=p.seed;l.theme=p.theme;l.form=p.form;l.north=p.countryNorth;l.varied=p.varied;l.valid=true;
    const int n=cols*rows;
    l.lift.assign(n,0);l.flags.assign(n,0);l.marks.clear();
    if(p.theme==2)return;
    const auto &land=countryOf(p);
    std::vector<Column> bed(n);
    for(int y=minY;y<=maxY;++y)for(int x=minX;x<=maxX;++x) {
        const int i=Layout::cell(x,y);
        bed[i]=undividedTownColumn(p,x,y);
        if(!bed[i].open || kept(p,land,x,y))l.flags[i]|=Kept;
    }
    std::vector<unsigned char> before,after;
    const std::vector<signed char> flat(n,0);
    reach({&bed,&flat,&l.flags},before);
    // District seeds sit on a jittered lattice, so every floor has a few
    // chambers of comparable size and none of them owns the whole cup.
    const auto &style=styling(p.theme);
    std::vector<Site> sites;
    for(int j=0;j<style.down;++j)for(int i=0;i<style.across;++i) {
        const unsigned h=hash(p.seed^0x6d1f3a5u,i,j);
        const float sx=-48.f+96.f*(i+.5f)/style.across+float(int(h%15)-7);
        const float sy=-38.f+80.f*(j+.5f)/style.down+float(int((h>>4)%13)-6);
        float u,v;transform(p,sx,sy,u,v);
        sites.push_back({u,v,style.lifts[(h>>9)%5]});
    }
    const int count=int(sites.size());
    std::vector<unsigned char> nearest(n,0);
    std::vector<float> margin(n,99.f);
    for(int y=minY;y<=maxY;++y)for(int x=minX;x<=maxX;++x) {
        const int c=Layout::cell(x,y);
        float u,v;transform(p,float(x),float(y),u,v);
        int a=0,b=1;float da=1e9f,db=1e9f;
        for(int k=0;k<count;++k) {
            const float d=metric(p.theme,u-sites[k].x,v-sites[k].y);
            if(d<da){db=da;b=a;da=d;a=k;}
            else if(d<db){db=d;b=k;}
        }
        nearest[c]=static_cast<unsigned char>(a);margin[c]=db-da;
        if(l.flags[c]&Kept || db-da>=style.thickness)continue;
        const unsigned pair=hash(p.seed,std::min(a,b),std::max(a,b));
        // A few neighbours share one broad chamber instead of a wall.
        if(pair%7==0)continue;
        const float mx=(sites[a].x+sites[b].x)*.5f,my=(sites[a].y+sites[b].y)*.5f;
        float ex=sites[b].x-sites[a].x,ey=sites[b].y-sites[a].y;
        const float len=std::max(.01f,std::sqrt(ex*ex+ey*ey));ex/=len;ey/=len;
        const float shift=float(int((pair>>4)%15)-7);
        bool pass=std::hypot(u-(mx-ey*shift),v-(my+ex*shift))<=3.7f;
        // Alternate routes: some walls have a second, distant breach.
        if((pair>>9)%3==0) {
            const float other=shift+((pair>>12)&1?13.f:-13.f);
            pass|=std::hypot(u-(mx-ey*other),v-(my+ex*other))<=3.3f;
        }
        // The old machine halls are ruins. Their walls are broken in places.
        if(p.theme==1 && hash(p.seed,(x+64)/3,(y+64)/3)%7==0)pass=true;
        l.flags[c]|=pass?Pass:Wall;
    }
    // Reopen any protected place a new wall cut off from the stair, along the
    // shortest line through the new rock, then fill unreachable pockets.
    const std::vector<signed char> &level=l.lift;
    for(int round=0;round<16;++round) {
        reach({&bed,&level,&l.flags},after);
        int lost=-1;
        for(int i=0;i<n && lost<0;++i)
            if(before[i] && !after[i] && (l.flags[i]&Kept))lost=i;
        if(lost<0)break;
        std::vector<int> from(n,-2),queue;
        for(int i=0;i<n;++i)if(after[i]){from[i]=-1;queue.push_back(i);}
        int found=-1;
        for(std::size_t head=0;head<queue.size() && found<0;++head) {
            const int i=queue[head],x=i%cols,y=i/cols;
            const int next[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
            for(const auto &d:next) {
                const int nx=x+d[0],ny=y+d[1];
                if(nx<0 || ny<0 || nx>=cols || ny>=rows)continue;
                const int j=ny*cols+nx;
                if(from[j]!=-2 || !bed[j].open || bed[j].roof-bed[j].ground<3)continue;
                from[j]=i;queue.push_back(j);
                if(!(l.flags[j]&Wall) && before[j] && !after[j]){found=j;break;}
            }
        }
        if(found<0)break;
        for(int i=found;i>=0;i=from[i]) {
            const int x=i%cols,y=i/cols;
            for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx) {
                const int nx=x+dx,ny=y+dy;
                if(nx<0 || ny<0 || nx>=cols || ny>=rows)continue;
                auto &f=l.flags[ny*cols+nx];
                if(f&Wall)f=static_cast<unsigned char>((f&~Wall)|Pass);
            }
            if(from[i]==-1)break;
        }
    }
    reach({&bed,&level,&l.flags},after);
    for(int i=0;i<n;++i)
        if(before[i] && !after[i] && !(l.flags[i]&Kept))l.flags[i]|=Wall;
    // Terraces and hollows rise from each district's heart. Every step stays
    // within one block and meets protected ground at its original grade.
    std::vector<int> target(n,0);
    for(int i=0;i<n;++i) {
        if(l.flags[i]&(Kept|Wall) || !bed[i].open)continue;
        const float weight=std::clamp((margin[i]-style.thickness)/6.f,0.f,1.f);
        int t=int(std::lround(sites[nearest[i]].lift*weight));
        t=std::min(t,bed[i].roof-bed[i].ground-8);
        t=std::max(t,-7-bed[i].ground);
        target[i]=std::max(-7,std::min(7,t));
    }
    auto settle=[&](std::vector<int> &value,bool raise) {
        for(int pass=0;pass<4;++pass)for(int dir=0;dir<2;++dir)
            for(int k=0;k<n;++k) {
                const int i=dir?n-1-k:k,x=i%cols,y=i/cols;
                if(!value[i])continue;
                int v=value[i];
                const int next[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
                for(const auto &d:next) {
                    const int nx=x+d[0],ny=y+d[1];
                    int neighbour=0;
                    if(nx>=0 && ny>=0 && nx<cols && ny<rows) {
                        const int j=ny*cols+nx;
                        if(l.flags[j]&Wall)continue;
                        neighbour=value[j];
                    }
                    v=raise?std::min(v,neighbour+1):std::max(v,neighbour-1);
                }
                value[i]=v;
            }
    };
    std::vector<int> up(n,0),down(n,0);
    for(int round=0;round<6;++round) {
        for(int i=0;i<n;++i){up[i]=std::max(0,target[i]);down[i]=std::min(0,target[i]);}
        // Opposite slopes meet on level ground.
        for(int i=0;i<n;++i) {
            const int x=i%cols,y=i/cols;
            for(int d=0;d<4;++d) {
                const int nx=x+(d==0)-(d==1),ny=y+(d==2)-(d==3);
                if(nx<0 || ny<0 || nx>=cols || ny>=rows)continue;
                const int j=ny*cols+nx;
                if(target[i]*target[j]<0){up[i]=0;down[i]=0;}
            }
        }
        settle(up,true);settle(down,false);
        for(int i=0;i<n;++i)l.lift[i]=static_cast<signed char>(up[i]+down[i]);
        reach({&bed,&level,&l.flags},after);
        bool changed=false;
        for(int i=0;i<n;++i)if(before[i] && !after[i] && !(l.flags[i]&Wall) && target[i]){target[i]=0;changed=true;}
        if(!changed)break;
        if(round==5)std::fill(l.lift.begin(),l.lift.end(),0);
    }
    // Faces of the new rock. Low dressing stays out of every pass.
    for(int y=minY+1;y<maxY;++y)for(int x=minX+1;x<maxX;++x) {
        const int i=Layout::cell(x,y);
        if(l.flags[i]&(Wall|Kept) || !bed[i].open)continue;
        const bool face=(l.flags[i-1]|l.flags[i+1]|l.flags[i-cols]|l.flags[i+cols])&Wall;
        if(!face)continue;
        l.flags[i]|=Face;
        bool narrow=false;
        for(int dy=-2;dy<=2 && !narrow;++dy)for(int dx=-2;dx<=2;++dx)
            if(inside(x+dx,y+dy) && (l.flags[Layout::cell(x+dx,y+dy)]&(Pass|Kept))){narrow=true;break;}
        if(!narrow)l.flags[i]|=Dressed;
    }
    // One landmark near the heart of each district, and for the fungal
    // floors a whole forest of caps of different heights and colours.
    for(int k=0;k<count;++k) {
        const unsigned h=hash(p.seed,k,0x1a2d);
        int bestX=0,bestY=0;float best=-1.f;
        for(int y=minY+4;y<=maxY-4;y+=2)for(int x=minX+4;x<=maxX-4;x+=2) {
            const int i=Layout::cell(x,y);
            if(nearest[i]!=k || l.flags[i]&(Wall|Kept))continue;
            if(margin[i]>best){best=margin[i];bestX=x;bestY=y;}
        }
        if(best<5.f)continue;
        switch(p.theme) {
        case 0:addMark(l,bed,p,bestX,bestY,3,0,int(h%3),13+int(h>>4)%6);break;
        case 1:addMark(l,bed,p,bestX,bestY,5+int(h%2),0,int((h>>3)&3),0);break;
        case 3:addMark(l,bed,p,bestX,bestY,6,1,0,0);break;
        case 4:addMark(l,bed,p,bestX,bestY,8,1,int(h%3),16+int(h>>5)%3);break;
        default:addMark(l,bed,p,bestX,bestY,2,0,0,9+int(h>>4)%4);break;
        }
    }
    if(p.theme==4) {
        for(int y=minY+3;y<=maxY-3;y+=9)for(int x=minX+3;x<=maxX-3;x+=9) {
            const unsigned h=hash(p.seed^0x5c0ffu,x,y);
            if(h%4==0)continue;
            const int big=int(h>>3)%7;
            const int radius=big==0?7:big<3?5:big<5?4:3;
            addMark(l,bed,p,x+int((h>>8)%7)-3,y+int((h>>12)%7)-3,radius,radius>=5?1:0,int((h>>16)%3),
                    5+radius+int((h>>20)%4));
        }
    } else if(p.theme==0 || p.theme==3) {
        // Satellite shards and lesser roots along the district margins.
        for(int y=minY+5;y<=maxY-5;y+=13)for(int x=minX+5;x<=maxX-5;x+=13) {
            const unsigned h=hash(p.seed^0x77e1u,x,y);
            if(h%3)continue;
            if(p.theme==0)addMark(l,bed,p,x+int((h>>8)%5)-2,y+int((h>>12)%5)-2,2,0,int((h>>16)%3),7+int(h>>20)%5);
            else addMark(l,bed,p,x+int((h>>8)%5)-2,y+int((h>>12)%5)-2,4,1,0,0);
        }
    }
}
inline const Layout &layout(const Plan &p) {
    struct Cache {std::array<Layout,24> slot;int next=0,last=0;};
    thread_local Cache cache;
    auto same=[&](const Layout &l){
        // The varied (confluence) outline changes undividedTownColumn, so it is part of the key.
        return l.valid && l.seed==p.seed && l.theme==p.theme && l.form==p.form && l.north==p.countryNorth &&
               l.varied==p.varied;
    };
    if(same(cache.slot[cache.last]))return cache.slot[cache.last];
    for(int i=0;i<int(cache.slot.size());++i)if(same(cache.slot[i])){cache.last=i;return cache.slot[i];}
    const int i=cache.next;cache.next=(i+1)%int(cache.slot.size());
    build(cache.slot[i],p);
    cache.last=i;
    return cache.slot[i];
}
inline Piece capPiece(int kind) {return kind==0?Piece::CapRust:kind==1?Piece::CapOchre:Piece::CapViolet;}
inline Piece landmark(const Landmark &m,int theme,int x,int y,int h,int ground,int roof) {
    const int dx=x-m.x,dy=y-m.y,r2=square(dx,dy),R=m.radius;
    if(h<=ground || h>=roof)return Piece::None;
    switch(theme) {
    case 0: {
        const int height=m.top-m.ground,k=h-m.ground;
        if(k<1 || k>=height)return Piece::None;
        const int lean=(m.kind%3-1)*k/6,width=(R*(height-k)+height/2)/height;
        if(square(dx-lean,dy)>width*width+(width>0?1:0))return Piece::None;
        return k>=height-3?Piece::Lamp:Piece::Shard;
    }
    case 1: {
        const int hub=m.ground+R-1,a=(m.kind&1)?dy:dx,perp=(m.kind&1)?dx:dy,z=h-hub,q=a*a+z*z;
        if(h<=m.ground+1 && std::abs(a)<=2 && std::abs(perp)<=1)return Piece::Stone;
        if(std::abs(perp)>0)return Piece::None;
        if((m.kind&2) && a>0 && z>0)return Piece::None;
        if(!a && !z)return Piece::Lamp;
        if(q>=(R-1)*(R-1) && q<=R*R)return Piece::Rib;
        if(q>R*R && q<=(R+1)*(R+1) && ((a+z+64)&3)==0)return Piece::Rib;
        if(q<(R-1)*(R-1) && (a==0 || z==0))return Piece::Rib;
        return Piece::None;
    }
    case 3: {
        if(r2<=2)return Piece::Root;
        if(h<=m.ground+2 && r2<=8-(h-m.ground-1)*2)return Piece::Root;
        if(h<m.top)return Piece::None;
        if(h==m.top && r2<=R*R && ((dx+dy+64)&3)==0)return Piece::Lamp;
        if(r2<=R*R-(h-m.top)*2 && h<roof-0)return Piece::Leaf;
        return Piece::None;
    }
    case 4: {
        const int rs=m.stalk;
        if(r2<=rs*rs+(rs?1:0) && h<m.top)return Piece::Stalk;
        if(r2>R*R || h<=ground+3)return Piece::None;
        const int dome=(R*R-r2)*3/(R*R);
        const int bottom=m.top-(r2>=(R-1)*(R-1)?1:0);
        if(h<bottom || h>m.top+dome)return Piece::None;
        if(h==m.top && r2>=(rs+1)*(rs+1) && r2<(R-1)*(R-1))return m.kind==2?Piece::Lamp:Piece::Gill;
        return capPiece(m.kind);
    }
    default: {
        if(h<=m.ground+1 && std::abs(dx)<=2 && std::abs(dy)<=2)return Piece::Stone;
        if(std::abs(dx)<=1 && std::abs(dy)<=1 && h<=m.top-2)return Piece::Stone;
        if(!dx && !dy && h==m.top-1)return Piece::Lamp;
        if(!dx && !dy && h==m.top)return Piece::Stone;
        return Piece::None;
    }
    }
}
// Dressing on the faces of the new rock and the district landmarks.
inline Piece piece(const Layout &l,int x,int y,int h,int ground,int roof) {
    if(!inside(x,y))return Piece::None;
    const auto flags=l.flags[Layout::cell(x,y)];
    if(flags&Wall)return Piece::None;
    for(const auto &m:l.marks) {
        if(std::abs(x-m.x)>m.radius+1 || std::abs(y-m.y)>m.radius+1)continue;
        const auto part=landmark(m,l.theme,x,y,h,ground,roof);
        if(part!=Piece::None)return part;
    }
    if(!(flags&Face) || (flags&Kept))return Piece::None;
    const unsigned g=hash(l.seed,x,y);
    const int k=h-ground;
    switch(l.theme) {
    case 0:
        if((flags&Dressed) && g%3==0 && k>=1 && k<=1+int(g>>4)%4)return k==1+int(g>>4)%4?Piece::Glint:Piece::Shard;
        break;
    case 1:
        if(k==7 || ((flags&Dressed) && (x+2*y+128)%6==0 && k>=1 && h<roof))return Piece::Rib;
        if((flags&Dressed) && g%11==0 && k==1)return Piece::Stone;
        break;
    case 3:
        if(g%2 && h>=roof-1-int(g>>5)%6)return Piece::Root;
        if((flags&Dressed) && g%5==0 && k==1)return Piece::Root;
        break;
    case 4:
        if(g%4==0 && k==4+int(g>>4)%5 && ((flags&Dressed) || k>=6))return (g&64)?Piece::Glint:Piece::CapOchre;
        break;
    case 5:
        if((flags&Dressed) && ((x+y+128)&1)==0 && (k==3 || k==6))return Piece::Plank;
        if((flags&Dressed) && g%9==0 && k==4)return Piece::Glint;
        break;
    }
    return Piece::None;
}
} // namespace districts
namespace landscape { inline Column town(const Plan &p,int x,int y); }
inline Column townColumn(const Plan &p,int x,int y) {
    if(p.landscape)return landscape::town(p,x,y);
    auto c=undividedTownColumn(p,x,y);
    if(!c.open || p.theme==2 || !districts::inside(x,y))return c;
    const auto &quarter=districts::layout(p);
    const int i=districts::Layout::cell(x,y);
    if(quarter.flags[i]&districts::Wall)return {};
    c.ground+=quarter.lift[i];
    return c;
}

// Architectural sections are swept between the actual landings, in site
// space. The same working drawing is clipped independently by each sector.
// The wall, outside stair, cellar and adjoining roofs of a wing share
// their cornices and a common ground datum.

// A support over a junction cannot just be cut off at head height.
// Start a new springer on solid ground beside the intersecting aisle and
// carry its load across the opening. Work in district space throughout so
// the column and diagonal also meet when a sector cuts through the support.
static bool pierGround(const Plan &q,int x,int y) {
    if(max(abs(x),abs(y))>=341||q.protectedWalk(x,y))return false;
    const Trace a=q.map.read(x,y);
    return (a.edge>0||a.room)&&!scars(q.i,x,y);
}
void Plan::brace(int x,int y,int bottom,int top,int radius) {
    if(!contains(x,y,20)||max(abs(x),abs(y))>=342||fitting||top-bottom<5)return;
    const int grade=level(x,y);
    // Upper arcades stand on the roof of the lower storey.
    if(bottom>grade+28||top<grade+3)return;
    const RGB rock=glaze(p.rock,p.wall);
    const int width=min(radius,2);
    if(pierGround(*this,x,y)) {
        if(bottom>grade)box(x,y,grade-1,width,width,bottom-grade+1,rock);
        return;
    }
    const int head=grade+(hasBoss(i)&&court(x,y)?25:cameraPad(i,x,y)?15:12);
    if(top<head)return;
    const int joint=min(top,max(head+2,bottom));
    constexpr int compass[][2]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{-1,-1},{-1,1},{1,-1}};
    for(int d=2;d<=17;++d)for(const auto &dir:compass) {
        const int u=x+dir[0]*d,v=y+dir[1]*d;
        if(!pierGround(*this,u,v)||!pierGround(*this,u+dir[0],v+dir[1]))continue;
        const int foot=level(u,v)-1;
        if(foot>joint-2||foot<joint-82)continue;
        const int ledge=max(foot+1,joint-d/2);
        box(u,v,foot,width,width,joint-foot+1,rock);
        box(u,v,ledge,width+1,width+1,1,p.edge);
        box(u,v,joint,width+1,width+1,2,p.wall);
        beam(u,v,joint,x,y,joint,p.wall,1);
        if(d>=4)beam(u,v,ledge,x,y,joint,rock,1);
        return;
    }
}

// Roof mesh is computed from the plotted route's signed edge. Carry both
// eaves to a common datum, also where a Hall continues beyond the masonry
// at the end of the district. Leave alternating bays open to the landscape.
static void supportGallery(Plan &q) {
    for(const auto &line:q.map.strokes) {
        if(line.kind!=Hall)continue;
        const auto &a=line.start,&b=line.end;
        int dx=b.x-a.x,dy=b.y-a.y,n=max(abs(dx),abs(dy));
        if(!n||!q.contains((a.x+b.x)/2,(a.y+b.y)/2,n/2+line.r+8))continue;
        float inv=1.f/std::sqrt(float(sq(dx)+sq(dy)));
        for(int t=0;t<=n;++t) {
            const int x=a.x+int(std::lround(float(dx)*t/n));
            const int y=a.y+int(std::lround(float(dy)*t/n));
            if(!q.contains(x,y,line.r+9))continue;
            for(int s:{-1,1}) {
                const int u=x-int(std::lround(s*(line.r+1)*dy*inv));
                const int v=y+int(std::lround(s*(line.r+1)*dx*inv));
                const int f=max(abs(u),abs(v));
                if(f<=(q.i==11?48:74)||f>=342)continue;
                const Trace a1=q.map.read(u,v);
                if(a1.kind!=Hall||a1.edge>2||a1.edge< -2)continue;
                const int h=a1.h-q.site.z+17-a1.edge;
                const RGB rib=glaze(q.p.rock,q.p.wall);
                q.post(u,v,h-1,h+1,rib);
                const int j=t%13;
                if(j>1&&j<12&&t<n-1&&f<339)continue;
                if(!pierGround(q,u,v))continue;
                const int z=q.level(u,v);
                if(z>h)continue;
                q.post(u,v,z-2,h,q.p.wall);
                q.box(u,v,z-1,1,1,2,rib);
                q.box(u,v,h-2,1,1,2,q.p.edge);
                q.box(u,v,h,1,1,1,rib);
            }
        }
    }
}

struct LateWing {
    Plan &q;
    const Colors &p;
    explicit LateWing(Plan &plan):q(plan),p(plan.p) {}
    enum Section { Cells, Drain, Chantry, Stacks, Cloister, Walk, Rampart, Gutter, Balcony,
                   Timber, SnowRoof, Arcade, Loggia, Sump, Broken, Mortuary, Burrow };
    // Side returns and caps are allowed to overlap the next course. The
    // active floor and all apertures are cut by the full union of aisles.
    void run(Section kind,int w,int rise,std::initializer_list<Pad> path,int mask=3) {
        auto a=*path.begin();
        for(auto b:path) {
            if(a.x!=b.x || a.y!=b.y)segment(kind,w,rise,a,b,mask);
            a=b;
        }
    }
    void segment(Section kind,int w,int rise,Pad a,Pad b,int mask) {
        const int dx=b.x-a.x,dy=b.y-a.y;
        const int n=max(abs(dx),abs(dy));
        if(!n||!q.contains((a.x+b.x)/2,(a.y+b.y)/2,n/2+w+12))return;
        const float inv=1.f/std::sqrt(float(dx*dx+dy*dy));
        const bool framed=kind==Timber||kind==SnowRoof;
        const bool lined=kind==Cells||kind==Drain||kind==Sump||kind==Burrow;
        const bool coveredBay=framed||lined||kind==Stacks||kind==Chantry||kind==Mortuary||kind==Cloister;
        const bool masonry=kind==Rampart||kind==Gutter;
        const bool balustrade=kind==Balcony||kind==Walk;
        const bool airy=kind==Cloister||kind==Loggia||kind==Arcade;
        const RGB mould=glaze(p.edge,p.wall),stone=glaze(p.wall,p.rock),dark=glaze(p.rock,iron);
        const RGB cap=kind==SnowRoof?0xd2dded:framed?oak:kind==Burrow?0x555778:mould;
        const int bays=max(1,(n+7)/(lined?11:airy?17:14));
        for(int t=0;t<=n;++t) {
            // Sample at whole block intervals in the dominant axis.
            const int x=a.x+int(std::lround(float(dx)*t/n)),y=a.y+int(std::lround(float(dy)*t/n));
            if(!q.contains(x,y,w+8)||max(abs(x),abs(y))>=331)continue;
            const int z=q.level(x,y),bay=(t*bays*100/n)%100;
            const int cusp=abs(bay-50),arc=rise-2-cusp*cusp*min(8,rise/2)/2500;
            const bool rib=cusp>=43;
            auto uv=[&](int cross)->Pad {
                return {x+int(std::lround(-dy*cross*inv)),y+int(std::lround(dx*cross*inv))};
            };
            for(int side:{-1,1}) {
                if(!(mask&(side<0?1:2)))continue;
                const auto u=uv(w*side),v=uv((w+1)*side),r=uv((w-1)*side);
                if(max(abs(u.x),abs(u.y))>338)continue;
                int lo=min(z-2,q.level(u.x,u.y));
                if(balustrade||masonry) {
                    // Deep, buttressed wall faces with a coping and either
                    // pierced bottle balusters or heavy staggered merlons.
                    const int h=kind==Walk?1:kind==Gutter?0:2;
                    q.post(u.x,u.y,lo,z-1,stone);
                    q.dot(u.x,u.y,z,cap);
                    if(balustrade) {
                        if((t%3)==0||rib)q.post(u.x,u.y,z+1,z+h,rib?p.edge:stone);
                        q.dot(u.x,u.y,z+h+1,q.i==26?glaze(stone,cap):cap);
                    } else {
                        q.post(v.x,v.y,lo,z-3,dark);
                        q.dot(v.x,v.y,z-2,mould);
                        if(t%7<4&&kind!=Gutter) {
                            q.post(u.x,u.y,z+1,z+rise-1,p.wall);
                            q.dot(u.x,u.y,z+rise,mould);
                        }
                    }
                    if(rib) {
                        q.post(v.x,v.y,min(lo,q.level(v.x,v.y)),z+1,p.wall);
                        q.dot(v.x,v.y,z+2,cap);
                        if(balustrade)q.dot(u.x,u.y,z+h+2,cap);
                    }
                    continue;
                }
                int top=z+rise;
                if(kind==Broken) {
                    const int shear=int(grain((t+2)/5,a.y,side)%9);
                    top-=max(0,rise*(2*(t+side*3)-n)/n)+shear;
                    if(top<=z+1)continue;
                }
                q.post(u.x,u.y,lo,z,framed?timber:p.rock);
                if(rib) {
                    // At a crossing carve a single clear opening, leaving
                    // a continuous lintel instead of a dangling half-post.
                    if(!pierGround(q,u.x,u.y)&&!pierGround(q,v.x,v.y)) {
                        if(t==0||t==n||bay<8)q.brace(u.x,u.y,lo,top,1);
                        q.post(u.x,u.y,top-2,top+1,framed?timber:stone);
                        q.post(v.x,v.y,top-1,top+1,framed?oak:p.wall);
                        continue;
                    }
                    q.post(v.x,v.y,min(lo,q.level(v.x,v.y)),top+1,framed?timber:p.wall);
                    q.post(u.x,u.y,z,top,framed?oak:stone);
                    q.post(r.x,r.y,z-1,z+1,framed?timber:mould);
                    q.post(r.x,r.y,top-2,top,framed?oak:p.edge);
                    if(!framed)q.dot(v.x,v.y,top+2,mould);
                } else if(kind==Cells) {
                    q.dot(u.x,u.y,z+1,p.wall);
                    if(t%2==0&&(q.i!=11||sq(u.x-237)+sq(u.y+139)>sq(12)))q.post(u.x,u.y,z+2,z+arc,iron);
                    if(q.i!=11||sq(u.x-237)+sq(u.y+139)>sq(12))q.dot(u.x,u.y,z+5,glaze(iron,p.wall,1));
                    q.post(u.x,u.y,z+arc+1,top,stone);
                    q.post(v.x,v.y,z+arc,top-1,dark);
                } else if(kind==Stacks) {
                    // Individual bindings between load-bearing timber
                    // uprights. Shelf pitch and gilding vary per bay.
                    q.post(v.x,v.y,z,top,timber);
                    constexpr RGB books[]={0x8a5137,0x607369,0x953f3e,0x533d4f,0x92723d,0x644149,0x305064,0x765138,0x475c6b,0xa77e55,0x6c663a};
                    for(int k=1;k+3<rise;k+=4) {
                        auto g=grain(u.x,u.y,k);
                        q.dot(u.x,u.y,z+k,oak);
                        if(g%8==0)continue;
                        q.post(u.x,u.y,z+k+1,z+k+2+int(g%3!=0),books[(g/7)%11]);
                        if(g%4==1)q.dot(u.x,u.y,z+k+2,glaze(brass,p.edge));
                    }
                } else if(airy) {
                    q.post(u.x,u.y,z+arc,top,p.wall);
                    q.dot(r.x,r.y,z+arc,mould);
                    if(kind==Loggia) {
                        if(t%3==0)q.post(u.x,u.y,z,z+2,p.wall);
                        q.dot(u.x,u.y,z+3,p.edge);
                    }
                } else if(framed) {
                    const int brace=abs(50-bay)*rise/58;
                    if(cusp>23||kind==Timber)q.post(u.x,u.y,z+1,top,glaze(timber,oak));
                    else q.post(u.x,u.y,z+1,z+rise/3,timber);
                    q.post(r.x,r.y,z+brace,z+brace+1,timber);
                    if(cusp<=23)q.post(u.x,u.y,z+rise*3/4,top,oak);
                    q.dot(u.x,u.y,z+rise/3,oak);
                } else if(kind==Chantry||kind==Mortuary||kind==Broken) {
                    int sill=kind==Mortuary?2:4;
                    q.post(u.x,u.y,z,min(top,z+sill),stone);
                    q.post(u.x,u.y,z+arc,top,stone);
                    if(top>=z+arc&&cusp<=34) {
                        q.post(v.x,v.y,z+sill+1,z+arc-1,kind==Chantry?glaze(p.inlay,p.rock,2):dark);
                        if(cusp<5||cusp>29)q.post(u.x,u.y,z+sill+1,z+arc-1,iron);
                        if(arc>8)q.dot(u.x,u.y,z+(sill+arc)/2,glaze(iron,p.edge));
                        q.dot(u.x,u.y,z+arc,mould);
                    } else q.post(u.x,u.y,z+sill+1,top,stone);
                } else {
                    q.post(u.x,u.y,z,top,kind==Burrow?dark:stone);
                    if(kind==Drain||kind==Sump) {
                        q.post(r.x,r.y,z,z+1,kind==Sump?0x622b34:glaze(p.wall,0x49665c,2));
                        if(cusp<21)q.post(r.x,r.y,z+3,z+5,dark);
                    } else {
                        const int offset=int(grain(u.x/5,u.y/6)%9);
                        q.post(r.x,r.y,top-2-offset,top-1,glaze(0x3e4369,p.wall));
                    }
                }
                q.dot(u.x,u.y,top,cap);
                if(!framed&&kind!=Broken&&t%4==1&&rise>15)q.dot(v.x,v.y,top-1,p.wall);
            }
            if(coveredBay&&mask==3) {
                // The masonry has a curved inner soffit. Timbered bays
                // have a pitched roof with an overhanging snow course.
                for(int j=-w;j<=w;++j) {
                    Pad r=uv(j);
                    int centre=w-abs(j),crown=framed?centre:(w*w-j*j)/(2*w);
                    int h=z+rise+crown;
                    q.post(r.x,r.y,h-int(rib),h+1,rib?(framed?timber:mould):framed?slate:stone);
                    if(kind==SnowRoof)q.dot(r.x,r.y,h+2,0xe3eeff,BlockSnow);
                    if(framed&&!j)q.dot(r.x,r.y,h+3,oak);
                }
            }
        }
    }

    // A round wall of staggered ashlar courses with arrow slits. On a
    // ruin only the outward quadrant survives above the first landing.
    void shell(int x,int y,int r,int h,bool ruin,int axis=0) {
        if(!q.contains(x,y,r+5))return;
        const int z=q.level(x,y);
        for(int u=-r-1;u<=r+1;++u)for(int v=-r-1;v<=r+1;++v) {
            int d=sq(u)+sq(v);
            if(d<sq(r-2)||d>sq(r+1))continue;
            int a=x+u,b=y+v,base=min(z-2,q.level(a,b));
            bool buttress=abs(u)<2||abs(v)<2||abs(abs(u)-abs(v))<2;
            if(d>sq(r)&&!buttress)continue;
            int top=h;
            if(ruin)top-=max(0,h*(u*(axis?0:1)+v*axis+r)/(2*r)-int(grain(a/3,b/4)%5));
            q.post(a,b,base,z-1,p.rock);
            for(int k=0;k<top;k+=10) {
                int e=min(top,k+10);
                const bool slit=!buttress && min(abs(u),abs(v))==4 && k;
                if(!slit)q.post(a,b,z+k,z+e-1,buttress?p.wall:glaze(p.wall,p.rock));
                else q.post(a,b,z+k,z+min(e-1,k+2),p.wall);
                q.dot(a,b,z+e-1,glaze(p.wall,p.edge));
            }
            if(buttress) {
                q.post(a,b,z+top,z+top+2,p.wall);
                q.dot(a,b,z+top+3,p.edge);
            }
        }
    }

    // A wing that toppled with its windows still in place. The skew
    // acts on the whole elevation, including the sills and roof line.
    void tipped(int x,int y,int width,int rise,int lean,bool side=false) {
        if(!q.contains(x,y,width+abs(lean)+4))return;
        const int z=q.level(x,y);
        for(int t=-width;t<=width;++t) {
            const int m=abs((t+width)%12-6);
            int last=rise-abs(t)/2-int(grain(x+t/4,y)%5);
            int from=min(z,q.level(x+(side?0:t),y+(side?t:0)));
            q.post(x+(side?0:t),y+(side?t:0),from,z,p.rock);
            for(int k=0;k<=last;++k) {
                const int d=k*lean/rise;
                int a=x+(side?d:t),b=y+(side?t:d);
                int course=k%16;
                if(course>3&&course<14&&m<4&&course<14-m)continue;
                RGB hue=(m==6||course==2||course==14||k==last)?p.wall:glaze(p.rock,p.wall);
                if(course==3||course==15)hue=glaze(hue,p.edge);
                q.dot(a,b,z+k,hue);
                q.dot(a+int(side),b+int(!side),z+k,hue);
                if(m==6)q.dot(a-int(side),b-int(!side),z+k,p.edge);
            }
        }
    }

    // Creases divide ice or rock into hooked prisms. Use several
    // overlapping fans to form a bank, maintaining one exposed face.
    void fan(int x,int y,int w,int h,int lean,bool ice=false,bool side=false) {
        if(!q.contains(x,y,w+abs(lean)+9))return;
        for(int j=-w;j<=w;++j)for(int t=-3;t<=3;++t) {
            auto g=grain((j+w)/4,x,y);
            const int rise=h-abs(j)*h/(2*w)-abs(t)*2+int(g%10);
            const int dx=(side?t:j),dy=(side?j:t),z=q.level(x+dx,y+dy)-2;
            const int drift=lean+(int(g/8%5)-2);
            const RGB hue=ice?glaze(0x6b93b5,0xcdeaff,(g/3)%4):glaze(p.rock,p.wall,(g/17)%3);
            int old=0;
            for(int k=0;k<rise;k+=3) {
                int shift=drift*k/rise;
                int u=x+dx+(side?shift:0),v=y+dy+(side?0:shift);
                if(shift!=old)q.post(x+dx+(side?old:0),y+dy+(side?0:old),z+k-1,z+k,hue);
                old=shift;
                if(k+3>=rise&&ice)q.post(u,v,z+k,z+rise,0xd6eeff,BlockSnow);
                else q.post(u,v,z+k,z+k+2,hue);
            }
        }
    }
};

void Plan::lateMasonry() {
    using L=LateWing;
    L build(*this);
    supportGallery(*this);
    const Pad C=campPad(i),B=coffer(i),F=relic(i),A=outpost(i,0),
        N=npc(i,0),D=lever(i),S=shard(i);
    switch(i) {
    case 11: {
        // From the cold outdoor wall descend through the suspended
        // cells. The drain beyond the giant is only two people wide.
        build.run(L::Cloister,9,16,{C,{-271,238},{-259,206}});
        build.run(L::Cells,6,14,{{-259,206},{-292,174},{-291,138},{-253,137},A});
        build.run(L::Drain,5,13,{A,{-181,158},{-169,130},{-204,100}});
        build.run(L::Cells,7,16,{{-204,100},{-214,40},{-216,3},{-210,-45},{-164,-53},{-123,-72}});
        build.run(L::Walk,5,2,{{-216,3},{-163,1},{-131,2}});
        build.run(L::Walk,5,2,{{-134,33},{-123,-72}});
        build.run(L::Cells,6,14,{{-114,85},{-158,111},{-161,130},{-181,158}});
        build.run(L::Cells,7,17,{{-214,40},{-134,33},{-114,85},S});
        // A vaulted cross passage under the high cells. Split barrel
        // tunnels and a glimpse of the deep giant well from the bars.
        build.run(L::Drain,7,14,{{-23,15},{8,8},{38,24},{76,22},{100,39},{87,68}});
        build.run(L::Drain,5,13,{{137,95},{142,46},{164,44},{181,10}});
        build.run(L::Cells,6,16,{{64,-62},{76,-102},{101,-131},B});
        build.run(L::Cells,9,16,{B,N,{237,-139},{254,-121},D});
        build.run(L::Arcade,9,24,{{-23,15},{0,-3},{0,-48},{64,-62}},1);
        build.run(L::Balcony,5,3,{{181,10},{187,-51},N});
        // A cage lowering frame at each lip of the pit, joined by a
        // staggered double beam carrying the chain wheels.
        for(int k=0;k<3;++k) {
            int y=-85+27*k;
            for(int s:{-1,1}) {
                box(33*s,y,-9,2,3,54,p.rock);
                beam(33*s,y,27,18*s,y,43,timber,1);
                post(19*s,y,29+(k%2)*5,45,iron);
                if(k!=1)cages(19*s,y,22+k,1,true);
            }
            box(0,y,44,35,1,2,timber);
            box(0,y,46,35,0,1,iron);
        }
        // Light at the small, irregular arched exit after the barred run.
        build.run(L::Cloister,6,15,{{169,-226},{242,-191},{304,-220}});
        break;
    }
    case 12:
        build.run(L::Gutter,6,2,{C,{-228,-173},{-189,-127}});
        build.run(L::Broken,7,25,{{-228,-173},{-232,-123},{-218,-94},{-185,-85},{-165,-64}},1);
        build.shell(-162,-129,19,51,true,-1);
        build.run(L::Arcade,6,22,{{-189,-127},{-170,-110},{-144,-128},{-151,-160}});
        build.run(L::Balcony,6,2,{{-151,-160},B,{-85,-169}});
        build.run(L::Drain,6,13,{{-165,-64},{-172,-9},{-118,21}});
        build.run(L::Broken,6,19,{{-111,69},{-95,111},{-99,146},{-106,178}},1);
        build.run(L::Cloister,6,20,{{-21,177},{-31,141},{2,110},{56,109},{77,134},N});
        build.run(L::Arcade,6,20,{{77,134},{104,102},{132,103},{130,147}});
        build.run(L::Chantry,9,22,{{130,147},{150,67},{111,38}},1);
        build.run(L::Arcade,7,22,{{57,63},{44,21},{26,15},{19,48}});
        build.run(L::Walk,6,2,{{-111,69},{-49,52},{19,48}});
        // Two tapering stacks of chimney masonry crown the furnace.
        for(int s:{-1,1}) {
            int x=34*s;
            for(int k=0;k<4;++k) {
                disk(x,7,k*8,7-k,8,glaze(p.wall,p.rock),2);
                disk(x,7,k*8+7,8-k,1,glaze(p.wall,p.edge),2);
            }
            arch(x,5,0,8,16,false,s<0);
        }
        break;
    case 13:
        // Stone nave on the lower level. A broad stair divides into a
        // small colonnade, open statue court and the hoist walk above.
        build.run(L::Balcony,8,2,{{94,327},C,{87,244},{118,198},{125,133}});
        build.run(L::Arcade,6,19,{{87,244},{56,244},{38,213},{44,173},{87,166},{125,133}},1);
        build.run(L::Balcony,5,2,{{87,166},{72,127},{82,83},{76,38}});
        build.run(L::Mortuary,6,18,{{118,198},{132,177},{176,159}});
        build.run(L::Rampart,7,3,{{176,159},B,{194,86},{138,65}},1);
        build.run(L::Loggia,8,25,{{138,65},{76,38},{30,67}});
        build.run(L::Chantry,7,22,{{-8,53},{-28,39},{-23,11}},2);
        build.run(L::Chantry,7,22,{{30,67},{30,35},{25,9}},1);
        build.run(L::Cloister,6,18,{{2,-105},{-25,-125},{-31,-167},F});
        build.run(L::Gutter,6,1,{{-137,-190},{-176,-220},{-217,-211},{-247,-171}});
        build.run(L::Walk,9,2,{{2,-216},{-51,-254},{-32,-305}});
        // The main aisle has paired openings into the antechambers.
        for(int s:{-1,1}) {
            arch(24*s,31,2,7,19);
            arch(24*s,11,0,7,18);
            for(int n=0;n<4;++n) {
                int y=-20-n*15;
                screen(39*s,y,9,6,20,true,0xa25435);
                box(40*s,y-7,1,2,1,33,p.wall);
                box(40*s,y-7,28,3,2,2,p.edge);
            }
        }
        break;
    case 14:
        // Buttressed outer stair. A knight can follow the ruined walk
        // over the drakes, or drop to the store passage under their feet.
        build.run(L::Rampart,8,4,{C,{-108,274},{-86,221},{-141,196},A},1);
        build.run(L::Balcony,6,2,{C,{-13,287},{-21,250},{-54,228},{-86,221}});
        build.run(L::Chantry,7,22,{{-108,274},{-132,258},{-137,225},{-141,196}});
        build.run(L::Cloister,7,21,{{-207,157},{-188,115},{-171,84},{-198,76}});
        build.run(L::Drain,6,13,{{-174,23},{-149,-11},{-105,-7},{-91,20}});
        build.run(L::Timber,6,14,{{-174,23},{-140,15},{-91,20},{-59,43}});
        build.run(L::Rampart,7,3,{A,{-93,97},{-38,77}});
        build.run(L::Loggia,6,17,{{-93,97},{-74,132},{-41,142},{-7,141}});
        build.run(L::Timber,6,17,{{50,182},{57,145},{92,125},{127,143}});
        build.run(L::Chantry,7,25,{{118,74},{135,47},{112,16},{78,50}});
        build.run(L::Balcony,7,2,{{118,74},{78,50},{41,20},{0,2}});
        build.run(L::Rampart,6,3,{{19,-126},{44,-169},{80,-168},{113,-149}});
        build.run(L::Loggia,7,17,{{113,-149},F,{176,-233}},1);
        // Four bearing arches imply the pressure of the raised ward.
        for(int k=0;k<4;++k) {
            int x=-152+k*31,y=120-k*11;
            arch(x,y,8,14,19,true,k==0);
            box(x,y,37,2,16,2,p.wall);
        }
        break;
    case 15: {
        // The book ranges are backed by transverse windows. The wax
        // recess is cut out of the first range, below the timber return.
        build.run(L::Mortuary,9,25,{C,{71,277}});
        build.run(L::Stacks,7,20,{{71,277},{103,245},{99,198},{67,177},{33,174}});
        build.run(L::Cloister,6,18,{{34,230},{2,239},{-29,226},{-13,200}});
        build.run(L::Stacks,6,20,{{-88,191},{-52,166},{-17,167},{-13,200}});
        build.run(L::Stacks,6,23,{{-103,232},{-138,268},{-183,263},{-181,231}});
        build.run(L::Chantry,7,23,{F,{-217,124},{-177,101},{-123,135}},2);
        build.run(L::Balcony,5,2,{F,{-123,135},{-41,136}});
        build.run(L::Loggia,6,18,{{-87,98},{-119,76},{-111,45},{-76,67}});
        build.run(L::Gutter,6,2,{{105,128},{127,100},{173,107},{169,153}});
        build.run(L::Walk,6,2,{{218,117},{245,77},{238,32},B});
        build.run(L::Arcade,6,23,{{185,-36},{139,-28},{109,-62},{148,-99}});
        build.run(L::Balcony,7,2,{{148,-99},{90,-124},portal(i),D});
        // High ribbed windows in the princes' hall take their light
        // from the same warm sky visible over the last roof.
        for(int s:{-1,1})for(int k=0;k<4;++k) {
            int x=s*38,y=-78+k*17;
            screen(x,y,4,7,30,true,0xcabf94);
            box(x,y+8,1,1,1,39,p.rock);
            beam(x,y+8,37,x-15*s,y+8,49,p.edge,1);
        }
        break;
    }
    case 16:
        build.run(L::Loggia,7,21,{C,{273,-130},{252,-104},F});
        build.run(L::Balcony,6,2,{{241,-134},F,S,{116,-136}});
        build.run(L::Arcade,6,16,{{116,-136},{91,-116},{62,-129},{9,-188}},2);
        build.run(L::Broken,6,19,{{-53,-185},{-31,-147},{-61,-126},{-110,-146}},1);
        build.run(L::Cloister,6,16,{{184,-41},{152,-25},{115,-36},{75,2}});
        build.run(L::Walk,5,2,{{75,2},{62,62},{28,92}});
        build.run(L::Drain,6,14,{{-193,-42},{-216,-92},{-264,-69},{-244,0}});
        // The hoist has a counterweight side and a balcony open to the
        // whole lower orchard. No second lift marker is placed here.
        for(int s:{-1,1}) {
            int x=176+s*8;
            box(x,-104,-15,2,2,64,p.rock);
            post(x+s*3,-106,-11,46,timber);
            post(x-s*2,-107,-12,45,iron);
            box(x,-104,44,3,3,2,glaze(p.wall,p.edge));
        }
        box(176,-104,47,9,1,2,timber);
        break;
    case 17:
        build.fan(213,98,36,26,7);
        build.fan(133,91,37,20,6);
        build.fan(-166,250,31,31,-5);
        build.fan(-132,3,39,32,8);
        build.run(L::Broken,6,17,{{-95,157},{-112,207},{-158,234}},1);
        build.run(L::Mortuary,6,14,{{-149,63},{-169,35},{-137,13},{-113,28},{-98,66}});
        build.run(L::Walk,6,2,{{18,-133},{-18,-145},{-18,-171}});
        build.run(L::Mortuary,6,18,{{-63,-203},{-80,-232},{-55,-265},{-36,-240}});
        build.run(L::Arcade,8,24,{{-18,-171},{-63,-203},{-36,-240}},2);
        break;
    case 18:
        build.run(L::Balcony,6,2,{{148,263},{126,212},{73,206},{47,193}});
        build.run(L::Loggia,7,18,{{-33,137},{-79,160},{-123,159},{-99,116}});
        build.run(L::Arcade,7,23,{{123,141},{132,112},{157,95},{177,81}});
        build.run(L::Walk,6,2,{B,{213,21},{187,37},{144,31}});
        build.run(L::Gutter,6,1,{{111,56},{80,19},{59,-20}});
        build.run(L::Cloister,7,22,{{-115,-104},{-106,-142},A});
        build.run(L::Mortuary,8,18,{{-170,-131},{-191,-158},{-177,-202},{-116,-246}});
        build.shell(-117,-218,19,47,true,1);
        for(int s:{-1,1}) {
            int x=50+s*23;
            disk(x,190,5,17,39,p.wall,2);
            for(int k=0;k<3;++k)disk(x,190,33+k*6,18,2,k==2?p.edge:p.rock,2);
        }
        arch(50,190,24,9,18);
        break;
    case 19:
        build.run(L::Walk,6,2,{{6,246},{-29,202},{-75,193},{-109,209}});
        build.run(L::Arcade,6,20,{{-109,209},{-163,208},{-182,154},B},1);
        build.run(L::Cloister,7,21,{{-130,126},{-133,84},{-159,63},{-148,26}});
        build.run(L::Loggia,7,23,{{-111,39},{-43,78},{11,51}});
        build.run(L::Mortuary,6,18,{{79,76},{117,105},{158,95},{166,52},{163,-5}});
        build.run(L::Broken,6,17,{{142,-73},{161,-113},{163,-151},F},2);
        // A band of round arches at the lip of the bell gallery.
        // There is no wall between the clapper and the cloud field.
        build.run(L::Arcade,8,24,{{-47,265},{-109,209},{-130,126}},2);
        build.shell(-127,122,16,41,true,-1);
        break;
    case 20:
        // Exterior shell of a cindered sanctuary. The graves lead
        // through its side wound into open, wind-shaped ash.
        build.shell(-143,268,27,31,true,-1);
        build.run(L::Broken,7,20,{{-160,229},{-151,265},{-111,271},{-90,244}},2);
        build.tipped(-174,186,32,64,30,true);
        build.tipped(-203,209,18,81,57,true);
        build.tipped(96,217,31,37,-22);
        build.tipped(165,111,43,69,-41,true);
        build.tipped(-89,49,20,28,-16);
        build.tipped(97,-77,28,54,35,true);
        build.tipped(-131,-125,36,65,49,true);
        break;
    case 21: {
        // Northern cliff and the half-ruined MillGuard tower. Upper
        // landing turns into the tower, lower steps keep to the cliff.
        build.fan(255,130,41,39,6,true,true);
        build.fan(220,190,23,18,-4,true);
        build.fan(142,149,34,23,4,true);
        build.shell(172,52,13,48,true,-1);
        build.run(L::Walk,5,2,{F,{185,64},{172,44}});
        build.run(L::Broken,6,19,{{172,44},{139,46},{119,61},{92,67}},1);
        build.run(L::SnowRoof,6,15,{{-167,51},{-137,15}});
        build.run(L::Gutter,5,1,{{-137,15},{-112,22},{-66,51}});
        build.run(L::Gutter,5,1,{{-109,81},{-90,108},{-56,116},{-35,84}});
        build.run(L::SnowRoof,7,15,{{-66,51},{-35,84},{20,59}});
        build.run(L::Arcade,6,19,{{20,59},{57,56},{73,25},N});
        build.run(L::Stacks,8,16,{{-24,-22},{-62,-29}},2);
        build.fan(-136,-136,26,28,7,true,true);
        // Cold slate eaves rise from the lower alley to the attic
        // walkway, terminating in pairs of projecting dormers.
        for(int k=0;k<4;++k) {
            int x=-167+26*k,y=32+k*6,z=level(x,y);
            for(int u=-11;u<=11;++u) {
                int h=z+18-abs(u)/2;
                box(x+u,y,h,0,12,2,u%3?slate:iron);
                if((u+k)%4)box(x+u,y,h+2,0,12,1,0xdbe8f3,BlockSnow);
                if(abs(u)==10)box(x+u,y,z-2,0,11,h-z+3,glaze(timber,p.rock));
            }
            for(int s:{-1,1}) {
                box(x+7*s,y+6,z+13,1,3,5,timber);
                box(x+7*s,y+6,z+18,2,4,1,0xdceaff,BlockSnow);
            }
        }
        break;
    }
    case 22:
        // Hanging roots above the stream frame the ice cathedral.
        // Keep the central flower field open all the way to the stone.
        build.fan(224,15,62,63,14,true);
        build.fan(155,57,36,45,9,true,true);
        build.fan(7,149,31,48,-11,true,true);
        build.fan(-135,81,47,39,7,true,true);
        build.fan(-126,10,36,61,12,true,true);
        build.fan(-81,-86,53,45,8,true,true);
        build.fan(-14,-156,54,58,13,true);
        build.fan(78,-126,41,43,7,true);
        build.fan(149,-41,52,47,-12,true,true);
        build.fan(129,50,28,36,-5,true,true);
        for(int s:{-1,1}) {
            const int x=99*s,y=43;
            int h=level(x,y);
            beam(x,y,h-4,72*s,63,43,timber,2,BlockTree);
            beam(72*s,63,43,24*s,65,56,glaze(timber,iron),1,BlockTree);
            beam(24*s,65,56,0,58,49,timber,1,BlockTree);
            for(int k=0;k<6;++k) {
                int u=s*(28+5*k);
                beam(u,65,54-k,u-4*s,63,44-k*2,glaze(timber,p.rock),0,BlockTree);
            }
        }
        break;
    case 23:
        build.fan(-245,182,53,33,4,true,true);
        build.fan(-97,248,58,27,-6,true);
        build.fan(173,179,39,25,-8,true,true);
        build.run(L::Sump,7,14,{{162,37},{139,84},{116,93},{69,65}});
        build.run(L::Arcade,7,17,{{69,65},{4,121},{-47,129}},2);
        build.run(L::Sump,6,15,{{4,121},{-21,93},{-47,96},{-78,76}});
        build.run(L::Walk,6,2,{{-78,76},{-46,32},{3,43}});
        build.run(L::Chantry,7,22,{{90,-25},{118,-43},{115,-85},{81,-86}});
        build.run(L::SnowRoof,7,17,{{81,-86},N});
        build.run(L::Broken,7,16,{{-110,21},{-126,58},{-168,37},{-181,-20}},1);
        // A darker ambulatory at the base of the chapel. Wood then
        // stone behind the apse, the windows extending above the nave.
        for(int s:{-1,1}) {
            for(int k=0;k<4;++k) {
                int y=-75+16*k;
                screen(s*40,y,15,6,19,true,0x7c695a);
                box(s*39,y+7,-4,1,1,47,timber);
                box(s*39,y+7,14,2,2,2,brass);
            }
            beam(s*43,-96,36,0,-96,57,glaze(oak,p.wall),1);
        }
        break;
    case 24:
        // The nested walls run askew. In the upper library the fallen
        // frieze is at shoulder height. Lower down it becomes a ceiling.
        build.run(L::Walk,6,2,{{-160,200},{-187,164},{-210,168}});
        build.run(L::Broken,7,23,{{-210,168},{-215,140},{-174,119}},2);
        build.run(L::Arcade,6,19,{{-174,119},{-165,78},N},1);
        build.run(L::Gutter,6,1,{{-237,-47},{-258,-83},{-216,-117},{-170,-116},{-160,-75}});
        build.run(L::Stacks,7,19,{{-160,-75},{-135,-50},{-130,-22},{-95,-18},{-83,-54}});
        build.run(L::Broken,8,21,{{-54,57},{-18,82},{22,63},{45,20},{55,-17}},1);
        build.tipped(-223,223,31,43,24);
        build.tipped(-111,168,28,66,-37,true);
        build.tipped(-169,107,26,40,24);
        build.tipped(-189,43,23,46,24,true);
        build.tipped(-72,24,36,52,-32);
        build.tipped(54,14,24,42,-17,true);
        build.tipped(100,-101,37,61,34);
        build.tipped(146,-91,37,58,-31,true);
        build.tipped(223,-65,32,53,25);
        build.tipped(278,-110,28,36,29,true);
        break;
    case 25: {
        // A second mill has collapsed. The flue is a hollow crossing
        // on its side and a pair of broken spars sink into the flats.
        build.run(L::Timber,6,15,{{-252,-71},{-256,-21},{-255,18}});
        build.run(L::Broken,6,16,{{-209,-25},{-166,-34},{-142,-3},{-158,41}},2);
        build.shell(-154,-12,18,34,true,1);
        build.fan(-16,136,31,12,-6);
        build.fan(226,5,43,36,-6,false,true);
        for(int k=0;k<=49;++k) {
            int x=-130+k,y=75+k/2,z=level(x,y)+1;
            for(int v=-10;v<=10;++v) {
                int d=int(std::sqrt(float(100-v*v)));
                if(k>35 && v>42-k)continue;
                post(x,y+v,z+d,z+d+1,k%9?glaze(p.rock,timber):iron);
                if(abs(v)>=9)post(x,y+v,z-3,z+d,p.wall);
            }
        }
        beam(-99,88,6,-97,92,21,oak,1);
        beam(-97,92,21,-79,126,-11,glaze(oak,iron),1);
        beam(-97,92,21,-148,101,14,timber,1);
        for(int k=1;k<9;++k) {
            beam(-97,92+k,21,-143+k,101+k,12,oak);
            beam(-97+k,92,21,-79+k/2,117,-2,k%3?timber:oak);
        }
        break;
    }
    case 26: {
        build.run(L::Arcade,6,19,{C,{-269,233},{-248,185},{-210,171},{-188,207}},1);
        build.run(L::Walk,5,2,{{-188,207},{-174,183},{-100,172},{-68,169},{-59,190}});
        // Repeated headstone shelters just outside the exposed run. The
        // rear ledge is visible in the openings between the supports.
        for(int k=0;k<7;++k) {
            int x=-171+17*k,y=197-k*2,z=level(x,y+8);
            const int low=min(level(x,y),z-14);
            box(x,y,low,4,2,z+7-low,p.wall);
            box(x,y,z+5,5,2,2,p.edge);
            box(x,y,z+7,3,1,2,p.wall);
            box(x,y,z+9,2,1,1,glaze(p.wall,p.edge));
            box(x,y+2,z,2,0,5,glaze(p.rock,p.wall));
        }
        build.run(L::Loggia,7,24,{{-33,165},N,{49,149},B},1);
        build.run(L::Balcony,6,2,{{49,149},{66,117},{48,99},{12,64}});
        build.run(L::Arcade,7,22,{{-91,51},{-95,94},{-136,85},{-150,39},{-138,4}},2);
        build.run(L::Mortuary,6,18,{{-139,-72},{-169,-25},{-138,4}});
        build.run(L::Broken,8,23,{{15,-108},{49,-150},{108,-149},{161,-120},F},1);
        build.run(L::Arcade,7,29,{{192,43},{228,39},{251,4},{231,-39},F},2);
        build.run(L::Chantry,7,22,{{241,-138},{203,-155},{184,-188},{224,-222}});
        build.run(L::Walk,7,2,{{224,-222},{157,-268},{213,-317}});
        // Slender ribs support the leaning bridge over the drowned city.
        for(int j=0;j<=6;++j) {
            int x=43+j*16,y=-31-j*4,z=18-j*3;
            arch(x,y,z-32,9,18,true,j==5);
            if(j<6)beam(x,y,z-4,x+16,y-4,z-7,p.wall,2);
        }
        break;
    }
    case 27:
        build.run(L::Balcony,6,2,{{162,236},{134,205},{128,171},{87,164},{57,202}});
        build.run(L::Arcade,6,17,{{-19,218},{-38,177},{-75,154},npc(i,2)},2);
        build.run(L::Mortuary,6,14,{B,{-239,91},{-222,57},{-191,64}});
        build.run(L::Cloister,6,16,{{-191,64},A,{-106,63}});
        build.run(L::Broken,6,15,{{-106,63},{-113,30},{-75,17},{-55,39},{-37,61}},2);
        build.run(L::Walk,6,2,{N,{118,32},{146,66}});
        build.run(L::Chantry,7,25,{{-108,-148},{-151,-138},F});
        build.run(L::Arcade,7,29,{{-193,-259},{-219,-223},{-200,-185},F},1);
        build.run(L::Balcony,7,3,{{-193,-259},{-99,-266},{-76,-317}});
        // Leave the actual Nightfin crossing at (-32,12) clear. Its
        // eastern abutment gives way into the arched sanctuary windows.
        for(int k=0;k<4;++k) {
            int y=-79+k*18;
            screen(37,y,5,6,27,true,0xb8c9ae);
            box(37,y+7,-2,2,1,41,p.rock);
            beam(38,y+7,36,15,y+7,46,p.wall,1);
        }
        break;
    case 28:
        build.run(L::Mortuary,6,19,{{-273,111},{-241,139},{-198,126},{-187,88},{-224,99}});
        build.run(L::Cloister,6,15,{{-191,41},{-164,16},{-178,-10},{-217,-21}});
        build.run(L::Drain,6,14,{B,{-219,-91},{-247,-52},{-217,-21}});
        build.run(L::Burrow,7,16,{{-117,44},{-131,93},{-98,113},{-76,87}});
        build.run(L::Burrow,6,17,{{48,168},{63,208},{103,212},F});
        build.shell(-212,87,25,45,false);
        for(int s:{-1,1}) {
            build.fan(64*s,0,37,44,-8*s,false,true);
            build.fan(74*s,-103,43,56,-11*s,false,true);
            build.fan(37*s,-120,28,39,9);
        }
        // Narrow stalactites and the blue rim of the opening at the
        // back of the grotto remain high above the dragon's clearance.
        for(int x=-76;x<=76;++x) {
            int y=-92+abs(x/3)/3;
            box(x,y,68,0,3,11,0x343b58,BlockRock);
            if(abs(x)>64)post(x,y,min(0,level(x,y)),72,p.rock,BlockRock);
        }
        for(int j=-24;j<=24;++j) {
            int x=j*3,y=-92+abs(j)/3;
            int z=41+int(grain(j,71)%18);
            post(x,y,z,72,p.rock,BlockRock);
            post(x,y-1,z+6,77,0x404867,BlockRock);
            if(j%3==1)post(x,y+1,z+5,65,glaze(p.rock,0x597eb3),BlockRock);
        }
        break;
    case 29:
        build.run(L::Mortuary,7,20,{C,{-101,259},{-91,223},{-48,217},{-14,251}});
        build.run(L::Broken,8,22,{{-14,251},{5,216},{55,211}},2);
        build.tipped(-134,193,19,26,11);
        build.tipped(-161,123,26,19,-7,true);
        build.tipped(172,89,23,35,14,true);
        build.tipped(-115,-168,31,22,8);
        build.tipped(110,-155,22,16,-11);
        break;
    }
    #include "VigilLandLateCourts.inl"
}

#include "VigilLandLateDetails.inl"

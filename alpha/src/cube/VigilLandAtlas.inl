// Author the walking surface first. Eight-block fringe samples blend the
// sides into the surrounding contour, except when the floor is a hanging
// bridge or a rock tunnel. Only tiles near the authored lines survive.
enum Skin : unsigned char {
    Wild, Earth, Grave, Silt, Stone, Risers, Wall, Roof, Hall, Crypt, Span,
    Wood, Ash, Ruin, Root, Ice, Cloud, Snow
};
struct Knot {
    int x,y,h;
    Knot(int x_,int y_,int h_=0):x(x_),y(y_),h(h_){}
    Knot(Pad q,int z=0):x(q.x),y(q.y),h(z){}
};
struct Trace {
    short h=0;
    signed char edge=127;
    Skin kind=Wild;
    bool aisle=false; // union of protected paths, independent of the dominant surface
};
// A crossing with two independently reachable open-air surfaces.
bool causeway(int x,int y) {return abs(x+51)<=8&&y>=166&&y<=277;}
int estuary(int x) {return 239+(x+53)/5;}
bool riverbed(int x,int y) {return x>=-68&&x<=-34&&abs(y-estuary(x))<=8;}
struct Course {Knot start,end;int r;Skin kind;};
struct Chart {
    static constexpr int D=Reach*2, W=D/16;
    using Tile=std::array<Trace,256>;
    std::array<std::unique_ptr<Tile>,W*W> tile;
    std::vector<Course> strokes;
    std::vector<Pad> stops;
    void survey(int);
    void line(Skin kind,int w,std::initializer_list<Knot> track) {
        auto last=*track.begin();
        for(const auto &q:track) {
            if(q.x!=last.x || q.y!=last.y) strokes.push_back({last,q,w,kind});
            bool seen=false;
            for(auto a:stops)if(a.x==q.x&&a.y==q.y){seen=true;break;}
            if(!seen)stops.push_back({q.x,q.y});
            last=q;
        }
    }
    Trace read(int x,int y) const {
        x+=Reach;y+=Reach;
        if(unsigned(x)>=D||unsigned(y)>=D)return {};
        const auto &t=tile[(x>>4)+(y>>4)*W];
        return t?(*t)[(x&15)+16*(y&15)]:Trace{};
    }
    explicit Chart(int i) {
        survey(i);
        const int z=sites[i].z;
        std::vector<Trace> bed(D*D);
        auto at=[&](int x,int y)->Trace&{return bed[(y+Reach)*D+x+Reach];};
        for(auto c:strokes) {
            const int dx=c.end.x-c.start.x,dy=c.end.y-c.start.y;
            int m=c.r+10;
            int x0=max(-Reach,min(c.end.x,c.start.x)-m),x1=min(Reach-1,max(c.end.x,c.start.x)+m);
            int y0=max(-Reach,min(c.end.y,c.start.y)-m),y1=min(Reach-1,max(c.end.y,c.start.y)+m);
            const float inv=1.f/float(dx*dx+dy*dy);
            for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x) {
                int a=x-c.start.x,b=y-c.start.y;
                float t=clamp(float(dx*a+dy*b)*inv,0.f,1.f);
                float u=a-dx*t,v=b-dy*t,d=u*u+v*v;
                if(d>m*m)continue;
                int gap=int(std::sqrt(d)+.4f)-c.r;
                // The navigable centre stays continuous. Natural banks
                // lap into small coves instead of making straight strips.
                if(gap>=-2 && (c.kind==Silt||c.kind==Ice||c.kind==Grave||c.kind==Earth||
                    c.kind==Snow||c.kind==Ash||c.kind==Ruin)) {
                    const int inlet=int(grain((x+384)/7,(y+384)/8,i)%4);
                    gap-=inlet;
                }
                Trace &cell=at(x,y);
                if(d<=sq(min(c.r,i==1?3:4)))cell.aisle=true;
                if(cell.edge<=gap)continue;
                int first=z+c.start.h,last=z+c.end.h;
                cell={short(clamp(int(first+.5f+(last-first)*t),5,430)),static_cast<signed char>(gap),c.kind,cell.aisle};
            }
        }
        // Preserve flat service, respawn and pickup space. A local rise
        // uses a full step at most, even across an acute join between two
        // independently graded routes. The height envelope adds no road.
        auto flat=[&](Pad q,int r,int explicitZ=0) {
            Trace base=at(q.x,q.y);
            if(explicitZ)base.h=short(explicitZ);
            if(!base.h)base.h=short(z);
            if(base.kind==Wild)base.kind=Stone;
            for(int y=-r;y<=r;++y)for(int x=-r;x<=r;++x) {
                if(sq(x)+sq(y)>sq(r))continue;
                auto &v=at(q.x+x,q.y+y);
                v={base.h,static_cast<signed char>(min(-1,int(v.edge))),base.kind,true};
            }
        };
        // Round out the first pool before placing the watch and the
        // vault before seating the rat. The camera and lunge sweeps
        // use more of the bend than the ordinary four-block aisle.
        if(i==0) {
            flat({-220,285},17,z+13);
            flat({-210,279},12,z+13);
        }
        // Leave room behind a descending player. The second flight
        // meets the existing outer tread without a jump at either end.
        if(i==1)for(int y=72;y<=112;++y)for(int x=-15;x<=9;++x) {
            auto &v=at(x,y);
            if(v.edge>0||v.kind!=Risers)continue;
            int h=y<83?1+(9*(y-72)+5)/11:10+max(0,y-94);
            v.h=short(min(int(v.h)+int(y<=83),z+h));
            if(x>=-5&&x<=5&&y<=96)v.aisle=true;
        }
        if(i==4) {
            // The outside of the hairpin is a round shoulder, not the
            // uphill point of the next bank.
            for(int v=-11;v<=11;++v)for(int u=-11;u<=11;++u) {
                if(sq(u)+sq(v)>sq(11))continue;
                auto &a=at(-236+u,-196+v);
                if(a.edge>0)a={short(z+13),-1,Earth,true};
                else a.aisle=true;
            }
        }
        if(i==3)flat({-46,163},11,z-8);
        if(i==20) {
            flat({0,-18},18,z);
            flat({12,-9},18,z);
        }
        for(auto p:station::marks[i]) {
            if(!p.x&&!p.y)break;
            if(at(p.x,p.y).edge<=0)flat({p.x,p.y},4);
        }
        flat(campPad(i),10);
        if(i==0)flat({-238,320},8,z+9);
        if(i==1) {
            // The pitch of the normal follow camera places its boom
            // behind the keeper and the stock-room counter.
            flat({6,54},6,z);
            flat({19,-12},6,z);
        }
        if(i==18)flat({39,-48},7,z+8);
        for(int k=0;k<outposts(i);++k)flat(outpost(i,k),9);
        for(int k=0;k<7;++k) {
            auto q=npc(i,k);
            if(at(q.x,q.y).edge<=2)flat(q,i==12&&q.x==88?8:4);
        }
        // Shoulder rooms at the cell, the Carthus chest and the
        // mourner. Keep the cell's lamp just outside the new cut.
        if(i==2||i==7) {
            auto recess=[&](Pad q,int half) {
                auto base=at(q.x,q.y);
                for(int y=2;y<=16;++y)for(int k=-half;k<=half;++k) {
                    if(y>14&&abs(k)>half-(y-14))continue;
                    auto &a=at(q.x+k,q.y+y);
                    if(a.edge>0)a={base.h,-1,Crypt,true};
                    else a.aisle=true;
                }
            };
            recess(npc(i,0),i==2?2:3);
            if(i==7)recess(coffer(i),3);
        }
        if(Shards&bit(i))flat(shard(i),5);
        flat(coffer(i),5);flat(relic(i),5);
        if(i==6)for(int n=0;n<3;++n)flat(brazier(n),4);
        if(i==11||i==15||i==21||i==23)flat(lever(i),5);
        if(i==2||i==5||i==11||i==13||i==15||i==20||i==23||i==25)flat(portal(i),5);
        if(hasBoss(i))flat({0,-48},i==3?34:32,z);
        if(i==1)for(int k=0;k<4;++k)flat(throne(k),5,z);
        if(i==3)for(int y=-67;y<=-19;++y)for(int x=26;x<=64;++x) {
            if(stairwell(x,y)||outlet(x,y))at(x,y)={short(z),-2,Stone};
        }
        if(i==18)for(int x=34;x<=49;++x)for(int y=-51;y<=-45;++y)at(x,y)={short(z+8),-2,Stone};
        if(i==25)for(int x=-54;x<=54;++x) {
            int y=rootBranch(x);
            for(int j=y-3;j<=y+3;++j)at(x,j)={short(z+gallery(i,x,j)),-2,Root};
        }
        if(i==27)for(int y=-1;y<=33;++y)for(int x=-37;x<=-27;++x)at(x,y)={short(z),-4,Span};
        // A lower-bound clamp near the court and the join protects the
        // datum where a neighboring path descends into a sunken chamber.
        for(int y=-Reach;y<Reach;++y)for(int x=-Reach;x<Reach;++x) {
            auto &v=at(x,y);
            if(v.edge>0){v.h=2000;continue;}
            int rim=1000;
            // A high beginning may be close to a map edge without a
            // road. Only a real crossing should pull that beginning down.
            for(int road=0;road<Roads;++road) {
                const Link &l=links[road];
                if((l.a!=i&&l.b!=i)||warp(road))continue;
                auto &d=sites[i==l.a?l.b:l.a];
                int dx=d.col-sites[i].col,dy=d.row-sites[i].row;
                int side=abs((dx?y:x)-seam(road));
                rim=min(rim,max(0,345-x*dx-y*dy)+max(0,side-24));
            }
            if(hasBoss(i) && !(i==18&&x>=32)) {
                int dx=abs(x),dy=abs(y+48);
                int limit=max(0,int(std::sqrt(float(dx*dx+dy*dy)))-(i==3?34:32));
                rim=min(rim,limit);
            }
            v.h=short(clamp(int(v.h),z-rim,z+rim));
        }
        for(int pass=0;pass<=1;++pass) {
            const int d=pass?-1:1;
            for(int y=pass?D-1:0;unsigned(y)<D;y+=d)for(int x=pass?D-1:0;unsigned(x)<D;x+=d) {
                const int n=y*D+x;
                int h=bed[n].h;
                if(unsigned(x-d)<D)h=min(h,int(bed[n-d].h)+1);
                if(unsigned(y-d)<D)h=min(h,int(bed[n-D*d].h)+1);
                bed[n].h=short(h);
            }
        }
        if(i==9) {
            // Never grade the high bridge down to the water beneath.
            // Both ends meet the crown of their own approach.
            for(int y=166;y<=277;++y)for(int x=-68;x<=-34;++x) {
                if(causeway(x,y))
                    at(x,y)={short(z+(y<222)+(y<195)),static_cast<signed char>(abs(x+51)-8),Span,abs(x+51)<=6};
                else if(riverbed(x,y))at(x,y)={short(z-30),-3,Silt,true};
            }
        }
        for(int y=0;y<D;++y)for(int x=0;x<D;++x) {
            auto &v=bed[y*D+x];
            if(v.kind==Wild)continue;
            auto &t=tile[(x>>4)+(y>>4)*W];
            if(!t)t=std::make_unique<Tile>();
            (*t)[(x&15)+16*(y&15)]=v;
        }
    }
};
#include "VigilLandRoutes.inl"

const Chart &chart(int i) {
    // C++ local static guards synchronize parallel client and host zone
    // requests. A not-yet-visited district costs just the static pointers.
    switch(i) {
#define VIGIL_TERRAIN(n) case n:{static const Chart c(n);return c;}
        VIGIL_TERRAIN(0) VIGIL_TERRAIN(1) VIGIL_TERRAIN(2) VIGIL_TERRAIN(3)
        VIGIL_TERRAIN(4) VIGIL_TERRAIN(5) VIGIL_TERRAIN(6) VIGIL_TERRAIN(7)
        VIGIL_TERRAIN(8) VIGIL_TERRAIN(9) VIGIL_TERRAIN(10) VIGIL_TERRAIN(11)
        VIGIL_TERRAIN(12) VIGIL_TERRAIN(13) VIGIL_TERRAIN(14) VIGIL_TERRAIN(15)
        VIGIL_TERRAIN(16) VIGIL_TERRAIN(17) VIGIL_TERRAIN(18) VIGIL_TERRAIN(19)
        VIGIL_TERRAIN(20) VIGIL_TERRAIN(21) VIGIL_TERRAIN(22) VIGIL_TERRAIN(23)
        VIGIL_TERRAIN(24) VIGIL_TERRAIN(25) VIGIL_TERRAIN(26) VIGIL_TERRAIN(27)
        VIGIL_TERRAIN(28) VIGIL_TERRAIN(29)
#undef VIGIL_TERRAIN
        default:{static const Chart zero(0);return zero;}
    }
}
bool alley(int i,int x,int y) {return chart(i).read(x,y).edge<=0;}
bool covered(Skin kind){return kind==Hall||kind==Crypt;}
bool spans(Skin kind){return kind==Span || kind==Root || kind==Wood;}
bool cameraPad(int i,int x,int y) {
    auto beside=[&](Pad q,int dist=5){return abs(y-q.y)<=dist && abs(x-q.x)<=dist;};
    if(beside(campPad(i),13)||beside(coffer(i))||beside(relic(i)))return true;
    for(int n=0;n<outposts(i);++n)if(beside(outpost(i,n),12))return true;
    return (Shards&bit(i))&&beside(shard(i),11);
}
bool scars(int i,int x,int y) {
    if(i!=6 && i!=8 && i!=12 && i!=22 && i!=25)return false;
    if(court(x,y)||alley(i,x,y)||max(abs(x),abs(y))>321)return false;
    const int n=int(grain((x+384)/6,(y+384)/5,i)%7);
    auto patch=[&](int u,int v,int a,int b){
        // Inputs are bounded by 321. Use float before multiplying radii.
        return float(sq(x-u))/sq(a+n)+float(sq(y-v))/sq(b+n)<1.f;
    };
    switch(i) {
    case 6:return patch(-65,147,184,102)||patch(-89,7,159,105)||patch(136,51,92,145)||
                   patch(38,-69,76,41)||patch(-43,18,30,31);
    case 8:return patch(63,168,91,51)||patch(-105,81,65,26)||patch(29,16,38,20)||patch(-162,13,37,49);
    case 12:return patch(-45,109,164,87)||patch(137,67,61,74)||patch(-33,15,29,30);
    case 22:return patch(39,43,116,70)&&abs(y+(x-40)/4)%39<7||patch(-52,-50,23,31);
    case 25:return patch(-68,102,162,77)||patch(161,48,56,57)||patch(34,26,25,21);
    default:return false;
    }
}

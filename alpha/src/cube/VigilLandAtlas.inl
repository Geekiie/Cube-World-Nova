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
    bool room=false;  // room floor beyond the marked walks, can carry structural posts
};
// A crossing with two independently reachable open-air surfaces.
bool causeway(int x,int y) {return abs(x+51)<=8&&y>=166&&y<=277;}
int estuary(int x) {return 239+(x+53)/5;}
bool riverbed(int x,int y) {return x>=-68&&x<=-34&&abs(y-estuary(x))<=8;}
// Nested bowls, two stone flights, the dwarf's dais and the forge
// apron. The crown sits directly over the low central entrance. A field
// there reports the crest; the lower floor is a second physical surface.
bool shrinePass(int x,int y) {return abs(x+4)<=5&&y>=6&&y<=33;}
int shrineGrade(int x,int y) {
    const int dx=abs(x+4);
    if(dx<=6&&y>=6&&y<=33)return 14;
    if(dx<=6&&y>=34)return 0;
    if(dx<=5&&y>=-6&&y<=5)return 4;
    if(y<0) {
        int aisle=4+clamp((-y-26)/7,0,4);
        if(x==21&&y==-16)return 5;
        if(abs(x-21)<6&&abs(y+16)<6)return 4;
        if(x< -33)aisle=max(aisle,min(10,5+(-x-33)/3));
        if(x>36)aisle=max(aisle,min(8,5+(x-36)/6));
        if(y< -83&&x< -22)aisle=max(aisle,min(12,8+(-x-22)/6));
        return aisle;
    }
    int n=max(0,4-y/2);
    if(y<=33)n=max(n,min(14-max(0,dx-6),4+2*y));
    for(int k=0;k<5;++k) {
        if(k==3)continue;
        Pad seat=k==4?npc(1,5):throne(k);
        int rise=k==4?9:throneRise(k);
        int d=max(abs(x-seat.x),abs(y-seat.y));
        if(k==4&&!d)return 10;
        n=max(n,rise-max(0,d-3));
    }
    // The lowest court is broadest about the coiled sword. The two
    // opposing galleries rise above the retaining courses before meeting
    // the plinths. A walkway skirts the upper level behind the thrones.
    int rim=clamp((dx-16)/3,0,7);
    if(x< -29&&y>36)rim=min(rim,max(0,44-y));
    if(y>52)rim=min(rim,max(0,(75-y)/3));
    n=max(n,rim);
    if(y<29)n=max(n,min((29-y)/2,5+max(0,dx-27)/4));
    return n;
}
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
        // Rooms are floors in their own right. Only the authored
        // arcades inside them receive automatic prop clearance. Wide
        // plazas and entire castle courts no longer end at a road curb.
        auto chamber=[&](int x,int y,int w,int d,int cut,int dz,Skin kind) {
            for(int v=-d;v<=d;++v)for(int u=-w;u<=w;++u) {
                if(abs(u)+abs(v)>w+d-cut)continue;
                auto &t=at(x+u,y+v);
                if(t.edge<=0)continue;
                t={short(z+dz),-1,kind,false,true};
            }
        };
        if(i==2) {
            chamber(-210,287,27,20,12,51,Wall);
            chamber(-263,266,15,16,6,36,Risers);
            chamber(-286,195,15,21,9,14,Stone);
            chamber(-259,142,27,13,3,14,Crypt);
            chamber(-162,276,19,15,7,48,Wall);
            chamber(-90,299,24,18,9,33,Wall);
            chamber(-47,247,19,20,6,19,Wall);
            chamber(-138,221,19,18,7,34,Stone);
            chamber(-144,197,14,15,7,33,Wall);
            chamber(-149,103,10,12,2,-3,Crypt);
            chamber(-112,142,29,11,4,27,Stone);
            chamber(-87,148,12,20,5,27,Stone);
            chamber(-41,185,17,16,4,22,Wall);
            chamber(33,197,25,12,6,28,Roof);
            chamber(89,180,16,17,4,28,Roof);
            chamber(71,95,34,15,5,6,Stone);
            chamber(-18,83,31,28,13,1,Stone);
            chamber(-26,35,31,17,8,1,Stone);
            chamber(23,31,20,14,7,4,Stone);
            chamber(0,-43,32,39,16,0,Stone);
            chamber(0,-102,11,14,6,0,Stone);
            chamber(141,-57,23,25,6,40,Wall);
            chamber(198,-197,26,17,9,34,Wall);
            chamber(103,-198,18,17,7,36,Wall);
        }
        // Joined courts and the occupied rooms off the main ways.
        // Cut at the corners where a roof, tower or bank turns the room.
        if(i==3) {
            chamber(-197,226,21,14,5,13,Earth);
            chamber(-102,116,23,19,9,0,Earth);
            chamber(-154,51,23,14,5,-2,Grave);
            chamber(-211,-90,29,19,10,4,Grave);
            chamber(30,102,16,15,4,16,Wood);
            chamber(92,39,21,17,9,5,Stone);
            chamber(209,-15,24,20,10,20,Stone);
            chamber(216,-109,21,23,10,4,Stone);
        } else if(i==4) {
            chamber(-193,-104,17,22,7,18,Stone);
            chamber(-141,-19,12,16,5,15,Stone);
            chamber(-103,78,27,21,9,-1,Earth);
            chamber(-43,36,20,24,10,3,Ruin);
            chamber(50,39,22,15,9,5,Ruin);
            chamber(98,164,29,27,12,-1,Earth);
            chamber(210,34,13,17,3,3,Stone);
            chamber(209,167,48,32,17,-3,Silt);
        } else if(i==5) {
            chamber(-118,138,19,23,3,13,Stone);
            chamber(-216,160,29,18,8,32,Grave);
            chamber(-186,-25,16,22,8,61,Roof);
            chamber(184,-66,16,24,4,49,Stone);
            chamber(113,21,20,20,5,13,Stone);
            chamber(37,83,41,25,8,-7,Silt);
            chamber(-53,84,30,27,8,-6,Silt);
            chamber(-18,22,25,19,7,0,Stone);
        } else if(i==6) {
            chamber(-200,144,15,17,7,-2,Ruin);
            chamber(126,149,15,16,6,0,Ruin);
            chamber(-172,-89,16,14,8,0,Ruin);
            chamber(-276,58,11,14,5,-6,Stone);
            chamber(-48,95,16,18,7,3,Ruin);
            chamber(-36,-174,18,15,6,47,Stone);
            chamber(78,-36,16,19,4,0,Grave);
            chamber(4,8,21,23,7,0,Grave);
        } else if(i==7) {
            chamber(-218,-180,25,19,7,23,Stone);
            chamber(-141,-116,15,17,7,29,Stone);
            chamber(-214,-23,20,15,5,-6,Crypt);
            chamber(-143,35,13,13,4,-8,Crypt);
            chamber(-80,56,15,23,3,7,Crypt);
            chamber(-27,132,15,20,5,4,Crypt);
            chamber(131,162,25,21,8,-14,Crypt);
            chamber(182,195,18,14,4,-16,Crypt);
        } else if(i==8) {
            chamber(284,-132,21,23,9,19,Ruin);
            chamber(140,-85,34,18,8,4,Silt);
            chamber(254,15,21,13,6,3,Silt);
            chamber(99,174,24,17,4,4,Crypt);
            chamber(30,160,14,19,6,6,Crypt);
            chamber(-152,168,17,19,4,16,Crypt);
            chamber(-125,95,15,14,5,14,Crypt);
        } else if(i==9) {
            chamber(-86,121,22,17,7,4,Stone);
            chamber(-143,59,18,23,6,24,Stone);
            chamber(-201,-25,16,21,4,12,Stone);
            chamber(131,181,22,14,4,-21,Crypt);
            chamber(130,155,16,12,3,-13,Stone);
            chamber(148,60,16,19,7,8,Stone);
            chamber(142,-207,24,18,7,30,Stone);
        } else if(i==10) {
            chamber(112,286,21,16,10,0,Stone);
            chamber(-5,133,40,13,4,57,Stone);
            chamber(-130,56,23,24,5,46,Stone);
            chamber(-82,3,13,21,6,36,Stone);
            chamber(130,-6,14,14,4,14,Stone);
            chamber(-10,34,24,21,6,1,Stone);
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
            flat({-112,314},17,z+4);
            flat({-127,315},11,z+4);
        }
        // Leave room behind a descending player. The second flight
        // meets the existing outer tread without a jump at either end.
        if(i==1)for(int y=70;y<=133;++y)for(int x=-15;x<=9;++x) {
            auto &v=at(x,y);
            if(v.edge>0)continue;
            if(v.kind!=Risers&&(x< -10||x>2))continue;
            // Two flights separated by a real landing at the door. A
            // broad last tread also leaves room to see back down the nave.
            int h=y<=81?0:y<=99?16*(y-81)/18:y<=113?16:16+12*(y-113)/20;
            v.h=short(z+h);
            if(x>=-10&&x<=2)v.aisle=true;
        }
        if(i==1) {
            // Use the same one-block grade relaxation as all other
            // routes. The crest over the short cut is added afterwards.
            for(int y=-91;y<=69;++y)for(int x=-62;x<=64;++x) {
                auto &t=at(x,y);
                if(t.edge>0||gallery(i,x,y)>=0)continue;
                if(x< -56&&y>20)continue;
                t.h=short(z+shrineGrade(x,y));
            }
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
        if(i==3){flat({-46,163},11,z-8);flat({-231,-91},4,z+5);}
        if(i==4)flat({211,35},5,z+3);
        if(i==5)flat({-183,292},5,z+1);
        if(i==6){flat({-277,59},5,z-6);flat({-33,-182},4,z+47);}
        if(i==7)flat({-147,39},4,z-8);
        if(i==9)flat({145,184},4,z-21);
        if(i==10){flat({70,272},4,z+11);flat({-139,56},5,z+46);}
        // Cut a broad landing where a flight turns down under a vault.
        // Preserve the roll of the next stair by feathering its high
        // side out to the original grade. The low side is left alone.
        auto landing=[&](Pad a,Pad b,int h,int radius) {
            const int n=max(abs(b.x-a.x),abs(b.y-a.y));
            for(int j=0;j<=n;++j) {
                const int tx=a.x+(b.x-a.x)*j/n,ty=a.y+(b.y-a.y)*j/n;
                for(int u=-radius;u<=radius;++u)for(int v=-radius;v<=radius;++v) {
                    if(u*u+v*v>radius*radius)continue;
                    auto &c=at(tx+u,ty+v);
                    const int ceiling=z+h+max(0,j+abs(u)+abs(v)-n-1)/2;
                    if(c.edge>0)c={short(ceiling),-1,Stone,true};
                    else {
                        c.aisle=true;
                        if(c.h>ceiling)c.h=short(ceiling);
                    }
                }
            }
        };
        if(i==5)landing({-109,-6},{-115,3},26,3);
        if(i==6)landing({88,-131},{81,-139},14,4);
        if(i==7)landing({134,163},{130,174},-14,3);
        if(i==8)landing({149,-267},{141,-259},16,3);
        if(i==9) {
            landing({-51,3},{-62,1},0,3);
            landing({-203,-90},{-212,-85},10,3);
            landing({85,166},{75,172},-18,3);
        }
        if(i==10) {
            landing({0,31},{0,40},0,4);
            landing({83,296},{72,298},8,3);
            landing({70,45},{70,54},0,3);
        }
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
            flat({19,-12},6,z+4);
        }
        if(i==2) {
            flat({-90,136},8,z+27);
            flat({-106,139},8,z+27);
            flat({-18,80},5,z+1);
            flat(vordtDoor(),6,z);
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
        // Landings on the ascending steps need a flat perimeter, not
        // just one level centre. Lower the treads into the envelope of
        // the adjacent return before propagating the one-block grades.
        if(i==1)flat({-3,104},5,z+16);
        if(i==10)flat(relic(i),5,z+32);
        if(i==15)flat({-10,67},5,z+33);
        if(i==6)for(int n=0;n<3;++n)flat(brazier(n),4);
        if(i==11||i==15||i==21||i==23)flat(lever(i),5);
        if(i==2||i==5||i==11||i==13||i==15||i==20||i==23||i==25)flat(portal(i),5);
        if(hasBoss(i))flat({0,-48},i==3?34:32,z);
        if(i==1) {
            for(int k=0;k<4;++k)flat(throne(k),3,z+throneRise(k));
            flat(npc(1,4),5,z+4);
            flat(npc(1,5),3,z+9);
            flat({26,24},5,z+6);
            for(int y=-6;y<=5;++y)for(int x=-9;x<=1;++x)at(x,y)={short(z+4),-2,Stone,true};
        }
        if(i==5)flat({-98,314},5,z+4);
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
        if(i==1) {
            at(21,-16).h=short(z+5); // chair seats are native standing surfaces
            at(-17,28).h=short(z+10);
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

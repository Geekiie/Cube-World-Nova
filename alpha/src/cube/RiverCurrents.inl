// Add moving surface facets to the same depth-tested batch as Alpha's water reflections.
// Only loaded native water is sampled. One strip of a local survey is refreshed per frame.
namespace river {
using WaterTile=river_motion::Tile;
constexpr int WaterRadius=108,WaterSide=2*WaterRadius+1;
struct WaterSurvey {
    int x=0,y=0,row=0;
    std::vector<WaterTile> cells;
    std::vector<river_motion::Strip> strips,falls,openCrests,distantCrests;
    const WaterTile &at(int wx,int wy)const {
        static const WaterTile empty;
        const int i=wx-x,j=wy-y;
        return i>=0 && j>=0 && i<WaterSide && j<WaterSide && !cells.empty()?cells[j*WaterSide+i]:empty;
    }
};
inline void collectWater(World &world,int floor,WaterSurvey &s) {
    const int finish=std::min(WaterSide,s.row+5);
    for(int j=s.row;j<finish;++j)for(int i=0;i<WaterSide;++i) {
        const int x=s.x+i,y=s.y+j;WaterTile &cell=s.cells[j*WaterSide+i];cell={};
        const auto *z=world.zone(x/256,y/256);
        if(!z || !z->m_fields || x<0 || y<0)continue;
        const Field &field=z->m_fields[(y&255)*256+(x&255)];
        if(floor>=0) {
            if(!field.m_blocks || field.m_size<2)continue;
            const auto sample=town_depths::environmentAt(*z,floor,x,y);
            if(sample.water<-32000)continue;
            const int k=sample.water-field.m_baseZ;
            if(k<0 || k>=field.m_size || field.m_blocks[k].blockType()!=BlockWater ||
               (k+1<field.m_size && field.m_blocks[k+1].blockType()!=BlockAir))continue;
            cell.top=short(sample.water+1);cell.flowing=sample.flow!=0;
            cell.dx=static_cast<signed char>(std::lround(sample.currentX*32));
            cell.dy=static_cast<signed char>(std::lround(sample.currentY*32));
        } else {
            const int water=open_water::surface(&field);
            if (water!=open_water::Missing) {
                cell.top=short(water+1); cell.flowing=z->riverWater(x,y);
            }
        }
    }
    // Sample one or two rings of distant open water incrementally. Only a wholly wet footprint
    // is retained, so these two small crest facets never cross rocks, banks or unloaded zones.
    if (floor<0) {
        if (!s.row) s.distantCrests.clear();
        const int cx=s.x+WaterRadius,cy=s.y+WaterRadius;
        for(int row=s.row;row<finish && row<27;++row) {
            const int yy=(cy/17+row-13)*17;
            for(int col=-13;col<=13;++col) {
                const int xx=(cx/17+col)*17;
                const int reach=(std::max)(std::abs(xx-cx),std::abs(yy-cy));
                if(reach<=WaterRadius-3 || reach>220 || xx<2 || yy<2)continue;
                const auto *zone=world.zone(xx/256,yy/256);
                if(!zone || zone->riverWater(xx,yy) || open_water::surface(world.getField(xx,yy))!=0)continue;
                bool wet=true;
                for(int j=-2;j<=2 && wet;++j)for(int i=-2;i<=2;++i)
                    if(open_water::surface(world.getField(xx+i,yy+j))!=0) {wet=false;break;}
                if(wet)s.distantCrests.push_back({xx,yy,1,0,0,river_motion::phaseKey(xx,yy),0});
            }
        }
    }
    s.row=finish;
}
inline void prepareWater(WaterSurvey &s) {
    using river_motion::Absent;
    s.falls.clear();s.strips.clear();s.openCrests.clear();
    // Carry the fall's downstream sign back through a long level stretch. A bend
    // can turn through north without its ripples reversing half-way around.
    const int total=WaterSide*WaterSide;
    std::vector<short> outlet,source;
    if(std::any_of(s.cells.begin(),s.cells.end(),[](const WaterTile &c){return c.flowing && !c.dx && !c.dy;})){
        auto distances=[&](bool descending) {
            std::vector<short> cost(total,-1);std::vector<int> queue;
            for(int i=0;i<total;++i){
                const auto &at=s.cells[i];if(!at.flowing)continue;
                for(int d:{-1,1,-WaterSide,WaterSide}){
                    const int j=i+d;if(j<0 || j>=total || std::abs(i%WaterSide-j%WaterSide)>1)continue;
                    const auto &next=s.cells[j];
                    if(next.top!=Absent && (descending?next.top<at.top:next.top>at.top)){
                        cost[i]=0;queue.push_back(i);break;
                    }
                }
            }
            for(size_t k=0;k<queue.size();++k){
                const int i=queue[k];
                for(int d:{-1,1,-WaterSide,WaterSide}){
                    const int j=i+d;if(j<0 || j>=total || std::abs(i%WaterSide-j%WaterSide)>1 ||
                       !s.cells[j].flowing || s.cells[j].top!=s.cells[i].top || cost[j]>=0)continue;
                    cost[j]=short(cost[i]+1);queue.push_back(j);
                }
            }
            return cost;
        };
        outlet=distances(true);source=distances(false);
    }
    for(int y=s.y+1;y<s.y+WaterSide-1;++y)for(int x=s.x+1;x<s.x+WaterSide-1;++x) {
        const auto &tile=s.at(x,y);
        if(!tile.flowing) {
            if(tile.top!=Absent && x%7==0 && y%6==0)
                s.openCrests.push_back({x,y,tile.top,0,0,river_motion::phaseKey(x,y),0});
            continue;
        }
        const unsigned seed=river_motion::phaseKey(x,y);
        // Use the face actually exposed above the receiving pool. On long drops
        // each column has two descending bands while the neighboring columns dephase.
        for(const auto &d:{std::array<int,2>{1,0},{-1,0},{0,1},{0,-1}}){
            const auto &pool=s.at(x+d[0],y+d[1]);
            if(pool.top==Absent || tile.top-pool.top<2)continue;
            s.falls.push_back({x,y,tile.top,float(d[0]),float(d[1]),seed,tile.top-pool.top});
        }
        if(x%4!=0 || y%4!=0)continue;
        float dx=tile.dx,dy=tile.dy;
        if(dx==0 && dy==0) {
            // Across a level reach, infer its tangent from the wet banks. A lower
            // surveyed reach chooses the sign whenever one lies within 15 blocks.
            float xx=0.f,xy=0.f,yy=0.f;
            for(int b=-15;b<=15;b+=3)for(int a=-15;a<=15;a+=3){
                if(!a && !b)continue;
                const int top=s.at(x+a,y+b).top;if(top==Absent)continue;
                const float weight=1.f/(a*a+b*b);
                float grade=float(std::clamp(tile.top-top,-5,5));
                if(!outlet.empty() && top==tile.top){
                    int i=(y-s.y)*WaterSide+x-s.x,j=(y+b-s.y)*WaterSide+x+a-s.x;
                    if(outlet[i]>=0 && outlet[j]>=0)grade=.25f*(outlet[i]-outlet[j]);
                    else if(source[i]>=0 && source[j]>=0)grade=.25f*(source[j]-source[i]);
                }
                dx+=a*grade*weight;dy+=b*grade*weight;
                xx+=a*a*weight;xy+=a*b*weight;yy+=b*b*weight;
            }
            const float angle=.5f*std::atan2(2.f*xy,xx-yy);
            float tx=std::cos(angle),ty=std::sin(angle);
            if(dx*tx+dy*ty<0){tx=-tx;ty=-ty;}
            dx=tx;dy=ty;
        }
        const float length=std::hypot(dx,dy);
        if(length>.001f)s.strips.push_back({x,y,tile.top,dx/length,dy/length,seed,0});
    }
}
inline void drawCurrents(World &w,const plasma::Vector<3,Fixed> &eye,double ox,double oy,int floor,float daylight,
                         std::vector<StarVertex> &vertices) {
    if(!w.m_livingGeography || w.m_marketTerritories<7 || floor==-2)return;
    struct Cache {const World *world=nullptr;std::string name;int seed=0,floor=-8;unsigned next=0;bool scanning=false;WaterSurvey live,pending;};
    static Cache cache;
    const int x=int(eye[0]),y=int(eye[1]);
    const unsigned now=unsigned(w.getClock());
    auto scan=[&]{
        auto &s=cache.pending;
        s.x=(x/6)*6-WaterRadius;s.y=(y/6)*6-WaterRadius;s.row=0;s.cells.resize(WaterSide*WaterSide);
        cache.scanning=true;
    };
    if(cache.world!=&w || cache.seed!=w.m_generationSeed || cache.name!=w.getName() || cache.floor!=floor ||
       (!cache.live.cells.empty() && std::abs(cache.live.x+WaterRadius-x)+std::abs(cache.live.y+WaterRadius-y)>WaterRadius*2)){
        cache=Cache{};cache.world=&w;cache.name=w.getName();cache.seed=w.m_generationSeed;cache.floor=floor;scan();
    }
    if(!cache.scanning && (std::abs(cache.live.x+WaterRadius-x)>9 || std::abs(cache.live.y+WaterRadius-y)>9 ||
                           int(now-cache.next)>=0))scan();
    if(cache.scanning){
        collectWater(w,floor,cache.pending);
        if(cache.pending.row==WaterSide){prepareWater(cache.pending);std::swap(cache.live,cache.pending);cache.scanning=false;cache.next=now+2200u;}
    }
    const auto &s=cache.live;
    if(s.strips.empty() && s.falls.empty() && s.openCrests.empty() && s.distantCrests.empty())return;
    const double time=double(now)*.001;
    auto vertex=[&](double wx,double wy,double wz,D3DCOLOR color) {
        vertices.push_back({plasma::Vector<3,float>(float(wx+ox),float(wy+oy),float(wz)),color});
    };
    auto crests=[&](const std::vector<river_motion::Strip> &water,bool distant) {
        for(const auto &crest:water) {
            const float reach=float((std::max)(std::abs(crest.x-x),std::abs(crest.y-y)));
            const float horizon=distant?std::clamp((220.f-reach)/45.f,0.f,1.f):1.f;
            river_motion::swell(crest,time,[&](auto a,auto b,auto c,auto d,float fade) {
                const int alpha=int((18.f+13.f*daylight)*fade*horizon);
                if(alpha<2) return;
                const auto color=D3DCOLOR_ARGB(alpha,152,199,202);
                if(distant) {
                    for(auto p:{a,b,c,a,c,d})vertex(p.x,p.y,p.z,color);
                } else {
                    const shore::Point quad[4]={{a.x,a.y},{b.x,b.y},{c.x,c.y},{d.x,d.y}};
                    shore::patch(quad,[&](int xx,int yy){return s.at(xx,yy).top==crest.top;},
                        [&](auto aa,auto bb,auto cc){for(auto p:{aa,bb,cc})vertex(p.x,p.y,a.z,color);});
                }
            });
        }
    };
    crests(s.openCrests,false);
    crests(s.distantCrests,true);
    for(const auto &flow:s.strips) {
        river_motion::surface(flow,time,[&](auto a,auto b,auto c,auto d,float fade) {
            const int alpha=int((23.f+16.f*daylight)*fade);if(alpha<3)return;
            const D3DCOLOR color=D3DCOLOR_ARGB(alpha,155,205,210);
            const shore::Point face[4]={{a.x,a.y},{b.x,b.y},{c.x,c.y},{d.x,d.y}};
            shore::patch(face,[&](int xx,int yy){const auto &v=s.at(xx,yy);return v.top==flow.top;},
                [&](shore::Point aa,shore::Point bb,shore::Point cc){
                    for(auto p:{aa,bb,cc})vertex(p.x,p.y,a.z,color);
                });
        });
    }
    // Patch 697 (the player: "This falling water looks really bad"): a fall was two thin white ticks
    // on a bare dark face, at full brightness even by night. The face now carries a sheet of the
    // water's own blue from lip to pool, soft broad runs of lighter water sliding down it, and a
    // line of foam where it lands; all of it dims with the daylight.
    for(const auto &sheet:s.falls) {
        const double cx=-sheet.dy,cy=sheet.dx;
        // .56: clear of the water block's own side face, which flickered through the sheet from afar.
        const double fx=sheet.x+.5+.56*sheet.dx,fy=sheet.y+.5+.56*sheet.dy;
        const double top=sheet.top,foot=sheet.top-sheet.drop;
        const D3DCOLOR lip=D3DCOLOR_ARGB(int(92.f+78.f*daylight),int(58.f+40.f*daylight),int(118.f+62.f*daylight),int(168.f+62.f*daylight));
        const D3DCOLOR low=D3DCOLOR_ARGB(int(70.f+66.f*daylight),int(74.f+52.f*daylight),int(132.f+68.f*daylight),int(176.f+60.f*daylight));
        const double q[4][3]={{fx-.5*cx,fy-.5*cy,top},{fx+.5*cx,fy+.5*cy,top},{fx+.5*cx,fy+.5*cy,foot},{fx-.5*cx,fy-.5*cy,foot}};
        for(int i:{0,1,2,0,2,3})vertex(q[i][0],q[i][1],q[i][2],i<2?lip:low);
        river_motion::cascade(sheet,time,[&](auto a,auto b,auto c,auto d,float fade){
            const D3DCOLOR color=D3DCOLOR_ARGB(int((34.f+58.f*daylight)*fade),int(150.f+50.f*daylight),int(190.f+38.f*daylight),int(206.f+26.f*daylight));
            for(auto p:{a,b,c,a,c,d})vertex(p.x,p.y,p.z,color);
        });
        // Foam along the foot, breathing in and out a little way onto the pool.
        const float beat=river_motion::cycle(time,sheet.key,.9f);
        const double out=.22+.16*std::sin(beat*6.28318f),z=foot+.04;
        const D3DCOLOR foam=D3DCOLOR_ARGB(int(46.f+74.f*daylight),int(170.f+50.f*daylight),int(204.f+30.f*daylight),int(214.f+24.f*daylight));
        const D3DCOLOR thin=D3DCOLOR_ARGB(0,200,226,232);
        const double g[4][3]={{fx-.5*cx,fy-.5*cy,z},{fx+.5*cx,fy+.5*cy,z},
                              {fx+.5*cx+out*sheet.dx,fy+.5*cy+out*sheet.dy,z},{fx-.5*cx+out*sheet.dx,fy-.5*cy+out*sheet.dy,z}};
        for(int i:{0,1,2,0,2,3,2,1,0,3,2,0})vertex(g[i][0],g[i][1],g[i][2],i<2?foam:thin);
    }
}
}

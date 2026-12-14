// Revision 7 cart roads, laid out the way a road builder would (included by OrdinaryRoads.h
// inside namespace cube::roads, after contour()).
//
// Each end is the town gate that faces the road (roads::end -> organic::gateToward), then a
// 24-block apron and a 56-block stub straight out along that gate's own bearing.
//
// The route between two town gates is a least-cost path over the real wild surface on a
// 32-block lattice laid along the line between the gates. A step costs its length, more
// for its grade (gentle up to about 1:11, steeply more past it), for the cut or fill its
// middle would need, and a little for every change of heading. Towns, castles, ruins,
// portals and the Crown's walled city are refused; lakes and the sea are refused except
// as a bridge. A bridge is a straight jump of 2..8 lattice steps from bank to bank, over
// water or a dip at least 9 blocks below the deck, with a near-level deck; it costs more
// than ground, so roads use one where the alternative is a long climb down and out.
//
// The lattice path is then pulled straight wherever a straight line costs no more than the
// path it replaces (so flat ground gives long straight runs and bends stay where the land
// asked for them), its corners are rounded, and it is graded on the mean ground across
// the road at most 1:5.5. Bridge spans stay straight and their deck runs level-graded
// from abutment to abutment. Everything is a pure function of the two towns, the record
// layout and the ground sampler, evaluated in a fixed order, so client and host agree.
namespace engineer {
constexpr int Step=32;
constexpr float Water=2.f;
inline double square(double v) { return v*v; }
// Cost of a straight piece of road of horizontal length d climbing dz, ignoring turns.
inline double gradeCost(double d,double dz) {
    const double g=std::abs(dz)/(std::max)(d,1.);
    return d*(1.+3.*g+250.*square((std::max)(0.,g-.09)));
}
}

// wet(x,y): the column is a river or brook channel (the wild surface does not show them).
struct NoWater { bool operator()(int,int) const { return false; } };
// The route from gate A to gate B through their aprons and stubs, into r (whose ends and
// width are set). spur: a waterfront road whose far end lies by its own town; a town's keep
// shrinks clear of that end, and a failed search keeps a straight line, still graded.
template<class Record,class Height,class Wet> bool engineeredBetween(Route &r,const Point &gateA,const Point &apronA,const Point &stubA,
        const Point &gateB,const Point &apronB,const Point &stubB,bool minor,bool spur,Record record,Height height,Wet wet) {
    using namespace engineer;
    const double len=(std::max)(1.,length(stubA,stubB));
    const double ux=(stubB.x-stubA.x)/len,uy=(stubB.y-stubA.y)/len,nx=-uy,ny=ux;
    const int N=(std::max)(4,int(std::lround(len/Step)));
    const double si=len/N,sj=Step;
    const int J=std::clamp(int(std::ceil(len*.32/Step)),6,40);
    const int I0=-4,I1=N+4,Wd=2*J+1,Ht=I1-I0+1;

    // Places a road may not cross, gathered once for the whole corridor.
    struct Keep { double x,y,reach; bool square; };
    std::vector<Keep> keeps;
    {
        const double pad=(J+2)*sj+64;
        const double x0=(std::min)(stubA.x,stubB.x)-pad,x1=(std::max)(stubA.x,stubB.x)+pad;
        const double y0=(std::min)(stubA.y,stubB.y)-pad,y1=(std::max)(stubA.y,stubB.y)+pad;
        for(int i=int(std::floor(x0/2048));i<=int(std::floor(x1/2048));++i)
            for(int j=int(std::floor(y0/2048));j<=int(std::floor(y1/2048));++j) {
                auto *site=record(i,j);
                if(!site) continue;
                const double sx=int(site->center[0]),sy=int(site->center[1]);
                if(site->kind==Region::Record::SceneryCity) {
                    const auto plan=wollay::townPlan(site->seed,int(site->center[0]),int(site->center[1]),site->radius);
                    // An organic town's gates face its roads in any direction; keep a circle (its
                    // outline lies within extent-4), so a stub leaving a diagonal gate is clear.
                    if(plan.compact) keeps.push_back({double(plan.cx),double(plan.cy),double(plan.extent)+36,!wollay::organic::active(plan)});
                } else if(site->kind==Region::Record::SceneryCastle || site->kind==Region::Record::SceneryRuins ||
                          site->kind==Region::Record::SceneryPortal)
                    keeps.push_back({sx,sy,double(site->radius)+42,false});
            }
        if(spur) for(auto &k:keeps) {
            // The quay's own approach may lie closer to its town than a cart road would go.
            for(const Point *q:{&stubB,&apronB}) {
                const double dx=q->x-k.x,dy=q->y-k.y;
                const double apart=k.square?(std::max)(std::abs(dx),std::abs(dy)):std::hypot(dx,dy);
                if(apart<k.reach) k.reach=(std::max)(0.,apart-6.);
            }
        }
    }
    auto refused=[&](double x,double y) {
        for(const auto &k:keeps) {
            const double dx=x-k.x,dy=y-k.y;
            if(k.square ? (std::max)(std::abs(dx),std::abs(dy))<k.reach : dx*dx+dy*dy<k.reach*k.reach) return true;
        }
        return wollay::crownCivicGround(int(x),int(y));
    };
    // Half-lattice ground memo: (hi,hj) in [2*I0,2*I1] x [-2J,2J].
    const int HI=2*(Ht-1)+1,HJ=4*J+1;
    std::vector<float> memo(size_t(HI)*size_t(HJ),std::numeric_limits<float>::quiet_NaN());
    std::vector<unsigned char> refusedMemo(size_t(HI)*size_t(HJ),0);
    auto world=[&](double hi,double hj,double &x,double &y) {
        x=stubA.x+ux*hi*si*.5+nx*hj*sj*.5;
        y=stubA.y+uy*hi*si*.5+ny*hj*sj*.5;
    };
    auto inHalf=[&](int hi,int hj){ return hi>=2*I0 && hi<=2*I1 && hj>=-2*J && hj<=2*J; };
    auto ground=[&](int hi,int hj)->float {
        if(!inHalf(hi,hj)) return -1e4f;
        float &m=memo[size_t(hi-2*I0)*size_t(HJ)+size_t(hj+2*J)];
        if(m!=m) {
            double x,y;world(hi,hj,x,y);
            const int ix=int(std::floor(x)),iy=int(std::floor(y));
            m=wet(ix,iy)?Water-1.f:float(height(ix,iy));
        }
        return m;
    };
    auto closed=[&](int hi,int hj)->bool {
        if(!inHalf(hi,hj)) return true;
        unsigned char &m=refusedMemo[size_t(hi-2*I0)*size_t(HJ)+size_t(hj+2*J)];
        if(!m) { double x,y;world(hi,hj,x,y);m=refused(x,y)?2:1; }
        return m==2;
    };

    static constexpr int dirs[16][2]={{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1},
                                      {2,1},{1,2},{-1,2},{-2,1},{-2,-1},{-1,-2},{1,-2},{2,-1}};
    const int count=Ht*Wd;
    auto index=[&](int i,int j){ return (i-I0)*Wd+(j+J); };
    std::vector<double> cost(size_t(count),1e300);
    std::vector<int> parent(size_t(count),-1);
    std::vector<signed char> heading(size_t(count),-1);
    std::vector<unsigned char> span(size_t(count),0),done(size_t(count),0);
    using Entry=std::pair<double,int>;
    std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> open;
    auto guess=[&](int i,int j){ return std::hypot((N-i)*si,j*sj); };
    const int start=index(0,0),goal=index(N,0);
    cost[size_t(start)]=0;open.push({guess(0,0),start});
    int expanded=0;bool found=false;
    while(!open.empty()) {
        const auto top=open.top();open.pop();
        const int at=top.second;
        if(done[size_t(at)]) continue;
        done[size_t(at)]=1;
        if(at==goal){found=true;break;}
        if(++expanded>60000) break;
        const int i=at/Wd+I0,j=at%Wd-J;
        const float hA=ground(2*i,2*j);
        const int was=heading[size_t(at)];
        auto relax=[&](int bi,int bj,double step,int dir,unsigned char bridge) {
            const int to=index(bi,bj);
            if(done[size_t(to)]) return;
            double turn=0;
            if(was>=0) {
                const double ax=dirs[was][0]*si,ay=dirs[was][1]*sj,bx=dirs[dir][0]*si,by=dirs[dir][1]*sj;
                const double c=(ax*bx+ay*by)/(std::hypot(ax,ay)*std::hypot(bx,by));
                turn=13.*(1.-c);
            }
            const double total=cost[size_t(at)]+step+turn;
            if(total<cost[size_t(to)]) {
                cost[size_t(to)]=total;parent[size_t(to)]=at;heading[size_t(to)]=static_cast<signed char>(dir);span[size_t(to)]=bridge;
                open.push({total+guess(bi,bj),to});
            }
        };
        for(int d=0;d<16;++d) {
            const int bi=i+dirs[d][0],bj=j+dirs[d][1];
            if(bi<I0 || bi>I1 || bj<-J || bj>J) continue;
            if(closed(2*bi,2*bj)) continue;
            const float hB=ground(2*bi,2*bj);
            if(hB<Water) continue;
            const int mi=2*i+dirs[d][0],mj=2*j+dirs[d][1];
            if(closed(mi,mj)) continue;
            const float hM=ground(mi,mj);
            const double dist=std::hypot(dirs[d][0]*si,dirs[d][1]*sj);
            double step=gradeCost(dist*.5,hM-hA)+gradeCost(dist*.5,hB-hM);
            step+=dist*.04*std::abs(hM-(hA+hB)*.5);
            if(hM<Water) { if(d>=8) continue; step+=95; } // a short plank span over a stream
            relax(bi,bj,step,d,0);
        }
        // Bridges: straight from bank to bank, tried only where the ground falls away.
        for(int d=0;d<8;++d) {
            const int di=dirs[d][0],dj=dirs[d][1];
            if(i+di<I0 || i+di>I1 || j+dj<-J || j+dj>J) continue;
            const float hN=ground(2*(i+di),2*(j+dj));
            if(!(hN<Water || hN<hA-5.f)) continue;
            const double unitLen=std::hypot(di*si,dj*sj);
            for(int k=2;k<=8;++k) {
                const int bi=i+k*di,bj=j+k*dj;
                if(bi<I0 || bi>I1 || bj<-J || bj>J) break;
                if(closed(2*bi,2*bj)) break;
                const float hB=ground(2*bi,2*bj);
                if(hB<Water || hB<hA-5.f) continue; // still over the water or the dip
                const double L=k*unitLen;
                if(std::abs(hB-hA)/L>.10) break;
                bool ok=true,wet=false;double deep=0,shallow=1e9;
                for(int m=1;m<2*k;++m) {
                    const int pi=2*i+m*di,pj=2*j+m*dj;
                    if(closed(pi,pj)){ok=false;break;}
                    const double line=hA+(hB-hA)*m/(2.*k);
                    const float h=ground(pi,pj);
                    if(h>line+1.5){ok=false;break;}
                    deep=(std::max)(deep,line-h);
                    // 2.2.9: the least clearance under the line, with the line's own sag
                    // (BridgeDeck.h) taken off at each sample, sets how far a rope deck may hang.
                    // 2.2.17: over a river the rope deck keeps three blocks above the water instead
                    // of hanging level; 2.2.17b: it hangs in one catenary (bridge::ropeShape).
                    const double shape=bridge::ropeShape(int(std::lround(L)),L*m/(2.*k));
                    const double under=h<Water?double(Water):double(h);
                    shallow=(std::min)(shallow,(line-under-3.)/(std::max)(.05,shape));
                    if(h<Water) wet=true;
                }
                if(ok && (wet || deep>=9.)) {
                    // 2.2.17b: a chasm (kind 3) and a big crossing (2) hang rope bridges where a
                    // short, low one (1) keeps its town's trestle (BridgeDeck.h spanStyle).
                    const int kind=(deep>=24. || L>=150.)?bridge::ChasmSpan:(deep>=14. || L>=96.)?bridge::BigSpan:bridge::ShortSpan;
                    relax(bi,bj,L*(wet?3.35:1.9)+(wet?78.:28.),d,bridge::packSpan(kind,int(std::floor(shallow*.6))));
                }
                break;
            }
        }
    }
    if(!found && !spur) return false;

    // The lattice path, start to goal, with the bridge flag of the step INTO each node.
    struct Node { double i,j; unsigned char span; };
    std::vector<Node> pulled;
    if(!found) pulled={Node{0.,0.,0},Node{double(N),0.,0}};
    else {
    std::vector<Node> path;
    for(int at=goal;at>=0;at=parent[size_t(at)]) {
        path.push_back({double(at/Wd+I0),double(at%Wd-J),span[size_t(at)]});
        if(at==start) break;
    }
    std::reverse(path.begin(),path.end());

    // Cost of a straight run in lattice coordinates, sampled every ~16 blocks on the half lattice.
    auto lineCost=[&](const Node &p,const Node &q)->double {
        const double dx=(q.i-p.i)*si,dy=(q.j-p.j)*sj,d=std::hypot(dx,dy);
        const int pieces=(std::max)(1,int(std::ceil(d/16.)));
        double total=0,prevH=ground(int(std::lround(2*p.i)),int(std::lround(2*p.j)));
        int wet=0;
        for(int s=1;s<=pieces;++s) {
            const double t=double(s)/pieces;
            const int hi=int(std::lround(2*(p.i+(q.i-p.i)*t))),hj=int(std::lround(2*(p.j+(q.j-p.j)*t)));
            if(closed(hi,hj)) return 1e300;
            const float h=ground(hi,hj);
            // A stream may pass under a short plank span; wider water needs a real bridge.
            wet=h<Water?wet+1:0;
            if(wet>=2) return 1e300;
            if(h<Water) total+=95;
            total+=gradeCost(d/pieces,h-prevH);
            prevH=h;
        }
        return total;
    };
    // Pull the path straight where that costs no more (bridges stay where they are).
    pulled.push_back(path.front());
    for(size_t k=0;k+1<path.size();) {
        size_t limit=k+1;
        while(limit+1<path.size() && !path[limit+1].span && limit<k+6 && !path[k+1].span) ++limit;
        size_t pick=k+1;
        if(!path[k+1].span) {
            double along=0;
            std::vector<double> prefix{0};
            for(size_t m=k+1;m<=limit;++m){along+=lineCost(path[m-1],path[m]);prefix.push_back(along);}
            for(size_t m=limit;m>k+1;--m)
                if(lineCost(path[k],path[m])<=prefix[m-k]*1.008+.5){pick=m;break;}
        }
        pulled.push_back(path[pick]);
        k=pick;
    }
    }

    // World polyline; round the corners of each ground run (two Chaikin passes).
    struct Mark { double x,y; unsigned char span; };
    std::vector<Mark> line;
    for(const auto &n:pulled) {
        double x,y;world(2*n.i,2*n.j,x,y);
        line.push_back({x,y,n.span});
    }
    // On long straight runs try two shallow arcs and favor the gentler,
    // dry side. Leave the original path alone on steep terrain or at a
    // bridge, and keep the surveyed gates and abutments fixed.
    if(!spur) {
        std::vector<Mark> bent{line.front()};
        for(size_t k=1;k<line.size();++k) {
            const auto &a=line[k-1],&b=line[k];
            const double dx=b.x-a.x,dy=b.y-a.y,d=std::hypot(dx,dy);
            if(d>=122. && !a.span && !b.span && (k+1==line.size() || !line[k+1].span)) {
                const unsigned key=wollay::landHash(unsigned(r.a.nameSeed)^unsigned(r.b.nameSeed),int(a.x),int(a.y));
                const double offset=(.048+.024*double((key>>8)&255)/255.)*d;
                auto node=[&](double t,double shift) {
                    const double c=4.*t*(1.-t);
                    return Mark{a.x+dx*t-shift*dy/d*c,a.y+dy*t+shift*dx/d*c,0};
                };
                auto effort=[&](double shift) {
                    const int count=int(std::ceil(d/10.));
                    double prior=height(int(a.x),int(a.y)),cost=0;
                    for(int i=1;i<=count;++i) {
                        auto q=node(double(i)/count,shift);
                        if(refused(q.x,q.y) || wet(int(q.x),int(q.y)))return 1e12;
                        const double z=height(int(q.x),int(q.y));
                        if(z<Water || std::abs(z-prior)>3.)return 1e12;
                        cost+=gradeCost(d/count,z-prior);prior=z;
                    }
                    return cost;
                };
                const double side=(key&1)?offset:-offset;
                const double straight=effort(0.),left=effort(side),right=effort(-side);
                if((std::min)(left,right)<(std::min)(1e11,straight*1.05)) {
                    const double shift=left<=right?side:-side;
                    for(int i=1;i<=3;++i)bent.push_back(node(.25*i,shift));
                }
            }
            bent.push_back(b);
        }
        line.swap(bent);
    }
    // The aprons are the fixed ends, so the turn out of each gate stub is rounded too.
    line.insert(line.begin(),Mark{apronA.x,apronA.y,0});
    line.push_back({apronB.x,apronB.y,0});
    for(int pass=0;pass<2;++pass) {
        std::vector<Mark> next{line.front()};
        for(size_t k=1;k<line.size();++k) {
            const auto &p=line[k-1],&q=line[k];
            if(q.span) { next.push_back(q); continue; }
            const bool keepP=(k==1) || line[k-1].span;           // run start (or a bridge's far abutment)
            const bool keepQ=(k+1==line.size()) || line[k+1].span; // run end (or a bridge's near abutment)
            if(keepP && keepQ) { next.push_back(q); continue; }
            if(!keepP) next.push_back({p.x*.75+q.x*.25,p.y*.75+q.y*.25,0});
            if(!keepQ) next.push_back({p.x*.25+q.x*.75,p.y*.25+q.y*.75,0});
            else next.push_back(q);
        }
        line.swap(next);
    }

    // Assemble with the gate stubs, densified to <=12 blocks. points[k].span marks the
    // segment from point k to k+1 as a bridge.
    // Main roads between two walled towns are wider; village lanes narrower (and their
    // middle thins to a footpath below).
    r.points.clear();
    auto push=[&](double x,double y,double z,unsigned char s) {
        Point p;p.x=x;p.y=y;p.z=z;p.span=0;
        if(!r.points.empty()) r.points.back().span=s;
        r.points.push_back(p);
    };
    push(gateA.x,gateA.y,gateA.z,0);
    push(apronA.x,apronA.y,apronA.z,0);
    for(size_t k=1;k<line.size();++k) {
        const auto &p=line[k-1],&q=line[k];
        const double d=std::hypot(q.x-p.x,q.y-p.y);
        // 2.2.222f (the player: "some rope bridges don't sag at all even if they're going over a large
        // gap"): a surveyed span runs from lattice node to lattice node, often well back from the
        // edge of its gap. The bridge is built over the part that really hangs (BridgeDeck.h hang)
        // with the sag the ground under that part leaves; the rest of the span is road on its bank.
        double from=0,to=d;
        unsigned char hung=q.span;
        if(q.span && d>=1.) {
            const double vx=(q.x-p.x)/d,vy=(q.y-p.y)/d;
            const auto part=bridge::hang(d,double(Water),[&](double s) {
                const int ix=int(std::floor(p.x+vx*s)),iy=int(std::floor(p.y+vy*s));
                return wet(ix,iy)?double(Water)-1.:double(height(ix,iy));
            });
            if(part.sag>=0) {
                from=part.from<.5?0.:part.from;to=d-part.to<.5?d:part.to;
                hung=bridge::packSpan(bridge::kindOf(q.span),part.sag);
            }
        }
        const double cuts[4]={0.,from,to,d};
        for(int part=0;part<3;++part) {
            const double s0=cuts[part],s1=cuts[part+1];
            if(s1-s0<.5 && part!=1) continue;
            const unsigned char flag=part==1?hung:static_cast<unsigned char>(0);
            const int pieces=(std::max)(1,int(std::ceil((s1-s0)/12.)));
            for(int s=1;s<=pieces;++s) {
                const double at=s0+(s1-s0)*s/pieces,t=d>0.?at/d:1.;
                const bool end=at>=d-.25;
                push(end?q.x:p.x+(q.x-p.x)*t,end?q.y:p.y+(q.y-p.y)*t,end && k+1==line.size()?apronB.z:0.,flag);
            }
        }
    }
    push(gateB.x,gateB.y,gateB.z,0);
    r.points.back().span=0;

    // Grade: the mean ground across the road, smoothed, then held to 1:5.5 both ways.
    const size_t n=r.points.size();
    std::vector<double> arc(n,0.);
    for(size_t k=1;k<n;++k) arc[k]=arc[k-1]+length(r.points[k-1],r.points[k]);
    auto interior=[&](size_t k){ return k>0 && k+1<n && r.points[k-1].span && r.points[k].span; };
    for(size_t k=2;k+2<n;++k) {
        auto &p=r.points[k];
        if(interior(k)) continue;
        const auto &u0=r.points[k-1],&u1=r.points[k+1];
        double tx=u1.x-u0.x,ty=u1.y-u0.y;const double tl=std::hypot(tx,ty);
        if(tl>0){tx/=tl;ty/=tl;}
        const double ox=-ty,oy=tx,side=r.width+3;
        const double h0=height(int(std::floor(p.x)),int(std::floor(p.y)));
        const double h1=height(int(std::floor(p.x+ox*side)),int(std::floor(p.y+oy*side)));
        const double h2=height(int(std::floor(p.x-ox*side)),int(std::floor(p.y-oy*side)));
        p.z=(std::max)(3.,(h0*2+h1+h2)*.25);
        const double slope=std::abs(h1-h2)/(2*side);
        double w=r.width*(1.-.35*ease((slope-.25)/.5));
        if(minor) {
            const double f=arc[k]/arc[n-1];
            w+=(2.2-w)*ease(((std::min)(f,1.-f)-.12)/.12);
        }
        p.w=w;
    }
    for(int pass=0;pass<2;++pass) {
        std::vector<double> z(n);
        for(size_t k=0;k<n;++k) z[k]=r.points[k].z;
        for(size_t k=2;k+2<n;++k) {
            if(interior(k) || r.points[k-1].span || r.points[k].span) continue; // abutments hold their bank
            r.points[k].z=(z[k-1]+2*z[k]+z[k+1])*.25;
        }
    }
    constexpr double rise=.18;
    size_t last=0;
    for(size_t k=1;k<n;++k) {
        if(interior(k)) continue;
        auto &p=r.points[k];
        if(k>=2 && k+2<n) { const double s=(arc[k]-arc[last])*rise; p.z=std::clamp(p.z,r.points[last].z-s,r.points[last].z+s); }
        last=k;
    }
    last=n-1;
    for(size_t k=n-1;k-->0;) {
        if(interior(k)) continue;
        auto &p=r.points[k];
        if(k>=2 && k+2<n) { const double s=(arc[last]-arc[k])*rise; p.z=std::clamp(p.z,r.points[last].z-s,r.points[last].z+s); }
        last=k;
    }
    // Bridge decks run straight between their abutments, clear of the water.
    for(size_t k=0;k<n;) {
        if(!r.points[k].span){++k;continue;}
        size_t e=k;
        while(e<n && r.points[e].span) ++e;
        if(e>=n) break;
        const double z0=(std::max)(4.,r.points[k].z),z1=(std::max)(4.,r.points[e].z);
        r.points[k].z=z0;r.points[e].z=z1;
        for(size_t m=k+1;m<e;++m) {
            const double t=(arc[m]-arc[k])/(std::max)(1.,arc[e]-arc[k]);
            r.points[m].z=z0+(z1-z0)*t;
            r.points[m].w=r.width;
        }
        k=e;
    }
    return true;
}

template<class Record,class Height,class Wet=NoWater> Route engineered(int seed,const Town &a,const Town &b,Record record,Height height,Wet wet={}) {
    using namespace engineer;
    const Point gateA=end(a,b,0),apronA=end(a,b,24),stubA=end(a,b,56);
    const Point gateB=end(b,a,0),apronB=end(b,a,24),stubB=end(b,a,56);
    if(length(stubA,stubB)<4*Step) return contour(seed,a,b,record,height);
    const bool minor=a.plan.size==wollay::Village && b.plan.size==wollay::Village;
    auto walled=[](const Town &t){ return t.plan.size==wollay::City || t.plan.size==wollay::Capital; };
    Route r{a,b,minor?3.2:(walled(a) && walled(b))?5.0:4.2,{}};
    if(!engineeredBetween(r,gateA,apronA,stubA,gateB,apronB,stubB,minor,false,record,height,wet))
        return contour(seed,a,b,record,height);
    return r;
}

// Revision 7 (2.2.8): a city's waterfront road. It leaves by the town gate that faces the quay
// (the same gate stub as a cart road) and is surveyed, bridged and graded like one, then
// arrives square onto the landward end of the deck at (x,y), height deckZ, heading (ux,uy).
template<class Record,class Height,class Wet=NoWater> Route quayRoad(const Town &a,int x,int y,int ux,int uy,int deckZ,
                                                                     Record record,Height height,Wet wet={}) {
    Town toward=a;toward.plan.cx=x;toward.plan.cy=y; // end() reads only the bearing of the far end
    const Point gateA=end(a,toward,0),apronA=end(a,toward,24),stubA=end(a,toward,56);
    const Point gateB{double(x),double(y),double(deckZ)};
    const Point apronB{double(x-ux*12),double(y-uy*12),double(deckZ)};
    const Point stubB{double(x-ux*40),double(y-uy*40),double(deckZ)};
    Route r{a,a,4.2,{}};
    if(length(stubA,stubB)>=16. && engineeredBetween(r,gateA,apronA,stubA,gateB,apronB,stubB,false,true,record,height,wet))
        return r;
    // Too short to survey: gate, aprons and deck in a straight graded line.
    r.points={gateA,apronA,apronB,gateB};
    return r;
}

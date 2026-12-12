// Included inside caverns::landscape::build (CavernLandscape.inl) after the land's finds, once the cells are
// final. 2.2.17 (FEEDBACK DUNGEONS I): a designed floor's signature structures, chests and foe posts
// (FloorDesign.h, laid out by CavernRoute.inl). The player: "rather than having structures, elements, or designs
// that make it distinct while also being simple". Each floor has three: one frames the way (an arch, a
// ribcage, a timber frame or a gate across it, or a pair standing at its sides, at every chamber's mouth and
// along the long passages), one is each great chamber's centrepiece (to one side of the way's line, so the
// way passes it), one is a sparse accent by the chamber walls and in the side caves. A floor whose design
// hangs formations from its roof (dripstone, ice, crystal) has a few great ones over its chambers. The
// chests stand at the far end of the side caves (some with a foe post guarding them) and in the hidden
// rooms; the foe posts in the great chambers and along the way, a few beasts' nests in the side caves.
// Nothing stands on the way's line. Pure function of the plan: no rand().
if(design) {
    namespace FD=floor_design;
    auto openAt=[&](int x,int y)->bool{
        if(!G.inside(x,y))return false;
        const auto &c=G.at(x,y);
        return (c.flags&Open) && !(c.flags&(Wet|Kept)) && c.under==-128;
    };
    auto artAt=[&](int x,int y)->unsigned char{return G.inside(x,y) && !G.art.empty()?G.art[std::size_t(id(x,y))]:0;};
    // Footing for a structure of the given reach: open dry ground, within two blocks of its middle's level,
    // no seam, pool, low way or deck under it, no camp or street.
    auto footing=[&](int x,int y,int reach)->bool{
        if(!openAt(x,y))return false;
        const auto &c=G.at(x,y);
        if((c.flags&Tunnel) || (c.more&(Town|Street|Camp|Haven)) || (artAt(x,y)&(ArtSeal|ArtLow|ArtPool)))return false;
        for(int dy=-reach;dy<=reach;++dy)for(int dx=-reach;dx<=reach;++dx) {
            if(dx*dx+dy*dy>reach*reach+reach)continue;
            if(!openAt(x+dx,y+dy) || std::abs(G.at(x+dx,y+dy).ground-c.ground)>2 || (artAt(x+dx,y+dy)&(ArtSeal|ArtLow)))return false;
        }
        return true;
    };
    // The way's line stays clear by the structure's reach and two blocks.
    auto offWay=[&](int x,int y,int reach){return G.inside(x,y) && routeLine[std::size_t(id(x,y))]>float(reach)+2.5f;};
    auto headroom=[&](int x,int y){return G.inside(x,y)?G.at(x,y).roof-G.at(x,y).ground:0;};
    auto make=[&](unsigned char kindOf,int x,int y,int radius,int stalk,int rise,int styleOf,bool light,int lean=0)->bool{
        if(!G.inside(x,y))return false;
        const auto &c=G.at(x,y);
        Mark m;m.kind=kindOf;m.x=short(x);m.y=short(y);m.ground=c.ground;
        m.radius=static_cast<unsigned char>(std::clamp(radius,0,30));m.stalk=static_cast<unsigned char>(std::clamp(stalk,0,30));
        m.style=static_cast<unsigned char>(styleOf);m.light=light;m.lean=static_cast<signed char>(lean);
        m.top=static_cast<signed char>(c.ground+std::max(1,std::min(rise,c.roof-c.ground-2)));
        m.lx=m.x;m.ly=m.y;m.lz=m.top;
        return addMark(m);
    };
    // The way's direction near a point.
    auto wayDir=[&](float x,float y,float &dx,float &dy,float &half) {
        float best=1e9f;dx=0.f;dy=1.f;half=8.f;
        for(std::size_t q=0;q<routePath.size();q+=2) {
            const float d=std::hypot(routePath[q].x-x,routePath[q].y-y);
            if(d<best){best=d;dx=routePath[q].dx;dy=routePath[q].dy;half=routePath[q].half;}
        }
    };
    // One signature structure, by its kind and role (0 frame, 1 centre, 2 scatter), standing at (x,y); `across`
    // tells a spanning one which way the way runs (dx,dy) and how wide it is.
    auto spans=[&](unsigned char k){return k==FD::SigArch || k==FD::SigRibs || k==FD::SigTimber;};
    // Patch 761 (the player: "In firefly hollow, a lot of the big glow plants all spawn next to each other, making everything
    // look really cluttered and messy"): a signature that grows (a cluster of glowing stalks or prisms, a giant cap, a
    // coral fan, a root tree, a spire) stood in pairs at every chamber mouth and every forty-odd blocks of the way, as
    // a chamber's centrepiece and as accents round its walls, kept apart only by touching; three or four together
    // were common. Each now keeps 15 blocks of ground between itself and any other such growth (a centrepiece 20).
    auto grows=[](unsigned char k){return k==FD::SigCluster || k==FD::SigGiant || k==FD::SigCoral || k==FD::SigTree || k==FD::SigSpire;};
    auto crowded=[&](int x,int y,int reach,int role)->bool{
        const int gap=role==1?20:15;
        for(const auto &o:G.marks) {
            if(o.kind!=Prisms && o.kind!=GiantCap && o.kind!=CoralFan && o.kind!=RootTree && o.kind!=Stalagmite)continue;
            const int r=int(o.radius)+reach+gap;
            if(districts::square(o.x-x,o.y-y)<r*r)return true;
        }
        return false;
    };
    auto place=[&](FD::Sign sig,int role,int x,int y,float dx,float dy,float wayHalf,unsigned h)->bool{
        const int head=headroom(x,y);
        if(head<7)return false;
        if(grows(sig.kind) && crowded(x,y,role==1?4:2,role))return false;
        const int big=role==1?2:role==0?1:0;
        const bool lightIt=role==1 || (h%3u)==0;
        switch(sig.kind) {
        case FD::SigColumn: {
            const int r=big==2?4+int(h%3u):big==1?2+int(h%2u):2;
            if(!footing(x,y,r) || !offWay(x,y,r) || head<10)return false;
            // From the floor to the roof: its top stands past every roof over it (each column of it ends at
            // its own roof); lz is the roof over its middle, for its profile.
            Mark m;m.kind=GreatColumn;m.x=short(x);m.y=short(y);m.ground=G.at(x,y).ground;m.radius=static_cast<unsigned char>(r);
            m.stalk=0;m.style=static_cast<unsigned char>(sig.style|(lightIt?16:0));m.light=false;m.top=127;m.lx=m.x;m.ly=m.y;m.lz=short(G.at(x,y).roof-1);

            return addMark(m);
        }
        case FD::SigCluster: {
            const int r=big==2?5+int(h%2u):big==1?3:2;
            const int rise=big==2?14+int(h%7u):big==1?8+int(h%4u):4+int(h%3u);
            if(!footing(x,y,r) || !offWay(x,y,r))return false;
            return make(Prisms,x,y,r,0,std::min(rise,head-4),sig.style,true,int(h>>8)%3-1);
        }
        case FD::SigGiant: {
            const int r=big==2?7+int(h%3u):big==1?4+int(h%2u):2+int(h%2u);
            const int rise=sig.style==2?r+2:big==2?15+int(h%5u):big==1?9+int(h%3u):5+int(h%2u);
            if(rise>head-3 || !footing(x,y,std::max(1,r/3)) || !offWay(x,y,r))return false;
            return make(GiantCap,x,y,r,big==2?2:1,rise,sig.style,role!=2 || (h%2u)==0);
        }
        case FD::SigArch: case FD::SigRibs: case FD::SigTimber: {
            // Across the way: its feet stand at the way's sides.
            const int span=int(std::lround(wayHalf))+(sig.kind==FD::SigRibs?3:2);
            const int rise=sig.kind==FD::SigTimber?std::min(10,head-2):std::min(span+7,head-3);
            if(rise<7)return false;
            const float px=-dy,py=dx;
            for(int sgn:{-1,1}) {
                const int fx=x+int(std::lround(px*float(span*sgn))),fy=y+int(std::lround(py*float(span*sgn)));
                if(!openAt(fx,fy) && !G.inside(fx,fy))return false;
            }
            // The axis across the way, as an angle in sixteenths of a turn (style's high nibble).
            const int dir=int(std::lround(std::atan2(py,px)/6.28318f*16.f+16.f))%16;
            return make(sig.kind==FD::SigArch?WayArch:sig.kind==FD::SigRibs?Ribcage:TimberFrame,x,y,span,sig.kind==FD::SigRibs?3:1,rise,
                        sig.style|(dir<<4),sig.kind==FD::SigTimber || role==1);
        }
        case FD::SigObelisk: {
            const int r=big==2?2:1;
            const int rise=big==2?14+int(h%5u):big==1?8+int(h%3u):5;
            if(!footing(x,y,r+1) || !offWay(x,y,r+1))return false;
            return make(Monolith,x,y,r,0,std::min(rise,head-3),sig.style,sig.style!=1 || role==1);
        }
        case FD::SigShelf: {
            // A wall of books along the way's side (its long axis along the way).
            const int r=4+int(h%3u);
            if(!footing(x,y,1) || !offWay(x,y,2))return false;
            const int dir=int(std::lround(std::atan2(dy,dx)/6.28318f*16.f+16.f))%16;
            return make(BookWall,x,y,r,1,std::min(7,head-2),dir<<4,false);
        }
        case FD::SigCoral: {
            const int r=big==2?5:big==1?3:2;
            const int rise=big==2?11+int(h%4u):big==1?7+int(h%3u):4+int(h%2u);
            if(!footing(x,y,1) || !offWay(x,y,r))return false;
            return make(CoralFan,x,y,r,0,std::min(rise,head-3),int(h%4u),role==1);
        }
        case FD::SigBoulder: {
            const int r=big==2?4+int(h%2u):big==1?2+int(h%2u):1+int(h%2u);
            if(!footing(x,y,r) || !offWay(x,y,r))return false;
            return make(Boulder,x,y,r,0,r+r/2+1,int(h%4u),false);
        }
        case FD::SigWeb: {
            // A web strung high across the way (its foot at seven over the ground), or in a chamber's corner.
            const int span=int(std::lround(wayHalf))+2;
            if(head<12)return false;
            const float px=-dy,py=dx;
            const int dir=int(std::lround(std::atan2(py,px)/6.28318f*16.f+16.f))%16;
            return make(Cobweb,x,y,span,7,head-2,dir<<4,false);
        }
        case FD::SigLantern: {
            if(!openAt(x,y) || head<9 || !offWay(x,y,1))return false;
            const int len=std::min(head-6,3+int(h%4u));
            Mark m;m.kind=HangLamp;m.x=short(x);m.y=short(y);m.ground=G.at(x,y).ground;m.radius=0;m.stalk=static_cast<unsigned char>(len);
            m.top=static_cast<signed char>(G.at(x,y).roof-1);m.light=true;m.lx=m.x;m.ly=m.y;m.lz=short(m.top-len);m.style=0;
            return addMark(m);
        }
        case FD::SigSpire: {
            const int r=big==2?4:big==1?2+int(h%2u):1+int(h%2u);
            const int rise=big==2?18+int(h%6u):big==1?9+int(h%5u):4+int(h%3u);
            if(!footing(x,y,r) || !offWay(x,y,r))return false;
            // A plain stalagmite of the floor's own stone (style 10: no glowing tip unless lit).
            return make(Stalagmite,x,y,r,0,std::min(rise,head-3),10,role==1 && (h%2u)==0);
        }
        case FD::SigTree: {
            const int kindOf=sig.style&3;
            const int r=kindOf==1?3+int(h%2u):kindOf==3?2:big==2?7+int(h%3u):5+int(h%2u);
            const int rise=big==2?14+int(h%6u):big==1?10+int(h%4u):7+int(h%3u);
            if(rise>head-5 || !footing(x,y,2) || !offWay(x,y,r))return false;
            Mark m;m.kind=RootTree;m.x=short(x);m.y=short(y);m.ground=G.at(x,y).ground;m.style=static_cast<unsigned char>(kindOf);
            m.stalk=static_cast<unsigned char>(kindOf==1?1:big==2?2:1);m.radius=static_cast<unsigned char>(r);
            m.top=static_cast<signed char>(m.ground+rise);m.light=kindOf==0 || kindOf==2;m.lx=short(x+m.stalk+1);m.ly=m.y;m.lz=m.top;
            return addMark(m);
        }
        case FD::SigGear: {
            const int R=big==2?6+int(h%2u):big==1?4:3;
            if(head<2*R+3 || !footing(x,y,1) || !offWay(x,y,R))return false;
            // The wheel stands edge-on to the way (its axle along the way).
            const bool alongX=std::fabs(dx)<std::fabs(dy);
            return make(Gear,x,y,R,0,2*R+1,(alongX?1:0),false);
        }
        case FD::SigBrazier: {
            if(!footing(x,y,1) || !offWay(x,y,1))return false;
            return make(Brazier,x,y,1,0,3,0,true);
        }
        case FD::SigCoffin: {
            if(!footing(x,y,3) || !offWay(x,y,3))return false;
            return make(Coffin,x,y,3,0,2,std::fabs(dx)>std::fabs(dy)?0:1,false);
        }
        case FD::SigPillar: {
            if(!footing(x,y,2) || !offWay(x,y,2))return false;
            const int rise=role==1?std::min(head-1,127):6+int(h%9u);
            Mark m;m.kind=Pillar;m.x=short(x);m.y=short(y);m.ground=G.at(x,y).ground;m.radius=2;
            m.top=static_cast<signed char>(m.ground+std::min(rise,head-1));m.lx=m.x;m.ly=m.y;m.lz=short(m.ground+4);m.light=lightIt;
            return addMark(m);
        }
        case FD::SigStatue: {
            const int R=big==2?7+int(h%3u):5;
            if(head<R+4 || !footing(x,y,R) || !offWay(x,y,R+5))return false;
            // It faces the way.
            const float fx=-dx,fy=-dy;   // set by the caller toward the way's line
            const int facing=(int(std::lround((std::atan2(fy,fx)+3.14159f)/.7854f))+8)%8;
            return make(Statue,x,y,R,0,R,facing,true);
        }
        default:return false;
        }
    };
    const unsigned ss=s^0x5197e4u;
    auto hh=[&](int a,int b){return hash(ss,a,b);};
    // ---- the frame: at every chamber's mouth and along the long passages ----
    if(design->frame.kind!=FD::SigNone && routePath.size()>8) {
        const float step=design->route==FD::RouteTunnels?34.f:design->route==FD::RouteGalleries?40.f:design->route==FD::RouteBand?58.f:46.f;
        float sinceLast=step*.6f;
        bool wasIn=true;
        for(std::size_t q=0;q<routePath.size();++q) {
            const auto &rp=routePath[q];
            sinceLast+=1.f;
            bool in=false,nearStop=false;
            for(const auto &st:routeStops) {
                const float d=std::hypot(st.x-rp.x,st.y-rp.y);
                if(d<st.r*.9f)in=true;
                if(d<st.r+10.f)nearStop=true;
            }
            const bool mouth=in!=wasIn;
            wasIn=in;
            if(!(mouth && sinceLast>12.f) && !(!nearStop && sinceLast>=step))continue;
            const unsigned h=hh(int(q),1);
            const int x=int(std::lround(rp.x)),y=int(std::lround(rp.y));
            // A built or open land's band is wide; its frames stand at the way itself (its structure's own
            // corridors and streets), five or so from its line.
            const float wayHalf=design->route==FD::RouteBand?8.f:rp.half;
            bool made=false;
            if(spans(design->frame.kind))made=place(design->frame,0,x,y,rp.dx,rp.dy,wayHalf,h);
            else {
                // A pair at the way's sides (patch 757: a growth stands on one side only, the side changing along the way).
                const bool single=grows(design->frame.kind);
                for(int sgn:{-1,1}) {
                    if(single && sgn!=((h&1u)?1:-1))continue;
                    float off=std::max(3.f,wayHalf-3.f);
                    for(int tries=0;tries<4;++tries,off-=1.f) {
                        const int fx=int(std::lround(rp.x-rp.dy*off*float(sgn))),fy=int(std::lround(rp.y+rp.dx*off*float(sgn)));
                        if(place(design->frame,0,fx,fy,rp.dx,rp.dy,wayHalf,h+unsigned(sgn+1))){made=true;break;}
                    }
                }
            }
            if(made)sinceLast=0.f;
        }
    }
    // ---- the centrepieces, the accents, the hanging formations, by stop ----
    for(std::size_t q=0;q<routeStops.size();++q) {
        const auto &st=routeStops[q];
        float dx,dy,wh;wayDir(st.x,st.y,dx,dy,wh);
        const unsigned h=hh(int(q),2);
        if((st.kind==0 || st.kind==5) && design->centre.kind!=FD::SigNone) {
            // To one side of the way's line, where the chamber opens out. 2.2.18: a great region holds one for
            // every forty blocks of its radius or so; the landmark region a group of three (the floor's grandest).
            const int wantCentres=st.kind==5?3:st.r>=44.f?2:1;
            int centres=0;
            for(int c2=0;c2<wantCentres;++c2) {
                const float side=((h+unsigned(c2))&1u)?1.f:-1.f;
                const float along=wantCentres>1?(float(c2)-float(wantCentres-1)*.5f)*st.r*.45f:0.f;
                for(int tries=0;tries<6;++tries) {
                    const float off=st.r*(.40f+.06f*float(tries))*side*((tries&1)?-1.f:1.f);
                    const int x=int(std::lround(st.x-dy*off+dx*along)),y=int(std::lround(st.y+dx*off+dy*along));
                    float fdx=dx,fdy=dy;
                    if(design->centre.kind==FD::SigStatue){fdx=-dy*((off>0.f)?1.f:-1.f);fdy=dx*((off>0.f)?1.f:-1.f);}
                    if(place(design->centre,1,x,y,fdx,fdy,wh,h+unsigned(tries)*7u+unsigned(c2)*31u)){++centres;break;}
                }
            }
            (void)centres;
        }
        // Accents by the walls of chambers and side caves (two in a chamber, one in a cave).
        if(design->scatter.kind!=FD::SigNone && (st.kind==0 || st.kind==2 || st.kind==5)) {
            const int want=st.kind!=2?2+int(h%2u)+(st.r>=44.f?2:0):1+(st.r>=30.f?1:0);
            int made=0;
            for(int tries=0;tries<10 && made<want;++tries) {
                const float a=float(hh(int(q)*13+tries,3)%628u)*.01f,rad=st.r*(.62f+.2f*float(hh(int(q),tries)%100u)/100.f);
                const int x=int(std::lround(st.x+std::cos(a)*rad)),y=int(std::lround(st.y+std::sin(a)*rad));
                if(place(design->scatter,2,x,y,dx,dy,wh,hh(x,y)))++made;
            }
        }
        // A side cave's far wall holds a rich lode (DeepVeins.h) one time in two: something to dig for.
        if(st.kind==2 && (h&2u)) {
            int best=-1;float bestD=1e9f;
            const int R=int(st.r)+3;
            for(int dy=-R;dy<=R;++dy)for(int dx=-R;dx<=R;++dx) {
                const int x=int(st.x)+dx,y=int(st.y)+dy;
                if(!openAt(x,y) || headroom(x,y)<5 || (artAt(x,y)&(ArtSeal|ArtLow|ArtPool)))continue;
                bool face=false;
                for(const auto &d:{std::array<int,2>{1,0},std::array<int,2>{-1,0},std::array<int,2>{0,1},std::array<int,2>{0,-1}})
                    if(!(G.at(x+d[0],y+d[1]).flags&Open))face=true;
                if(!face)continue;
                // The wall farthest from the cave's middle (its back, away from the way in).
                const float d=-std::hypot(float(x)-st.x,float(y)-st.y);
                if(d<bestD){bestD=d;best=id(x,y);}
            }
            if(best>=0){Spot q;q.x=short(X(best));q.y=short(Y(best));q.kind=Lode;q.owner=static_cast<unsigned char>((h>>4)%3u==0?1:0);G.spots.push_back(q);}
        }
        // Great formations hanging over the chambers (dripstone, ice, crystal), never within reach.
        const int hang=design->hang;
        if((st.kind==0 || st.kind==5) && (hang==FD::HangStalactites || hang==FD::HangIcicles || hang==FD::HangCrystals)) {
            const int want=std::max(2,int(st.r/7.f));
            int made=0;
            for(int tries=0;tries<want*3 && made<want;++tries) {
                const float a=float(hh(int(q)*17+tries,5)%628u)*.01f,rad=st.r*.75f*float(hh(int(q),tries+40)%100u)/100.f;
                const int x=int(std::lround(st.x+std::cos(a)*rad)),y=int(std::lround(st.y+std::sin(a)*rad));
                if(!openAt(x,y))continue;
                const auto &c=G.at(x,y);
                const int head=c.roof-c.ground;
                // A floor that may open on its sky (FloorSky) takes a hanging piece of up to seven with its
                // roof; a longer one would float there.
                const int most=deep_floors::skies[G.look].mode!=deep_floors::SkyCave?7:14;
                const int len=std::min({head-8,most,6+int(hh(x,y)%9u)});
                if(len<4)continue;
                Mark m;m.kind=Hanging;m.x=short(x);m.y=short(y);m.ground=c.ground;m.radius=static_cast<unsigned char>(2+hh(x,y)%2u);
                m.stalk=static_cast<unsigned char>(len);m.top=static_cast<signed char>(c.roof-1);
                m.style=static_cast<unsigned char>(hang==FD::HangIcicles?1:hang==FD::HangCrystals?2:0);
                m.light=hang!=FD::HangStalactites || (hh(x,y)%4u)==0;m.lx=m.x;m.ly=m.y;m.lz=short(m.top-len);
                if(addMark(m))++made;
            }
        }
    }
    // ---- the den: its own signature in a ring round its back ----
    if(design->scatter.kind!=FD::SigNone) {
        int made=0;
        for(int q=0;q<10 && made<4;++q) {
            const unsigned h=hh(q,9);
            const float a=backAngle+(float(h%200u)*.01f-1.f)*1.9f;
            const float rim=denRadius(a)-3.f;
            const int x=lairX+int(std::lround(std::cos(a)*rim)),y=lairY+int(std::lround(std::sin(a)*rim));
            if(place(design->scatter.kind==FD::SigLantern?design->frame:design->scatter,2,x,y,std::cos(a),std::sin(a),6.f,h))++made;
        }
    }
    // ---- the chests ----
    auto standNear=[&](int x0,int y0,int radius,bool offLanes,bool hidden=false)->int{
        int best=-1;long long bestD=1ll<<40;
        for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx) {
            const int x=x0+dx,y=y0+dy;
            if(!footing(x,y,1) || (hidden && !(G.art[id(x,y)]&ArtHidden)))continue;
            if(offLanes && !G.lanes.empty() && G.lanes[std::size_t(id(x,y))])continue;
            if(headroom(x,y)<4)continue;
            const long long d=districts::square(dx,dy);
            if(d<bestD){bestD=d;best=id(x,y);}
        }
        return best;
    };
    int chests=0,bonus=0;
    for(const auto &want:wantChests) {
        int at=standNear(want[0],want[1],5,true,want[2]==3);
        if(at<0)at=standNear(want[0],want[1],7,false,want[2]==3);
        if(at<0)at=standNear(want[0],want[1],12,false,want[2]==3);   // 2.2.18: a great region's chest finds its footing further out
        if(at<0)continue;
        const int x=X(at),y=Y(at);
        Spot q;q.x=short(x);q.y=short(y);q.kind=Cache;
        // A hidden room's chest is the floor's best (TownDepths reads the high bit); 2.2.18: so is a side hoard's.
        if(want[2]==3){q.kind=BonusCache;q.owner=static_cast<unsigned char>(bonus++);G.spots.push_back(q);continue;}
        q.owner=static_cast<unsigned char>((want[2]?0x80:0)|(chests&0x7f));
        G.spots.push_back(q);++chests;
        // A side cave's chest is lit, so it is seen from the cave's mouth; a hidden room keeps its dark.
        if(want[2]!=1)for(const auto &d:{std::array<int,2>{2,-1},std::array<int,2>{-2,1},std::array<int,2>{1,2}}) {
            if(footing(x+d[0],y+d[1],0) && std::abs(G.at(x+d[0],y+d[1]).ground-G.at(x,y).ground)<=1) {
                Mark m;m.kind=LampPost;m.x=short(x+d[0]);m.y=short(y+d[1]);m.ground=G.at(m.x,m.y).ground;m.radius=0;
                m.top=static_cast<signed char>(m.ground+3);m.light=true;m.lx=m.x;m.ly=m.y;m.lz=m.top;
                if(addMark(m))break;
            }
        }
    }
    // ---- the foe posts and nests ----
    int posts=0;
    // 2.2.18: want[2] 0 a post, 1 a nest, 2 a post of harder beasts (owner bit 0x40: TownDepths gives its pack more
    // beasts and levels). A post whose spot has no footing looks further out, so every territory keeps its share.
    for(const auto &want:wantPosts) {
        int at=standNear(want[0],want[1],8,false);
        if(at<0)at=standNear(want[0],want[1],16,false);
        if(at<0)continue;
        const int x=X(at),y=Y(at);
        bool crowded=false;
        for(const auto &q2:G.spots)if((q2.kind==Post || q2.kind==Nest) && districts::square(q2.x-x,q2.y-y)<14*14)crowded=true;
        if(crowded)continue;
        Spot q;q.x=short(x);q.y=short(y);
        q.kind=want[2]==1?Nest:Post;
        q.owner=static_cast<unsigned char>(want[2]==1?p.theme:((posts&0x3f)|(want[2]==2?0x40:0)));
        G.spots.push_back(q);++posts;
        // Its leavings: a few bones and scraps round the place the beasts gather.
        const int bones=want[2]==1?7:want[2]==2?5:3;
        for(int b=0;b<bones;++b) {
            const float a=float(b)*6.28318f/float(bones)+float(hh(x,b)%60u)*.01f,r=3.f+float(hh(y,b)%3u);
            const int lx=x+int(std::lround(std::cos(a)*r)),ly=y+int(std::lround(std::sin(a)*r));
            if(!footing(lx,ly,0) || std::abs(G.at(lx,ly).ground-G.at(x,y).ground)>1)continue;
            Mark m;m.kind=Leavings;m.x=short(lx);m.y=short(ly);m.ground=G.at(lx,ly).ground;m.radius=1;
            m.top=static_cast<signed char>(m.ground+1+(b&1));m.style=static_cast<unsigned char>(b&3);m.lx=m.x;m.ly=m.y;m.lz=m.top;
            addMark(m);
        }
    }
}

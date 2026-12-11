// Included inside caverns::landscape::build (CavernLandscape.inl) after the lakes, river and
// the keeper's island, before the ground is settled. 2.2.8 wonders: two (first floor) or three
// named set-pieces per land, placed in the wild beyond the outpost, the mouth and the camps,
// clear of the keeper's range, each shaping its own ground. Pure function of the plan.
if(!scar && wideLand) {
    // Which wonder suits a habitat; deeper floors favour the stranger ones.
    auto weight=[&](int t,int kindOf) {
        static const unsigned char w[6][WonderKinds]={
            // Lantern, Cathedral, Falls, Gorge, Colossus, Rime, Glowpools, Garden, Chasm
            {1,5,1,0,1,3,2,0,2},   // Prism Quarry
            {0,0,1,3,4,0,0,0,3},   // Brass Works
            {0,1,5,0,1,2,4,2,0},   // Stillwater Reach
            {3,0,2,0,0,0,2,5,1},   // Root Commons
            {5,0,0,4,1,0,2,1,1},   // Cinder Exchange
            {1,2,0,1,4,3,1,0,3},   // Midnight Vault
        };
        int v=w[std::clamp(t,0,5)][kindOf];
        // 2.2.11: a themed floor raises only the set-pieces its theme calls for (no ice falls in
        // a magma floor); deeper floors still lean toward the grander of them.
        if(floorLook) {
            v=floorLook->wonders[kindOf];
            if(v>0 && p.depth>=2 && (kindOf==Colossus || kindOf==Rime || kindOf==Gorge || kindOf==Chasm))v+=p.depth>=4?2:1;
        }
        else if(p.depth>=2 && (kindOf==Colossus || kindOf==Rime || kindOf==Gorge || kindOf==Chasm))v+=p.depth>=4?2:1;
        if(p.top && kindOf==Gorge)v=0;   // the first floor stays kind
        return v;
    };
    auto radiusOf=[](int kindOf) {
        constexpr short r[WonderKinds]={40,30,26,44,26,30,30,32,36};
        return r[kindOf];
    };
    struct Candidate {int x,y;unsigned h;};
    std::vector<Candidate> cand;
    for(int y=G.y0+40;y<G.y0+H-40;y+=18)for(int x=G.x0+40;x<G.x0+W-40;x+=18) {
        const unsigned h=hash(s^0xe7u,x,y);
        const int cx=x+int(h%11u)-5,cy=y+int((h>>4)%11u)-5;
        if(!G.inside(cx,cy))continue;
        const int i=id(cx,cy);
        if(kind[i]!=1 || cupCell[i] || lair[i] || (more[i]&(Town|Camp)) || (flag[i]&Pad))continue;
        if(frontier(north,cy)<(townE1>0?townE1+30:eStart+40))continue;
        cand.push_back({cx,cy,h>>8});
    }
    std::sort(cand.begin(),cand.end(),[](const Candidate &a,const Candidate &b){return a.h<b.h;});
    // 2.2.18: a designed floor's one set-piece is its mid-floor landmark: it stands in the landmark region of the
    // chain (CavernRegions.inl), else in another territory of it; never out in the rock between regions (where it
    // would stand open and join regions the way keeps apart).
    if(regionDesign && regionChain>=2) {
        std::vector<Candidate> inRegions;
        for(int q=0;q<regionChain;++q)if(regionPlan[std::size_t(q)].role==RoleLandmark)
            {const int lx=int(std::lround(regionPlan[std::size_t(q)].x)),ly=int(std::lround(regionPlan[std::size_t(q)].y));inRegions.push_back({lx,ly,hash(s^0xe7u,lx,ly)>>8});}
        for(const auto &c:cand)for(int q=0;q<regionChain;++q) {
            const auto &rg=regionPlan[std::size_t(q)];
            if(rg.role!=RoleTerritory && rg.role!=RoleLandmark)continue;
            if(std::hypot(float(c.x)-rg.x,float(c.y)-rg.y)<rg.r*.35f){inRegions.push_back(c);break;}
        }
        cand.swap(inRegions);
    }
    int want=p.top?2:3;
    if(floorLook && p.landscape) {
        // 2.2.12: a built or burrowed land (maze, warren, fortress, comb, city) keeps one set-piece, its
        // great chamber; a cathedral, rift or void two, so the structure holds the land.
        const int lay=deep_floors::layouts[G.look];
        if(lay==deep_floors::LayoutLabyrinth || lay==deep_floors::LayoutWarrens || lay==deep_floors::LayoutHalls ||
           lay==deep_floors::LayoutHive || lay==deep_floors::LayoutRuins)want=1;
        else if(lay==deep_floors::LayoutCathedral || lay==deep_floors::LayoutChasm || lay==deep_floors::LayoutVoid)want=std::min(want,2);
        // 2.2.17 (the player: "sensory overload"): a floor with a design language keeps one set-piece, its own
        // great chamber on a side way (CavernRoute.inl); its signature structures carry the rest.
        if(floor_design::of(G.look))want=1;
    }
    bool used[WonderKinds]={};
    for(const auto &c:cand) {
        if(G.wonders>=want)break;
        const int t=themeAt(id(c.x,c.y));
        // Pick the kind by weight among those not yet on this floor.
        int total=0;
        for(int k=0;k<WonderKinds;++k)if(!used[k])total+=weight(t,k);
        if(total<=0)continue;
        int roll=int(c.h%unsigned(total)),pick=-1;
        for(int k=0;k<WonderKinds && pick<0;++k){if(used[k])continue;roll-=weight(t,k);if(roll<0)pick=k;}
        if(pick<0)continue;
        const int r=radiusOf(pick);
        if(c.x-r-4<G.x0 || c.x+r+4>=G.x0+W || c.y-r-4<G.y0 || c.y+r+4>=G.y0+H)continue;
        const float spare=G.w<300?28.f:48.f;   // a deep city's smaller lands pack their wonders closer
        if(districts::square(c.x-lairX,c.y-lairY)<(baseR+spare+float(r))*(baseR+spare+float(r)))continue;
        bool clear=true;
        for(int k=0;k<G.camps && clear;++k)if(districts::square(c.x-G.camp[k].x,c.y-G.camp[k].y)<(r+20)*(r+20))clear=false;
        for(int k=0;k<G.wonders && clear;++k) {
            const int gap=r+G.wonder[k].r+int(spare)-8;
            if(districts::square(c.x-G.wonder[k].x,c.y-G.wonder[k].y)<gap*gap)clear=false;
        }
        if(!clear)continue;
        // Most of the disc lies in the land.
        int inLand=0;
        for(int q=0;q<16;++q) {
            const float a=float(q)*.3927f;
            const int sx=c.x+int(std::cos(a)*float(r)*.8f),sy=c.y+int(std::sin(a)*float(r)*.8f);
            if(G.inside(sx,sy) && kind[id(sx,sy)]==1 && !cupCell[id(sx,sy)])++inLand;
        }
        if(inLand<13)continue;
        Wonder wd;wd.x=short(c.x);wd.y=short(c.y);wd.r=short(r);wd.kind=static_cast<unsigned char>(pick);
        wd.angle=float((c.h>>9)%628u)*.01f;
        const int ci=id(c.x,c.y);
        wd.level=static_cast<signed char>(std::clamp<int>(int(std::lround(g[ci])),groundMin(ci)+12,groundMax(ci)-36));
        wd.deep=static_cast<signed char>(groundMin(ci));
        G.wonder[G.wonders++]=wd;used[pick]=true;
    }
    for(int k=0;k<G.wonders;++k) {
        const auto &wd=G.wonder[k];
        const float lv=float(wd.level),R=float(wd.r);
        const float ca=std::cos(wd.angle),sa=std::sin(wd.angle);
        for(int dy=-wd.r-8;dy<=wd.r+8;++dy)for(int dx=-wd.r-8;dx<=wd.r+8;++dx) {
            const int x=wd.x+dx,y=wd.y+dy;
            if(!G.inside(x,y))continue;
            const int j=id(x,y);
            if(kind[j]!=1 || cupCell[j] || lair[j] || (flag[j]&(Pad|Lair)) || (more[j]&(Town|Camp)))continue;
            const float d=std::sqrt(float(dx*dx+dy*dy)),t=d/R;
            const float along=float(dx)*ca+float(dy)*sa,off=std::fabs(-float(dx)*sa+float(dy)*ca);
            const float lo=float(groundMin(j)),hi=float(groundMax(j));
            switch(wd.kind) {
            case Gorge: case Chasm: {
                // A long cleft across the disc: a molten floor between basalt banks, or a deep
                // chasm crossed by a rope bridge at its middle (its deck keeps the rim's level).
                const float half=wd.kind==Gorge?3.f:5.f,bank=wd.kind==Gorge?5.f:2.5f;
                if(std::fabs(along)>R+6.f || off>half+bank+4.f)break;
                const float endTaper=ease((R-std::fabs(along))/10.f);   // the cleft rises to its ends
                if(off<=half+bank) {solid[j]=0;water[j]=-128;}
                if(wd.kind==Chasm && std::fabs(along)<=2.5f && off<=half+bank){g[j]=lv;break;}
                if(off<=half) {
                    const float floorAt=wd.kind==Gorge?lv-5.f:std::max(lo,lv-24.f);
                    g[j]=lv+(floorAt-lv)*endTaper;
                } else if(off<=half+bank) {
                    const float u=(off-half)/bank;
                    const float rim=wd.kind==Gorge?lv+3.f:lv;
                    const float floorAt=wd.kind==Gorge?lv-5.f:std::max(lo,lv-24.f);
                    g[j]=(floorAt+(rim-floorAt)*ease(u))*endTaper+lv*(1.f-endTaper);
                } else {
                    const float u=(off-half-bank)/4.f;
                    const float rim=wd.kind==Gorge?lv+3.f:lv;
                    g[j]=rim*(1.f-ease(u))+g[j]*ease(u);
                }
                g[j]=std::clamp(g[j],lo,hi);
                break;
            }
            default: {
                if(t>1.25f)break;
                // An open floor: the massifs and pillars inside give way; the ground eases
                // toward the wonder's level and the disc's edge blends into the land round it.
                if(t<.9f){solid[j]=0;if(wd.kind!=Falls && wd.kind!=Glowpools)water[j]=-128;}
                const float pull=.85f*ease((1.25f-t)/.5f);
                g[j]=std::clamp(g[j]+(lv-g[j])*pull,lo,hi);
                if(wd.kind==Falls && d<12.f) {
                    // The plunge pool below the falls.
                    water[j]=static_cast<signed char>(wd.level);
                    g[j]=std::max(lo,lv-1.f-4.f*ease((12.f-d)/8.f));
                }
                if(wd.kind==Cathedral && t<.6f)g[j]=lv-std::floor(2.f*ease((.6f-t)/.6f));   // a shallow nave
                break;
            }
            }
        }
        if(wd.kind==Glowpools)for(int q=0;q<7;++q) {
            // Bright pools among stepping stones, their beds alight.
            const unsigned h=hash(s^0xe9u,k,q);
            const float a=float(h%628u)*.01f,rr=R*.62f*float((h>>10)%100u)/100.f;
            const int px=wd.x+int(std::cos(a)*rr),py=wd.y+int(std::sin(a)*rr),pr=3+int((h>>18)%3u);
            for(int dy=-pr;dy<=pr;++dy)for(int dx=-pr;dx<=pr;++dx) {
                if(dx*dx+dy*dy>pr*pr || !G.inside(px+dx,py+dy))continue;
                const int j=id(px+dx,py+dy);
                if(kind[j]!=1 || solid[j] || lair[j] || (flag[j]&(Pad|Lair)) || (more[j]&(Town|Camp)))continue;
                water[j]=wd.level;g[j]=float(wd.level-2);
            }
        }
    }
}

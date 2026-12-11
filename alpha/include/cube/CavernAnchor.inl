// Patch 751 (the player, 2026-12-11, the Overgrown Caverns: "I found a lot of random floating blocks"). Included at the
// end of caverns::landscape (CavernLandscape.inl); grid() runs anchorPieces() last, after the floor's places are
// stamped.
//
// A floor is rock (its ground, walls and roof, its decks and islands) and, in the air between, what its makers
// put there: the marks' pieces and the loose growth (piece()), and the places' own voxels (Grid::poiVoxels).
// Each maker answers for one column at a time, so none of them can see that a bough it laid over a bank, a limb
// cut where a way was cleared under it, or a wall whose foot landed on water no longer touches anything. This
// pass lays all of it out once, floods it from the rock through the blocks' faces, and takes away what the
// flood does not reach:
//   - a clump that touches neither rock nor water, whatever it is made of (but a place's own lights stay: its moths,
//     fireflies and wisps are single glowing voxels set in the air on purpose);
//   - a clump of rock, wood or leaf growth that touches the rest only by an edge or a corner (on screen it is a
//     block hanging beside a tree). Built and woven things keep such a joint: a tent's slope, a web, a rope
//     rail, a coral fan, a place's own stair or roof.
// A place's own work is not thrown away for want of a block: where a piece of it hangs free (a wasp nest whose
// stalk stopped short of a high roof, a dolmen's capstone over uprights that stood on lower ground, a titan's
// finger past the edge of its levelled court), it is joined to what is nearest straight under or over it, in its
// own material: every gap of one or two blocks under it is filled, or else one stalk or prop is run to the nearest
// hold within thirty blocks. Only a scrap of three voxels or fewer, or a piece with nothing in reach, is removed.
// The Floating Stacks' books float on purpose and are left.
// A place's voxel that only its doors hold up becomes a door itself, so it leaves with them when the place is
// won (the lamps on a caged chest's lid stayed in the air over the open cage).
// The land's own decks are rock here. anchorDecks() runs first: the way's bridges are laid before the land is
// eased toward its datum and the places are stamped, so a stretch of deck could be left with every bank two or
// more blocks under it, a slab of planks in the air. A small one comes down to the ground beside it; a larger
// one stands on piers (a column of the floor's rock under the deck every few blocks, away from its rails). A
// deck that meets a bank a step up is borne, like any bridge. The void floors' islands and stepping stones float
// by design and are left.
// A pure function of the finished grid: no rand(), no save or packet change.
inline void anchorDecks(Grid &G) {
    if(G.look>=0 && G.look<int(deep_floors::Count) && deep_floors::layouts[G.look]==deep_floors::LayoutVoid)return;
    const int W=G.w,H=G.h,N=W*H;
    auto lowest=[](const Cell &c) {   // the deck's lowest solid block
        const int m=c.deco&DecoMaterial;
        return (m==DecoStoneDeck || m==DecoRootDeck || m==DecoIceDeck)?int(c.ground)-1:int(c.ground);
    };
    auto deck=[&](const Cell &c) {
        return (c.flags&Open) && c.under!=-128 && (c.deco&DecoMaterial)!=DecoIceSheet && lowest(c)-1>c.under;
    };
    enum : unsigned char {Land,Hung,Borne,Taken};
    std::vector<unsigned char> state(std::size_t(N),Land);
    bool any=false;
    for(int i=0;i<N;++i)if(deck(G.cells[std::size_t(i)])){state[std::size_t(i)]=Hung;any=true;}
    if(!any)return;
    const int around[4]={1,-1,W,-W};
    auto beside=[&](int i,int d){const int j=i+d;return j>=0 && j<N && std::abs(j%W-i%W)<=1;};
    // a place's own solid voxel in a column, between two heights
    auto placedIn=[&](int i,int from,int to) {
        const auto range=poi::voxelsAt(G,G.x0+i%W,G.y0+i/W);
        for(const auto *q=range.first;q && q!=range.second;++q) {
            const int type=q->type&0x7f;
            if(type!=poi::Air && type!=poi::Water && q->h>=from && q->h<=to)return true;
        }
        return false;
    };
    // two decks side by side that meet by a face or an edge: one bears the other
    auto joined=[&](const Cell &a,const Cell &b){return std::max(lowest(a),lowest(b))<=std::min(int(a.ground),int(b.ground))+1;};
    std::vector<int> queue;
    for(int i=0;i<N;++i) {
        if(state[std::size_t(i)]!=Hung)continue;
        const auto &c=G.cells[std::size_t(i)];
        const int low=lowest(c);
        bool borne=c.roof<=c.ground+1 || placedIn(i,low-1,low-1);
        for(int d:around) {
            if(borne)break;
            if(!beside(i,d)){borne=true;break;}   // the grid's rim is rock
            const int j=i+d;
            const auto &b=G.cells[std::size_t(j)];
            if(!(b.flags&Open))borne=true;
            else if(state[std::size_t(j)]==Land)borne=b.ground>=low-1 || b.roof<=c.ground+1 || placedIn(j,low-1,c.ground+1);
            else borne=placedIn(j,low-1,c.ground+1);
        }
        if(borne){state[std::size_t(i)]=Borne;queue.push_back(i);}
    }
    for(std::size_t q=0;q<queue.size();++q) {
        const int i=queue[q];
        const auto &c=G.cells[std::size_t(i)];
        for(int d:around) {
            if(!beside(i,d))continue;
            const int j=i+d;
            if(state[std::size_t(j)]!=Hung)continue;
            const auto &b=G.cells[std::size_t(j)];
            if(joined(c,b)){state[std::size_t(j)]=Borne;queue.push_back(j);}
        }
    }
    const int ring[8]={1,-1,W,-W,W+1,W-1,-W+1,-W-1};
    std::vector<int> clump;
    for(int start=0;start<N;++start) {
        if(state[std::size_t(start)]!=Hung)continue;
        clump.assign(1,start);state[std::size_t(start)]=Taken;
        int level=-128;bool wet=false;long sx=0,sy=0;
        for(std::size_t q=0;q<clump.size();++q) {
            const int i=clump[q];
            const auto &c=G.cells[std::size_t(i)];
            sx+=i%W;sy+=i/W;
            if(c.water!=-128)wet=true;
            for(int d:ring) {
                if(!beside(i,d))continue;
                const int j=i+d;
                const auto &b=G.cells[std::size_t(j)];
                if(state[std::size_t(j)]==Hung && (d==1 || d==-1 || d==W || d==-W) && joined(c,b)){state[std::size_t(j)]=Taken;clump.push_back(j);continue;}
                if(state[std::size_t(j)]!=Land || !(b.flags&Open))continue;
                if(b.flags&Wet)wet=true;
                level=std::max(level,int(b.ground));
            }
        }
        if(clump.size()<=12 && !wet && level>-128) {
            // a scrap of deck: plain ground at the level of the ground beside it
            for(int i:clump) {
                auto &c=G.cells[std::size_t(i)];
                c.ground=static_cast<signed char>(std::max(int(c.under),std::min(int(c.ground),level)));
                c.under=-128;c.deco=0;
            }
            continue;
        }
        // piers: every sixth block both ways, on a column with deck all round it (so no rail is broken)
        auto inside=[&](int i) {
            for(int d:around)if(!beside(i,d) || state[std::size_t(i+d)]!=Taken || !deck(G.cells[std::size_t(i+d)]))return false;
            return true;
        };
        auto pier=[&](int i) {
            auto &c=G.cells[std::size_t(i)];
            c.under=-128;
            if(c.water!=-128 && c.water<=c.ground)c.water=-128;
        };
        const float mx=float(sx)/float(clump.size()),my=float(sy)/float(clump.size());
        int stood=0,nearest=-1,nearestInside=-1;float best=1e9f,bestInside=1e9f;
        for(int i:clump) {
            const int x=G.x0+i%W,y=G.y0+i/W;
            const float off=std::hypot(float(i%W)-mx,float(i/W)-my);
            const bool in=inside(i);
            if(off<best){best=off;nearest=i;}
            if(in && off<bestInside){bestInside=off;nearestInside=i;}
            if(in && ((x%6)+6)%6==0 && ((y%6)+6)%6==0){pier(i);++stood;}
        }
        if(!stood)pier(nearestInside>=0?nearestInside:nearest);
    }
}
inline void anchorPieces(Grid &G) {
    G.pruned.clear();
    if(!G.valid || G.scar || G.w<=0 || G.h<=0 || G.tw<=0)return;
    const int W=G.w,H=G.h,N=W*H;
    auto &placed=G.poiVoxels;
    auto before=[](const PoiVoxel &a,const PoiVoxel &b){return a.cell<b.cell || (a.cell==b.cell && a.h<b.h);};
    if(!std::is_sorted(placed.begin(),placed.end(),before))std::stable_sort(placed.begin(),placed.end(),before);
    anchorDecks(G);
    enum : unsigned char {Strict,Lenient,Placed,Door};
    enum : unsigned char {Held=1,Seen=2,Gone=4,WasHeld=8,Fixed=16};   // Fixed: holds whatever is round it
    struct Vox {int cell;int poi;short h;unsigned char kind,state;};
    std::vector<Vox> vox;
    std::vector<int> first(std::size_t(N)+1,0);
    auto lenient=[](const Mark *m,Part part) {
        if(!m)return part==Part::Rope;   // loose growth is strict; a bridge's rope rail runs corner to corner
        switch(m->kind) {
        case RootTree:case Mangrove:case GroundCluster:case HollowRoot:case StoneGarden:case ChalkShelf:case LanternReeds:
        case Boulder:case Stalagmite:case Spire:case Shard:case Prisms:case Hanging:case GreatColumn:case Monolith:
        case Pillar:case Stele:
            return false;
        default:return true;
        }
    };
    std::vector<unsigned char> hasPlaced(std::size_t(N),0);
    for(const auto &q:placed)if(q.cell>=0 && q.cell<N)hasPlaced[std::size_t(q.cell)]=1;
    // Only a mark's pieces, a deck's rails and a wonder's dressing can be left unheld: a column's loose growth
    // (ferns, tufts, vines, root tips) is laid from its own ground or roof. So only the columns in their reach
    // are read (a floor has a few million blocks of air).
    std::vector<unsigned char> scan(std::size_t(N),0);
    for(const auto &m:G.marks) {
        const int r=std::max<int>(m.radius,m.stalk)+3;
        for(int y=std::max(G.y0,m.y-r);y<=std::min(G.y0+H-1,m.y+r);++y)
            for(int x=std::max(G.x0,m.x-r);x<=std::min(G.x0+W-1,m.x+r);++x)scan[std::size_t((y-G.y0)*W+(x-G.x0))]=1;
    }
    for(int i=0;i<N;++i) {
        const auto &c=G.cells[std::size_t(i)];
        if((c.flags&Open) && ((c.deco&DecoRail) || (G.wonders>0 && wonderAt(G,G.x0+i%W,G.y0+i/W)>=0)))scan[std::size_t(i)]=1;
    }
    std::vector<unsigned char> adrift(G.pois.size(),0);
    for(std::size_t n=0;n<G.pois.size();++n)
        if(const poi::Def *d=poi::def(G.look,G.pois[n].def)) {
            const char *a=d->key,*b="library.stacks";
            while(*a && *a==*b){++a;++b;}
            adrift[n]=*a==*b;
        }
    std::size_t pv=0;
    for(int i=0;i<N;++i) {
        first[std::size_t(i)]=int(vox.size());
        const auto &c=G.cells[std::size_t(i)];
        std::size_t q=pv;
        while(pv<placed.size() && placed[pv].cell==i)++pv;
        auto place=[&](std::size_t n) {
            const int type=placed[n].type&0x7f;
            if(type==poi::Air || type==poi::Water)return;
            const bool floats=placed[n].site<adrift.size() && adrift[placed[n].site];
            vox.push_back({i,int(n),short(placed[n].h),static_cast<unsigned char>((placed[n].type&poi::DoorBit)?Door:Placed),
                           static_cast<unsigned char>(floats?Fixed:0)});
        };
        if(c.flags&Open) {
            const int x=G.x0+i%W,y=G.y0+i/W;
            const bool moving=hasRun(G,x,y);
            const int pool=c.water==-128?-99:(moving?streamSurface(G,x,y):int(c.water));
            while(q<pv && placed[q].h<=c.ground)place(q++);
            for(int h=c.ground+1;h<c.roof;++h) {
                if(q<pv && placed[q].h==h){place(q++);continue;}   // a place's voxel is the last word on its block
                if(!scan[std::size_t(i)] || (moving && h<=pool))continue;
                const Mark *from=nullptr;
                const Part part=pieceRaw(G,x,y,h,&from);
                if(part==Part::None || part==Part::FallWater)continue;
                vox.push_back({i,-1,short(h),static_cast<unsigned char>(lenient(from,part)?Lenient:Strict),0});
            }
        }
        while(q<pv)place(q++);
    }
    first[std::size_t(N)]=int(vox.size());
    if(vox.empty())return;
    // The land itself at a block (a place's voxel there, solid or dug out, is never the land's), or water: a
    // pool, a stream or a place's own water bears what floats on it or stands in it (a raft, plates of salt on
    // a spring, a coffin adrift in a flooded vault).
    auto rock=[&](int i,int h)->bool {
        if(hasPlaced[std::size_t(i)] && h>=-128 && h<=127) {
            const auto lo=std::lower_bound(placed.begin(),placed.end(),PoiVoxel{i,static_cast<signed char>(h),0,0,0,0,0},before);
            if(lo!=placed.end() && lo->cell==i && lo->h==h)return (lo->type&0x7f)==poi::Water;
        }
        const auto &c=G.cells[std::size_t(i)];
        if(!(c.flags&Open) || h>=c.roof)return true;
        if(h>c.ground) {
            if(c.water==-128 || c.water<=c.ground)return false;
            const int x=G.x0+i%W,y=G.y0+i/W;
            return h<=(hasRun(G,x,y)?streamSurface(G,x,y):int(c.water));
        }
        if(c.under!=-128 && c.under<c.ground-1 && h>c.under) {
            const int mat=c.deco&DecoMaterial;
            if(mat==DecoIceSheet)return true;   // the water under the ice bears it
            const bool thick=mat==DecoStoneDeck || mat==DecoRootDeck || mat==DecoIceDeck;
            if(h<c.ground-(thick?1:0))return c.water!=-128 && h<=c.water;   // the hollow under a deck, or the water in it
        }
        return true;
    };
    // What is at a block: a voxel's index, -1 air, -2 rock (off the grid is rock).
    auto at=[&](int cx,int cy,int h)->int {
        if(cx<0 || cy<0 || cx>=W || cy>=H)return -2;
        const int i=cy*W+cx;
        for(int n=first[std::size_t(i)];n<first[std::size_t(i)+1];++n)if(vox[std::size_t(n)].h==h)return n;
        return rock(i,h)?-2:-1;
    };
    static constexpr int face[6][3]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    std::vector<int> queue;
    // Held: joined to the rock through faces (doors: whether the places' doors still stand).
    auto flood=[&](bool doors) {
        queue.clear();
        auto out=[&](const Vox &v){return (v.state&Gone) || (!doors && v.kind==Door);};
        for(std::size_t n=0;n<vox.size();++n) {
            auto &v=vox[n];
            v.state&=static_cast<unsigned char>(~Held);
            if(out(v))continue;
            if(v.state&Fixed){v.state|=Held;queue.push_back(int(n));continue;}
            const int cx=v.cell%W,cy=v.cell/W;
            for(const auto &d:face)if(at(cx+d[0],cy+d[1],v.h+d[2])==-2){v.state|=Held;queue.push_back(int(n));break;}
        }
        for(std::size_t k=0;k<queue.size();++k) {
            const Vox v=vox[std::size_t(queue[k])];
            const int cx=v.cell%W,cy=v.cell/W;
            for(const auto &d:face) {
                const int m=at(cx+d[0],cy+d[1],v.h+d[2]);
                if(m<0)continue;
                auto &o=vox[std::size_t(m)];
                if((o.state&Held) || out(o))continue;
                o.state|=Held;queue.push_back(m);
            }
        }
    };
    flood(true);
    // The rest, clump by clump (blocks that touch by a face, an edge or a corner are one clump).
    bool anyDoor=false;
    std::vector<int> clump;
    std::vector<PoiVoxel> added;
    constexpr int Reach=30;
    struct Tie {int n,gap,dir;};
    std::vector<Tie> ties;
    // what is at a block, for a tie: -1 air (or a block already taken away), -2 a hold, -3 a block that hangs itself
    auto hold=[&](int cx,int cy,int h) {
        const int m=at(cx,cy,h);
        if(m<0)return m;
        const auto &o=vox[std::size_t(m)];
        return (o.state&Gone)?-1:(o.state&Held)?-2:-3;
    };
    for(std::size_t n0=0;n0<vox.size();++n0) {
        if(vox[n0].kind==Door)anyDoor=true;
        if(vox[n0].state&(Held|Seen))continue;
        clump.assign(1,int(n0));vox[n0].state|=Seen;
        bool touches=false,strict=true,lights=true,built=false;
        for(std::size_t k=0;k<clump.size();++k) {
            const Vox v=vox[std::size_t(clump[k])];
            if(v.kind!=Strict)strict=false;
            if(v.poi<0 || (placed[std::size_t(v.poi)].type&0x7f)!=poi::Glow)lights=false;
            if(v.poi>=0)built=true;
            const int cx=v.cell%W,cy=v.cell/W;
            for(int dz=-1;dz<=1;++dz)for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx) {
                if(!dx && !dy && !dz)continue;
                const int m=at(cx+dx,cy+dy,v.h+dz);
                if(m==-1)continue;
                if(m==-2){touches=true;continue;}
                auto &o=vox[std::size_t(m)];
                if(o.state&Held){touches=true;continue;}
                if(o.state&Seen)continue;
                o.state|=Seen;clump.push_back(m);
            }
        }
        if((touches && !strict) || (lights && clump.size()<=4))continue;
        if(!touches && built) {
            ties.clear();
            Tie best{-1,Reach+1,0};
            bool shims=false;
            for(int n:clump) {
                const Vox v=vox[std::size_t(n)];
                if(v.poi<0)continue;
                const int cx=v.cell%W,cy=v.cell/W;
                for(int dir=-1;dir<=1;dir+=2) {
                    if(hold(cx,cy,v.h+dir)!=-1)continue;
                    int gap=1,met=-1;
                    for(;gap<=Reach;++gap)if((met=hold(cx,cy,v.h+dir*(gap+1)))!=-1)break;
                    if(gap>Reach || met!=-2)continue;
                    if(dir<0 && gap<=2){if(!shims){ties.clear();shims=true;}ties.push_back({n,gap,dir});}
                    if(gap<best.gap || (gap==best.gap && dir<0 && best.dir>0))best={n,gap,dir};
                }
            }
            if(!shims && best.n>=0 && (clump.size()>3 || best.gap<=2))ties.push_back(best);
            if(!ties.empty()) {
                for(const Tie &t:ties) {
                    const Vox v=vox[std::size_t(t.n)];
                    PoiVoxel made=placed[std::size_t(v.poi)];
                    if((made.type&0x7f)==poi::Glow) {   // a stalk is not a lamp
                        made.type=static_cast<unsigned char>((made.type&poi::DoorBit)|poi::Built);
                        made.r=static_cast<unsigned char>(made.r*3/5);made.g=static_cast<unsigned char>(made.g*3/5);made.b=static_cast<unsigned char>(made.b*3/5);
                    }
                    for(int k=1;k<=t.gap;++k) {
                        made.h=static_cast<signed char>(int(v.h)+t.dir*k);
                        const auto lo=std::lower_bound(placed.begin(),placed.end(),made,before);
                        if(lo!=placed.end() && lo->cell==made.cell && lo->h==made.h)*lo=made;   // a dug-out voxel there
                        else added.push_back(made);
                    }
                }
                for(int n:clump)vox[std::size_t(n)].state|=Held|Fixed;
                continue;
            }
        }
        for(int n:clump) {
            auto &v=vox[std::size_t(n)];
            v.state|=Gone;
            if(v.poi>=0)placed[std::size_t(v.poi)].type=poi::Air;
            else G.pruned.push_back((unsigned(v.cell)<<8)|unsigned(int(v.h)+128));
        }
    }
    std::sort(G.pruned.begin(),G.pruned.end());
    if(anyDoor) {
        // With the doors gone: a place's voxel that was held and no longer is leaves with them.
        for(auto &v:vox)if(v.state&Held)v.state|=WasHeld;
        flood(false);
        for(auto &v:vox)
            if((v.state&WasHeld) && !(v.state&(Held|Gone)) && v.kind==Placed && v.poi>=0)
                placed[std::size_t(v.poi)].type|=poi::DoorBit;
    }
    if(!added.empty()) {   // the stalks and props (the voxels' indices are used no more)
        placed.insert(placed.end(),added.begin(),added.end());
        std::stable_sort(placed.begin(),placed.end(),before);
    }
}

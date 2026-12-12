// Four growing habits share a rooted stem, fork and real load-bearing boughs. Coordinates
// here are in blocks, so the limbs and their leaf clusters meet face to face in the voxel mesh.
inline Part woodlandPart(const Mark &m,int x,int y,int h,int standing) {
    const int dx=x-m.x,dy=y-m.y,rotation=m.lean&3;
    const int u=rotation==0?dx:rotation==1?dy:rotation==2?-dx:-dy;
    const int v=rotation==0?dy:rotation==1?-dx:rotation==2?-dy:dx;
    const int r=m.radius,H=m.top-m.ground,k=h-m.ground,base=standing<-1000?m.ground:standing;
    if(h<=base || k>H+2 || H<6)return Part::None;
    const int shape=(m.style>>2)&3;
    const bool swamp=m.kind==Mangrove,willow=shape==1,snag=shape==3 && !swamp;
    const unsigned seed=hash(unsigned(m.x),m.y,53);
    // Roots run down to the local bank, including the four separate feet of a mangrove.
    const int rootHeight=swamp?std::max(4,H/3):std::max(2,H/6);
    if(h-base<=rootHeight+1){
        constexpr int toes[4][2]={{5,1},{-3,4},{-4,-2},{2,-5}};
        for(const auto &t:toes){
            const float f=std::clamp(float(h-base-1)/float(rootHeight),0.f,1.f);
            const float spread=(1.f-f)*(swamp?1.18f:.86f),ex=t[0]*spread,ey=t[1]*spread;
            const float a=u-ex,b=v-ey;
            if(a*a+b*b<=(1.2f+f)*(1.2f+f))return f<.3f && ((seed+dx+dy)&3)==0?Part::LichenBark:Part::Wood;
        }
    }
    const int fork=std::max(3,H*(snag?3:4)/10);
    const float bend=shape==2?-2.6f:swamp?2.1f:1.5f;
    const float t=std::clamp(float(k)/float(fork),0.f,1.f);
    const float leader=bend*t*t,back=.8f*t;
    if(k<=fork+1 && (!swamp || k>=rootHeight-1)){
        const float radius=(k<=2?2.55f:2.1f)-.43f*t;
        if((u-leader)*(u-leader)+(v-back)*(v-back)<=radius*radius)
            return k>1 && ((u*7+v*3+int(seed&15))&7)==0?Part::LichenBark:Part::Wood;
    }
    const int arms=snag?3:4;
    static constexpr int dirs[4][2]={{-5,1},{4,3},{1,-5},{-1,4}};
    for(int arm=0;arm<arms;++arm){
        const int start=fork+(arm&1)*2;
        const float side=shape==2 && arm==1?1.36f:1.f;
        const float ex=dirs[arm][0]*r*(shape==2?.143f:.118f)*side+bend*.48f,ey=dirs[arm][1]*r*(shape==2?.083f:.112f);
        // Patch 751 (the player: "I found a lot of random floating blocks"): a bough was one disc a level, at the place its
        // curve had reached by that level. Where it travelled further in a level than it is thick (a low tree's
        // boughs, any bough's flat first stretch) the discs no longer met: the bough's far end, and the crown on
        // it, hung in the air beside the trunk. Now a level holds the whole stretch the bough travels from half a
        // level under it to half a level over it, so each level shares a column with the next, and the wood runs
        // on into the middle of its crown. A bough never ends lower than it starts.
        const int end=std::max(start,H-(snag?int((seed>>(arm*2))&3u)+2:willow?(arm&1)+1:shape==2?(arm==0?8:arm==2?4:2):2+(arm*3)%5));
        if(k>=start-1 && k<=end+1){
            const float span=float(std::max(1,end-start));
            const float s=std::clamp(float(k-start)/span,0.f,1.f);
            const float s0=std::clamp((float(k-start)-.5f)/span,0.f,1.f),s1=std::clamp((float(k-start)+.5f)/span,0.f,1.f);
            const float bow0=s0*(2.f-s0),bow1=s1*(2.f-s1);
            const float lu=ex-bend,lv=ey-.8f,len2=lu*lu+lv*lv;
            const float along=len2>1e-4f?std::clamp(((float(u)-bend)*lu+(float(v)-.8f)*lv)/len2,bow0,bow1):bow0;
            const float bx=bend+lu*along,by=.8f+lv*along;
            const float radius=std::max(1.f,1.55f-.67f*s);
            if((u-bx)*(u-bx)+(v-by)*(v-by)<=radius*radius)return Part::Wood;
        }
        if(snag)continue;
        const int crown=end+(shape==0?1:0);
        const float lx=std::max(2.2f,r*(shape==2?.55f:.40f)),ly=std::max(2.f,r*(shape==2?.31f:willow?.40f:.44f));
        const float tx=(u-ex)/lx,ty=(v-ey)/ly,rad=tx*tx+ty*ty;
        if(rad>1.f)continue;
        const float dome=(1.f-rad);
        const int low=crown-1-int(dome*(willow?3:2)),high=crown+1+int(dome*(shape==2?1:3));
        const unsigned grain=hash(seed,dx,dy);
        if(k>=low && k<=high){
            if(rad>.86f && (grain&7)==0)continue;
            if(k<=low+1)return Part::LeafShade;
            if(k==high && arm!=2)return willow?Part::LeafGrey:Part::LeafTip;
            return arm==2 && ((seed>>5)&1u)?Part::LeafGrey:Part::Leaf;
        }
        // Patch 751: no strand under a gap in the crown's rim (it hung from nothing).
        if(willow && rad>.46f && rad<.92f && grain%4u==0 && !(rad>.86f && (grain&7)==0) && k<low && k>=low-2-int((grain>>6)%5))
            return Part::Vine;
    }
    return Part::None;
}

// Low terrain-scale formations, including colonies with several stems or layers.
// All the feet follow the local rock and each piece grows into its neighbours.
inline Part clusterPart(const Mark &m,int x,int y,int h,int standing) {
    const int dx=x-m.x,dy=y-m.y,turn=m.lean&3;
    const int a=turn==0?dx:turn==1?dy:turn==2?-dx:-dy,b=turn==0?dy:turn==1?-dx:turn==2?-dy:dx;
    const int z=h-(standing<-1000?m.ground:standing),r=m.radius,aa=std::abs(a),bb=std::abs(b);
    if(z<1 || z>12 || aa>r || bb>r)return Part::None;
    const unsigned roll=hash(unsigned(m.x),m.y,39);
    const int shift=int((roll>>8)%3u)-1;
    switch(m.style) {
    case cave_life::NurseLog: {
        const int offset=std::max(0,aa-r/2)/2;
        if(aa<r && (b-offset)*(b-offset)+(z-2)*(z-2)<=4)
            return z>=3 && a<=1?Part::Moss:Part::Wood;
        // Patch 751: the log's limb climbs a block every two; each step now stands on the one before (its steps
        // met only at their edges and looked like slabs hanging over the log).
        if(a>0 && a<r-2 && b==-1 && (z==3+(a-1)/2 || ((a&1) && a>1 && z==2+(a-1)/2)))return Part::Wood;
        if((a==-3 || a==1) && b==2 && z<=2)return Part::CapOchre;
        break;
    }
    case cave_life::Flowstone:case cave_life::StoneFan:
        if(aa<r && bb<r-1){
            const int beds=m.style==cave_life::Flowstone?std::max(0,5-std::abs(a+b/3)/2-bb/3):
                                                     std::max(0,6-aa/2-std::abs(b-a/2)/2);
            if(z<=beds)return z==beds?(m.style==cave_life::Flowstone?Part::Calcite:Part::DSecond):Part::Rock;
        }
        break;
    case cave_life::ShelfFungus: {
        // Patch 751: the stalk stands on each column's own ground, but its shelves keep one level (the mark's):
        // on a slope a shelf followed the ground and broke into slabs a block apart.
        const int zc=h-m.ground;
        if(a*a+b*b<=4 && zc<=6)return Part::Stalk;
        if((zc==3 && (a-1)*(a-1)+b*b<=11) || (zc==5 && (a+2)*(a+2)+(b-1)*(b-1)<=10) ||
           (zc==7 && a*a+(b+1)*(b+1)<=9))return zc==7?Part::CapOchre:Part::Gill;
        break;
    }
    case cave_life::ReedBed:
        for(const auto &t:{std::array<int,2>{-3,1},{-1,-2},{1,0},{2,3},{3,-2}}) {
            const int len=3+(std::abs(t[0]+2*t[1])+int(roll&3u))%4;
            // Patch 751: where the reed leans over (its fourth block) it holds both columns, so it stays one stem.
            if(z<=len && b==t[1] && (a==t[0]+(z>3?1:0) || (z==4 && a==t[0])))return z==len?Part::Stalk:Part::LeafShade;
            if(z==2 && a==t[0]-1 && b==t[1])return Part::Leaf;
        }
        break;
    case cave_life::CrystalSpray:case cave_life::CoralBed:
        for(const auto &t:{std::array<int,2>{-1,2},{1,1},{-2,-1},{2,-2},{0,0}}) {
            const int len=3+(std::abs(t[0]+t[1]*3+shift)%7);
            if(z>len)continue;
            const int s=z==len?z-2:z-1;   // patch 751: the tip stands on the block under it (it leaned off by a corner)
            const int ax=t[0]+s*t[0]/4,by=t[1]+s*t[1]/5;
            if((a-ax)*(a-ax)+(b-by)*(b-by)<=(z==len?0:1)){
                if(m.style==cave_life::CoralBed)return z>=len-1?Part::DAccent:Part::Calcite;
                return z>=len-1?Part::DSecond:Part::Crystal;
            }
            if(m.style==cave_life::CoralBed && z>len/2 && b==by && a==ax-1)return Part::DAccent;
        }
        break;
    case cave_life::BoneBed:
        if(aa<r && b==0 && z==1)return Part::Bone;
        // Patch 751: a rib is an arc that stands on the ground at its end (its blocks met only at their corners
        // and its end hung a block over the floor).
        // Each end column stands on its own ground, so on a slope only the two blocks of the crown can come loose.
        if(aa<r-1 && ((a+r)&1)==0 && bb<=3 && (z==1+bb-std::max(0,bb-2)*2 || (bb>=2 && z==bb-std::max(0,bb-2)*2) || (bb==1 && z==1)))return Part::Bone;
        break;
    case cave_life::Clinker:case cave_life::Rubble: {
        const int d1=a*a+(b+1)*(b+1),d2=(a-3)*(a-3)+(b-2)*(b-2),d3=(a+4)*(a+4)+b*b;
        const int top=std::max({4-d1/3,3-d2/3,3-d3/2});
        if(z<=top)return m.style==cave_life::Clinker?Part::Basalt:z==top?Part::DSecond:Part::Rock;
        break;
    }
    }
    return Part::None;
}

// Four habitat-scale silhouettes. All growth starts at the actual terrain of its column;
// a bent lantern ends in a hanging bell, while a shelf exposes its bedding on the side.
inline Part countryGrowth(const Mark &m,int x,int y,int h,int standing) {
    const int dx=x-m.x,dy=y-m.y,r=m.radius,direction=m.lean&3;
    const int u=direction==0?dx:direction==1?dy:direction==2?-dx:-dy;
    const int v=direction==0?dy:direction==1?-dx:direction==2?-dy:dx;
    const int z=h-(standing<-1000?m.ground:standing);
    const unsigned seed=hash(unsigned(m.x),m.y,17);
    if(z<=0 || z>m.top-m.ground+1)return Part::None;
    if(m.kind==LanternReeds){
        // Patch 761 (the player: "a lot of the big glow plants all spawn next to each other, making everything look really
        // cluttered and messy"): five lanterns stood anywhere in a nine-block square, their blades and bells crossing
        // one another. A stand is now two or three, set round a ring three to five blocks out at even turns, so each
        // stalk and its bell stand clear of the next.
        const int stems=2+int(seed%2u);
        const float turn=float((seed>>4)%628u)*.01f;
        for(int stem=0;stem<stems;++stem){
            const unsigned k=hash(seed,stem,9);
            const float a=turn+6.2831853f*float(stem)/float(stems)+float(int((k>>24)%41u)-20)*.01f;
            const float ring=stem==0 && stems==3?0.f:3.f+float((k>>20)%3u);
            const int bx=int(std::lround(std::cos(a)*ring)),by=int(std::lround(std::sin(a)*ring));
            const int height=6+int((k>>16)%5),side=(k&1)?1:-1;
            // Patch 751: where the stem bends over it holds the column it leaves as well, and its blade leans out
            // in two overlapping steps (both met their own stem only at an edge).
            const int lift=std::max(0,z-height+4),bend=side*(lift/2),before=side*(std::max(0,lift-1)/2);
            if(z<=height && (u==bx+bend || u==bx+before) && v==by)return z+2>=height?Part::Stalk:Part::LeafGrey;
            if(z>height-3 && z<=height && u==bx+side*3 && std::abs(v-by)<=int(z==height-1))
                return z==height-2?Part::DShine:Part::Brass;
            if(v==by && ((z<=2 && u==bx-side) || (z>=2 && z<=4 && u==bx-2*side)))return Part::LeafShade;
        }
        return Part::None;
    }
    if(m.kind==HollowRoot){
        const int top=std::max(0,6-std::abs(v+u/4));
        if(std::abs(u)<r && z<=top && (z>top-3 || top<4))return z==top?Part::Moss:Part::LichenBark;
        if(std::abs(u-1)<3 && (v==z-4 || v==z-3) && z<6)return Part::Wood;   // patch 751: two thick, so its steps overlap
        return Part::None;
    }
    const int reach=r-std::abs(u)/2;
    if(std::abs(u)>=r || std::abs(v+u/3)>reach)return Part::None;
    const int ridge=std::abs(v+u/3);
    if(m.kind==ChalkShelf){
        const int top=std::max(0,4-ridge/2-std::abs(u+2)/4)+(u>=1 && u<=3?1:0);
        if(z<=top)return z==top?Part::Calcite:z%2?Part::Stone:Part::DSecond;
        return Part::None;
    }
    const int form=m.style;
    if(form==Reef || form==Shoal || form==Delta || form==Fen){
        const int top=std::max(0,3-ridge/2)+(u>-3 && u<2 && ridge<3?2:0);
        if(z<=top)return z==top?Part::Moss:Part::DMain;
        if((u+21)%4==0 && v==u/3 && z<top+4)return Part::Calcite;
    }else if(form==Geode || form==Icefield || form==Karst || form==Grotto){
        for(int j=-1;j<=1;++j){const int base=2-std::abs(j),a=u-j*3-z/4,b=v-j;
            if(z<=4+base*3 && a*a+b*b<=std::max(0,base+1-z/5))return z>=3+base*3?Part::DShine:Part::Crystal;}
    }else if(form==Caldera || form==LavaTube || form==Dune || form==Playa){
        const int top=std::max(0,6-ridge-std::abs(u)/3);
        if(z<=top)return form==Dune || form==Playa?Part::DSecond:((z+u+12)%4==0?Part::DAccent:Part::Basalt);
    }else{
        const int top=std::max(0,5-ridge/2-std::abs(u)/3+(u>0?1:0));
        if(z<=top)return z==top?Part::Calcite:z%3?Part::DMain:Part::DAccent;
    }
    return Part::None;
}

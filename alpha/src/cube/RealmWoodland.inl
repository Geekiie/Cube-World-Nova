// Included inside realms::outside. Use the mainland's own narrowing trunks,
// branch crowns, birches, conifer whorls, roots and bird/leaf emitters.
// Decoration is restricted to the current zone and never requests a neighbour.
namespace woods {
struct Stem { int x,y,spacing; };

// World::generateZone seeds the game thread immediately before entering
// realms::generate. The terrain sampler uses dice, so this is also the exact
// start of the stream expected by the subsequent resident/equipment pass.
struct ZoneStream {
    unsigned start;
    ~ZoneStream() { srand(start); }
};

// Retain every natural surface on the steep side of a tree. The normal tree
// builder can otherwise replace a cliff with leaves or drive a hanging vine
// through turf. Reuse one allocation per zone. Where crowns overlap,
// let the branches pass through the foliage without losing their bark.
struct Branches {
    WriteLog log;
    void grow(World &w,Zone &zone,int x,int y,int h,int radius,int height,int form,
              unsigned seed) {
        log.entries.clear();
        log.clipped=false;
        auto *previous=writeLog();
        struct Restore {
            WriteLog *saved;
            ~Restore() { writeLog()=saved; }
        } restore{previous};
        writeLog()=&log;
        srand(seed);
        w.buildTree(x,y,h+1,radius,height,form,&zone);
        // Walk backwards so multiple overlapping sprays in one voxel
        // restore the original solid even when they overlap each other.
        for(auto it=log.entries.rbegin();it!=log.entries.rend();++it) {
            const int was=it->old.blockType();
            if(was==BlockAir || was==BlockLeaves)continue;
            auto &f=zone.m_fields[(it->x&255)+(it->y&255)*256];
            auto &now=f.m_blocks[it->z-f.m_baseZ];
            if(was!=BlockTree || now.blockType()==BlockLeaves)now=it->old;
        }
    }
};

bool room(const std::vector<country::Ground> &plot,int a,int b,int reach,int foot,int height) {
    if(a<reach || b<reach || a+reach>=256 || b+reach>=256)return false;
    const int index=a+1+(b+1)*258;
    const int z=plot[index].top;
    for(int j=-reach;j<=reach;++j)for(int i=-reach;i<=reach;++i) {
        const auto &s=plot[index+i+j*258];
        if(s.road || s.causeway || s.parcel<10)return false;
        const int span=(std::max)(std::abs(i),std::abs(j));
        // Seat only the heart on a shelf. Outer branches can sweep over
        // banks, gullies and water. Do not drive a crown into a high cliff.
        if(span<=foot && (s.top<=s.water || std::abs(s.top-z)>2+span))return false;
        if(s.top-z>height*2/3+3)return false;
    }
    return true;
}

// Keep the vertical shade and patch variation of the native foliage. A
// blossom orchard, a copper stand or a mist forest supplies its own pigment.
void stain(Zone &z,const Garden &g,unsigned key) {
    using namespace country;
    if(g.cover==Green || g.cover==Snow)return;
    int amount=4;
    if(g.cover==Amber || g.cover==Blossom)amount=14;
    if(g.cover==Dark || g.cover==Mist || g.cover==Ancient)amount=10;
    for(int n=0;n<256*256;++n) {
        auto &f=z.m_fields[n];
        const int first=(std::max)(0,int(f.m_groundZ)-int(f.m_baseZ)+1);
        if(first>=f.m_size)continue;
        const unsigned patch=dice(key,(n&255)/4,(n>>8)/4);
        const int tone=int(patch%19)-9;
        const Pixel leaf=g.cover==Blossom && (patch&7)==0?Pixel(255,211,204):
            g.cover==Amber && (patch&3)==0?Pixel(237,173,42):g.leaf;
        for(int y=first;y<f.m_size;++y) {
            auto &b=f.m_blocks[y];
            if(b.blockType()!=BlockLeaves)continue;
            const int shade=(b.color[0]+b.color[1]*2+b.color[2])/4;
            b.color=blend(b.color,leaf,amount,(shade-106)*amount/32+tone);
        }
    }
}
} // namespace woods

bool woodland(World &w,Zone &z,const Plan &p,const Garden &g,int cx,int cy,int kind,
              const std::vector<country::Ground> &plot) {
    using namespace country;
    // Keep the authored arcade sites, mineral gardens, palms and mushroom
    // stands. Their spires and fronds need the specialised copse generator.
    if(p.floor==5 || (p.floor>=65 && p.floor<=67))return false;
    switch(g.cover) {
    case Green:case Mist:case Cedar:case Amber:case Blossom:case Snow:
    case Reed:case Heather:case Dark:case Ancient:break;
    default:return false;
    }
    const unsigned zoneKey=dice(p.key^0x68757a6cu,cx,cy);
    const int originX=p.origin.x*256+128,originY=p.origin.y*256+128;
    const bool highland=g.cover==Cedar || g.cover==Snow || g.cover==Dark;
    const bool wetland=g.cover==Reed || g.cover==Mist;
    const int reserve=kind==3?architecture::CrownRadius:plotSize(kind);
    const unsigned sequence=unsigned(w.m_generationSeed)+(unsigned(z.m_position[1])<<16)+unsigned(z.m_position[0]);
    woods::ZoneStream stream{sequence};
    woods::Branches branch;
    std::vector<woods::Stem> trees;
    trees.reserve(96);
    // Two scales of coherent density span zone boundaries. The first few
    // candidates get room to spread before young woodland fills the gaps.
    // Cap occupied canopy area as well as count in very wet zones.
    const int budget=3700+g.density*45;
    int used=0;
    for(int i=0;i<380 && used<budget && trees.size()<96;++i) {
        const unsigned s=dice(zoneKey,i,113);
        const int a=int(s&255),b=int((s>>8)&255);
        const int x=cx-128+a,y=cy-128+b;
        const auto &land=plot[a+1+(b+1)*258];
        if(land.road || land.causeway || land.parcel<10 || land.top<=land.water ||
           land.top>218)continue;
        const int dx=x-originX,dy=y-originY;
        const float copse=field(p.key+401,dx,dy,97);
        const float fringe=field(p.key+402,dx,dy,32);
        const float growth=.19f+g.density*.004f+copse*.42f+fringe*.26f+land.wet*.14f;
        if(float(s>>24)/256.f>growth && i>=6)continue;

        const unsigned gene=dice(zoneKey,x,y);
        const bool bank=land.top<=land.water+5;
        const bool giant=i<(g.cover==Ancient?22:6) && !bank && !highland;
        const bool seedling=!giant && (i>=290 || (gene&7)==0);
        const int elevation=land.top-Grade;
        const int pine=highland?76:wetland?6:12+std::clamp(elevation/2,0,58);
        const int species=int((gene>>16)%100);
        const int form=giant?0:(g.ice || species<pine)?1:
            species>=89 && !wetland?2:wetland && bank && species>=55?4:0;
        int radius=7+int((gene>>3)%5)+int(copse>.36f)*2;
        if(form==2)radius=6;
        else if(seedling)radius=form==1?3+int((gene>>3)%3):5+int((gene>>3)%2);
        else if(giant)radius=16+int((gene>>3)%6);
        else if(form==1)radius-=2;
        const int variation=int((gene>>10)%7);
        const int highCrown=g.cover==Ancient?radius+radius/2:giant?6:0;
        const int height=form==1?radius*2+variation:form==2?14+variation:
            form==4?24+variation:radius+radius/2+variation+highCrown;
        // Native branch centres reach 2.75 foot radii and leaves add
        // another 3.25. Birch has a fixed foot, conifers use slanted
        // whorls of two-block discs. Include the final rounding voxel.
        const int reach=form==1?(radius*14+9)/10+3:form==2?11:(3*radius+1)/2+1;
        if(reserve && (std::max)(std::abs(a-128),std::abs(b-128))<=reserve+reach)continue;
        const int spacing=(std::max)(3,radius+int((gene>>24)%3)-int(growth>.57f)*2);
        bool crowded=false;
        for(const auto &t:trees) {
            const int u=t.x-a,v=t.y-b,minimum=spacing+t.spacing;
            if(u*u+v*v<minimum*minimum){crowded=true;break;}
        }
        if(crowded || !woods::room(plot,a,b,reach,(std::max)(1,radius/4),height))continue;
        branch.grow(w,z,x,y,land.top,radius,height,form,dice(gene,331,97));
        trees.push_back({a,b,spacing});
        used+=radius*radius;
    }
    if(!trees.empty())woods::stain(z,g,zoneKey);
    return true;
}

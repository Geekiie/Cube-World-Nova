// Included in cube after glade::Grove. Ground, spawn and object lists have
// already settled. Never replace a crest, a saved fixture or an existing tree.
namespace garden {
template<class Road>
void plant(World &w,Zone &zone,int ox,int oy,Road &&road) {
    const auto center=glade::at(w.m_generationSeed,ox+128,oy+128);
    const auto region=wollay::landAt(w.m_generationSeed,ox+128,oy+128,w.m_compactSettlements,true);
    if(center.mix==0 && region.biome==wollay::Native && region.edge>200)return;
    const unsigned salt=wollay::landHash(w.m_generationSeed^0x719c4u,ox,oy);
    struct Voxel { int x,y,z,c; Piece type; };
    std::vector<Voxel> stamp;
    auto soil=[&](int x,int y) {
        const auto &f=zone.m_fields[(x-ox)+(y-oy)*256];
        int i=f.m_size-1;
        while(i>=0 && f.m_blocks[i].blockType()==BlockAir)--i;
        if(i<0 || f.m_blocks[i].isInterior())return -1;
        const int b=f.m_blocks[i].blockType();
        if(b!=BlockGrass && b!=BlockGround && b!=BlockRock && b!=BlockSnow && b!=BlockSand)return -1;
        return i+f.m_baseZ;
    };
    int accepted=0;
    for(int n=0;n<212;++n) {
        bool small=n>=72;
        const unsigned q=wollay::landHash(salt,n,61);
        int px=ox+17+int(q%222),py=oy+17+int((q>>12)%222);
        const auto moon=glade::at(w.m_generationSeed,px,py);
        Form form;
        if(moon.mix>.25f) {
            if((q>>24)%100>=unsigned(100*moon.mix))continue;
            form=Form(moon.kind);
            if(small && form!=Lantern && (q>>20)%5<2)continue;
            if(!small && (accepted>=18 || (form==Lantern && q%3)))continue;
            if(form==Crescent && std::hypot(float((px+92)%184-92),float((py+92)%184-92))<38)continue;
        } else {
            if(n%3!=0 || (!small && accepted>=5))continue;
            const auto land=wollay::landAt(w.m_generationSeed,px,py,w.m_compactSettlements,true);
            if(land.mixWild[0]!=wollay::WildForm::None || land.biome==wollay::Native)continue;
            form=Form(int(Baobab)+int(land.biome)-int(wollay::Savanna));
        }
        const int root=soil(px,py),radius=small?3:8;
        if(root<4 || road(px,py,radius,radius))continue;
        auto overlaps=[&](const auto &p,int pad) {
            return std::abs(int(p[0])-px)<=pad && std::abs(int(p[1])-py)<=pad &&
                   std::abs(int(p[2])-root)<(small?8:42);
        };
        bool clear=true;
        for(auto &o:zone.m_objects)if(overlaps(o.position,small?5:16)){clear=false;break;}
        if(!clear)continue;
        for(auto *s:zone.m_spawns)if(s && overlaps(s->position,radius)){clear=false;break;}
        if(!clear)continue;
        for(auto &item:zone.m_items)if(overlaps(item.position,small?3:5)){clear=false;break;}
        if(!clear)continue;
        stamp.clear();
        const int turn=(q>>9)&3;
        specimen(form,q,small,[&](int x,int y,int z,int color,Piece part) {
            if(!clear)return;
            if(turn&1)std::swap(x,y);
            if(turn&2)x=-x;
            const int wx=x+px,wy=y+py;
            const auto &spot=w.getBlock(wx,wy,root+z,&zone);
            if(spot.isInterior()){clear=false;return;}
            if(spot.blockType()!=BlockAir) {
                // Embed roots in a local rise, but never bury a trunk in
                // masonry, a road, water or a cliff.
                const int bed=soil(wx,wy);
                if(bed>=root+z && bed-root<=(small?1:3))return;
                clear=false;return;
            }
            if(z==1) {
                int bed=soil(wx,wy);
                if(bed<4 || root-bed>(small?1:3)){clear=false;return;}
                for(int i=bed+1;i<=root;++i)stamp.push_back({wx,wy,i,color,part});
            }
            stamp.push_back({wx,wy,root+z,color,part});
        });
        if(!clear)continue;
        if(!small)++accepted;
        for(const auto &v:stamp) {
            int mat=v.type==Pollen?13:v.type==Timber?BlockTree:v.type==Stone?BlockRock:BlockLeaves;
            w.setBlock(v.x,v.y,v.z,Block(glade::rgb(v.c),mat|(1<<BlockFlagDestructible)),&zone);
        }
    }
}
}

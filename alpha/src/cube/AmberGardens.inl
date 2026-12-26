// Amberstone's rock gardens are ordinary carved terrain. Build them after
// dressing the rooms, before applying player changes. No new roster slots.
void seatAmber(Field *fields,const Zone::AmberSeat &seat) {
    amber::fan(seat.seed,seat.length,[&](int x,int y,int h,int c,bool lit) {
        auto &field=fields[(seat.x+x)+256*(seat.y+y)];
        const int level=seat.root+(seat.pendant?-h:h);
        const int i=level-field.m_baseZ;
        if(i<0 || i>=field.m_size || field.m_blocks[i].blockType()!=BlockAir)return;
        field.m_blocks[i]=stone(Color((c>>16)&255,(c>>8)&255,c&255),lit?13:BlockRock);
    });
}
void growAmber(World &w,Zone &z) {
    z.m_depthAmber.clear();
    if(!w.m_livingGeography || w.m_marketTerritories<7 || !z.m_cavernLandscape || z.m_depthTownX<0)return;
    namespace L=caverns::landscape;
    const int zx=z.m_position[0]*256,zy=z.m_position[1]*256;
    for(int f=0;f<z.m_depthPlan.count;++f) {
        if(lookOf(z,f)!=13)continue;
        const auto &G=L::grid(relief(z,f),false);
        if(G.look!=13 || G.cells.empty())continue;
        const int bed=base(z,f);
        const unsigned seed=caverns::hash(G.seed^0xabe27u,f,13);
        std::vector<unsigned char> busy(256*256,0);
        auto reserve=[&](int x,int y,int radius) {
            for(int b=std::max(y-radius,0);b<=std::min(y+radius,255);++b)
                for(int a=std::max(x-radius,0);a<=std::min(x+radius,255);++a)busy[b*256+a]=1;
        };
        auto protect=[&](const auto &pos) {
            if(std::abs(int(pos[2])-bed)<54)reserve(int(pos[0])-zx,int(pos[1])-zy,4);
        };
        for(const auto &o:z.m_objects)protect(o.position);
        for(const auto &i:z.m_items)protect(i.position);
        for(const auto *s:z.m_spawns)if(s)protect(s->position);
        for(const auto &s:G.spots)reserve(z.m_depthTownX+sign(f)*s.x-zx,z.m_depthTownY+s.y-zy,4);
        // A room can have several outcrops, with a different aspect and
        // member count. Try alternate seats on irregular banks and vaults.
        for(int ty=0;ty<256;ty+=32)for(int tx=0;tx<256;tx+=32) {
            const unsigned k=caverns::hash(seed,zx+tx,zy+ty);
            for(int n=0;n<25;++n) {
                const unsigned q=caverns::hash(k,n,5);
                const int x=tx+int(q%32),y=ty+int((q>>8)%32);
                if(x<7 || x>248 || y<7 || y>248 || busy[x+y*256])continue;
                const int sx=(zx+x-z.m_depthTownX)*sign(f),sy=zy+y-z.m_depthTownY;
                if(!G.inside(sx,sy))continue;
                const auto &center=G.at(sx,sy);
                const int head=int(center.roof)-center.ground;
                if(!(center.flags&L::Open) || head<12)continue;
                const bool pendant=(k+n/7)%4==0;
                const int len=std::min(head-(pendant?8:3),int((q>>18)%(pendant?9:10))+(pendant?7:(k%5?13:8)));
                if(len<6)continue;
                const int root=pendant?center.roof:center.ground;
                if(!w.getBlock(zx+x,zy+y,bed+root,&z).isSolid())continue;
                bool clear=true;
                bool present=false;
                amber::fan(q,len,[&](int a,int b,int h,int,bool) {
                    if(!clear)return;
                    const int mx=sx+sign(f)*a,my=sy+b;
                    if(!G.inside(mx,my) || busy[(y+b)*256+x+a]){clear=false;return;}
                    const int index=(my-G.y0)*G.w+mx-G.x0;
                    const auto &c=G.cells[index];
                    if(!(c.flags&L::Open) || (c.flags&(L::Kept|L::Lair|L::Pad)) ||
                       (c.more&(L::Town|L::Street|L::Rail|L::Camp|L::Trail|L::Haven)) ||
                       (!G.lanes.empty() && G.lanes[index]) ||
                       (!G.art.empty() && (G.art[index]&(L::ArtWaymark|L::ArtSeal|L::ArtHidden|L::ArtPool))) ||
                       (!pendant && (c.water!=-128 || c.under!=-128 || (c.deco&L::DecoMaterial)!=L::DecoNone))) {
                        clear=false;return;
                    }
                    const int rel=pendant?root-h:root+h;
                    if(pendant?rel>=c.roof:rel<=c.ground)return;
                    if(pendant?rel<=std::max(int(c.ground),int(c.water))+6:rel>=c.roof-1){clear=false;return;}
                    if(w.getBlock(zx+x+a,zy+y+b,bed+rel,&z).blockType()!=BlockAir){clear=false;return;}
                    present=true;
                });
                if(!clear || !present)continue;
                z.m_depthAmber.push_back({q,bed+root,static_cast<unsigned char>(x),static_cast<unsigned char>(y),
                                          static_cast<unsigned char>(len),pendant});
                seatAmber(&z.m_fields[0],z.m_depthAmber.back());
                reserve(x,y,15);
                break;
            }
        }
    }
}

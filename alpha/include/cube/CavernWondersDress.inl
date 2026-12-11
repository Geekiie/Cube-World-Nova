// Included inside caverns::landscape::build (CavernLandscape.inl) after the outpost's and camps'
// marks are set down, before the wild landmarks. 2.2.8: each wonder's own growth and silhouette.
// 2.2.14 (the player: cave growth "so unbelievably overwhelming"): each grove is about half as thick and its
// growth goes down through addFlora (CavernLandscape.inl): clear of the walking lanes, at most three
// tall growths with their foot in any 32x32 square.
for(int k=0;k<G.wonders;++k) {
    const auto &wd=G.wonder[k];
    const float R=float(wd.r);
    auto around=[&](int q,float inner,float outer,int &x,int &y) {
        const unsigned h=hash(s^0xeau,k*97+q,wd.kind);
        const float a=float(h%628u)*.01f,rr=R*(inner+(outer-inner)*float((h>>10)%1000u)/1000.f);
        x=wd.x+int(std::lround(std::cos(a)*rr));y=wd.y+int(std::lround(std::sin(a)*rr));
        return h>>20;
    };
    int x,y;
    // 2.2.17: on a designed floor (FloorDesign.h) a set-piece keeps a third of its growth, in the floor's own
    // colours: the chamber reads by its few great pieces, not by a field of small glowing ones.
    const int thin=design?3:1;
    switch(wd.kind) {
    case Lanternwood:
        // A forest of towering lantern caps: the great ones first, then the understorey.
        for(int q=0;q<18;++q) {
            if(q%thin)continue;
            const unsigned v=around(q,0.f,.95f,x,y);
            if(!usable(x,y,1,false))continue;
            const auto &c=G.at(x,y);
            const int head=c.roof-c.ground;
            const bool great=q<6;
            Mark m;m.kind=Cap;m.x=short(x);m.y=short(y);m.ground=c.ground;m.lx=m.x;m.ly=m.y;
            m.radius=static_cast<unsigned char>(great?6+v%5:2+v%3);
            m.stalk=static_cast<unsigned char>(m.radius>=8?3:m.radius>=5?2:1);
            m.style=static_cast<unsigned char>((v>>3)%3u);
            m.top=static_cast<signed char>(c.ground+std::min(head-5,(great?14+2*m.radius:5+m.radius)+int(v>>5)%8));
            if(m.top-c.ground<6)continue;
            m.light=m.style==2 || (v>>7)%2u==0;m.lx=short(x+m.stalk+1);m.lz=short(m.top);
            addFlora(m,3);
        }
        break;
    case Cathedral: {
        // Pillars of crystal stand in a ring to the vault round one great glowing spire.
        const auto &centre=G.at(wd.x,wd.y);
        if(usable(wd.x,wd.y,3,false)) {
            Mark m;m.kind=Spire;m.x=wd.x;m.y=wd.y;m.ground=centre.ground;m.radius=5;
            m.top=static_cast<signed char>(centre.roof-5);m.light=true;m.lx=m.x;m.ly=m.y;m.lz=short(m.top-1);
            if(m.top-m.ground>=14)addMark(m);
        }
        // 2.2.14: eight pillars (was twelve), none across a lane into the nave; they count toward the
        // tall cap, so the shards round them thin out.
        for(int q=0;q<8;++q) {
            if(q%thin)continue;
            const float a=wd.angle+float(q)*.7854f;
            x=wd.x+int(std::lround(std::cos(a)*R*.62f));y=wd.y+int(std::lround(std::sin(a)*R*.62f));
            if(!usable(x,y,2,false))continue;
            const auto &c=G.at(x,y);
            Mark m;m.kind=Spire;m.x=short(x);m.y=short(y);m.ground=c.ground;m.radius=3;
            m.top=static_cast<signed char>(c.roof-3);m.light=q%2==0;m.lx=m.x;m.ly=m.y;m.lz=short(m.top-1);
            if(m.top-m.ground>=12)addFlora(m,255);
        }
        for(int q=0;q<12;++q) {
            if(q%thin)continue;
            const unsigned v=around(q+20,.1f,1.f,x,y);
            if(!usable(x,y,1,false))continue;
            const auto &c=G.at(x,y);
            Mark m;m.kind=Shard;m.x=short(x);m.y=short(y);m.ground=c.ground;m.radius=static_cast<unsigned char>(1+v%2);
            m.top=static_cast<signed char>(c.ground+std::min(c.roof-c.ground-3,3+int(v%7)));
            m.lean=static_cast<signed char>(int(v>>3)%3-1);m.light=v%3==0;m.lx=m.x;m.ly=m.y;m.lz=short(m.top);
            addFlora(m,3);
        }
        break;
    }
    case Falls: case Glowpools:
        // Dripstone round the plunge pool, or lit stalagmites among the bright pools.
        for(int q=0;q<(wd.kind==Falls?10:12);++q) {
            if(q%thin)continue;
            const unsigned v=around(q,wd.kind==Falls?.5f:.1f,1.f,x,y);
            if(!usable(x,y,1,true))continue;
            const auto &c=G.at(x,y);
            const int base=(c.flags&Wet)?c.water:c.ground;
            Mark m;m.kind=Stalagmite;m.x=short(x);m.y=short(y);m.ground=c.ground;m.radius=static_cast<unsigned char>(1+v%2);
            m.top=static_cast<signed char>(base+std::min(c.roof-base-3,3+int(v%(wd.kind==Falls?12:6))));
            m.light=wd.kind==Glowpools || v%4==0;m.lx=m.x;m.ly=m.y;m.lz=short(m.top);
            m.style=wd.kind==Glowpools?8:0;
            addFlora(m,3);
        }
        break;
    case Gorge:
        // Ember vents along the rims and black basalt columns on the banks.
        for(int q=0;q<16;++q) {
            if(q%thin)continue;
            const unsigned v=around(q,.1f,1.f,x,y);
            if(!usable(x,y,1,false))continue;
            const auto &c=G.at(x,y);
            Mark m;m.x=short(x);m.y=short(y);m.ground=c.ground;m.lx=m.x;m.ly=m.y;
            if(q%3==0){m.kind=Fire;m.radius=1;m.top=static_cast<signed char>(c.ground+1);m.light=true;m.lz=short(c.ground+1);}
            else {m.kind=Stalagmite;m.radius=static_cast<unsigned char>(1+v%2);m.style=9;
                  m.top=static_cast<signed char>(c.ground+std::min(c.roof-c.ground-3,4+int(v%10)));m.lz=short(m.top);}
            addFlora(m,3);
        }
        break;
    case Colossus: {
        // A colossus sleeps in the ground: its head, a raised hand, the broken court round it.
        const auto &c=G.at(wd.x,wd.y);
        Mark m;m.kind=Statue;m.x=wd.x;m.y=wd.y;m.ground=c.ground;m.radius=9;m.stalk=17;
        // It faces the way in.
        const float face=std::atan2(float(-wd.y),float(-wd.x));
        m.style=static_cast<unsigned char>(int(std::lround((face+3.14159f)/.7854f))&7);
        m.top=static_cast<signed char>(c.ground+std::min(c.roof-c.ground-2,14));m.light=true;m.lx=m.x;m.ly=m.y;m.lz=short(c.ground+8);
        if(c.roof-c.ground>=18)addMark(m);
        for(int q=0;q<16;++q) {
            if(q%thin)continue;
            const unsigned v=around(q,.55f,1.f,x,y);
            if(!usable(x,y,1,false))continue;
            const auto &b=G.at(x,y);
            Mark n;n.x=short(x);n.y=short(y);n.ground=b.ground;n.lx=n.x;n.ly=n.y;
            if(q%4==3){n.kind=Stele;n.radius=2;n.top=static_cast<signed char>(b.ground+std::min(b.roof-b.ground-3,7));n.light=true;n.lz=short(n.top-1);}
            else if(q%4==2){n.kind=Coffin;n.radius=3;n.style=static_cast<unsigned char>(v&1);n.top=static_cast<signed char>(b.ground+2);}
            else {n.kind=Pillar;n.radius=2;n.top=static_cast<signed char>(b.ground+std::min(b.roof-b.ground-2,3+int(v%12)));n.lz=short(b.ground+3);}
            addMark(n);
        }
        break;
    }
    case Rime:
        // Ice: blue shards and columns, frost on the ground, icicles overhead (piece()).
        for(int q=0;q<16;++q) {
            if(q%thin)continue;
            const unsigned v=around(q,0.f,1.f,x,y);
            if(!usable(x,y,1,false))continue;
            const auto &c=G.at(x,y);
            Mark m;m.x=short(x);m.y=short(y);m.ground=c.ground;m.lx=m.x;m.ly=m.y;m.style=7;
            if(q<4){m.kind=Stalagmite;m.radius=static_cast<unsigned char>(2+v%2);
                    m.top=static_cast<signed char>(c.ground+std::min(c.roof-c.ground-3,8+int(v%10)));m.light=true;m.lz=short(m.top);}
            else {m.kind=Shard;m.radius=static_cast<unsigned char>(1+v%2);m.lean=static_cast<signed char>(int(v>>3)%3-1);
                  m.top=static_cast<signed char>(c.ground+std::min(c.roof-c.ground-3,3+int(v%8)));m.light=v%3==0;m.lz=short(m.top);}
            addFlora(m,3);
        }
        break;
    case Garden:
        // Root giants hold their crowns high under the vault; vines hang from it (piece()).
        for(int q=0;q<4;++q) {
            if(q%thin)continue;
            const unsigned v=around(q,.1f,.85f,x,y);
            if(!usable(x,y,2,false))continue;
            const auto &c=G.at(x,y);
            if(c.roof-c.ground<20)continue;
            Mark m;m.kind=RootTree;m.x=short(x);m.y=short(y);m.ground=c.ground;
            m.stalk=static_cast<unsigned char>(2+v%2);m.radius=static_cast<unsigned char>(8+v%4);
            m.top=static_cast<signed char>(c.roof-6);m.light=true;m.lx=short(x+3);m.ly=m.y;m.lz=short(m.top);
            addFlora(m,3);
        }
        break;
    case Chasm: {
        // Lamps and warning signs at both ends of the rope bridge.
        const float ca=std::cos(wd.angle),sa=std::sin(wd.angle);
        for(int end:{-1,1}) {
            const float off=float(end)*10.f;
            for(int side:{-1,1}) {
                x=wd.x+int(std::lround(-sa*off+ca*3.5f*float(side)));y=wd.y+int(std::lround(ca*off+sa*3.5f*float(side)));
                if(!G.inside(x,y))continue;
                const auto &c=G.at(x,y);
                if(!(c.flags&Open) || (c.flags&Wet))continue;
                Mark m;m.x=short(x);m.y=short(y);m.ground=c.ground;m.lx=m.x;m.ly=m.y;
                if(side<0){m.kind=LampPost;m.top=static_cast<signed char>(c.ground+5);m.light=true;m.lz=m.top;}
                else {m.kind=Sign;m.stalk=1;m.style=static_cast<unsigned char>(std::fabs(ca)>std::fabs(sa)?0:1);
                      m.top=static_cast<signed char>(c.ground+5);}
                G.marks.push_back(m);
            }
        }
        break;
    }
    default:break;
    }
}

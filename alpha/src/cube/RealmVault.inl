// Included inside WollayScar.cpp. The original keeper cavern remains
// connected to its galleries. Only its eastern bay becomes a high court.
bool vaultDoor(const Zone &z) {
    return z.m_scarLandscape && z.m_scarBasin>=1 && z.m_scarBasin<=realms::Count && !z.m_scarInstance;
}
Block doorLeaf(int q,int h,int rise) {
    constexpr int inside=1<<BlockFlagInterior;
    int rung=h-rise;
    if(rung<=0)return Block({23,0,0},BlockAir|inside);
    const int side=std::abs(q);
    const int star=std::abs(rung-7)+side;
    Color c(56,47,44);
    if(rung<3 || rung>11 || side==6 || rung==5 || rung==9)c={105,91,67};
    if(side==0 || side==6 || star==5 || star==4)c={184,137,71};
    if(star<=2 || ((rung==5 || rung==9) && (side==4 || side==6)))return Block({255,217,139},13|inside);
    return Block(c,BlockBuilding|inside);
}
void carveSanctum(Zone &z,const caverns::ScarBasin &area,const Color *colors) {
    constexpr int gate=realms::Portcullis;
    const int datum=caverns::scarColumn(area,scar_gear::stationX,0).ground;
    const int inside=1<<BlockFlagInterior;
    const int pattern=int(area.rock.seed%4u);
    const Block obsidian({2,2,3},BlockBuilding|inside),end({255,255,255},13|inside);
    const Block granite(colors[0],BlockRock|inside),rim(colors[2],BlockBuilding|inside);
    const Block beacon(colors[3],13|inside),gilt({180,139,81},BlockBuilding|inside);
    // Two colonnades with lit bays, staggered ribs and a sunken approach
    // from the west. Leave the original northern bench and both loops open.
    for(int y=-20;y<=20;++y)for(int x=49;x<=realms::PortalX+4;++x) {
        const int a=std::abs(y), d=x-gate;
        const bool tunnel=d>0;
        if(tunnel && a>10)continue;
        if(x<61 && a>6 && !caverns::scarColumn(area,x,y).open)continue;
        const int old=caverns::scarColumn(area,(std::min)(104,x),y).ground;
        const int run=(std::max)(0,61-x);
        const int base=z.m_scarBed+datum+std::clamp(old-datum,-run,run);
        const int span=(std::max)(0,18-a);
        const int rib=(x+pattern)%9;
        const int crown=tunnel?15:21+(span*span)/43+((rib==0 || rib==1)?-2:0);
        Field &f=z.m_fields[(128+y)*256+128+x];
        const int low=base-3;
        if(low<f.m_baseZ) {
            const int more=f.m_baseZ-low;
            f.resize(f.m_size+more,more);
            std::fill(f.m_blocks,f.m_blocks+more,granite);
        }
        auto write=[&](int h,const Block &b) {
            int k=base+h-f.m_baseZ;
            if(k>=0 && k<f.m_size)f.m_blocks[k]=b;
        };
        for(int h=-3;h<=crown+1;++h) {
            if(tunnel) {
                const int width=6-(d>=8?1:0);
                const bool exit=x==realms::PortalX+3 && a<=5 && h>=1 && h<=11;
                const bool closed=x>=realms::PortalX+3 || h<=0 || h>=14 || a>width;
                if(exit)write(h,end);
                else if(closed)write(h,obsidian);
                else write(h,Block({static_cast<unsigned char>(d<23?2:12+(d-23)*19),0,0},BlockAir|inside));
                continue;
            }
            if(h<0){write(h,granite);continue;}
            if(!h) {
                const int ring=(x-68)*(x-68)+a*a;
                const bool trace=(ring>=76 && ring<=94) || (a==7 && x>72) ||
                    (std::abs((x-68)*y)==0 && ring<56) || (ring>=158 && ring<=170);
                write(0,trace?rim:Block(colors[1],BlockRock|inside));
                continue;
            }
            const bool pier=x>=59 && x<80 && a>=16 && a<=18 && (rib<=1 || (h<=2 && rib==2));
            const bool jamb=d>=-2 && a>6 && a<=12;
            if(x==gate && a<=6 && h<=realms::PortHeight) {
                write(h,doorLeaf(y,h,0));continue;
            }
            if(pier || jamb || (d==0 && a<=12) || (d>=-2 && a<=12 && h>realms::PortHeight)) {
                const bool light=(h==5 && pier) || (jamb && a==9 && h>=5 && h<=11) ||
                    (a<=6 && h==16 && d==-2);
                write(h,light?beacon:h<=2 || h==13 || h==14?rim:h==3 || h==12?gilt:granite);
            } else if(h>=crown)write(h,rib<2?rim:granite);
            else if((a==14 || a==15) && h>=crown-4 && rib<2)write(h,rim);
            else if(h==crown-1 && rib==0 && a%7==0)write(h,beacon);
            else write(h,Block({static_cast<unsigned char>(a>=12?154:113),0,0},BlockAir|inside));
        }
    }
}
// The host moves one complete course per beat. Recording every changed
// block through the zone journal also serves clients entering mid-lift.
void raiseSanctum(World &w,Zone &z,ServerUpdates *out) {
    constexpr int limit=realms::PortHeight;
    const bool cold=z.m_scarLiftFrame<0;
    if(z.m_scarGate!=2) {z.m_scarLiftFrame=0;return;}
    if(z.m_scarLiftFrame>=limit)return;
    const unsigned now=unsigned(w.getClock());
    if(!cold && z.m_scarLiftAt && now-z.m_scarLiftAt<140u)return;
    const int next=cold?limit:z.m_scarLiftFrame+1;
    const auto area=caverns::scar(z.m_scarKey,z.m_scarBasin,z.m_scarLandscape);
    const int ground=z.m_scarBed+caverns::scarColumn(area,scar_gear::stationX,0).ground;
    const int wx=z.m_position[0]*256+128+realms::Portcullis,wy=z.m_position[1]*256+128;
    for(int y=-6;y<=6;++y)for(int h=1;h<=limit;++h) {
        auto &f=z.m_fields[(128+y)*256+128+realms::Portcullis];
        const int k=ground+h-f.m_baseZ;
        if(k<0 || k>=f.m_size)continue;
        const auto piece=doorLeaf(y,h,next);
        auto &old=f.m_blocks[k];
        if(old.type==piece.type && old.color==piece.color)continue;
        old=piece;
        Zone::CubeChange change{};
        change.position={wx,wy+y,ground+h};change.block=piece;change.day=-1;
        z.recordBlock(change);z.m_modified=true;
        if(out)out->blocks.push_back(change);
    }
    z.m_scarLiftFrame=next;z.m_scarLiftAt=now;
    if(out && !cold && (next==1 || next==7 || next==limit)) {
        ServerUpdates::SoundPacket s{};
        s.position={float(wx)+.5f,float(wy)+.5f,float(ground)+next};
        s.sound=next==1?SoundLever:SoundSmash1;s.pitch=next==limit?.72f:.58f;s.volume=next==7?.14f:.26f;
        out->sounds.push_back(s);
    }
}

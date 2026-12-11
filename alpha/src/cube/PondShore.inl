static void finishPondBank(World &world,Zone &zone,int cx,int cy,int grade,unsigned seed) {
    const auto land=wollay::landAt(world.m_generationSeed,cx,cy,world.m_compactSettlements,true);
    const bool ash=land.biome==wollay::DeadLands;
    for(int dx=-18;dx<=16;++dx)for(int dy=-14;dy<=12;++dy) {
        const int x=cx+dx,y=cy+dy;
        if(x/256!=zone.m_position[0] || y/256!=zone.m_position[1] ||
           pond::basin(dx,dy,seed) || pond::decking(dx,dy) || pond::dryLanding(dx,dy) || pond::returnTread(dx,dy))continue;
        float edge=pond::waterEdge(seed,dx,dy);
        if(edge<-.74f)continue;
        Field *field=world.getField(x,y,&zone);
        if(!field || !field->m_size)continue;
        int top=field->m_baseZ+field->m_size-1;
        while(top>=field->m_baseZ && world.getBlock(x,y,top,&zone).blockType()==BlockAir)--top;
        if(top<field->m_baseZ || std::abs(top-grade)>2)continue;
        const auto original=world.getBlock(x,y,top,&zone);
        const int material=original.blockType();
        if(!shore_banks::soil(material) && material!=BlockRock)continue;
        const unsigned grit=wollay::landHash(seed,x/2,y/2);
        const int grain=int(grit%15u)-7;
        const bool pebble=grit%11u<3 && edge>-.28f;
        Color sediment=pebble?Color(154+grain,151+grain,137+grain):
            ash?Color(112+grain,97+grain,110+grain):Color(126+grain,111+grain,80+grain);
        float wet=std::clamp((edge+.74f)*1.23f,0.f,.86f);
        Color exposed;
        for(int k=0;k<3;++k)exposed[k]=static_cast<unsigned char>(
            original.color[k]+(int(sediment[k])-int(original.color[k]))*wet);
        world.setBlock(x,y,top,Block(exposed,wet>.44f?(pebble?BlockSand:BlockGround):original.type),&zone);
    }
    // The inlet, downstream bar and far lip each have one small stand. Plant
    // at actual wetted soil after grading; leave the pierside casting stretch open.
    const int stands[][2]={{-12,-7},{0,-9},{3,7}};
    for(int k=0;k<3;++k) {
        int planted=0;
        int shift=int((seed>>(3*k))&3u);
        for(int i=0;i<25 && planted<3;++i) {
            int n=(i*7+shift)%25;
            int x=cx+stands[k][0]+n%5-2,y=cy+stands[k][1]+n/5-2;
            if(x/256!=zone.m_position[0] || y/256!=zone.m_position[1] ||
               pond::decking(x-cx,y-cy) || pond::dryLanding(x-cx,y-cy))continue;
            shore_banks::Bank bank{};
            if(!shore_banks::sample(world,zone,x,y,bank))continue;
            bool crowded=false;
            for(const auto &p:zone.m_plants)if(std::abs(int(p.position[0])-x)<=1 &&
                std::abs(int(p.position[1])-y)<=1 && std::abs(int(p.position[2])-bank.floor)<=3) {
                crowded=true;break;
            }
            if(crowded)continue;
            const unsigned blade=wollay::landHash(seed,x,y);
            Zone::Plant tuft;tuft.type=ash?PlantFrostedSeedheads:
                (k==2 && planted==0?PlantFloweringSedge:PlantMarshRush);
            tuft.position=Pos(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(bank.floor+1));
            tuft.rotation=float(blade%360);tuft.scale=.060f+.004f*float((blade>>12)%6);
            tuft.daylight=255;tuft.flags|=1<<PlantFlagSway;
            zone.m_plants.push_back(tuft);++planted;
        }
    }
}

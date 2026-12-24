// Inside Plan::draw, after the final vault and street cuts. Clumps use the
// existing small Nova sprites. They neither alter a step nor claim a slot
// in the object list, even when a saved zone is generated again.
{
    // Native cave-growth offsets in CaveFoliage.h. Leave lamps and the
    // large landmark slots to the architecture. Scale below is per voxel.
    constexpr int ferngrass=PlantCaveGrowth, fern=ferngrass+2,
        chalk=ferngrass+26, limestone=ferngrass+27, root=ferngrass+37,
        reed=ferngrass+125, sedge=ferngrass+150, rush=ferngrass+152,
        swampFern=ferngrass+155, pale=ferngrass+180, schist=ferngrass+183,
        scoria=ferngrass+186, singed=ferngrass+187, cinder=ferngrass+189,
        lichen=ferngrass+192, rib=ferngrass+194, flax=ferngrass+195,
        stubble=ferngrass+198, spine=ferngrass+200, shale=ferngrass+201,
        briar=ferngrass+206, frost=ferngrass+216, sprig=ferngrass+217,
        bent=ferngrass+219, roots=ferngrass+236;
    struct Habitat {int mat,tuft,detail;unsigned density,stoneTint,reedTint;};
    constexpr Habitat groundCover[]={
        {lichen,flax,rib,82,0xc7cada,0xe9d59e},     // bone-white ash among the wet graves
        {shale,lichen,PlantStone,23,0xb6957b,0x989083},
        {shale,stubble,briar,61,0xcabdac,0xf0b270},
        {roots,stubble,rib,78,0xcbac85,0xb89063},
        {root,fern,rush,86,0x9b967d,0xd5ac63},
        {lichen,flax,briar,69,0xaa9391,0xd5b47c},
        {sedge,rush,swampFern,92,0x8b825a,0xada45a},
        {shale,rib,spine,76,0xc1a186,0xf4d79b},
        {scoria,singed,cinder,51,0xb29476,0xfaa066},
        {frost,bent,sprig,64,0xb3c4eb,0xbed8fb},
        {frost,pale,schist,46,0xb3c1e8,0xbad2ec},
        {lichen,rib,root,59,0x989ba2,0xb1a483},
        {scoria,flax,spine,67,0xb7a590,0xb69568},
        {shale,stubble,briar,54,0xbc9d82,0xe8ac66},
        {shale,stubble,flax,58,0xcfac87,0xef974b},
        {schist,lichen,limestone,32,0xd2b792,0xcb9d65},
        {root,sedge,briar,91,0x978f75,0xa6976b},
        {lichen,flax,spine,77,0x929abd,0xabadc3},
        {chalk,pale,shale,57,0xe6d4ae,0xf6e1b7},
        {chalk,limestone,sprig,61,0xdbd4c9,0xd5c4a2},
        {scoria,singed,shale,44,0xb2a3a2,0xbd8167},
        {frost,bent,roots,72,0xc6d0dc,0xc2ccd9},
        {frost,sprig,schist,51,0xc9d3ec,0xc9d5f7},
        {shale,bent,briar,62,0xe2cfba,0xb6cae1},
        {schist,flax,rib,47,0xbab2a2,0xc6ac91},
        {scoria,stubble,root,78,0xc5b499,0xb6986e},
        {lichen,fern,pale,73,0xd2c6a4,0xdcd39f},
        {limestone,ferngrass,roots,75,0xd5b999,0xb7ba72},
        {schist,shale,pale,40,0x839ad4,0x818bb9},
        {chalk,shale,spine,36,0xe1d3c2,0xdbc5b8}
    };
    static_assert(sizeof(groundCover)/sizeof(*groundCover)==Count);
    const auto &hab=groundCover[i];
    // One anchor to a four-block square, with satellite shoots leaning
    // along the same wind. A second, slower field breaks up the spacing.
    for(int v=north;v<north+256;v+=4)for(int u=west;u<west+256;u+=4) {
        const auto seed=grain(u,v,i+617);
        int x=u+int(seed&3),y=v+int((seed>>2)&3);
        if(i==3&&pit(x,y))continue;
        if(i==1&&x>-55&&x<48&&y>-92&&y<111)continue;
        const Trace trace=map.read(x,y);
        if(trace.edge>5||abs(x)>355||abs(y)>355)continue;
        const bool pool=trace.kind==Silt;
        const bool tomb=trace.kind==Grave;
        const bool internal=trace.kind==Crypt||trace.kind==Hall;
        const bool outdoor=pool||tomb||trace.kind==Earth||trace.kind==Root||
                           trace.kind==Ruin||trace.kind==Snow||trace.kind==Ash;
        const bool rim=trace.edge>=-3;
        if(!rim&&spans(trace.kind))continue;
        const int dist2=sq(x)+sq(y+48);
        if(hasBoss(i)&&dist2<sq(i==0||i==17?23:29))continue;
        if(i==2&&abs(x)<13&&y>=-122&&y<=-77)continue;
        const unsigned field=grain((x+512)/13,(y+512)/11,352+i);
        const bool sparse=(field%5)<2;
        unsigned chance=hab.density;
        if(!rim)chance/=outdoor?3:9;
        if(internal)chance=chance*2/3;
        if(sparse)chance=chance*2/5;
        if((seed>>7)%100>=chance)continue;
        const int count=rim&&!sparse?2+int((seed>>12)%4):1+int((seed>>18)%2);
        const int base=limits[cell(x,y)].floor;
        for(int k=0;k<count;++k) {
            const auto n=grain(x,y,i*7+902+k);
            const int a=k?x+int(n%5)-2:x;
            const int b=k?y+int((n>>6)%5)-2:y;
            if(!contains(a,b)||(k&&a==x&&b==y))continue;
            auto &floorField=zone.m_fields[cell(a,b)];
            const int at=floorField.m_groundZ-floorField.m_baseZ;
            const int z=floorField.m_groundZ+1;
            if(at<0||at>=floorField.m_size||abs(z-base)>1||
               !floorField.m_blocks[at].isSolid()||
               (at+1<floorField.m_size&&floorField.m_blocks[at+1].isSolid())||
               (at+2<floorField.m_size&&floorField.m_blocks[at+2].isSolid()))continue;
            const bool grass=rim&&!internal&&(n>>17)%8<5;
            int kind=k==0&&rim&&field%4==1?hab.detail:grass?hab.tuft:hab.mat;
            if(pool&&(i==0||i==4||i==6||i==9||i==16||i==17||i==25)) {
                if(!rim&&n%3)continue;
                kind=grass?(i==6?rush:reed):n%2?PlantStone:lichen;
            } else if(internal&&i!=7&&i!=11)kind=n%5?shale:PlantStone2;
            else if(!rim&&!tomb&&n%3)kind=n%2?PlantStone2:shale;
            else if(rim&&tomb&&n%7==0)kind=rib;
            else if(i==3&&kind==roots&&trace.kind!=Earth)kind=shale;
            const bool chip=kind==PlantStone||kind==PlantStone2||kind==schist||kind==shale||
                            kind==scoria||kind==frost||kind==chalk;
            const bool rigid=chip||kind==rib||kind==spine||kind==lichen||kind==root||kind==roots;
            const auto tone=rigid?hab.stoneTint:hab.reedTint;
            const float size=(kind==PlantStone||kind==PlantStone2)?.037f:
                             chip?.050f:kind==roots||kind==briar?.048f:
                             kind==fern||kind==swampFern?.078f:.064f;
            Zone::Plant plant;
            plant.type=kind;
            plant.scale=size*(.78f+.01f*float((n>>13)%45))*(rim?1.f:.69f);
            plant.rotation=float(((field>>9)%360+(n>>16)%(rigid?360:73))%360);
            plant.position={Fixed(site.x()+a)+Fixed(.23f+.01f*float((n>>4)%54)),
                            Fixed(site.y()+b)+Fixed(.23f+.01f*float((n>>20)%54)),Fixed(z)};
            plant.color={float((tone>>16)&255)/220.f,float((tone>>8)&255)/220.f,float(tone&255)/220.f};
            plant.daylight=0.f;
            plant.flags=(1u<<PlantFlagNeedsSupport)|(rigid?0u:1u<<PlantFlagSway);
            zone.m_plants.push_back(plant);
        }
    }
}
// Sample from the traveler's actual viewpoint while this bank is in memory.
// A full cell represents three blocks. The saved first row is +Y (south). The field guide turns it north-up.
int shoreSketch(lua_State *L) {
    using namespace cube;
    auto *g=static_cast<GameController *>(lua_touserdata(L,1));
    if(!g || !g->m_player)return 0;
    const int cx=arg(L,2),cy=arg(L,3),cz=arg(L,4);
    if(cx<0 || cy<0 || cx>=BlocksPerWorld || cy>=BlocksPerWorld || cz< -1000000 || cz>1000000)return 0;
    const auto eye=g->m_player->sightPosition();
    if(std::abs(int(eye[0])-cx)>24 || std::abs(int(eye[1])-cy)>24 ||
       std::abs(int(eye[2])-cz)>18)return 0;
    auto &w=g->m_world;
    std::string grid;
    bool filled=false;
    for(int dy=8;dy>=-8;--dy)for(int dx=-8;dx<=8;++dx) {
        const int x=cx+dx*3,y=cy+dy*3;
        char mark='.';
        if(x>=0 && y>=0 && x<BlocksPerWorld && y<BlocksPerWorld && dx*dx+dy*dy<=70) {
            auto *zone=w.zone(x/256,y/256);
            if(zone) {
                // Nearest exposed surface to the catch height also works under
                // a cavern roof. An overhead ceiling cannot masquerade as shore.
                int height=0;
                int distance=99;
                for(int z=cz-8;z<=cz+7;++z) {
                    auto kind=w.getBlock(x,y,z,zone).blockType();
                    if(kind==BlockAir || w.getBlock(x,y,z+1,zone).blockType()!=BlockAir)continue;
                    if(std::abs(z-cz)<distance) {distance=std::abs(z-cz);height=z;}
                }
                if(distance!=99) {
                    const Point tip{Fixed(x)+Fixed(.5),Fixed(y)+Fixed(.5),Fixed(height)+Fixed(1.5)};
                    plasma::Vector<3,float> ray(tip-eye);
                    const float length=ray.length();
                    if(length<1.f || w.rayLength(eye,ray/length,length,false,true)>=length-2.f) {
                        auto kind=w.getBlock(x,y,height,zone).blockType();
                        mark=kind==BlockWater?'w':kind==BlockBuilding?'b':kind==BlockRoad?'r':'g';
                        filled=true;
                    }
                }
            }
        }
        grid.push_back(mark);
    }
    if(!filled)return 0;
    std::string name;
    if(auto *record=w.getRecord(cx/2048,cy/2048)) {
        if(record->kind==Region::Record::SceneryCity &&
           std::hypot(double(cx-int(record->center[0])),double(cy-int(record->center[1])))<record->radius+48)
            name=utf8(w.m_speech.regionName(&w,record));
    }
    if(name.empty()) {
        const auto land=wollay::landAt(w.m_generationSeed,cx,cy,w.m_compactSettlements,w.m_livingGeography);
        name=utf8(wollay::biomeName(land.biome));
    }
    lua_pushlstring(L,grid.data(),grid.size());
    lua_pushlstring(L,name.data(),name.size());
    return 2;
}

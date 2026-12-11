// Called during the original ship's zone-generation callback, before its block
// builders run. Trim only the occupied hull and boarding-stair volume.
int airshipClear(lua_State *L) {
    auto *z=zone(L);
    const int cx=arg(L,2),cy=arg(L,3),deck=arg(L,4);
    auto bounds=[&](int x,int y,int &low,int &high,int &headroom) {
        const int dx=x-cx,dy=std::abs(y-cy);
        if(dy<=6 && std::abs(dx)<=14-dy) {
            low=deck-2;high=deck+14;headroom=deck+5;return true;
        }
        if(dx>=-24 && dx<=-12 && dy<=1) {
            low=deck+dx+10;high=low+6;headroom=low+5;return true;
        }
        return false;
    };
    for(int y=std::max(0,cy-6);y<=std::min(255,cy+6);++y) {
        for(int x=std::max(0,cx-24);x<=std::min(255,cx+14);++x) {
            int low,high,headroom;
            if(!bounds(x,y,low,high,headroom))continue;
            auto &f=z->m_fields[y*256+x];
            int top=std::min(high,f.m_baseZ+f.m_size-1);
            // Remove the rest of a crown that otherwise hangs unsupported on
            // top of the envelope. Isolated foliage elsewhere stays untouched.
            while(top+1<f.m_baseZ+f.m_size) {
                auto next=f.getBlock(top+1-f.m_baseZ).blockType();
                if(next!=cube::BlockLeaves && next!=cube::BlockTree)break;
                ++top;
            }
            for(int h=std::max(low+1,f.m_baseZ);h<=top;++h) {
                const auto kind=f.getBlock(h-f.m_baseZ).blockType();
                if(kind!=cube::BlockAir && (kind==cube::BlockTree || kind==cube::BlockLeaves || h<=headroom))
                    f.setBlock(h-f.m_baseZ,cube::Block({128,154,169},cube::BlockAir));
            }
        }
    }
    auto &plants=z->m_plants;
    plants.erase(std::remove_if(plants.begin(),plants.end(),[&](const cube::Zone::Plant &plant) {
        const int x=int(plant.position[0])-z->m_position[0]*256;
        const int y=int(plant.position[1])-z->m_position[1]*256;
        int low,high,headroom;
        return bounds(x,y,low,high,headroom) && plant.position[2]>=cube::Fixed(low) && plant.position[2]<=cube::Fixed(high);
    }),plants.end());
    return 0;
}

int archivalFoot(lua_State *L) {
    auto *w=world(L);
    auto *out=static_cast<cube::ServerUpdates *>(lua_touserdata(L,2));
    if(!w || w->m_client || !out)return 0;
    auto *actor=w->creatureByID(luaL_checkinteger(L,3));
    if(!actor || actor->m_entityData.hp<=0)return 0;
    const auto &e=actor->m_entityData;
    const bool metal=e.questZone[2]==(tag|0x602);
    if(!metal && e.questZone[2]!=(tag|0x209) && e.questZone[2]!=(tag|0x20a))return 0;
    const float yaw=e.rotation[2]*.01745329f;
    const float side=arg(L,4)<0?-.31f:.31f;
    auto sole=e.position+Point(cube::Fixed(side*e.appearance.size[0]*std::cos(yaw)),
        cube::Fixed(side*e.appearance.size[0]*std::sin(yaw)),cube::Fixed(-.5f*e.appearance.size[2]));
    const int x=cube::toBlock(sole[0]),y=cube::toBlock(sole[1]),h=cube::toBlock(sole[2]);
    auto *z=w->zone(x/256,y/256);
    if(!z)return 0;
    for(int floor=h+2;floor>=h-3;--floor) {
        const auto &ground=w->getBlock(x,y,floor,z);
        if(!ground.isSolid() || w->getBlock(x,y,floor+1,z).blockType()!=cube::BlockAir)continue;
        sole[2]=cube::Fixed(floor)+1.07f;
        cube::ServerUpdates::SoundPacket step{};step.position=plasma::Vector<3,float>(sole);
        step.sound=metal?cube::SoundLever:cube::SoundStep2;step.pitch=metal?.67f+side*.11f:.74f+side*.13f;
        step.volume=metal?.31f:.25f;out->sounds.push_back(step);
        cube::ServerUpdates::ParticlePacket grains{};grains.position=sole;
        grains.type=cube::ParticleLitCube;grains.count=metal?3:2;grains.size=metal?.075f:.095f;
        grains.spread=.20f;grains.acceleration={side*.46f,0,.92f};
        grains.color={ground.color[0]/255.f,ground.color[1]/255.f,ground.color[2]/255.f,.77f};
        out->particles.push_back(grains);break;
    }
    return 0;
}

// The waking stone, cleared cargo latch and dispatch lamp each speak at their
// own real position. The site flags and ordinary quest rewards remain authoritative.
int archivalCue(lua_State *L) {
    auto *w=world(L);
    auto *out=static_cast<cube::ServerUpdates *>(lua_touserdata(L,2));
    if(!out || w->m_client)return 0;
    auto *c=w->creatureByID(luaL_checkinteger(L,3));
    if(!c)return 0;
    int event=arg(L,4),marker=c->m_entityData.questZone[2];
    int expected=0;
    switch(event) {
    case 1: case 2: expected=tag|0x105;break;
    case 3: expected=tag|0x404;break;
    case 4: expected=tag|0x604;break;
    case 5: expected=tag|0x303;break;
    default:return 0;
    }
    if(marker!=expected)return 0;
    const auto centre=c->m_entityData.position+Point(0,0,cube::Fixed(.55f));
    cube::ServerUpdates::SoundPacket note{};
    note.position=plasma::Vector<3,float>(centre);
    note.sound=event==5?cube::SoundDrink2:event<=2?cube::SoundCraftProc:cube::SoundLever;
    note.volume=event==3?.42f:.70f;note.pitch=event==2?1.22f:event==3?.72f:.98f;
    out->sounds.push_back(note);
    if(event==3 || event==5)return 0;
    if(event==2) {
        // The skull comes apart directly above the earned seal. Leave its
        // gold in the floor and let the larger, pale splinters lift out of it.
        for(int i=0;i<6;++i) {
            const float a=float(i)*1.04719755f;
            cube::ServerUpdates::ParticlePacket tooth{};
            tooth.type=cube::ParticleLitCube;tooth.count=3;tooth.size=.16f-.012f*(i%3);
            tooth.position=centre+Point(cube::Fixed(.71f*std::cos(a)),cube::Fixed(.71f*std::sin(a)),cube::Fixed(.37f*(i%3)));
            tooth.acceleration={std::cos(a)*.9f,std::sin(a)*.9f,2.2f};
            tooth.spread=.15f;tooth.color={.76f,.79f,.69f,.87f};out->particles.push_back(tooth);
        }
    }
    const int spokes=event==2?8:event==1?4:2;
    for(int i=0;i<spokes;++i) {
        const float a=6.2831853f*i/spokes;
        cube::ServerUpdates::ParticlePacket glint{};
        glint.type=cube::ParticleGlow;glint.count=event==2?4:2;
        glint.position=centre+Point(cube::Fixed(.45f*std::cos(a)),cube::Fixed(.45f*std::sin(a)),cube::Fixed(.1f));
        glint.acceleration={std::cos(a)*.5f,std::sin(a)*.5f,event==2?1.4f:.8f};
        glint.color=event==4?plasma::Vector<4,float>(1.f,.29f,.12f,.85f):plasma::Vector<4,float>(1.f,.79f,.29f,.85f);
        glint.spread=.10f;glint.size=event==2?.15f:.09f;out->particles.push_back(glint);
    }
    return 0;
}

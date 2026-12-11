// Included in quests.cpp after the Lua bridge helpers. Wayposts are real blocks
// on the generated roads, so they have collision and appear on the voxel map.
std::string utf8(const std::wstring &value) {
    if (value.empty()) return {};
    int size=WideCharToMultiByte(CP_UTF8,0,value.data(),int(value.size()),nullptr,0,nullptr,nullptr);
    std::string result(size,'\0');
    WideCharToMultiByte(CP_UTF8,0,value.data(),int(value.size()),result.data(),size,nullptr,nullptr);
    return result;
}
constexpr unsigned char signRed=151, signGreen=99, signBlue=47;
int wayposts(lua_State *L) {
    auto *w=world(L);
    auto *z=static_cast<cube::Zone *>(lua_touserdata(L,2));
    int ox=z->m_position[0]*256,oy=z->m_position[1]*256;
    auto *rec=w->getRecord(z->m_position[0]/8,z->m_position[1]/8);
    if (!rec || rec->kind!=cube::Region::Record::SceneryCity) return 0;
    auto town=cube::wollay::townPlan(rec->seed,int(rec->center[0]),int(rec->center[1]),rec->radius);
    // One roadside sign on either approach, set beside the walking lane.
    for (int side:{-1,1}) {
        int avenue=4,along=side*(town.extent-12);
        int ax=town.cx+(town.turn?along:avenue),ay=town.cy+(town.turn?avenue:along);
        if (ax/256!=z->m_position[0] || ay/256!=z->m_position[1]) continue;
        int best=100000,bx=0,by=0,bz=0;
        for(int dy=-35;dy<=35;++dy) for(int dx=-35;dx<=35;++dx) {
            int x=ax-ox+dx,y=ay-oy+dy;
            if (x<3||y<3||x>252||y>252) continue;
            auto &f=z->m_fields[x+y*256];
            int h=ceiling(f);
            if (h<3 || f.getBlock(h-f.m_baseZ-1).blockType()!=cube::BlockRoad) continue;
            int score=dx*dx+dy*dy;
            if (score>=best) continue;
            // Avoid lamp posts, railings and other structures alongside the sign.
            bool clear=true;
            for(int i=-2;i<=2;++i) {
                auto &neighbor=z->m_fields[x+(town.turn?0:i)+(y+(town.turn?i:0))*256];
                if (std::abs(ceiling(neighbor)-h)>1) {clear=false;break;}
            }
            if (clear) {best=score;bx=x+ox;by=y+oy;bz=h;}
        }
        if (best==100000) continue;
        auto wood=[&](int x,int y,int h,unsigned char r,unsigned char g,unsigned char b) {
            w->setBlock(x,y,h,cube::Block({r,g,b},cube::BlockBuilding),z);
        };
        for(int h=0;h<=4;h++) wood(bx,by,bz+h,100,67,40);
        for(int i=-2;i<=2;++i) for(int h=3;h<=4;h++) {
            int x=bx+(town.turn?0:i),y=by+(town.turn?i:0);
            wood(x,y,bz+h,signRed,signGreen,signBlue);
        }
        wood(bx+(town.turn?0:1),by+(town.turn?1:0),bz+4,219,184,110);
    }
    return 0;
}
// A sign reports its measured horizontal block distance to the actual settlement
// centre. The Alpha world uses east=+X and north=-Y.
int readWaypost(lua_State *L) {
    auto *w=world(L);
    auto *c=player(w,luaL_checkinteger(L,2));
    if (!c) return 0;
    auto p=c->m_entityData.position;
    int px=int(p[0]),py=int(p[1]),pz=int(p[2]);
    for(int dx=-5;dx<=5;++dx) for(int dy=-5;dy<=5;++dy) {
        if(dx*dx+dy*dy>26) continue;
        int x=px+dx,y=py+dy;
        auto *z=w->zone(x/256,y/256);
        if(!z) continue;
        for(int h=pz-1;h<=pz+5;++h) {
            const auto &b=w->getBlock(x,y,h,z);
            if(b.blockType()!=cube::BlockBuilding || b.color[0]!=signRed ||
               b.color[1]!=signGreen || b.color[2]!=signBlue) continue;
            auto *r=w->getRecord(x/2048,y/2048);
            if (!r||r->kind!=cube::Region::Record::SceneryCity) continue;
            double east=coord(r->center[0]-p[0]),north=coord(p[1]-r->center[1]);
            int octant=(int(std::lround(std::atan2(east,north)*4/3.141592653589793))+8)%8;
            constexpr const char *directions[]={"north","northeast","east","southeast","south","southwest","west","northwest"};
            std::string name=utf8(w->m_speech.regionName(w,r));
            if (name.empty()) name="Settlement";
            std::string message=name+"   "+std::to_string(int(std::lround(std::hypot(east,north))))+" blocks "+directions[octant];
            lua_pushlstring(L,message.data(),message.size());
            lua_pushinteger(L,x); lua_pushinteger(L,y); lua_pushinteger(L,h); return 4;
        }
    }
    return 0;
}
#ifndef CUBE_SERVER
int mapAnnotations(lua_State *L) {
    auto *g=static_cast<cube::GameController *>(lua_touserdata(L,1));
    lua_newtable(L);
    if (!g || !g->m_mapOpen || !g->m_player) return 1;
    auto center=g->m_player->m_entityData.position+Point(g->getMapOffset());
    int rx=int(center[0])/2048,ry=int(center[1])/2048,index=0;
    auto add=[&](int x,int y,int z,const char *kind,const char *name) {
        // A street or hall in a visited zone stays unlabelled until its own cell is in sight.
        if(!g->m_worldMap.seenOnChart(x,y))return;
        lua_createtable(L,5,0);
        append(L,1,x);append(L,2,y);append(L,3,z);
        lua_pushstring(L,kind);lua_rawseti(L,-2,4);
        lua_pushstring(L,name);lua_rawseti(L,-2,5);lua_rawseti(L,-2,++index);
    };
    g->m_worldMap.enterZones();
    for(int x=rx-3;x<=rx+3;++x) for(int y=ry-3;y<=ry+3;++y) {
        auto *r=g->m_worldMap.getRecord(x,y);
        if (!r || !r->kind) continue;
        int cx=int(r->center[0]),cy=int(r->center[1]);
        auto *tile=g->m_worldMap.getZoneTile(cx/256,cy/256);
        if (!tile || !tile->wasVisited()) continue;
        // Alpha already labels discovered cell districts and named natural
        // landmarks. The additional labels follow the very same town generator.
        if(r->kind!=cube::Region::Record::SceneryCity) continue;
        auto town=cube::wollay::townPlan(r->seed,cx,cy,r->radius);
        if(town.compact) {
            if(g->m_mapZoom>=1.8f) {
                add(cx,cy,int(r->height)+20,"civic","The Deepway");
                int hallX=cx+(town.turn?-21:-32),hallY=cy+(town.turn?-32:-21);
                auto *hall=g->m_worldMap.getZoneTile(hallX/256,hallY/256);
                if(hall && hall->wasVisited()) add(hallX,hallY,int(r->height)+6,"civic","Guild hall");
            }
            continue;
        }
        if(town.size==cube::wollay::Village) continue;
        auto at=[&](int u,int v,const char *type,const char *name) {
            int bx=cx+(town.turn?v:u),by=cy+(town.turn?u:v);
            auto *street=g->m_worldMap.getZoneTile(bx/256,by/256);
            if (!street || !street->wasVisited()) return;
            auto surface=cube::wollay::streetAt(town,bx,by);
            int h=std::max(10,int(r->height))+cube::wollay::terrace(town,v)+cube::wollay::bridgeLift(surface);
            add(bx,by,h+5,type,name);
        };
        int s=town.spacing,a=town.extent;
        if (g->m_mapZoom>=1.3f) {
            at(0,a-15,"road","High Road");at(-s/2,s/2,"garden","Town Garden");
            at(15,13,"civic","Fountain Square");at(-s,-s/2,"bridge","Stone Crossing");
            at(0,-s/2,"bridge","Red Steps");at(s,-s/2,"bridge","Long Bridge");
            at(s/2,-s/2,"river","Town Waterway");
        }
        for(int side:{-1,1}) {
            for(int v=-a;v<=a;v+=24) {
                int u=std::abs(v)>a*2/3?a-32:a;
                at(side*u,v,"border","");
            }
            for(int u=-a+32;u<=a-32;u+=24) at(u,side*a,"border","");
        }
    }
    g->m_worldMap.leaveZones();
    return 1;
}
#endif

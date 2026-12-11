template<class FieldAt>
void surveyedGrowth(const caverns::Plan &p,const caverns::landscape::Grid &G,
                    int townX,int townY,int bed,int mirror,const wollay::Survey &survey,
                    int cx,int cy,int radius,FieldAt fieldAt,std::vector<wollay::ChartBough> &out) {
    namespace L=caverns::landscape;
    const auto *design=land_paint::designOf(G);
    const auto *look=G.look>=0?&deep_floors::themes[G.look]:nullptr;
    for(const auto &m:G.marks) {
        if(m.kind!=L::RootTree && m.kind!=L::Mangrove && m.kind!=L::Cap && m.kind!=L::GiantCap)continue;
        const int reach=(std::max)(int(m.radius),int(m.stalk))+2;
        const int tx=townX+mirror*m.x,ty=townY+m.y;
        if(std::abs(tx-cx)>radius+reach || std::abs(ty-cy)>radius+reach)continue;
        auto explored=survey.tiles.lower_bound({tx-reach,INT_MIN,INT_MIN});
        bool seen=false;
        for(;explored!=survey.tiles.end();++explored) {
            const auto [wx,wy,wz]=explored->first;
            if(wx>tx+reach)break;
            if(std::abs(wy-ty)<=reach && std::abs(wz-bed-m.ground)<=10){seen=true;break;}
        }
        if(!seen)continue;
        for(int wx=(tx-reach+1)&~1;wx<=tx+reach;wx+=2)for(int wy=(ty-reach+1)&~1;wy<=ty+reach;wy+=2) {
            const int x=mirror*(wx-townX),y=wy-townY;
            if(!G.inside(x,y))continue;
            const auto &c=G.at(x,y);
            if(!(c.flags&L::Open))continue;
            // A whole unvisited crown behind rock must stay in fog. A column under a solid
            // trunk may itself have no floor sample; a charted neighbour is enough there.
            bool charted=false;
            for(const int dx:{0,-2,2}) {
                auto t=survey.tiles.lower_bound({wx+dx,wy-2,bed+c.ground-4});
                for(;t!=survey.tiles.end() && std::get<0>(t->first)==wx+dx && std::get<1>(t->first)<=wy+2;++t)
                    if(std::get<2>(t->first)>=bed+c.ground-4 && std::get<2>(t->first)<=bed+m.top+4){charted=true;break;}
                if(charted)break;
            }
            if(!charted)continue;
            const Field *field=fieldAt(wx,wy);
            const int theme=std::clamp(int(c.biome),0,ThemeCount-1);
            const auto &gallery=(G.look>=0 && theme==p.theme)?paletteOf(p):galleries[theme];
            const unsigned hue=caverns::hash(p.seed,x/3,y/3);
            const bool moving=L::hasRun(G,x,y);
            const int pool=c.water==-128?-99:(moving?L::streamSurface(G,x,y):int(c.water));
            const int ground=bed+(std::max)(int(c.ground),pool);
            Color groundColor=gallery.ground;
            if(field && ground>=field->m_baseZ && ground<field->m_baseZ+field->m_size)
                groundColor=field->m_blocks[ground-field->m_baseZ].color;
            const unsigned char floorCode=pool>c.ground?static_cast<unsigned char>(wollay::BlueWater):
                    wollay::paletteCode(groundColor[0],groundColor[1],groundColor[2]);
            const int top=(std::min)(int(c.roof)-1,int(m.top)+int(m.radius)+2);
            int from=0;L::Part material=L::Part::None;unsigned rgb=0;
            for(int h=c.ground+1;h<=top+1;++h) {
                auto part=h>top?L::Part::None:L::markPart(m,x,y,h,c.ground);
                if(part!=L::Part::None && ((moving && h<=pool) || L::piece(G,x,y,h)!=part))part=L::Part::None;
                if(part!=L::Part::None && field && (bed+h<field->m_baseZ || bed+h>=field->m_baseZ+field->m_size ||
                        !field->m_blocks[bed+h-field->m_baseZ].isSolid()))part=L::Part::None;
                if(part!=material) {
                    if(material!=L::Part::None)out.push_back({wx,wy,ground,bed+from,bed+h-1,rgb,floorCode});
                    from=h;material=part;
                }
                if(part!=L::Part::None) {
                    Color color;
                    if(field)color=field->m_blocks[bed+h-field->m_baseZ].color;
                    else {
                        Block piece=land_paint::part(part,gallery,theme,caverns::hash(hue,h,7),design);
                        land_paint::grovePart(part,G.look,caverns::hash(hue,h,7),piece);   // patch 712: the floor's own wood
                        color=land_paint::toned(piece,look,design!=nullptr).color;
                    }
                    rgb=(unsigned(color[0])<<16)|(unsigned(color[1])<<8)|color[2];
                }
            }
        }
    }
}

// Saved floor samples can be under the new ground or left suspended where a tree used to
// stand. Revalidate only the explorer's known horizontal columns inside this chamber.
template<class FieldAt>
void chartedFloor(const caverns::Plan &p,const caverns::landscape::Grid &G,int townX,int townY,
                  int bed,int mirror,FieldAt fieldAt,const std::vector<wollay::ChartBough> &growth,wollay::Survey &ground) {
    namespace L=caverns::landscape;
    std::map<wollay::Survey::Tile,unsigned char> moved;
    for(auto it=ground.tiles.begin();it!=ground.tiles.end();) {
        auto old=it++;
        const auto [wx,wy,z]=old->first;
        const int x=mirror*(wx-townX),y=wy-townY,h=z-bed;
        if(old->second>=wollay::StairMark || !G.inside(x,y))continue;
        const auto &c=G.at(x,y);
        if(!(c.flags&L::Open) || h>=c.roof || h<c.ground-24 || (c.under!=-128 && h<c.ground))continue;
        const int water=c.water==-128?-128:(L::hasRun(G,x,y)?L::streamSurface(G,x,y):int(c.water));
        const int at=(std::max)(int(c.ground),water);
        if(h==at)continue;
        const auto *field=fieldAt(wx,wy);
        if(field && z>=field->m_baseZ && z+1<field->m_baseZ+field->m_size) {
            const auto *b=field->m_blocks+(z-field->m_baseZ);
            if((b->isSolid() || b->blockType()==BlockWater) && b[1].blockType()==BlockAir)continue;
        } else if(h>at && L::piece(G,x,y,h)!=L::Part::None)continue;
        const auto &gallery=(G.look>=0 && c.biome==p.theme)?paletteOf(p):galleries[std::clamp(int(c.biome),0,ThemeCount-1)];
        const auto color=land_paint::ground(gallery,c.biome,G,c,x,y,caverns::hash(p.seed,x/3,y/3));
        const unsigned char code=water>c.ground?static_cast<unsigned char>(wollay::BlueWater):wollay::paletteCode(color[0],color[1],color[2]);
        moved.emplace(std::make_tuple(wx,wy,bed+at),code);
        ground.tiles.erase(old);
    }
    for(const auto &b:growth) {
        auto it=ground.tiles.lower_bound({b.x,b.y,b.low});
        while(it!=ground.tiles.end() && std::get<0>(it->first)==b.x && std::get<1>(it->first)==b.y && std::get<2>(it->first)<=b.top) {
            auto top=it++;
            if(top->second>=wollay::StairMark || std::get<2>(top->first)<=b.ground)continue;
            ground.tiles.erase(top);
            moved.emplace(std::make_tuple(b.x,b.y,b.ground),b.floorCode);
        }
    }
    ground.tiles.merge(moved);
}

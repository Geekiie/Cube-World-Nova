bool audible(cube::World &w,const cube::Creature &listener,const cube::Creature &speaker) {
    if(speaker.m_entityData.hp<=0 || !tagged(speaker.m_entityData.questZone[2])) return false;
    auto ear=listener.m_entityData.position;
    ear[2]+=cube::Fixed(1);
    auto offset=plasma::Vector<3,float>(speaker.m_entityData.position-listener.m_entityData.position);
    float distance=std::sqrt(offset.squaredLength());
    return distance<=12.f && (distance<.03f ||
        w.rayLength(ear,offset*(1.f/distance),distance,false,true)>=distance-.03f);
}
bool audiblePair(cube::World &w,cube::Creature *listener,cube::Creature *a,cube::Creature *b) {
    return listener && listener->m_entityData.hp>0 && a && b && a!=b &&
        audible(w,*listener,*a) && audible(w,*listener,*b);
}
int listenPair(lua_State *L) {
    auto *w=world(L);
    lua_pushboolean(L,w && audiblePair(*w,player(w,luaL_checkinteger(L,2)),
        w->creatureByID(luaL_checkinteger(L,3)),w->creatureByID(luaL_checkinteger(L,4))));
    return 1;
}
#ifndef CUBE_SERVER
// Read only the reserved nearby-speech widget. Its draw routine commits
// m_textUncovered after laying out the glyphs; world time alone cannot certify a line.
int listenLine(lua_State *L) {
    auto *g=static_cast<cube::GameController *>(lua_touserdata(L,1));
    if(!g || !g->m_player || g->m_speechWidgets.empty() || g->m_speechBubbles.empty()) return 0;
    const auto first=luaL_checkinteger(L,2),second=luaL_checkinteger(L,3);
    const auto id=arg(L,4)==1?first:second;
    const std::string bytes=luaL_checkstring(L,5);
    // The two authored exchanges are ASCII English, as are their saved journal entries.
    const std::wstring line(bytes.begin(),bytes.end());
    const bool ours=g->m_livingSpeaker==id && g->m_livingLastLine==line;
    auto &w=g->m_world;
    auto *a=w.creatureByID(first),*b=w.creatureByID(second);
    bool visible=!lua_toboolean(L,6) && g->m_gameScreen && g->m_gameScreen->isVisible() &&
        !g->isCursorVisible() && audiblePair(w,g->m_player,a,b);
    if(visible) {
        auto *actor=id==first?a:b;
        auto at=actor->m_drawnPosition;
        at+=Point(g->m_drawOriginX,g->m_drawOriginY,cube::Fixed(actor->m_entityData.appearance.size[2]*.5f+1.f));
        auto view=g->m_viewMatrix*plasma::Vector<3,float>(at);
        visible=view[2]>0.f;
        if(visible) {
            auto ndc=g->m_projectionMatrix*view;
            // Alpha's 250 px balloon places its text roughly 125 px to either
            // side and 145 px above the projected head position.
            float x=(1.f+ndc[0])*.5f*g->m_windowWidth;
            float y=(1.f-ndc[1])*.5f*g->m_windowHeight;
            visible=x>=115 && x<=g->m_windowWidth-115 && y>=145 && y<=g->m_windowHeight;
        }
    }
    if(!visible) {
        if(ours) g->clearNearbySpeech();
        return 0;
    }
    auto *voice=g->m_speechWidgets.back();
    if(ours && !voice->m_creature) g->clearNearbySpeech();
    if(!ours || !voice->m_creature) {
        // Yield to a current conversation. Once our turn starts, keep an inn
        // greeting from replacing the final words before the reader sees them.
        if(g->speakNearby(id,line,false)) g->m_livingDeliberate=true;
        return 0;
    }
    int duration=voice->getDialogDuration();
    if(voice->m_creature!=(id==first?a:b) || !g->m_speechBubbles.back()->isVisible() ||
       duration<=0 || voice->m_textUncovered*voice->m_characterTime<duration ||
       voice->m_readTime<duration+750) return 0;
    lua_pushinteger(L,2);
    return 1;
}
#endif

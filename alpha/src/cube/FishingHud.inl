// Included by GameControllerRender.cpp inside namespace cube's anonymous namespace.
//
// The drawn end of a fishing line, and the vertical catch gauge. The
// gauge exists only while the local angler has a fish on; its prompt text is the crosshair
// line (gear::fishingPrompt in SpecialItemUse.inl).

// The server moves the lure (and a hooked fish) in steps about every 160 ms. The line's end
// follows the same two eased stages as a drawn school fish (WorldUpdate.cpp), so the line stays
// on the fish's mouth instead of jumping ahead of the smoothly drawn body.
plasma::Vector<3,Fixed> drawnLure(Creature &angler) {
    const auto &target=angler.m_rodCue.lure;
    const unsigned long long now=GetTickCount64();
    auto &glide=angler.m_lureGlide;
    auto &drawn=angler.m_lureDrawn;
    const unsigned long long since=now-angler.m_lureEasedAt;
    if (!angler.m_lureEasedAt || since>500 || plasma::Vector<3,float>(target-drawn).squaredLength()>9.f) {
        glide=drawn=target;                   // a new cast, or the angler came into view
    } else if (since>0) {
        const float ease=1.f-std::pow(1.f-.0095f,float(since));
        glide+=(target-glide)*Fixed(ease);
        drawn+=(glide-drawn)*Fixed(ease);
    }
    angler.m_lureEasedAt=now;
    return drawn;
}

// Deep water track, moving catch band and a separate catch meter.
void drawFishingGauge(GameController &g) {
    const Creature &p=*g.m_player;
    if (!g.m_world.m_hasMarketWard || !angling::showingRod(p) || !(p.m_rodCue.flags&angling::HasFish)) return;
    const auto goal=angling::gauge(p.m_rodCue);
    if(goal.radius<=0.f)return;
    static angling::LakeGauge shown{};
    static unsigned long long stamp=0;
    static unsigned mark=0;
    auto now=GetTickCount64();
    auto fish=angling::cueFish(p.m_rodCue.flags);
    float f=fish!=mark || now-stamp>250?1.f:1.f-std::exp(-.034f*float(now-stamp));
    stamp=now;mark=fish;
    shown.bar+=(goal.bar-shown.bar)*f;
    shown.fish+=(goal.fish-shown.fish)*f;
    shown.progress+=(goal.progress-shown.progress)*f;
    const int k=std::clamp(g.m_windowHeight/420,1,4);
    const int x=g.m_windowWidth/2+54*k,y=g.m_windowHeight/2-79*k;
    auto box=[&](int u,int v,int w,int h,D3DCOLOR color) {
        if(w<=0 || h<=0)return;
        D3DRECT r{LONG(x+u*k),LONG(y+v*k),LONG(x+(u+w)*k),LONG(y+(v+h)*k)};
        g.m_device->Clear(1,&r,D3DCLEAR_TARGET,color,1.f,0);
    };
    constexpr D3DCOLOR rim=0xff090f1c,edge=0xff647e9a,ice=0xffc8eaff;
    box(-3,-1,38,162,rim);box(-1,-3,34,166,rim);
    box(-1,0,34,160,edge);box(0,-1,32,162,ice);
    box(0,0,32,160,rim);
    for(int j=0;j<8;++j){
        box(2,2+19*j,20,j==7?23:19,D3DCOLOR_XRGB(28-j*2,90-j*8,128-j*9));
        box(2,4+j*19,1+(j%2==0)*2,1,edge);
    }
    box(24,2,6,156,0xff293040);
    const int fill=int(156*shown.progress+.5f);
    box(24,158-fill,6,fill,0xff2fbd83);box(25,158-fill,2,fill,0xff90ffd2);
    if(fill>1)box(24,158-fill,6,1,ice);
    for(int j=1;j<4;++j)box(28,2+39*j,2,1,rim);
    const int top=2+int((1-shown.bar-goal.radius)*156+.5f);
    const int h=int(312*goal.radius+.5f);
    const bool hit=std::abs(shown.fish-shown.bar)<=goal.radius;
    box(3,top,18,h,hit?0xff88ffad:0xffffc76a);
    box(4,top+2,16,h-4,hit?0xff218461:0xff96532e);
    box(6,top+3,12,h-6,hit?0xff31ac78:0xffba7134);
    box(6,top,12,1,0xfffcffde);
    const int v=2+int(156*(1.f-shown.fish));
    // Stepped fins and a dark outline stay visible on both band colors.
    box(6,v-3,5,7,rim);box(9,v-2,12,5,rim);box(11,v-4,7,9,rim);
    box(7,v-2,2,5,0xffffac39);box(9,v-1,10,3,0xfffbf6c5);
    box(11,v-2,8,4,0xfff9d55e);box(12,v-3,4,2,0xfffffbd4);
    box(12,v+1,4,3,0xffee8034);box(16,v-1,2,2,rim);
}

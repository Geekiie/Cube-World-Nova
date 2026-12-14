// Included by GameControllerRender.cpp inside namespace cube's anonymous namespace.
//
// The drawn end of a fishing line, and the small line-tension gauge above the crosshair. The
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

// A compact Alpha-style bar: dark frame, slate trough, fill from green through amber to red.
// The red part right of the notch is the strain a line only survives for a moment.
void drawFishingGauge(GameController &g) {
    const Creature &p=*g.m_player;
    if (!g.m_world.m_hasMarketWard || !angling::showingRod(p) || !(p.m_rodCue.flags&angling::HasFish)) return;
    static float shown=0.f;
    static unsigned long long last=0;
    const unsigned long long now=GetTickCount64();
    const float target=(std::clamp)(p.m_rodCue.strain/1.3f,0.f,1.f);
    shown=now-last>400?target:shown+(target-shown)*(std::min)(1.f,float(now-last)*.012f);
    last=now;
    // 2.2.222: grows with the interface scale past 1080p (it stayed 124 x 6 pixels at 4K); unchanged at
    // 1080p and below (the menus' scale is about 1.7 there).
    const float k=(std::max)(1.f,skin::state().scale/1.7f);
    const int width=int(124.f*k+.5f),height=int(6.f*k+.5f);
    const int x=g.m_windowWidth/2-width/2,y=g.m_windowHeight/2-int(46.f*k+.5f);
    auto box=[&](int left,int top,int w,int h,D3DCOLOR color) {
        if (w<=0 || h<=0) return;
        D3DRECT r{LONG(left),LONG(top),LONG(left+w),LONG(top+h)};
        g.m_device->Clear(1,&r,D3DCLEAR_TARGET,color,1.f,0);
    };
    const bool straining=p.m_rodCue.strain>=angling::StrainLimit;
    const bool blink=straining && (now/400)%2==0; // 2.2.222: a slow pulse, not a 4 Hz flicker
    box(x-2,y-2,width+4,height+4,blink?0xff6a1a12:0xff141414);
    box(x,y,width,height,0xff3b4246);
    const float s=shown;
    // Green (slack to working) to amber to red, in Alpha's flat interface colours.
    int r,gr,b;
    if (s<.5f) { const float t=s/.5f; r=int(92+t*(232-92)); gr=int(196+t*(178-196)); b=int(84+t*(52-84)); }
    else { const float t=(std::min)(1.f,(s-.5f)/.27f); r=int(232+t*(220-232)); gr=int(178+t*(62-178)); b=int(52+t*(44-52)); }
    box(x,y,int(width*s+.5f),height,D3DCOLOR_XRGB(r,gr,b));
    box(x,y,int(width*s+.5f),1,D3DCOLOR_XRGB((std::min)(255,r+30),(std::min)(255,gr+30),(std::min)(255,b+30)));
    // Green brackets span the only range where the fish tires.
    const int low=x+int(width*(.25f/1.3f)),high=x+int(width*(.93f/1.3f));
    box(low,y-2,high-low,2,0xff69ec9a);
    box(low,y-1,2,height+2,0xff69ec9a);
    box(high,y-1,2,height+2,0xff69ec9a);
    const int notch=x+int(width*(angling::StrainLimit/1.3f));
    box(notch,y-2,1,height+4,0xffe8e0c8);
}

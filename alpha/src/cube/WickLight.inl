// Inside the world pass, ahead of Nova's existing temporal light smoothing.
// Horizon, zenith and bounce keep the silhouettes readable even beneath the vaults.
if(!m_mapOpen&&!m_drawPlayerOnly&&!underwater&&wick::inside(m_world,viewer)) {
    const int district=wick::where(viewer);
    const auto &v=*m_world.m_wick;
    struct Wash {unsigned horizon,zenith,key,ground;};
    constexpr Wash grade[wick::Count]={
        {0xbe886d,0x383653,0xeacba9,0x737484},{0xf8c381,0x694369,0xffda9a,0x997c71},
        {0xd19a5b,0x413d56,0xffcf86,0x8f8171},{0x868397,0x36395c,0xcbd9f4,0x78788b},
        {0xe9ae85,0x60526d,0xecc3b1,0x9f8178},{0xb7b065,0x333947,0xf5df97,0x878b65},
        {0x626578,0x202036,0x9ce6de,0x59677c},{0xb6deef,0x384981,0xd7f7ff,0x81a5c5},
        {0x734e5b,0x191a2e,0xffb780,0x696073},{0xf77139,0x521f3b,0xff9666,0x905867},
        {0xa19db9,0x373669,0xcedeeb,0x8588aa},{0xffb672,0x854759,0xffdfa0,0xb58a66},
        {0x984f59,0x170f29,0xffde9e,0x635477},{0x83abae,0x363660,0xace8da,0x667785}
    };
    const auto &q=grade[district];
    const float dusk=.76f+.24f*daylight;
    const float ending=v.localScene==5?std::clamp(1.f-v.age/30000.f,0.f,1.f):1.f;
    const bool released=(v.record.story&wick::Release)!=0;
    const float dawn=(v.record.story&wick::End)?ending:0.f;
    const bool surge=v.localScene>=2 && v.localScene<=4;
    const float bloom=surge?.15f*std::sin(3.14159265f*std::clamp(v.age/(v.localScene==4?3600.f:1450.f),0.f,1.f)):0.f;
    for(int c=0;c<3;++c) {
        auto channel=[&](unsigned rgb){return float((rgb>>(16-8*c))&255)/255.f;};
        auto horizon=channel(q.horizon);
        horizon+=(channel(released?0xffe4ab:0xee9145)-horizon)*dawn;
        auto sky=channel(q.zenith);
        sky+=(channel(released?0x588ccc:0x4b374b)-sky)*dawn;
        skyColor0[c]=horizon*dusk+bloom;
        skyColor1[c]=(.38f*horizon+.62f*sky)*dusk;
        skyColor2[c]=sky*dusk;
        frontLight[c]=channel(q.key)*(.72f+.18f*dawn)+bloom;
        backLight[c]=.17f*sky+.25f*channel(q.ground);
        fogColor[c]=(.56f*horizon+.44f*sky)*dusk;
        terrainAmbient[c]=channel(q.ground)*(.71f+.16f*daylight)+dawn*.09f;
    }
}

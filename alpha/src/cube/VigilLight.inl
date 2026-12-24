// Inside the world pass, ahead of Nova's existing temporal light smoothing.
// Horizon, zenith and bounce keep the silhouettes readable even beneath the vaults.
if(m_world.m_vigil&&!m_mapOpen&&!m_drawPlayerOnly&&!underwater) {
    const int district=vigil::where(viewer);
    const auto &v=*m_world.m_vigil;
    struct Wash {unsigned horizon,zenith,key,ground;};
    constexpr Wash grade[vigil::Count]={
        {0x949eac,0x454659,0xe7dcd6,0x96929a},
        {0x624a41,0x211f31,0xf6bd88,0x84727a},
        {0xb6a6a0,0x585667,0xf9deba,0x948d8d},
        {0xb09d80,0x565268,0xf1ca93,0x92817b},
        {0x9c9380,0x43515c,0xcccfc3,0x858c80},
        {0x978886,0x454158,0xe1ba9a,0x8c858a},
        {0x727963,0x313841,0xb3af87,0x83856d},
        {0x59443d,0x171724,0xd98d57,0x78645b},
        {0x984932,0x341d29,0xff9b68,0x92645b},
        {0xa7c2dd,0x273761,0xdcecff,0x859bc3},
        {0x7e95b2,0x263450,0xc7e4ff,0x8690af},
        {0x303e48,0x111520,0x92b2c6,0x626f7f},
        {0x745541,0x241e26,0xfeae6a,0x7e7167},
        {0x815947,0x322431,0xffbb80,0x836c67},
        {0xda905a,0x723546,0xffd6a1,0xb18b78},
        {0xdf8f50,0x5d3847,0xffc289,0xa08273},
        {0x977565,0x443647,0xdba67c,0x948278},
        {0x292438,0x090811,0x8787b1,0x595372},
        {0xedf1fc,0x7a9ace,0xfff1cf,0xa5a2a0},
        {0xafa994,0x534e53,0xf1e7cc,0x989795},
        {0x804747,0x211828,0xffc080,0x856974},
        {0xbdc8d8,0x576888,0xdeeaff,0x97a6bf},
        {0xbdd8ed,0x475484,0xefffff,0x9aaecf},
        {0x808594,0x393143,0xf4d7ba,0x878396},
        {0x928d92,0x3d354a,0xddcba9,0x827f8b},
        {0x8b795f,0x352f3a,0xe3b589,0x8f816e},
        {0xcdb69d,0x735760,0xfde3b1,0xa49378},
        {0x9d7c76,0x463444,0xf1b889,0x958076},
        {0x324261,0x0d142a,0x8aa3ed,0x526784},
        {0xa0958b,0x433c46,0xe4c6ae,0x8a8080}
    };
    const auto &q=grade[vigil::valid(district)?district:12];
    const bool pit=district==3 && vigil::brokenCourt(v);
    const float depth=pit?std::clamp((float(vigil::sites[3].z)-float(viewer[2]))/29.f,0.f,1.f):0.f;
    // Keep moonlit cities, the cemetery eclipse and the shrine independent of
    // the normal day cycle. Other exterior grades still respond to the sun.
    const bool fixed=vigil::vault(district)||district==1||district==9||district==10||
        district==13||district==17||district==20||district==23;
    const float dusk=fixed?.86f:.77f+.23f*daylight;
    const float ending=v.localScene==5?std::clamp(1.f-v.age/30000.f,0.f,1.f):1.f;
    const bool released=(v.record.story&vigil::Release)!=0;
    const float dawn=(district==20&&(v.record.story&vigil::End))?ending:0.f;
    const float blackout=1.f-(released?(v.localScene==5?.95f:.35f):.18f)*dawn;
    const float frost=district==23&&vigil::phase(v.viewPhases,23)==2?.29f:0.f;
    const auto stormTime=m_world.getClock()%7231;
    const bool tempest=district==19 && vigil::phase(v.viewPhases,19)!=0;
    const float fork=(district==19||(district==29&&vigil::phase(v.viewPhases,29)>=2))&&stormTime<370?
        .28f*std::exp(-float(stormTime%185)/41.f):0.f;
    const bool surge=v.localScene>=2 && v.localScene<=4;
    const float bloom=surge?.15f*std::sin(3.14159265f*std::clamp(v.age/(v.localScene==4?3600.f:1450.f),0.f,1.f)):0.f;
    for(int c=0;c<3;++c) {
        auto channel=[&](unsigned rgb){return float((rgb>>(16-8*c))&255)/255.f;};
        auto horizon=channel(q.horizon);
        horizon+=(channel(released?0x171321:0xee9145)-horizon)*dawn;
        auto sky=channel(q.zenith);
        sky+=(channel(released?0x090817:0x4b374b)-sky)*dawn;
        skyColor0[c]=horizon*dusk+bloom;
        skyColor1[c]=(.38f*horizon+.62f*sky)*dusk;
        skyColor2[c]=sky*dusk;
        frontLight[c]=channel(q.key)*(.72f+.18f*dawn)+bloom;
        backLight[c]=.17f*sky+.25f*channel(q.ground);
        fogColor[c]=(.56f*horizon+.44f*sky)*dusk;
        terrainAmbient[c]=channel(q.ground)*(.72f+.15f*dusk)+dawn*.09f;
        skyColor0[c]=(skyColor0[c]+fork+frost*(c==0?1.f:.18f))*blackout;
        skyColor1[c]=(skyColor1[c]+fork)*blackout;
        skyColor2[c]=(skyColor2[c]+fork)*blackout;
        fogColor[c]=(fogColor[c]+.6f*fork)*blackout;
        terrainAmbient[c]=(terrainAmbient[c]+.5f*fork)*blackout;
        frontLight[c]=(frontLight[c]+fork+frost*(c==0?1.f:.1f))*blackout;
        backLight[c]*=blackout;
        if(tempest) {
            fogColor[c]=channel(0x9d9b93)+fork*.5f;
            skyColor0[c]=channel(0xaaa699)+fork;
            skyColor1[c]=channel(0x807f7d)+fork;
            skyColor2[c]=channel(0x52515b)+fork;
            frontLight[c]*=.79f;
            terrainAmbient[c]*=.73f;
        }
        if(district==22) {
            frontLight[c]*=.85f;
            terrainAmbient[c]*=.86f;
        }
        if(depth>0.f) {
            terrainAmbient[c]+=(channel(0x485366)-terrainAmbient[c])*depth;
            frontLight[c]+=(channel(0x768799)-frontLight[c])*depth;
            backLight[c]+=(channel(0x353a4b)-backLight[c])*depth;
            fogColor[c]+=(channel(0x242939)-fogColor[c])*depth;
        }
    }
}

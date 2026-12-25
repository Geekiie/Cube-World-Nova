// Inside the world pass, ahead of Nova's existing temporal light smoothing.
// Horizon, zenith and bounce keep the silhouettes readable even beneath the vaults.
if(m_world.m_vigil&&!m_drawPlayerOnly&&!underwater&&vigil::inside(m_world,viewer)) {
    const int district=vigil::where(viewer);
    const auto &v=*m_world.m_vigil;
    struct Wash {unsigned horizon,zenith,key,ground;};
    constexpr Wash grade[vigil::Count]={
        {0xd1c7bc,0x68646d,0xffe6d4,0x81849b},
        {0x404351,0x12131e,0xc1c4e5,0x6e7593},
        {0xf6db9e,0x807565,0xffd098,0x888392},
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
    // Evaluate each side at the same world point. Blending the base tables
    // first made the low river, poison mist and shrine snap at the boundary.
    auto smooth=[](float x) {
        x=std::clamp(x,0.f,1.f);
        return x*x*(3.f-2.f*x);
    };
    auto mix=[](Wash a,Wash b,float t) {
        auto channel=[&](unsigned x,unsigned y) {
            unsigned c=0;
            for(int shift:{0,8,16}) {
                float lo=float((x>>shift)&255),hi=float((y>>shift)&255);
                c|=unsigned(lo+(hi-lo)*t+.5f)<<shift;
            }
            return c;
        };
        return Wash{channel(a.horizon,b.horizon),channel(a.zenith,b.zenith),
                    channel(a.key,b.key),channel(a.ground,b.ground)};
    };
    struct Air {
        Wash tint;
        plasma::Vector<3,float> direction;
        float shade,fill,cold,stream,roof;
    };
    auto airAt=[&](int i) {
        const auto &a=vigil::sites[i];
        const float x=float(viewer[0]-Fixed(a.x())),y=float(viewer[1]-Fixed(a.y()));
        const float z=float(viewer[2]-Fixed(a.z));
        const float stream=i==0?smooth((y-110.f)/65.f):0.f;
        const float shrine=i==1?smooth((142.f-std::hypot(x,y-14.f))/49.f):0.f;
        const float roof=i==2?smooth((z-10.f)/33.f):0.f;
        Wash tint=grade[i];
        if(i==0)tint=mix(tint,{0xb6bcc7,0x565e72,0xdaddec,0x929db1},stream);
        if(i==1)tint=mix(grade[0],tint,shrine);
        if(i==9)tint=mix(tint,{0x647f9e,0x17223d,0xabbce8,0x637595},smooth((-z-1.f)/14.f));
        if(i==6)tint=mix(tint,{0x88874f,0x354038,0xb9ae69,0x68745a},smooth((12.f-z)/14.f));
        if(i==4)tint=mix(tint,{0xc3b38f,0x667277,0xeee8ce,0x9ca496},.62f);
        plasma::Vector<3,float> sun(-.55f,-.70f,.45f);
        if(i==18||i==19)sun={.45f,-.41f,.79f};
        else if(i==9||i==10||i==21||i==22)sun={-.62f,.41f,.67f};
        const float interior=std::clamp((std::max)(shrine,stream*.76f)+.32f*flash_trace::state().indoor,0.f,1.f);
        const float shade=vigil::vault(i)||i==17?.7f:interior;
        const float fill=i==17?.174f:i==28?.164f:i==1?.209f:i==0?.267f:i==4?.258f:
                         i==22||i==21?.24f:i==24?.222f:.196f;
        return Air{tint,sun,shade,fill,i==8||i==12||i==20?1.01f:1.18f,stream,roof};
    };
    const int current=vigil::valid(district)?district:12;
    const auto &anchor=vigil::sites[current];
    const float u=float(viewer[0]-Fixed(anchor.x())),vpos=float(viewer[1]-Fixed(anchor.y()));
    auto air=airAt(current);
    if(vigil::valid(district)&&(std::max)(std::abs(u),std::abs(vpos))>292.f) {
        for(int n=0;n<vigil::Roads;++n) {
            const auto edge=vigil::links[n];
            if(!vigil::joined(n)||vigil::warp(n)||(district!=edge.a&&district!=edge.b))continue;
            int j=district==edge.a?edge.b:edge.a;
            auto &b=vigil::sites[j];
            int dx=b.col-anchor.col,dy=b.row-anchor.row;
            float along=dx*u+dy*vpos,side=std::abs((dx?vpos:u)-vigil::seam(n));
            if(along<=292.f||side>=110.f)continue;
            const float t=smooth((along-292.f)/184.f)*smooth((110.f-side)/68.f);
            const auto other=airAt(j);
            air.tint=mix(air.tint,other.tint,t);
            air.direction+=(other.direction-air.direction)*t;
            air.fill+=(other.fill-air.fill)*t;
            air.shade+=(other.shade-air.shade)*t;
            air.cold+=(other.cold-air.cold)*t;
            air.stream+=(other.stream-air.stream)*t;
            air.roof+=(other.roof-air.roof)*t;
        }
    }
    // Keep the surrounding biome's dawn, weather and moonlight on the
    // approaches. Paired stations already blend their own environments.
    float reach=(std::max)(std::abs(u),std::abs(vpos));
    for(int n:{3,10,14,27}) {
        const auto edge=vigil::links[n];
        if(current!=edge.a&&current!=edge.b)continue;
        const auto &b=vigil::sites[edge.a==current?edge.b:edge.a];
        if((b.col-anchor.col)*u+(b.row-anchor.row)*vpos>0)
            reach=b.col!=anchor.col?std::abs(vpos):std::abs(u);
    }
    const float border=smooth((reach-253.f)/130.f);
    const auto skyA=skyColor0,skyB=skyColor1,skyC=skyColor2;
    const auto sunBefore=lightDirection;
    const auto moonBefore=moonBounce;
    const float fillBefore[4]={roomFill[0],roomFill[1],roomFill[2],roomFill[3]};
    const auto keyBefore=frontLight;
    const auto rearBefore=backLight;
    const auto mistBefore=fogColor;
    const auto ambientBefore=terrainAmbient;
    const Wash q=air.tint;
    const float deep=air.shade,hollow=air.stream,rooftop=air.roof;
    lightDirection=air.direction*(1.f/(std::max)(.01f,air.direction.length()));
    moonBounce={0.f,0.f,0.f,0.f};
    roomFill[0]=air.fill*.94f;
    roomFill[1]=air.fill;
    roomFill[2]=air.fill*air.cold;roomFill[3]=1.f;
    const bool pit=district==3 && vigil::brokenCourt(v);
    const float depth=pit?std::clamp((float(vigil::sites[3].z)-float(viewer[2]))/29.f,0.f,1.f):0.f;
    const float dusk=.94f-.27f*deep+.052f*rooftop;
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
        auto sky=channel(q.zenith);
        skyColor0[c]=horizon*dusk+bloom;
        skyColor1[c]=(.38f*horizon+.62f*sky)*dusk;
        skyColor2[c]=sky*dusk;
        frontLight[c]=channel(q.key)*.72f+bloom;
        backLight[c]=.17f*sky+.25f*channel(q.ground);
        fogColor[c]=(.56f*horizon+.44f*sky)*dusk;
        terrainAmbient[c]=channel(q.ground)*(.72f+.15f*dusk);
        skyColor0[c]=(skyColor0[c]+fork+frost*(c==0?1.f:.18f));
        skyColor1[c]=(skyColor1[c]+fork);
        skyColor2[c]=(skyColor2[c]+fork);
        fogColor[c]=(fogColor[c]+.6f*fork);
        terrainAmbient[c]=(terrainAmbient[c]+.5f*fork);
        frontLight[c]=(frontLight[c]+fork+frost*(c==0?1.f:.1f));
        // Separate skylight and bounce from localized warm practical lamps.
        terrainAmbient[c]*=.95f-.11f*deep+.05f*rooftop+.11f*hollow;
        frontLight[c]*=.93f-.20f*deep+.09f*rooftop;
        backLight[c]*=1.02f-.05f*deep;
        fogColor[c]+=deep*.42f*(channel(0x1a2235)-fogColor[c]);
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
    if(border>0.f) {
        auto blend=[&](auto &a,const auto &b){a+=(b-a)*border;};
        blend(skyColor0,skyA);blend(skyColor1,skyB);blend(skyColor2,skyC);
        blend(lightDirection,sunBefore);blend(moonBounce,moonBefore);
        for(int n=0;n<4;++n)blend(roomFill[n],fillBefore[n]);
        blend(frontLight,keyBefore);blend(backLight,rearBefore);
        blend(fogColor,mistBefore);blend(terrainAmbient,ambientBefore);
    }
}

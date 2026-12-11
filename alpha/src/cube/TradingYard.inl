static void tradingFixture(Zone &zone,const TownPlan &town,int grade,int kind,WardPoint p,
                           float sx,float sy,float sz,int rotation,int tag=0) {
    const int x=wardX(town,p),y=wardY(town,p);
    if(x/256!=zone.m_position[0] || y/256!=zone.m_position[1])return;
    Zone::Object o;o.type=kind;o.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(grade+1)};
    o.rotation=town.turn?(3-rotation)&3:rotation;o.size={sx,sy,sz};o.unused38=tag;
    zone.m_objects.push_back(o);
}

static void buildTradingYard(World &world,Zone &zone,const TownPlan &town,int base) {
    // The covered weigh-house opens onto the east-west freight lane. Stalls,
    // scales and wall stacks leave a continuous path for the carrier and carts.
    const auto grade=townPublicFloor(town,base);
    const Color timber(105,72,47),board(147,108,72),iron(70,81,84),plaster(217,199,159),
                chalk(179,164,133),dark(77,94,88),burlap(171,150,99),tile=civicRoof(town.key);
    auto set=[&](int u,int v,int h,const Color &c,int type=BlockBuilding) {
        const WardPoint at{u,v};
        const int x=wardX(town,at),y=wardY(town,at);
        if(x/256==zone.m_position[0] && y/256==zone.m_position[1])
            world.setBlock(x,y,grade+h,Block(c,static_cast<unsigned char>(type)),&zone);
    };
    auto box=[&](int u0,int v0,int h0,int u1,int v1,int h1,const Color &c) {
        for(int u=u0;u<=u1;++u)for(int v=v0;v<=v1;++v)for(int h=h0;h<=h1;++h)set(u,v,h,c);
    };
    for(int u=-70;u<=-44;++u)for(int v=-28;v<=-8;++v) {
        // The worn loading channel continues directly to the public avenue.
        const int joint=(u+v/3+94)%6==0 || v%4==0 ? -9:0;
        const Color p(v<-15?board:chalk);
        set(u,v,0,Color(p[0]+joint,p[1]+joint,p[2]+joint),v<-15 ? BlockBuilding:BlockRoad);
    }
    // A deep overhanging timber roof and half-plastered back wall. The west
    // counter has an opening facing the approach, even for a short traveler.
    for(int u=-71;u<=-57;++u)for(int v=-29;v<=-13;++v) {
        const int ridge=9+(std::min)(v+29,-13-v)/2;
        set(u,v,ridge,(v&1)?tile:dark);
        if(u==-70 || u==-58)set(u,v,ridge-1,timber);
    }
    box(-70,-28,1,-58,-28,6,plaster);
    box(-70,-28,1,-70,-18,3,plaster);
    for(int u:{-70,-64,-58}) {
        box(u,-28,1,u,-28,8,timber);
        if(u!=-64)box(u,-14,1,u,-14,8,timber);
    }
    box(-70,-14,8,-58,-14,8,timber);
    box(-68,-16,1,-65,-16,1,board);box(-61,-16,1,-59,-16,1,board);
    // Stacked burlap and timber bales sit against the back. Iron hoops are
    // visible from the road, with a small beam scale beside the ledger.
    for(int u:{-67,-62}) {
        box(u,-26,1,u+2,-24,2,burlap);
        box(u+1,-26,1,u+1,-24,2,iron);
        box(u,-25,3,u+2,-24,3,burlap);
    }
    box(-68,-18,2,-68,-18,5,timber);box(-69,-18,5,-66,-18,5,iron);
    box(-69,-18,3,-69,-18,4,iron);box(-66,-18,3,-66,-18,4,iron);
    set(-69,-18,2,board);set(-66,-18,2,board);
    // An adjoining work bay has an open footpath and its own sloped awning.
    for(int u=-54;u<=-44;++u)for(int v=-28;v<=-17;++v)
        set(u,v,7+(-17-v)/4,(u%4==0)?plaster:tile);
    for(int u:{-54,-44})for(int v:{-27,-18})box(u,v,1,u,v,7,timber);
    box(-54,-27,1,-44,-27,4,plaster);box(-54,-27,5,-44,-27,5,timber);
    auto position=[&](WardPoint p,int h) {
        return plasma::Vector<3,Fixed>(Fixed(wardX(town,p))+.5f,Fixed(wardY(town,p))+.5f,Fixed(grade+h));
    };
    tradingFixture(zone,town,grade,StaticObjectWorkbench,{-48,-24},3.f,2.f,1.6f,0);
    tradingFixture(zone,town,grade,StaticObjectLoom,{-52,-23},2.4f,1.5f,2.2f,0);
    tradingFixture(zone,town,grade,StaticObjectBench,{-45,-22},2.f,1.f,1.f,1);
    // The counter lamp hangs from a short iron cleat under the front rafter.
    // The workshop lamp sits on a projecting bracket anchored in its corner post.
    box(-68,-15,8,-68,-14,8,timber);set(-68,-15,7,iron);
    box(-45,-18,5,-44,-18,5,timber);
    // A carved shop sign projects into the open court. Its beam is fixed to the post.
    box(-58,-14,6,-58,-11,6,timber);
    const auto signPos=position({-58,-11},5);
    if(int(signPos[0])/256==zone.m_position[0] && int(signPos[1])/256==zone.m_position[1]) {
        Zone::Plant sign;sign.type=PlantShopSign;sign.position=signPos;
        // 2.2.16: a turned town is a transpose of the plan (a reflection): the sign's arm, along -x at
        // angle 0, turns to 180 there, not 0 (it pointed back at the post; WardSigns.inl, 2.2.11).
        sign.rotation=town.turn?180.f:-90.f;sign.scale=.10f;sign.daylight=255.f;sign.flags=0;
        zone.m_plants.push_back(sign);
    }
    for(WardPoint at: {WardPoint{-68,-15},{-45,-18}}) {
        auto foot=position(at,6);
        if(int(foot[0])/256==zone.m_position[0] && int(foot[1])/256==zone.m_position[1])
            addTownLantern(zone,int(foot[0]),int(foot[1]),grade+6,.07f,true);
    }
}

// Called after the quest node has been identified on the host or the drawing client.
int travelLook(lua_State *L) {
    auto *c=static_cast<cube::Creature *>(lua_touserdata(L,1));
    if(!c || !tagged(c->m_entityData.questZone[2])) return 0;
    auto &e=c->m_entityData;
    auto &a=e.appearance;
    const int form=arg(L,2);
    if(form==1) {
        e.race=cube::RaceGolem;
        a.headModel=short(arg(L,3)); a.chestModel=short(arg(L,4)); a.shoulderModel=short(arg(L,5));
        a.handsModel=short(arg(L,6)); a.feetModel=short(arg(L,7));
        a.appearanceFlags|=1<<cube::AppearanceFlagUnarmored;
        a.headPosition={0,5.f,9.1f}; a.handsPosition={9.15f,3,0}; a.chestPosition={0,0,0};
        a.headScale=.82f; a.chestScale=1.f; a.shoulderModelScale=1.07f; a.handsScale=.87f; a.feetScale=.83f;
        a.size={2.35f,2.35f,5.2f}; a.hairModel=a.wingsModel=a.tailModel=-1;
        e.equipment=cube::Equipment();
    } else if(form==2) {
        e.race=cube::RaceLich;
        // Old raw slots stay assigned. The chest socket is the skull; the head
        // pivots the attached lower mandible, and the rear teeth trail its turn.
        a.chestModel=short(arg(L,3));a.headModel=short(arg(L,4));a.tailModel=short(arg(L,5));
        a.handsModel=a.shoulderModel=-1;
        a.chestPosition={0,0,2.65f};a.headPosition={0,.35f,-4.1f};
        a.tailPosition={0,-1.55f,-5.f};a.tailScale=1.01f;a.tailRotation=0;
        a.appearanceFlags|=1<<cube::AppearanceFlagUnarmored;
        a.headScale=.62f;a.chestScale=.62f;
        a.size={2.15f,1.89f,3.48f};a.hairModel=a.wingsModel=a.feetModel=-1;
        e.equipment=cube::Equipment();
    } else if(form==3) {
        const bool orc=e.race==cube::RaceOrcMale;
        const bool female=e.race==cube::RaceHumanFemale;
        const short first=orc?cube::SpriteOrcHeadM01:female?cube::SpriteHumanHeadF01:cube::SpriteHumanHeadM01;
        const short last=orc?cube::SpriteOrcHeadM05:female?cube::SpriteHumanHeadF06:cube::SpriteHumanHeadM06;
        if(a.headModel<first || a.headModel>last) a.headModel=first;
        a.hairModel=short(arg(L,3)); a.hairColor={255,255,255}; a.chestModel=short(arg(L,4));
        a.shoulderModel=cube::SpriteIronShoulder1;
        a.handsModel=orc?cube::SpriteOrcHand:a.headModel>=first+3?cube::SpriteBrownHand:cube::SpriteHand2;
        e.equipment.chest=e.equipment.shoulder=cube::Item();
    } else if(form==4) {
        a.headModel=short(arg(L,3));
        a.hairModel=short(arg(L,4)); a.hairColor={255,255,255};
        a.chestModel=short(arg(L,5)); a.shoulderModel=short(arg(L,6)); a.wingsModel=short(arg(L,7));
        if(a.wingsModel>=0) { a.wingScale=1.35f; a.wingsPosition={0,3,0}; }
        if(lua_gettop(L)>=8) a.handsModel=short(arg(L,8));
        if(lua_gettop(L)>=9) a.feetModel=short(arg(L,9));
        e.equipment.chest=e.equipment.shoulder=cube::Item();
    }
    return 0;
}


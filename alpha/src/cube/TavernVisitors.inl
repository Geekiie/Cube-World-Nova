// Furnish the large inn after the ward's regular spawns. Use the same stable
// identities as the returning inn guests, with their own reserved seat numbers.
// The runner carries the local guild roll. The other patron hosts a table game.
if(wollay::inns::applies(town) && wollay::settlement::tierOf(town)>=wollay::settlement::TownTier) {
    for(int table=0;table<2;++table) {
        const auto at=table?wollay::inns::at(4,-1):wollay::inns::at(11,3);
        const int x=wollay::wardX(town,at), y=wollay::wardY(town,at);
        if(x/256!=z.m_position[0] || y/256!=z.m_position[1])continue;
        const int floor=wollay::wardFloor(town,int(r.height),at)+(table?17:1);
        const Point feet(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(floor));
        auto *guest=new Spawn;
        gear(w,*guest,table?Factor:Messenger,std::max(1,r.level));
        localName(*guest,town.cx,town.cy,18+table,w.m_generationSeed);
        guest->position=feet;
        guest->rotation=table?(town.turn?0.f:270.f):(town.turn?180.f:90.f);
        guest->hostilityType=HostilityFriendlyNpc;
        guest->spawnRadius=68;
        guest->creatureId=crewId(town.cx,town.cy,8+table);
        guest->questZone={town.cx,town.cy,Actor|(table?FirstIdler:Clerk)};
        auto *host=new SequentialBehavior;
        host->m_behaviors.push_back(new LookAtPlayerBehavior);
        auto *stand=new WalkPathBehavior(2.0f);
        stand->m_path.push_back(feet);
        host->m_behaviors.push_back(stand);
        guest->m_behavior=host;
        z.m_spawns.push_back(guest);
    }
}

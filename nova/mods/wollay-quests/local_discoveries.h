#pragma once
// Called while constructing the entries visible on the current field survey.
template<class Add>
void appendLocalDiscoveries(cube::GameController &game,const cube::Zone &zone,Add add)
{
    using namespace cube;
    auto &w=game.m_world;
    auto *player=game.m_player;
    if(!player || !w.m_hasMarketWard) return;
    auto p=wollay::crownPlan(w.m_generationSeed,w.m_livingGeography);
    const auto &e=player->m_entityData;
    const auto q=wollay::crownLocal(p,int(e.position[0]),int(e.position[1]));
    const int x=q.u+p.span-288,y=q.v-83;
    const auto road=local::spot(p,0,-43);
    const int ground=wollay::crownGrade(p,road.u,road.v);
    const bool atSpringHeight=int(e.position[2])>=ground-2 && int(e.position[2])<=ground+6;
    if(zone.m_alderBath && atSpringHeight) {
        if(local::inPool(x,y) && w.getBlock(e.position[0],e.position[1],e.position[2]-1,nullptr).blockType()==BlockWater)
            add("place-hot-spring","Alder mineral spring",3,0);
        if(x>=5 && x<=19 && y>=0 && y<=11)
            add("place-dipper","The Dipper tavern",1,0);
        if(local::festival(w.m_generationSeed,w.m_day,w.m_time) &&
           wollay::magnitude(x-4)<=14 && wollay::magnitude(y+7)<=8)
            add("festival-reedwake","Reedwake Day",1,0);
    }
    const auto &j=w.m_alderJournal;
    if(wollay::magnitude(x)<=30 && wollay::magnitude(y)<=24 &&
       j.player==player->m_id && j.seed==w.getSeed() && j.owner==traveler::stamp(player->m_legacySeal.data())) {
        using namespace local;
        struct Record {int bit;const char *key,*label;int flags;};
        static constexpr Record entries[]={
            {Bathing,"place-hot-spring","Alder mineral spring",3},{Festival,"festival-reedwake","Reedwake Day",3},
            {Recipe,"recipe-alder","Ro's spring broth recipe",3},{Cooked,"dish-broth","Alder spring broth, cooked",7},
            {Song,"tavern-reed-song","Aven's six-note reed song",3},{Played,"instrument-reed-pipe","The poolside reed pipe",7},
            {Calmed,"habit-bristle","Bristle calmed by the reed song",7},{Title,"title-springfriend","Springfriend",3},
            {Story,"story-springfriend","The reed and the resting wolf",7},{Cloth,"attire-reedwake","Reedwake shoulder mantle",3},
            {PickedStone,"souvenir-bathstone","Striped bathstone",3},{AteAtFeast,"festival-bowl","Reedwake mushroom bowl",3}
        };
        for(const auto &r:entries) if(j.bits&r.bit)add(r.key,r.label,r.flags,0);
    }
    auto owned=[&](const Item &i,bool worn) {
        if(!local::itemName(i) || i.modifier!=local::code(p,i.modifier&15))return;
        switch(i.modifier&15) {
        case local::Shawl:add("attire-reedwake","Reedwake shoulder mantle",worn?7:3,0);break;
        case local::Stone:add("souvenir-bathstone","Striped bathstone",3,0);break;
        case local::FeastBowl:add("festival-bowl","Reedwake mushroom bowl",3,0);break;
        }
    };
    owned(e.equipment.shoulder,true);
    for(const auto &tab:player->m_inventory.m_inventoryTabs)
        for(const auto &stack:tab) if(stack.quantity>0)owned(stack.item,false);
}


// Tiered household counters (worlds at revision 6+, see SettlementTier.h). Included by
// WollayResidents.cpp inside cube::wollay's anonymous namespace.
//
// Every counter's stock is a pure function of the town, the house and the trade, so the
// same house always sells the same shelf, but no two towns share a list: the tier sets how
// many lots and how far the levels and rarities reach, the land picks the local goods.
// No rand(): generation of the zone's later contents keeps its sequence.

int counterClass(int trade)
{
    using namespace settlement;
    if(trade==Innhouse)return ClassInnkeeper;
    // 2.2.17: Alpha's identifier (openInteraction opens the identification panel, the map shows its sign).
    if(trade==Identifier)return ClassAnalyzer;
    if(trade==Weaponsmith)return ClassWeaponVendor;
    // Cloth and rings are sold over an ordinary counter; only the armourer takes forge work.
    if(trade==Armourer)return ClassArmorVendor;
    return ClassItemVendor;
}

struct Shelf {
    Spawn &s;
    unsigned key;
    int level;
    settlement::Tier tier;
    int draw=0;
    unsigned next() { return landHash(key,++draw,0x51e1); }
    void goods(int category,int id,int material,int count,int itemLevel=1) {
        Item item;
        item.category=static_cast<unsigned char>(category);item.id=static_cast<unsigned char>(id);
        item.material=static_cast<unsigned char>(material);item.level=static_cast<short>(itemLevel);
        item.rarity=ItemRarityWhite;item.modifier=0;item.flags=0;
        for(int i=0;i<count;++i)s.inventory.add(item,0);
    }
    // 2.2.6 (recipe-discovery, RecipeLore.h): a written lesson, Alpha's Formula item. Reading it in
    // the bag (right click) teaches the recipe. It draws nothing from next(), so the rest of the
    // counter's stock is unchanged.
    void lesson(int category,int id) {
        Item item;
        item.category=ItemCategoryFormula;item.formulaCategory=static_cast<unsigned char>(category);
        item.id=static_cast<unsigned char>(id);
        s.inventory.add(item,0);
    }
    // 1-3 of a material; the larger the place, the deeper the pile.
    int pile(int low) { return low+int(next()%unsigned(1+int(tier))); }
    int rarity() {
        const unsigned r=next()%60u;
        switch(tier) {
        case settlement::HamletTier: case settlement::VillageTier: return ItemRarityWhite;
        case settlement::TownTier: return r<15?1:0;
        case settlement::CityTier: return r<6?2:r<24?1:0;
        default: return r<2?3:r<12?2:r<30?1:0;
        }
    }
    // Gear spreads from a little under the town's level to a reach set by its size.
    int gearLevel() {
        const int reach=tier==settlement::VillageTier?3:tier==settlement::TownTier?6:tier==settlement::CityTier?10:16;
        return (std::max)(1,level-3+int(next()%unsigned(reach+4)));
    }
    void gear(int category,int id,int material,bool adapted=true) {
        Item item;
        item.category=static_cast<unsigned char>(category);item.id=static_cast<unsigned char>(id);
        item.material=static_cast<unsigned char>(material);item.level=static_cast<short>(gearLevel());
        item.rarity=static_cast<unsigned char>(rarity());item.modifier=next();
        item.flags=adapted?static_cast<unsigned char>(1<<ItemFlagAdapted):0;
        s.inventory.add(item,0);
    }
    int lots(int village,int town,int city,int seat) {
        return tier<=settlement::VillageTier?village:tier==settlement::TownTier?town:tier==settlement::CityTier?city:seat;
    }
};

// Weapon families by land: an iron country forges maces and axes, the savanna bows and
// boomerangs, the swamp knives and fists, the mushroom woods staves and wands.
void stockWeapons(Shelf &shelf,Biome land,int count)
{
    struct Kind { int id,material; };
    static const Kind families[5][5]={
        {{WeaponSword,ItemMaterialIron},{WeaponShield,ItemMaterialWood},{WeaponAxe,ItemMaterialIron},{WeaponBow,ItemMaterialWood},{WeaponLongsword,ItemMaterialIron}},
        {{WeaponBow,ItemMaterialWood},{WeaponBoomerang,ItemMaterialWood},{WeaponDagger,ItemMaterialIron},{WeaponStaff,ItemMaterialWood},{WeaponLongsword,ItemMaterialIron}},
        {{WeaponMace,ItemMaterialIron},{WeaponGreatmace,ItemMaterialIron},{WeaponAxe,ItemMaterialIron},{WeaponGreataxe,ItemMaterialIron},{WeaponShield,ItemMaterialIron}},
        {{WeaponDagger,ItemMaterialIron},{WeaponFist,ItemMaterialIron},{WeaponLongsword,ItemMaterialIron},{WeaponWand,ItemMaterialWood},{WeaponBow,ItemMaterialWood}},
        {{WeaponStaff,ItemMaterialWood},{WeaponWand,ItemMaterialWood},{WeaponBracelet,ItemMaterialSilver},{WeaponDagger,ItemMaterialIron},{WeaponGreatsword,ItemMaterialIron}}};
    const auto &family=families[land];
    for(int i=0;i<count;++i) {
        // Two in three from the land's own family, the rest any common blade.
        const unsigned r=shelf.next();
        if(r%3u) {
            const auto &k=family[(r>>4)%5u];
            shelf.gear(ItemCategoryWeapon,k.id,k.material);
        } else {
            const int common[]={WeaponSword,WeaponAxe,WeaponMace,WeaponDagger,WeaponGreatsword,WeaponShield};
            const int id=common[(r>>4)%6u];
            shelf.gear(ItemCategoryWeapon,id,id==WeaponShield?ItemMaterialWood:ItemMaterialIron);
        }
    }
    smith_stock::commonRack(shelf.s.inventory);
}

// 2.2.5: every counter sells its own trade and nothing else (the player, 2.2.4: an "ingredients
// vendor" also sold food and pet food).
//   farm stall   raw produce only (the ingredients vendor)
//   grocer       the general store: flasks, lamps, camp and travel gear, bombs; no food, no pet food
//   herbalist    raw herbs and roots only
//   apothecary   potions and remedies, and the flasks they are bottled in
//   bakery       prepared food (StockBakery, the ward bakery and the Crown baker)
//   stable       pet food (StockStable, the ward stable)
//   weaponsmith, armourer, tailor, jeweller, materials: weapons, plate, cloth, rings, metals
// Prepared food, remedies and bombs are sold at the town's level so a bought meal keeps pace
// with the road; raw materials stay at level 1 (a material's level is its stack count).
void stockTrade(World &w,Spawn &s,int trade,int tierValue,int landValue,bool cold,int level,unsigned key)
{
    using namespace settlement;
    // 2.2.9 (revision 7): no two trades share goods (the player: "repeat vendors that sell the same things").
    const bool own=w.m_livingGeography && w.m_marketTerritories>=7;
    Shelf shelf{s,key,(std::max)(1,level),Tier(std::clamp(tierValue,int(HamletTier),int(SeatTier)))};
    const auto tier=shelf.tier;
    const Biome land=Biome(std::clamp(landValue,int(Native),int(Mushroom)));
    constexpr int M=ItemCategoryMaterial,C=ItemCategoryConsumable,P=ItemCategoryPetFood;
    switch(trade) {
    case FarmStall:
        shelf.goods(M,MaterialItemPumpkin,0,shelf.pile(2));
        if(land==Savanna || land==Native)shelf.goods(M,MaterialItemPineapple,0,shelf.pile(1));
        if(cold)shelf.goods(M,MaterialItemSnowBerry,0,shelf.pile(2));
        // 2.2.9: roots and mushrooms are the herbalist's; the farm stall keeps to produce.
        if(!own && land==Swamp)shelf.goods(M,MaterialItemGinsengRoot,0,shelf.pile(1));
        if(!own && (land==Mushroom || land==DeadLands))shelf.goods(M,MaterialItemMushroom,0,shelf.pile(2));
        if(shelf.next()&1u) {
            shelf.goods(M,MaterialItemOnionSlice,0,shelf.pile(2));
            if(tier>=VillageTier)shelf.goods(M,MaterialItemRadishSlice,0,shelf.pile(1));
        } else {
            shelf.goods(M,MaterialItemRadishSlice,0,shelf.pile(2));
            if(tier>=VillageTier)shelf.goods(M,MaterialItemOnionSlice,0,shelf.pile(1));
        }
        if(land==Savanna)shelf.goods(M,MaterialItemPricklyPear,0,shelf.pile(1));
        // 2.2.39 (the player: shops "stock only original Alpha items"): the land's own garden produce
        // (FarmPlots.h), after every older draw, so the rest of the stall is unchanged.
        if(own) {
            static const int produce[5][2]={{farm::Cabbage,farm::Carrot},{farm::Melon,farm::CornCob},
                {farm::Carrot,farm::Berries},{farm::Cabbage,farm::Berries},{farm::Berries,farm::Carrot}};
            shelf.goods(M,produce[land][0],0,shelf.pile(1));
            if(tier>=VillageTier)shelf.goods(M,produce[land][1],0,shelf.pile(1));
        }
        break;
    case Grocer:
        shelf.goods(ItemCategoryPetFood,PetFoodBananaSplit,0,1);
        shelf.goods(M,MaterialItemFlask,ItemMaterialGlass,shelf.pile(2));
        shelf.goods(ItemCategoryLamp,LampLamp,ItemMaterialIron,1);
        shelf.goods(ItemCategorySpecial,wollay::CampKit,ItemMaterialWood,1);
        shelf.goods(ItemCategorySpecial,wollay::ReedPipe,ItemMaterialWood,1);
        // 2.2.39: a village store hangs a hand drum; a town's has a lute as well (Lifeways.h).
        if(tier>=VillageTier)shelf.goods(ItemCategorySpecial,lifeway::DrumItem,ItemMaterialWood,1);
        if(tier>=TownTier)shelf.goods(ItemCategorySpecial,lifeway::LuteItem,ItemMaterialWood,1);
        // 2.2.9: fibre and logs are the timber yard's (raw materials), not the general store's.
        if(!own) {
            shelf.goods(M,MaterialItemFiber,ItemMaterialPlant,shelf.pile(2));
            shelf.goods(M,MaterialItemLog,ItemMaterialWood,shelf.pile(1));
        }
        if(tier>=TownTier) {
            shelf.goods(ItemCategorySpecial,SpecialItemHangGlider,ItemMaterialWood,1);
            shelf.goods(ItemCategorySpecial,SpecialItemBoat,ItemMaterialWood,1);
            shelf.goods(C,ConsumableBomb,0,shelf.pile(1),shelf.level);
        }
        // 2.2.39: the angler's split-cane rod and glowcap bait (WollayAngling.h) beside the camp
        // roll and the reed pipe; the general stores of Alpha's own towns already carry them.
        if(own) {
            shelf.goods(ItemCategorySpecial,angling::ReedRod,ItemMaterialWood,1);
            shelf.goods(M,angling::GlowPaste,0,shelf.pile(2));
        }
        // 2.2.39: now and then a city's general store has a cliff hook on the back shelf (one counter in
        // four, by its own hash, so the rest of its stock is unchanged; AirArts.inl).
        if(own && tier>=CityTier && landHash(key^0x484f4f4bu,7,11)%4u==0u)
            shelf.goods(ItemCategorySpecial,journey::Hook,ItemMaterialIron,1);
        break;
    case Herbalist:
        shelf.goods(C,ConsumableGinsengSoup,0,shelf.pile(2),shelf.level);
        shelf.goods(C,ConsumableLifePotion,0,shelf.pile(2),shelf.level);
        shelf.lesson(C,ConsumableGinsengSoup);
        if(cold || tier>=TownTier)shelf.lesson(C,ConsumableVigorTonic);
        if(land==Swamp || land==Mushroom)shelf.goods(C,ConsumableGlowcapBroth,0,shelf.pile(1),shelf.level);
        // 2.2.39: the land's own camp tea (TravelCamp.h; the regions of TravelCamp.cpp teaRegion).
        if(own) {
            const int region=land==Savanna?1:land==DeadLands?2:land==Swamp || land==Mushroom?3:0;
            shelf.goods(C,wollay::FirstTea+region,0,shelf.pile(1),shelf.level);
        }
        break;
    case Apothecary:
        shelf.goods(C,ConsumableLifePotion,0,shelf.pile(3),shelf.level);
        if(land==Savanna || shelf.next()%3u==0)shelf.goods(C,ConsumableCactusPotion,0,shelf.pile(1),shelf.level);
        if(cold || tier>=CityTier)shelf.goods(C,ConsumableVigorTonic,0,1,shelf.level);
        if(tier>=SeatTier)shelf.goods(C,ConsumableFocusDraught,0,1,shelf.level);
        // 2.2.9: empty flasks are the general store's; the apothecary sells what is in them.
        if(!own) {
            shelf.goods(M,MaterialItemFlask,ItemMaterialGlass,shelf.pile(2));
        }
        // The apothecary's written lessons for the remedies it brews (RecipeLore.h).
        if(cold || tier>=CityTier)shelf.lesson(C,ConsumableVigorTonic);
        if(tier>=SeatTier)shelf.lesson(C,ConsumableFocusDraught);
        // Patch 748: the brewed potions (ElixirItems.h), after everything older so no earlier draw changes.
        // Every apothecary keeps the Antidote and its lesson; a cold land the Frostward Potion, a hot one the
        // Fireward; a town one of the five others, a city two, a seat three, and from a city up the lesson
        // for the first of them.
        {
            auto bottles=[&](int kind,int count) {for(int i=0;i<count;++i)s.inventory.add(elixir::make(kind),0);};
            auto lesson=[&](int kind) {
                Item page=elixir::make(kind);
                page.formulaCategory=page.category;page.category=ItemCategoryFormula;
                s.inventory.add(page,0);
            };
            bottles(elixir::Antidote,tier>=TownTier?3:2);
            lesson(elixir::Antidote);
            if(cold)bottles(elixir::Frostward,1);
            else if(land==Savanna || land==DeadLands)bottles(elixir::Fireward,1);
            const int kept=tier>=SeatTier?3:tier>=CityTier?2:tier>=TownTier?1:0;
            const int first=int(shelf.next()%5u);
            for(int i=0;i<kept;++i)bottles(elixir::Ironhide+(first+i*2)%5,1);
            if(tier>=CityTier)lesson(elixir::Ironhide+first);
        }
        break;
    case Weaponsmith:
        // A city's second smith imports: the family of the next land over.
        stockWeapons(shelf,Biome((int(land)+2)%5),shelf.lots(4,6,9,12));
        break;
    case Armourer:
        for(int i=0,n=shelf.lots(4,6,9,12);i<n;++i) {
            const int pieces[]={ItemCategoryChest,ItemCategoryShoulder,ItemCategoryHands,ItemCategoryFeet};
            shelf.gear(pieces[shelf.next()%4u],0,ItemMaterialIron);
        }
        // 2.2.9: shields are the weaponsmith's.
        if(!own && tier>=CityTier)shelf.gear(ItemCategoryWeapon,WeaponShield,ItemMaterialIron);
        break;
    case Tailor: {
        // Cotton on the savanna, linen in the swamp, silk under the mushroom caps.
        const int cloth[]={ItemMaterialLinen,ItemMaterialCotton,ItemMaterialSilk,ItemMaterialLinen,ItemMaterialSilk};
        for(int i=0,n=shelf.lots(4,6,8,11);i<n;++i) {
            const int pieces[]={ItemCategoryChest,ItemCategoryShoulder,ItemCategoryHands,ItemCategoryFeet};
            const unsigned r=shelf.next();
            const int material=r%3u ? cloth[land] : (r>>3)&1u ? ItemMaterialCotton : ItemMaterialSilk;
            shelf.gear(pieces[(r>>5)%4u],0,material);
        }
        shelf.goods(M,MaterialItemYarn,land==Savanna?ItemMaterialCotton:ItemMaterialLinen,shelf.pile(2));
        // 2.2.39: a hat of the land's own fashion (WollayGoods.h Millinery); spectacles in a city.
        if(own) {
            static const int hats[]={WayfarerHat,WayfarerHat,WayfarerHat,RiverBandanna,FlowerCrown};
            shelf.goods(ItemCategoryHeadgear,hats[land],0,1);
            if(tier>=CityTier)shelf.goods(ItemCategoryHeadgear,BrassSpectacles,0,1);
        }
        break;
    }
    case Materials: {
        shelf.goods(M,MaterialItemCube,ItemMaterialIron,shelf.pile(2));
        shelf.goods(M,MaterialItemCube,ItemMaterialWood,shelf.pile(2));
        shelf.goods(M,MaterialItemYarn,land==Savanna?ItemMaterialCotton:ItemMaterialLinen,shelf.pile(1));
        if(tier>=TownTier)shelf.goods(M,MaterialItemCube,ItemMaterialCopper,shelf.pile(1));
        if(tier>=CityTier)shelf.goods(M,MaterialItemCube,ItemMaterialSilver,shelf.pile(1));
        if(tier==SeatTier)shelf.goods(M,MaterialItemCube,ItemMaterialGold,1);
        // 2.2.39: a plain iron pickaxe at the town's level, the miner's stand's white pick
        // (MinerStock.h); better picks are still the miners' own.
        if(own && tier>=VillageTier) {
            Item pick;
            pick.category=ItemCategoryWeapon;pick.id=WeaponIronPickaxe;pick.material=ItemMaterialIron;
            pick.level=static_cast<short>(shelf.level);pick.rarity=ItemRarityWhite;
            pick.modifier=1+int(landHash(key,0x5049,0x434b)%99u);
            s.inventory.add(pick,0);
        }
        break;
    }
    case Jeweller:
        for(int i=0,n=shelf.lots(3,4,6,8);i<n;++i) {
            const unsigned r=shelf.next();
            shelf.gear(r&1u?ItemCategoryRing:ItemCategoryNeck,0,(r>>1)&1u?ItemMaterialGold:ItemMaterialSilver);
        }
        break;
    case StockBakery: {
        shelf.goods(C,ConsumablePumpkinMuffin,0,shelf.pile(2),shelf.level);
        shelf.goods(C,ConsumableCookie,0,shelf.pile(1),shelf.level);
        const int local[]={ConsumablePineappleSlice,ConsumablePineappleSlice,ConsumableMushroomSpit,ConsumableGinsengSoup,ConsumableMushroomSpit};
        shelf.goods(C,local[land],0,shelf.pile(1),shelf.level);
        if(cold)shelf.goods(C,ConsumableSnowBerryMash,0,shelf.pile(1),shelf.level);
        if(tier>=TownTier)shelf.goods(C,land==Savanna || (shelf.next()&1u)?ConsumableSavannaHash:ConsumableMushroomSpit,0,1,shelf.level);
        // The cook's written lessons (RecipeLore.h): the hash in a town, the glowcap broth in a city
        // or under the mushroom caps.
        if(tier>=TownTier)shelf.lesson(C,ConsumableSavannaHash);
        if(tier>=CityTier || land==Mushroom)shelf.lesson(C,ConsumableGlowcapBroth);
        break;
    }
    case StockStable: {
        shelf.goods(P,PetFoodCarrot,0,shelf.pile(3));
        shelf.goods(P,PetFoodAppleRing,0,shelf.pile(1));
        // 2.2.8: the slime jelly the tackle stall used to sell (the pond slime's feed) is stable stock.
        shelf.goods(P,RaceGreenSlime,0,1);
        if(tier>=TownTier) {
            const int treats[]={PetFoodWaffle,PetFoodCroissant,PetFoodCinnamonRole,PetFoodVanillaCupcake};
            shelf.goods(P,treats[shelf.next()%4u],0,1);
            // The feed for one of the common pets (the general store no longer carries it).
            const int pets[]={RaceSheep,RaceBunny,RaceCollie,RaceTerrier,RaceCat,RaceMole};
            shelf.goods(P,pets[shelf.next()%6u],0,1,shelf.level);
            if(tier>=CityTier)shelf.goods(P,pets[shelf.next()%6u],0,1,shelf.level);
        }
        break;
    }
    default:break;
    }
}

// 2.2.40 (TravelWays.h): a river runs past the town: its channel (riverDistance under .02, where the
// generator digs) within a few hundred blocks of the walls.
bool riverTown(World &w,const TownPlan &town)
{
    for(int ring=0;ring<3;++ring) for(int i=0;i<16;++i) {
        const float a=float(i)*.3927f,r=float(town.extent)+60.f+80.f*float(ring);
        const int x=town.cx+int(std::lround(std::cos(a)*r)),y=town.cy+int(std::lround(std::sin(a)*r));
        if(x>=0 && y>=0 && w.riverDistance(x,y,nullptr)<.02f)return true;
    }
    return false;
}

void stockCounter(World &w,Spawn &s,int trade,const TownPlan &town,Biome land,int level,unsigned key)
{
    stockTrade(w,s,trade,int(settlement::tierOf(town)),int(land),w.blendedTemperature(town.cx,town.cy)<.3f,level,key);
    // 2.2.40: a river hamlet's or village's general store keeps a boat on the back wall, as a town's
    // does (appended after every other item, no draw, so the rest of the stock is unchanged).
    if(trade==settlement::Grocer && settlement::tierOf(town)<settlement::TownTier &&
       w.m_livingGeography && w.m_marketTerritories>=7 && riverTown(w,town)) {
        Item boat;
        boat.category=ItemCategorySpecial;boat.id=SpecialItemBoat;boat.material=ItemMaterialWood;boat.level=1;
        boat.rarity=ItemRarityWhite;boat.modifier=0;boat.flags=0;
        s.inventory.add(boat,0);
    }
}

// The bakery and stable seats of a tiered town: prepared food at the bakery, pet food at the
// stable, each from its own land.
void stockHomeTrade(World &w,Spawn &s,int trade,const TownPlan &town,Biome land,int level,unsigned key)
{
    stockTrade(w,s,trade==orders::OvenTrade?StockBakery:StockStable,int(settlement::tierOf(town)),int(land),
               w.blendedTemperature(town.cx,town.cy)<.3f,level,key);
}

// Yard animals: most hamlet cottages keep a pig or sheep; villages fewer; towns and cities
// keep cats and dogs. Pets with no behaviour wander their yard as the Alpha plot animals do.
void yardAnimal(Zone &zone,const TownPlan &town,const WardHouse &house,int streetFloor,unsigned seed)
{
    using namespace settlement;
    const auto tier=tierOf(town);
    const unsigned odds=tier==HamletTier?3u:tier==VillageTier?5u:tier==TownTier?8u:12u;
    if((seed>>23)%odds>=(tier==HamletTier?2u:1u))return;
    const int farm[]={RacePig,RaceSheep,RaceSheep,RaceCollie};
    const int town_[]={RaceCat,RaceCat,RaceTerrier,RaceCollie};
    const int race=(tier<=VillageTier?farm:town_)[(seed>>25)%4u];
    const int hand=(seed&2)?-1:1;
    const WardPoint yard=houseSpot(house,{house.u+hand*(house.halfU+3),house.v+house.front*(house.halfV-1)});
    const int x=wardX(town,yard),y=wardY(town,yard);
    if(x/256!=zone.m_position[0] || y/256!=zone.m_position[1])return;
    const auto c=streetAt(town,x,y);
    if(c.road || c.channel || c.plaza)return;
    auto *animal=new Spawn;
    animal->position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(streetFloor+1)};
    animal->rotation=float((seed>>8)%360u);
    animal->race=race;
    int low=1,high=1;
    raceLevelRange(race,low,high);
    animal->level=low+int((seed>>12)%unsigned((std::max)(1,high-low+1)));
    animal->hostilityType=HostilityPet;
    zone.m_spawns.push_back(animal);
}

// Local room measurements in blocks. A pass stays round so that adjoining
// rooms of different orientation always meet with the prescribed clearance.
enum class Outline {Petal,Flute,Hollow,Round,Gallery,Ribbon,Fork,Facet,Court,Hex,Pan,Cross,Ridge};
struct ChamberDesign {
    int look;
    Outline form;
    int aspect, rise, half, vault, arch, link, diagonal, bend, erosion;
};
inline ChamberDesign chamberDesign(int look) {
    static constexpr ChamberDesign rooms[]={
    {0, Outline::Petal, 110, 4, 7, 30, 12, 81, 34, 9, 5}, // Overgrown Caverns
    {4, Outline::Flute, 77, 3, 6, 40, 16, 64, 22, 6, 4}, // Dripstone Cave
    {8, Outline::Hollow, 119, 7, 8, 24, 8, 76, 46, 11, 3}, // Firefly Hollow
    {9, Outline::Round, 124, 3, 10, 40, 7, 85, 42, 8, 3}, // Mushroom Meadow
    {10, Outline::Gallery, 69, 4, 8, 28, 6, 88, 10, 2, 2}, // Limestone Galleries
    {11, Outline::Ribbon, 65, 2, 7, 43, 14, 83, 35, 12, 6}, // Glowworm Grotto
    {12, Outline::Fork, 72, 3, 6, 22, 11, 73, 39, 13, 4}, // Mudroot Burrows
    {13, Outline::Facet, 102, 6, 9, 38, 18, 76, 19, 3, 2}, // Amberstone Cave
    {17, Outline::Court, 83, 3, 8, 26, 5, 90, 0, 0, 1}, // The Brass Works
    {18, Outline::Hollow, 132, 3, 10, 42, 13, 84, 31, 6, 2}, // Stillwater Reach
    {24, Outline::Fork, 65, 4, 6, 19, 5, 92, 48, 5, 3}, // Goblin Warrens
    {25, Outline::Flute, 94, 5, 8, 52, 22, 64, 16, 7, 5}, // The Bat Roost
    {26, Outline::Hex, 101, 4, 7, 28, 12, 90, 53, 1, 1}, // Beetle Hive
    {27, Outline::Pan, 143, 2, 12, 24, 4, 82, 8, 2, 1}, // Salt Flats
    {28, Outline::Ribbon, 53, 2, 10, 38, 16, 94, 54, 16, 3}, // Sunless River
    {33, Outline::Petal, 85, 6, 6, 36, 16, 70, 50, 14, 7}, // Thornroot Tangle
    {34, Outline::Hollow, 100, 6, 7, 45, 24, 71, 18, 4, 2}, // Geode Hollows
    {35, Outline::Cross, 72, 4, 7, 24, 9, 80, 0, 0, 1}, // Dripping Catacombs
    {44, Outline::Ridge, 88, 5, 8, 38, 18, 73, 34, 6, 3}, // Magma Depths
    {45, Outline::Flute, 60, 3, 10, 36, 17, 85, 18, 4, 3}, // Frozen Caverns
    {47, Outline::Court, 130, 3, 11, 39, 12, 88, 4, 0, 1}, // Sunken City
    {49, Outline::Petal, 117, 5, 9, 54, 21, 86, 30, 6, 4}, // Fungal Cathedral
    {52, Outline::Cross, 49, 3, 6, 21, 7, 94, 0, 0, 2}, // Haunted Mineshaft
    {53, Outline::Ridge, 67, 3, 10, 46, 19, 72, 42, 4, 2}, // Glass Desert Hollow
    {64, Outline::Hollow, 129, 5, 9, 36, 10, 77, 55, 10, 5}, // Coral Grotto
    {65, Outline::Fork, 107, 3, 8, 28, 9, 78, 51, 12, 5}, // Witchlight Bog
    {67, Outline::Gallery, 81, 3, 11, 45, 14, 80, 19, 3, 3}, // Troll Kingdom
    {68, Outline::Cross, 96, 4, 6, 31, 12, 72, 0, 0, 1}, // Minotaur Labyrinth
    {71, Outline::Ribbon, 58, 5, 6, 48, 24, 64, 61, 10, 3}, // Silkweb Hollows
    {72, Outline::Petal, 88, 3, 7, 50, 24, 67, 16, 9, 2}, // Void Gardens
    {76, Outline::Facet, 61, 4, 9, 56, 22, 72, 13, 1, 1}, // Crystal Cathedral
    {77, Outline::Hollow, 122, 8, 10, 50, 26, 68, 15, 4, 3}, // Heart of Magma
    {78, Outline::Court, 70, 5, 7, 30, 8, 80, 0, 0, 1}, // Dead King's Necropolis
    {81, Outline::Ridge, 99, 6, 9, 49, 23, 69, 30, 8, 5}, // Titans' Graveyard
    {85, Outline::Pan, 99, 6, 10, 39, 10, 87, 0, 0, 1}, // Vampire Court
    {87, Outline::Gallery, 55, 5, 7, 46, 13, 91, 0, 0, 1}, // The Lich Library
    {95, Outline::Facet, 83, 3, 11, 41, 10, 86, 0, 0, 1}, // Glacial Citadel
    {96, Outline::Fork, 62, 2, 10, 51, 24, 89, 36, 14, 4}, // The Kraken Deep
    {98, Outline::Pan, 113, 7, 9, 53, 19, 66, 17, 5, 2}, // Starfall Crater
    {99, Outline::Petal, 129, 7, 8, 55, 22, 80, 46, 15, 5}, // The Worldroot
    };
    for(const auto &room:rooms)if(room.look==look)return room;
    return rooms[0];
}
inline float roomRadius(Outline form,float x,float y) {
    const float a=std::abs(x),b=std::abs(y),hi=std::max(a,b),lo=std::min(a,b);
    const float d=std::sqrt(x*x+y*y);
    switch(form) {
    case Outline::Facet:return hi+.44f*lo;
    case Outline::Hex:return std::max(b,.866f*a+.5f*b);
    case Outline::Pan:return .72f*d+.28f*hi;
    case Outline::Court:return hi;
    case Outline::Gallery:return std::max(a,b)+.12f*lo;
    case Outline::Cross:return std::max(hi,lo*2.1f);
    case Outline::Ribbon:return std::hypot(x+.32f*std::sin(3.f*y),y);
    case Outline::Flute:return d*(1.f+.12f*std::cos(y*10.f));
    case Outline::Ridge:return std::max(.75f*a+.55f*b,b);
    case Outline::Petal:return d*(1.f-.18f*std::cos(5.f*std::atan2(y,x)));
    case Outline::Hollow:return d*(1.f+.09f*std::cos(x*6.f-y*3.f));
    case Outline::Fork:return std::min(d,std::hypot(a-.54f*y,y)*.94f);
    default:return d;
    }
}
inline float roomGrade(Outline form,float r,float grain) {
    const float rim=ease((r-.53f)/.47f);
    switch(form) {
    case Outline::Court:case Outline::Gallery:case Outline::Cross:return ease((r-.63f)/.34f);
    case Outline::Pan:return ease((r-.62f)/.32f);
    case Outline::Hollow:return .9f*std::sin(3.14159f*ease(r/.97f))+.28f*rim;
    case Outline::Hex:case Outline::Facet:return .48f*ease((r-.26f)/.22f)+.52f*ease((r-.69f)/.23f);
    case Outline::Ridge:case Outline::Flute:return .35f*rim+.65f*ease(.45f+grain*.89f);
    case Outline::Ribbon:case Outline::Fork:return .75f*ease(r)+.25f*grain;
    default:return rim+.32f*grain;
    }
}

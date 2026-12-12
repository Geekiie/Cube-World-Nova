// Included by TownDepths.cpp after MineBasinCountry.inl. Polish-revision
// worlds: the voxels of one open landscape column of a town floor. The
// kept original columns (camp, stair heads, gate, court, works, survey and
// treasury shells) still go through the classic cavernColumn path.
namespace land_paint {
namespace L=caverns::landscape;
using Part=L::Part;
Color mix(Color a,Color b,int amount) {
    Color c;
    for(int i=0;i<3;++i)c[i]=static_cast<unsigned char>((int(a[i])*(16-amount)+int(b[i])*amount)/16);
    return c;
}
// 2.2.11: a themed floor's tone (DeepFloors.h): each block leans toward its own brightness in the
// theme's colour. Lamps and glowing blocks (type 13), water, air and ore keep their colour.
// 2.2.17: a designed floor is already in its own palette; its tone is a breath (at most 3/16), not a wash.
Block toned(Block b,const deep_floors::Theme *t,bool designed=false) {
    if(!t || t->toneAmount<=0)return b;
    const int type=b.blockType();
    if(type==BlockAir || type==BlockWater || type==13 || b.isDestructible())return b;
    const int lum=(int(b.color[0])*3+int(b.color[1])*6+int(b.color[2]))/10;
    Color target;
    for(int i=0;i<3;++i)target[i]=static_cast<unsigned char>(std::min(255,lum*int(t->tone[i])/200));
    b.color=mix(b.color,target,std::min(designed?3:16,t->toneAmount));
    return b;
}
// ---- 2.2.17 (the player: "all the different things sticking out and all the colors, lighting levels"): a designed
// floor (FloorDesign.h) is painted in its own palette only: its rock (main), its floor (second), the rock in
// shadow (dark), one accent and one light colour. Faces carry the design's texture in soft, large patterns:
// no glowing seams, no stripes every three blocks, no other habitat's colours.
inline Color dcol(const unsigned char c[3]) {return Color(c[0],c[1],c[2]);}
// 2.2.226 (the player: dungeon ground "looks obviously random"): ground brightness drifts in soft, rounded patches a few
// blocks across instead of jumping in hashed 3x3 squares, with only a one-step grain between single blocks.
inline Color mottle(Color c,unsigned seed,int x,int y,int amplitude) {
    const float n=.65f*L::vnoise(seed^0x51e7u,float(x)/6.5f,float(y)/6.5f)+.35f*L::vnoise(seed^0x2a9fu,float(x)/2.7f,float(y)/2.7f);
    const int amount=int(std::lround(n*float(amplitude)*1.6f))+int(caverns::hash(seed^0x90bu,x,y)%3u)-1;
    for(int i=0;i<3;++i)c[i]=static_cast<unsigned char>(std::clamp(int(c[i])+amount,0,255));
    return c;
}
// A blend weight (0..16) rising smoothly as t crosses from a to b, for soft patch edges.
inline int ramp(float t,float a,float b,int most) {
    const float u=std::clamp((t-a)/(b-a),0.f,1.f);
    return int(std::lround(u*u*(3.f-2.f*u)*float(most)));
}
Block designFace(const floor_design::Design &D,unsigned seed,int x,int y,int h) {
    namespace FD=floor_design;
    const Color main=dcol(D.main),second=dcol(D.second),accent=dcol(D.accent),dark=dcol(D.dark);
    const unsigned grain=caverns::hash(seed^0x7a11u,x/2+h*13,y/2);
    const float patch=L::vnoise(seed^0x3c1u,float(x)/13.f+float(h)/29.f,float(y)/13.f-float(h)/31.f);
    Color c=patch>.28f?mix(main,second,4):patch<-.32f?mix(main,dark,3):main;
    int type=BlockRock;
    switch(D.face) {
    case FD::FaceStrata: {
        // Broad beds six high, gently alternating, offset over long reaches.
        const int bed=((h+640)/6+int(caverns::hash(seed,(x+4096)/23,(y+4096)/23)%2u))%3;
        c=bed==1?mix(c,second,5):bed==2?mix(c,dark,4):c;
        break;
    }
    case FD::FaceMasonry: {
        const int course=(h+640)/3;
        const bool bed=((h+640)%3)==0,joint=((x+y+course*3+640)%6)==0;
        c=(bed || joint)?mix(main,dark,8):mix(main,second,3);
        type=BlockBuilding;
        break;
    }
    case FD::FaceVeined: {
        // Thin veins of the accent winding through the rock, few and long.
        const float v=L::vnoise(seed^0x9e1u,float(x)/12.f+float(h)/16.f,float(y)/12.f-float(h)/19.f);
        if(std::fabs(v)<.028f)c=accent;
        else if(std::fabs(v)<.055f)c=mix(c,accent,5);
        break;
    }
    case FD::FaceGlassy: {
        const int facet=((x*2+y+h*3+4096)/5+int(grain%2u))%3;
        c=facet==1?mix(c,accent,4):facet==2?mix(c,second,5):c;
        break;
    }
    case FD::FaceFibre:if(((x*3+y*5+4096)%5)==0)c=mix(c,dark,5);break;
    case FD::FacePorous:if(grain%9u==0)c=mix(c,dark,7);break;
    default:break;
    }
    return stone(variation(c,grain,2),type);
}
Color designGround(const floor_design::Design &D,const L::Grid &G,const L::Cell &c,int x,int y,unsigned hue) {
    namespace FD=floor_design;
    const Color main=dcol(D.main),second=dcol(D.second),accent=dcol(D.accent),dark=dcol(D.dark);
    const unsigned grain=caverns::hash(G.seed^0x6e2u,x,y);
    const float patch=L::vnoise(G.seed^0x2b7u,float(x)/17.f,float(y)/17.f);
    Color b=mix(mix(second,main,ramp(patch,.12f,.5f,4)),dark,ramp(-patch,.18f,.55f,3));
    const unsigned char art=G.art.empty()?0:G.art[std::size_t((y-G.y0)*G.w+(x-G.x0))];
    switch(D.floor) {
    case FD::FloorMoss: {
        const float m=L::vnoise(G.seed^0x5d3u,float(x)/9.f,float(y)/9.f);
        b=mix(b,accent,ramp(m,.12f,.5f,7));
        break;
    }
    case FD::FloorSand:
        if(((x+2*y+4096)/3+int(2.f*L::vnoise(G.seed^0x77u,float(x)/7.f,float(y)/7.f)))%2==0)b=mix(b,main,3);
        break;
    case FD::FloorBones:if(grain%97u==0)b=Color(214,206,184);break;
    case FD::FloorAsh:if(L::vnoise(G.seed^0x1a5u,float(x)/6.f,float(y)/6.f)>.3f)b=mix(b,dark,6);break;
    case FD::FloorPaved:
        if(art&(L::ArtRoute|L::ArtSide)) {
            const bool joint=((x+4096)%3==0) || ((y+4096+((x+4096)/3)%2)%3==0);
            b=joint?mix(second,dark,7):mix(second,main,2);
        }
        break;
    default:break;
    }
    if(G.look==9) {
        const float moss=L::vnoise(G.seed^0x1338u,float(x)/12.f,float(y)/12.f);
        // Fern beds, leaf mould and lichen occupy contiguous patches across the meadow.
        const float bed=L::vnoise(G.seed^0x4c77u,float(x)/32.f,float(y)/32.f);
        b=bed<-.28f?Color(94,103,123):moss>.23f?Color(80,130,100):
          patch<-.14f?Color(145,102,81):Color(125,145,98);
        if(moss>.43f && grain%11u<2)b=Color(178,157,111);
    } else if(G.look==10) {
        b=patch<-.18f?Color(158,162,149):Color(201,193,165);
        const int u=(x+8192)%46-23,v=(y+8192)%37-18;
        const float angle=std::atan2(float(v),float(u));
        const float radius=std::hypot(float(u),float(v));
        if(radius<8.f && std::fabs(std::remainder(radius-angle*.65f,4.08f))<.75f)b=Color(103,90,71);
    }
    if(c.more&L::Trail)b=mix(b,dark,3);
    if(c.flags&L::Lair)b=mix(b,dark,(grain%3u)?4:6);
    (void)hue;return mottle(b,G.seed,x,y,3);
}
// The floor's liquid in its pools (resin, moonmilk, honey, ooze, venom): a smooth surface a block down.
inline Color designLiquid(const floor_design::Design &D) {return mix(dcol(D.accent),dcol(D.shine),5);}
// Habitat rock in banded strata, for faces, cliffs and the vault overhead.
Block face(const Gallery &g,int theme,unsigned seed,int x,int y,int h) {
    const unsigned grain=caverns::hash(seed^0x7a11u,x/2+h*13,y/2);
    const int band=((h+640)/3+int(caverns::hash(seed,x/9,y/9)%3u))%5;
    Color c=band==0?mix(g.wall,g.vein,6):band==3?mix(g.wall,g.ground,5):g.wall;
    switch(theme) {
    case 0: // Quartz seams catch the light; a few of them shine.
        if(grain%41u==0)return stone(g.glow,13);
        if(band==1)c=mix(c,Color(136,123,166),8);
        break;
    case 1: if(band==2)c=mix(c,Color(122,84,52),7);break;        // rust-stained courses
    case 2: if(grain%5u==0)c=mix(c,Color(162,165,137),6);break; // calcite flows
    case 3: if(grain%3u==0)c=mix(c,Color(76,111,65),9);break;   // moss over the stone
    case 4: if(grain%53u==0)return stone(Color(253,150,82),13);  // ember spores in the cracks
            if(band==4)c=mix(c,Color(106,82,120),6);break;
    default: // The vault walls are dressed masonry in long courses.
        if(((h+640)%3==0) || ((x+y+h/3*5+640)%7==0))c=mix(c,Color(40,40,58),5);
        break;
    }
    return stone(variation(c,grain,5));
}
inline Color base0(const Gallery &g,int) {return g.ground;}
const floor_design::Design *designOf(const L::Grid &G) {return G.look>=0?floor_design::of(G.look):nullptr;}
// 2.2.12 layouts (CavernLayouts.inl): the built and grown faces of a themed land's structure, by the
// column's material (Cell::deco). Dressed courses for a fortress, maze or nave; bark or stalk for a
// root forest's columns; banded crystal; resin comb; ice; basalt. A sconce is a lamp set in the face
// four over the floor beside it. 0 (natural rock) returns the habitat's face.
Block builtFace(const Gallery &g,int theme,unsigned seed,int x,int y,int h,int mat,bool sconce,int floorBelow) {
    const unsigned grain=caverns::hash(seed^0x5b11u,x*7+h*13,y*5);
    if(sconce && h==floorBelow+4 && ((x+y+512)%3==0))return stone(g.glow,13);
    switch(mat) {
    case L::DecoMasonry: {
        // Courses three high, the joints of each course offset from the last.
        const int course=(h+640)/3;
        const bool bed=((h+640)%3)==0,joint=((x+y+course*2+640)%5)==0;
        Color c=mix(g.wall,Color(150,146,140),5);
        if(bed || joint)c=mix(c,Color(40,38,46),7);
        return stone(variation(c,grain,4),BlockBuilding);
    }
    case L::DecoBark: {
        const bool ridge=((x*3+y*5+512)%4)==0;
        return stone(variation(ridge?Color(86,66,50):Color(110,84,62),grain,5),BlockBuilding);
    }
    case L::DecoStalk:return stone(variation(((h+640)%5==0)?Color(178,166,140):Color(204,192,166),grain,4),BlockBuilding);
    case L::DecoCrystal: {
        if(sconce && ((h+640)%7)==0)return stone(g.glow,13);   // the column's glowing bands
        // 2.2.17: a themed floor's crystal is its own vein's colour (no other habitat's lilac; only themed
        // floors have built materials).
        return stone(variation(mix(g.vein,g.glow,3),grain,4));
    }
    case L::DecoComb: {
        // Resin in the floor's own tints, its cells picked out in darker wax.
        const bool rim=((x+(h/4)*3+640)%4==0) || ((h+640)%4==0);
        Color c=mix(mix(g.wall,g.vein,8),Color(196,150,72),6);
        if(rim)c=mix(c,Color(70,52,30),6);
        return stone(variation(c,grain,5),BlockBuilding);
    }
    case L::DecoIce:return stone(variation(((h+x+640)%6==0)?Color(200,228,244):Color(162,204,228),grain,4));
    case L::DecoBasalt:return stone(variation(Color(46,44,52),grain,4));
    default:return face(g,theme,seed,x,y,h);
    }
}
// The top block of a built or grown floor (Cell::deco), or false for the land's own ground.
bool builtGround(const Gallery &g,const L::Cell &c,int x,int y,unsigned hue,Block &b) {
    switch(c.deco&L::DecoMaterial) {
    case L::DecoMasonry: case L::DecoPaving: {
        const bool joint=((x+512)%3==0) || ((y+512+((x+512)/3)%2)%3==0);
        b=stone(variation(joint?mix(g.ground,Color(80,76,74),8):mix(g.ground,Color(132,126,116),9),hue,5),BlockRoad);
        return true;
    }
    case L::DecoLava:b=stone(Color(255,124,44),13);return true;
    case L::DecoFrost:b=stone(variation(((x*3+y+512)%7==0)?Color(186,212,228):Color(212,226,236),hue,4));return true;
    case L::DecoIceSheet: case L::DecoIceDeck:b=stone(variation(Color(170,208,228),hue,3));return true;
    case L::DecoBasalt:b=stone(variation(Color(52,48,56),hue,4));return true;
    case L::DecoPlanks:b=stone(variation(((x+y+512)%2)?Color(139,105,73):Color(113,82,61),hue,3),BlockRoad);return true;
    case L::DecoStoneDeck:b=stone(variation(mix(g.wall,Color(140,136,128),7),hue,4),BlockRoad);return true;
    case L::DecoRootDeck:b=stone(variation(Color(105,82,67),hue,5),BlockBuilding);return true;
    default:return false;
    }
}
Color ground(const Gallery &g,int theme,const L::Grid &G,const L::Cell &c,int x,int y,unsigned hue) {
    const unsigned grain=caverns::hash(G.seed^0x6e2u,x,y);
    const floor_design::Design *D=designOf(G);
    if((c.flags&L::Wet) && D)return variation(mix(dcol(D->second),dcol(D->dark),6),grain,3);   // 2.2.17: its own silt
    if(c.flags&L::Wet) {
        const Color silt[]={{78,78,104},{84,80,66},{73,105,111},{70,92,74},{74,66,78},{66,70,88}};
        return variation(silt[theme],grain,5);
    }
    // 2.2.6: the settlement's setts, rails and trodden yards, and a camp's packed earth.
    // 2.2.8: the ferry's piers are pine boards flush with the water (FerryRoute.inl).
    if(c.more&L::Ferry)return variation(((x+y+512)%3)?Color(139,105,73):Color(113,82,61),grain,3);
    if(c.more&L::Rail)return variation(Color(96,98,104),grain,4);
    if(c.more&L::Street) {
        const bool joint=((x+512)%3==0) || ((y+512+((x+512)/3)%2)%3==0);
        return variation(joint?Color(92,88,86):Color(128,122,112),grain,6);
    }
    // 2.2.9 (the player: "the underground town area is too brown and dirty"): the Landing at the stair's
    // foot is clean pale cave stone with moss in its joints and a few lighter slabs, not trodden earth.
    // Patch 701 (the player: the ground "looks like random generation. It's so obvious."): the moss and the pale
    // stone lie in soft drifts several blocks across, where they used to be dealt block by block (one in
    // seven mossy, one in thirteen pale, over a 3x3 hashed tone), which read as scattered coloured squares.
    if(c.more&L::Town) {
        Color slab=mix(g.ground,Color(138,136,130),9);
        const float pale=L::vnoise(G.seed^0x1d4bu,float(x)/11.f,float(y)/11.f);
        const float moss=L::vnoise(G.seed^0x3a55u,float(x)/8.f,float(y)/8.f);
        slab=mix(slab,Color(176,172,162),ramp(pale,.05f,.5f,7));
        slab=mix(slab,mix(Color(86,128,76),g.ground,4),ramp(moss,.16f,.46f,12));
        return mottle(slab,G.seed,x,y,2);
    }
    if(c.more&(L::Camp|L::Landing))
        return mottle(mix(Color(92,78,64),Color(104,88,70),ramp(L::vnoise(G.seed^0x2c9du,float(x)/7.f,float(y)/7.f),-.2f,.4f,16)),G.seed,x,y,3);
    if((c.more&L::Trail) && grain%4u && !D)return variation(mix(base0(g,theme),Color(84,72,58),10),hue,5);
    // 2.2.8 wonders wear their own ground, blended into the land at their rims.
    if(G.wonders>0) {
        const int k=L::wonderAt(G,x,y,4);
        if(k>=0) {
            const auto &w=G.wonder[k];
            const float t=std::sqrt(float(caverns::districts::square(x-w.x,y-w.y)))/float(w.r);
            Color tint;
            // 2.2.17: a designed floor's set-piece wears the floor's own accent, not a colour of its own.
            if(D) {
                const float pn=L::vnoise(G.seed^0x4c1u,float(x)/7.f,float(y)/7.f);
                tint=pn>.35f?mix(dcol(D->accent),dcol(D->second),7):pn<-.3f?mix(dcol(D->second),dcol(D->dark),4):mix(dcol(D->second),dcol(D->main),4);
            }
            else switch(w.kind) {
            case L::Lanternwood:tint=(grain%23u==0)?Color(120,200,170):(grain%3u)?Color(50,70,68):Color(66,58,82);break;
            case L::Cathedral:tint=(grain%11u==0)?Color(196,184,232):(grain%3u)?Color(146,136,176):Color(124,116,158);break;
            case L::Falls:tint=(grain%4u)?Color(68,104,90):Color(96,128,112);break;
            case L::Gorge:case L::Chasm:tint=(grain%5u)?Color(50,48,56):Color(70,62,60);break;
            case L::Colossus:tint=(((x+512)%4==0) || ((y+512)%4==0))?Color(94,90,82):Color(122,116,104);break;
            case L::Rime:tint=(grain%4u)?Color(204,220,232):Color(170,198,220);break;
            case L::Glowpools:tint=(grain%7u==0)?Color(110,200,180):Color(58,104,100);break;
            default:tint=(grain%5u==0)?Color(104,150,72):Color(66,126,62);break;
            }
            if(t<1.15f)return variation(t<.9f?tint:mix(tint,D?dcol(D->second):g.ground,int((t-.9f)*40.f)),hue,D?3:5);
        }
    }
    if(D)return designGround(*D,G,c,x,y,hue);
    Color base=g.ground;
    switch(theme) {
    // 2.2.15: a themed floor's ledges wear its own ground; their pale lilac tops read as stray pockets of
    // another land with nothing at them (the player). Older floors keep the quarry's pale ledges.
    case 0:base=((c.flags&L::Ledge) && G.look<0)?Color(124,114,150):Color(93,86,112);
           if(grain%9u==0)base=Color(136,123,166);break;
    case 1:base=Color(104,87,60);
           // Level terraces were paved in plates; their joints show in rows.
           if(((x+512)%5==0 || (y+512)%5==0) && grain%3u)base=Color(92,80,62);
           else if(grain%11u==0)base=Color(148,108,59);break;
    case 2:base=(c.flags&L::Shore)?Color(150,142,112):Color(105,117,123);
           if(grain%7u==0)base=Color(126,134,128);break;
    case 3:base=(hue%5u<2u)?Color(98,82,60):Color(76,111,65);
           if(c.flags&L::Shore)base=Color(92,84,62);break;
    case 4:base=Color(79,64,62);
           if(hue%4u==0)base=Color(106,82,120);
           else if(grain%13u==0)base=Color(160,88,58);break;
    default:base=Color(81,82,104);
           if((x+512)%4==0 || (y+512)%4==0)base=Color(66,67,86);
           else if(grain%17u==0)base=Color(102,104,124);break;
    }
    // Trampled earth and old spoor on the approaches to the keeper's hollow.
    const int lair=L::distanceToLair(G,x,y);
    if(G.look>=0)base=mix(base,variation(g.ground,grain,9),9);   // 2.2.11: the theme's own ground
    if(c.flags&L::Lair)base=mix(base,Color(46,40,40),(grain%3u)?5:8);
    else if(lair<G.lairR+44 && grain%6u==0)base=mix(base,Color(50,44,42),6);
    return variation(base,hue,6);
}
Block part(Part p,const Gallery &g,int theme,unsigned hue) {
    switch(p) {
    case Part::Rock:return stone(variation(g.wall,hue,5));
    case Part::Crystal:return stone(variation(Color(136,123,166),hue,6));
    case Part::Glow:return stone(g.glow,13);
    case Part::Wood:return stone(variation(Color(105,82,67),hue,5),BlockBuilding);
    case Part::Leaf:return stone(variation(Color(69,115,76),hue,6),BlockBuilding);
    case Part::LeafGlow:return stone(Color(189,229,127),13);
    case Part::Stalk:return stone(variation(Color(199,187,162),hue,5),BlockBuilding);
    case Part::CapRust:return stone(variation(Color(164,72,61),hue,5),BlockBuilding);
    case Part::CapOchre:return stone(variation(Color(186,137,72),hue,5),BlockBuilding);
    case Part::CapViolet:return stone(variation(Color(106,90,152),hue,5),BlockBuilding);
    case Part::Gill:return stone(variation(Color(229,205,146),hue,4),BlockBuilding);
    case Part::GillGlow:return stone(theme==4?Color(253,170,96):g.glow,13);
    case Part::Iron:return stone(variation(Color(92,100,104),hue,4),BlockBuilding);
    case Part::Brass:return stone(variation(Color(169,138,75),hue,5),BlockBuilding);
    case Part::Lamp:return stone(g.glow,13);
    case Part::Stone:return stone(variation(theme==5?Color(98,100,122):Color(120,118,124),hue,5),BlockBuilding);
    case Part::Bone:return stone(variation(Color(214,206,184),hue,4),BlockBuilding);
    case Part::Calcite:return stone(variation(Color(162,165,137),hue,5));
    case Part::Moss:return stone(variation(Color(86,128,76),hue,6),BlockBuilding);
    // The settlement and the camps (2.2.6), in Alpha's flat town colours.
    case Part::Plaster:return stone(variation(Color(205,196,170),hue,4),BlockBuilding);
    case Part::PlasterOchre:return stone(variation(Color(196,164,112),hue,4),BlockBuilding);
    case Part::Slate:return stone(variation(Color(78,84,102),hue,4),BlockBuilding);
    case Part::Thatch:return stone(variation(Color(168,138,82),hue,5),BlockBuilding);
    case Part::RoofRed:return stone(variation(Color(146,62,52),hue,4),BlockBuilding);
    case Part::Plank:return stone(variation(Color(120,86,58),hue,4),BlockBuilding);
    case Part::Window:return stone(Color(255,208,120),13);
    case Part::Cloth:return stone(variation(Color(170,58,52),hue,4),BlockBuilding);
    case Part::ClothBlue:return stone(variation(Color(58,92,156),hue,4),BlockBuilding);
    case Part::Rail:return stone(variation(Color(70,72,78),hue,3),BlockBuilding);
    case Part::Fire:return stone(Color(255,150,64),13);
    case Part::Ore:return stone(variation(g.vein,hue,6),BlockBuilding);
    case Part::Crate:return stone(variation(Color(150,112,70),hue,5),BlockBuilding);
    // 2.2.8 wonders and warning signs.
    case Part::Ice:return stone(variation(Color(170,208,228),hue,5),BlockBuilding);
    case Part::IceGlow:return stone(Color(156,218,255),13);
    case Part::Lava:return stone(Color(255,124,44),13);
    case Part::Rope:return stone(variation(Color(152,124,82),hue,4),BlockBuilding);
    case Part::FallWater:return water();
    case Part::Basalt:return stone(variation(Color(46,44,52),hue,4));
    case Part::LeafShade:return stone(variation(Color(57,91,56),hue,5),BlockBuilding);
    case Part::LeafTip:return stone(variation(Color(111,144,75),hue,5),BlockBuilding);
    case Part::LeafGrey:return stone(variation(Color(98,130,105),hue,5),BlockBuilding);
    case Part::LichenBark:return stone(variation(Color(100,105,70),hue,5),BlockBuilding);
    case Part::Vine:return stone(variation(Color(62,118,68),hue,6),BlockBuilding);
    case Part::VineGlow:return stone(Color(172,240,150),13);
    case Part::Gold:return stone(variation(Color(214,176,84),hue,5),BlockBuilding);
    // 2.2.17 (only drawn on designed floors; a floor without a design takes its gallery's colours).
    case Part::DMain:return stone(variation(g.wall,hue,3));
    case Part::DSecond:return stone(variation(g.ground,hue,3));
    case Part::DAccent:return stone(variation(g.vein,hue,3));
    case Part::DShine:return stone(g.glow,13);
    case Part::DDark:return stone(variation(mix(g.wall,Color(0,0,0),6),hue,2));
    case Part::DLiquid:return stone(mix(g.vein,g.glow,5));
    case Part::Silk:return stone(variation(Color(226,226,218),hue,2),BlockBuilding);
    default:return air();
    }
}
// 2.2.17: a designed floor's pieces in its own palette. Natural growth (rock, crystal, dripstone, stone,
// moss, lamps) takes the design's colours; built, grown and people's things keep theirs.
Block part(Part p,const Gallery &g,int theme,unsigned hue,const floor_design::Design *D) {
    if(!D)return part(p,g,theme,hue);
    const Color main=dcol(D->main),second=dcol(D->second),accent=dcol(D->accent),shine=dcol(D->shine),dark=dcol(D->dark);
    switch(p) {
    case Part::Rock:case Part::DMain:return stone(variation(main,hue,3));
    case Part::DSecond:return stone(variation(second,hue,3));
    case Part::Crystal:case Part::DAccent:return stone(variation(accent,hue,3));
    case Part::Glow:case Part::Lamp:case Part::DShine:case Part::GillGlow:return stone(shine,13);
    case Part::DDark:return stone(variation(dark,hue,2));
    case Part::Calcite:return stone(variation(mix(second,Color(208,204,194),7),hue,3));
    case Part::Stone:return stone(variation(mix(main,second,8),hue,3),BlockBuilding);
    case Part::Moss:return stone(variation(mix(second,accent,7),hue,3),BlockBuilding);
    case Part::Gill:return stone(variation(mix(second,shine,4),hue,3),BlockBuilding);
    case Part::CapRust:case Part::CapOchre:case Part::CapViolet:return stone(variation(accent,hue,3),BlockBuilding);
    case Part::Ore:return stone(variation(accent,hue,4),BlockBuilding);
    case Part::Stalk:return stone(variation(mix(second,Color(214,208,196),8),hue,3),BlockBuilding);
    case Part::DLiquid:return stone(designLiquid(*D));
    default:return part(p,g,theme,hue);
    }
}
// Patch 712 (the player, 2026-12-07: "The biome tree leaves and wood color should be different for each dungeon biome
// so it feels more mystical. They don't need to match, sometimes they could stand-out, and sometimes they could
// be normal. But in this case [the Sunless River], it would be cool if the tree leaves were blue and were
// glowing."): each themed floor's woods wear one of six groves, dealt by the floor's theme: the common green
// wood, leaves in the floor's own light over pale wood, an autumn wood, a blossom wood, a frost wood over dark
// wood, and a glowing wood (a third of its leaves and all their tips lit, in the floor's light).
struct Grove {Color leaf,shade,tip,wood;bool lit=false;};
bool groveOf(int look,Grove &v) {
    if(look<0 || look>=deep_floors::Count)return false;
    const auto &t=deep_floors::themes[look];
    const Color glow(t.glow[0],t.glow[1],t.glow[2]);
    const unsigned deal=deep_floors::mix(0x6f2eu,unsigned(look));
    int style=int(deal%7u);                       // two of seven keep the green wood
    if(std::strcmp(t.name,"Sunless River")==0)style=6;
    switch(style) {
    case 2:v.leaf=mix(glow,Color(34,52,60),8);v.shade=mix(glow,Color(16,24,30),11);v.tip=mix(glow,Color(255,255,255),3);
           v.wood=Color(176,168,150);return true;
    case 3:v.leaf=Color(198,106,54);v.shade=Color(142,64,46);v.tip=Color(238,172,72);v.wood=Color(76,58,52);return true;
    case 4:v.leaf=Color(214,138,178);v.shade=Color(160,92,142);v.tip=Color(246,200,218);v.wood=Color(94,74,80);return true;
    case 5:v.leaf=Color(196,210,208);v.shade=Color(140,158,162);v.tip=Color(238,244,242);v.wood=Color(60,56,66);return true;
    case 6:
        if(std::strcmp(t.name,"Sunless River")==0) {
            v.leaf=Color(72,164,242);v.shade=Color(40,98,176);v.tip=Color(156,224,255);v.wood=Color(122,134,154);
        } else {
            v.leaf=mix(glow,Color(255,255,255),2);v.shade=mix(glow,Color(20,28,36),9);v.tip=mix(glow,Color(255,255,255),7);
            v.wood=mix(Color(t.ground[0],t.ground[1],t.ground[2]),Color(196,200,206),8);
        }
        v.lit=true;return true;
    default:return false;
    }
}
// The grove's colour of a tree's piece (false: the piece keeps its own).
bool grovePart(Part p,int look,unsigned hue,Block &b) {
    if(p!=Part::Leaf && p!=Part::LeafShade && p!=Part::LeafTip && p!=Part::LeafGrey && p!=Part::LeafGlow &&
       p!=Part::Wood && p!=Part::Vine && p!=Part::VineGlow)return false;
    Grove v;
    if(!groveOf(look,v))return false;
    switch(p) {
    case Part::Wood:b=stone(variation(v.wood,hue,5),BlockBuilding);return true;
    case Part::LeafShade:b=stone(variation(v.shade,hue,5),BlockBuilding);return true;
    case Part::LeafGlow:case Part::VineGlow:b=stone(v.tip,13);return true;
    case Part::LeafTip:b=v.lit?stone(v.tip,13):stone(variation(v.tip,hue,5),BlockBuilding);return true;
    case Part::Vine:b=stone(variation(mix(v.leaf,v.shade,6),hue,5),BlockBuilding);return true;
    default:b=(v.lit && hue%3u==0)?stone(v.leaf,13):stone(variation(v.leaf,hue,6),BlockBuilding);return true;
    }
}
}
// 2.2.8 mining: an ore or gem seam in the face a vein's deposit stands against (DeepVeins.h).
// Only solid blocks between low and high are recoloured.
// 2.2.9: the vein is no longer a deposit creature at the seam's foot. The seam's core (the
// face within a block of the vein, one to four blocks over its ground) and some of the floor at
// its foot are ore voxels (OreBlocks.h), of the ore 2.2.8's deposit would have been there;
// the thinner seam round them stays tinted stone, a halo that shows the vein from afar.
void veinSeam(Field &field,int baseZ,const caverns::Plan &p,const caverns::landscape::Grid &G,const Gallery &g,
              int x,int y,int low,int high) {
    const auto *s=deep_veins::veinNear(deep_veins::of(G),x,y);
    if(!s)return;
    const int ore=ore_blocks::ofRace(deep_veins::deposit(*s,p.depth,p.seed));
    const int d=std::max(std::abs(x-s->x),std::abs(y-s->y));
    {
        const auto &c=G.at(x,y);
        const int at=baseZ+c.ground-field.m_baseZ;
        // Patch 758 (the player, 2026-12-12: "Ore shouldn't be spawning in the ground if it's on grass. Ore should only
        // spawn in stone or rock/dirt type ground or walls"): the floor at the seam's foot takes ore only where it is
        // bare rock, stone or earth. A turfed or mossy floor (its colour green over red, and not blue water-weed teal
        // below it; grass, sand and snow by type) keeps its own ground, and the vein shows in the wall face alone.
        auto bare=[](const Block &b){
            const int t=b.blockType();
            if(t==BlockGrass || t==BlockSand || t==BlockSnow || t==BlockWet || t==BlockLeaves || t==BlockTree) return false;
            const int r=b.color[0],g=b.color[1],bl=b.color[2];
            return !(g>=r+10 && g+8>=bl);
        };
        if(d<=1 && (c.flags&caverns::landscape::Open) && c.ground==s->ground && low<=c.ground && high>=c.ground &&
           at>=0 && at<field.m_size && field.m_blocks[at].isSolid() && bare(field.m_blocks[at]) &&
           (d==0 || caverns::hash(G.seed^0x0e2fu,x,y)%100u<(s->rich?85u:62u)))
            field.m_blocks[at]=ore_blocks::block(ore,d==0?2:int(caverns::hash(G.seed,x,y)%3u==0u));
    }
    for(int h=std::max(low,s->ground+1);h<=std::min(high,s->ground+5);++h) {
        const int k=deep_veins::seam(*s,G,x,y,h);
        const int at=baseZ+h-field.m_baseZ;
        if(!k || at<0 || at>=field.m_size || !field.m_blocks[at].isSolid())continue;
        const unsigned hue=caverns::hash(G.seed,x*3+h,y);
        if(d<=1 && h<=s->ground+4) {
            field.m_blocks[at]=ore_blocks::block(ore,(k==2 || k==4)?2:int(hue%2u));
            continue;
        }
        // 2.2.17: on a designed floor the halo is one quiet tint of its accent in its rock (no glinting
        // stones, no foreign rust or metal colours); the ore voxels at its core stay as they are.
        if(const auto *D=land_paint::designOf(G)) {
            field.m_blocks[at]=stone(variation(land_paint::mix(land_paint::dcol(D->main),land_paint::dcol(D->accent),k==3?7:5),hue,3));
            continue;
        }
        switch(k) {
        case 1:field.m_blocks[at]=stone(variation(Color(132,84,58),hue,8));break;          // rust-brown ore
        case 2:field.m_blocks[at]=stone(variation(Color(186,182,170),hue,6));break;        // bright metal fleck
        case 3:field.m_blocks[at]=stone(variation(land_paint::mix(g.wall,g.glow,7),hue,6));break; // gem-tinted rock
        default:field.m_blocks[at]=stone(g.glow,13);break;                                 // a glinting stone
        }
    }
}
// roofCap (2.2.17, the cover cap): the highest roof this column may have over baseZ, from the surface
// over it (TownDepths carveFloors; 1000 none). Where the vault would reach into the surface cover
// (DepthCover.h), the cover's own blocks used to stand in as the roof: a smooth, untextured slab
// following the ground overhead (the player: "a big random wall that looks like an error in the generation").
// Now the roof comes down under the cover in the floor's own rock, a dome eased by its neighbours.
void landscapeColumn(Field &field,int baseZ,const caverns::Plan &p,int x,int y,int roofCap=1000) {
    namespace L=caverns::landscape;
    const auto &G=L::grid(p,false);
    const auto span=L::span(G,x,y);
    if(!span.draw)return;
    const auto &c=G.at(x,y);
    // 2.2.6: each column wears its own habitat (a closed face, that of the open ground beside it).
    int theme=c.biome;
    if(!(c.flags&L::Open)) {
        theme=p.theme;
        for(const auto &d:{std::array<int,2>{1,0},std::array<int,2>{-1,0},std::array<int,2>{0,1},std::array<int,2>{0,-1}}) {
            const auto &n=G.at(x+d[0],y+d[1]);
            if(n.flags&L::Open){theme=n.biome;break;}
        }
    }
    theme=std::clamp(theme,0,ThemeCount-1);
    // 2.2.11: a themed floor (one habitat, DeepFloors.h) wears its theme's palette, and its tone
    // washes the whole land (rock, ground, growth; not lamps, water or ore).
    const auto &g=(G.look>=0 && theme==p.theme)?paletteOf(p):galleries[theme];
    const deep_floors::Theme *look=G.look>=0?&deep_floors::themes[G.look]:nullptr;
    // 2.2.17: a designed floor (FloorDesign.h) is painted in its own palette and textures.
    const floor_design::Design *D=land_paint::designOf(G);
    auto put=[&](Field &f,int h,const Block &b,int line=__builtin_LINE()){town_depths::put(f,h,land_paint::toned(b,look,D!=nullptr),__FILE__,line);};
    auto rock=[&](int h){return D?land_paint::designFace(*D,p.seed,x,y,h):land_paint::face(g,theme,p.seed,x,y,h);};
    const unsigned hue=caverns::hash(p.seed,x/3,y/3);
    const int mat=c.deco&L::DecoMaterial;
    const int cover=G.inside(x,y) && !G.landCover.empty()?G.landCover[(y-G.y0)*G.w+x-G.x0]:0;
    const unsigned char art=(D && !G.art.empty())?G.art[std::size_t((y-G.y0)*G.w+(x-G.x0))]:0;
    // 2.2.224: a point of interest's authored voxels (CavernPoi.inl), over everything else in the column.
    auto poiVoxels=[&](){
        const auto range=L::poi::voxelsAt(G,x,y);
        for(const auto *q=range.first;q && q!=range.second;++q) {
            const int at=baseZ+q->h-field.m_baseZ;
            if(at<0 || at>=field.m_size)continue;
            const int type=q->type&0x7f;
            if(type==BlockAir){field.m_blocks[at]=air();continue;}
            if(type==BlockWater){field.m_blocks[at]=water();continue;}
            const Block block=stone(Color(q->r,q->g,q->b),static_cast<unsigned char>(type));
            field.m_blocks[at]=type==13?block:land_paint::toned(block,look,D!=nullptr);
        }
    };
    if(!(c.flags&L::Open)) {
        // The face of a massif, pillar or cavern wall beside open ground (2.2.12: or of the built
        // or grown structure of a themed land: a hall's dressed wall, a root column, a crystal pier).
        if(mat)for(int h=span.low;h<=span.high;++h)
            put(field,baseZ+h,land_paint::builtFace(g,theme,p.seed,x,y,h,mat,(c.deco&L::DecoSconce)!=0,span.floorBelow));
        else for(int h=span.low;h<=span.high;++h)put(field,baseZ+h,rock(h));
        if(G.look==10 && !mat) {
            for(const auto &d:{std::array<int,2>{1,0},{-1,0},{0,1},{0,-1}}) {
                const auto &ledge=G.at(x+d[0],y+d[1]);
                if(!(ledge.flags&L::Open))continue;
                const int axis=d[0]?y:x;
                const int along=(axis+8192)%39-19;
                if(std::abs(along)>6)continue;
                const int wall=d[0]?x:y;
                const int kind=int(caverns::hash(p.seed,(axis+8192)/39+(d[0]?0:347),(wall+8192)/32)%gallery_fossils::Count);
                // Use one horizon across a specimen wherever the same terrace continues.
                const auto &middle=G.at(x+d[0]-(d[1]?along:0),y+d[1]-(d[0]?along:0));
                const int horizon=(middle.flags&L::Open) && std::abs(middle.ground-ledge.ground)<=3 ? middle.ground : ledge.ground;
                for(int v=-6;v<=6;++v) {
                    const int h=horizon+8+v;
                    if(h<span.low || h>span.high || h>=ledge.roof || h<=ledge.ground)continue;
                    const char strand=gallery_fossils::impression(kind,along,v);
                    if(strand==' ')continue;
                    const auto &pigment=gallery_fossils::mineral[kind][strand=='X'?0:1];
                    town_depths::put(field,baseZ+h,stone(Color(pigment[0],pigment[1],pigment[2])));
                }
                break;
            }
        }
        veinSeam(field,baseZ,p,G,g,x,y,span.low,span.high);
        poiVoxels();
        return;
    }
    // The cover cap: never under three blocks of headroom (DepthCover fills a column left lower).
    int roof=c.roof;
    if(roofCap<roof)roof=std::max(roofCap,int(c.ground)+3);
    const bool masonry=mat==L::DecoMasonry;
    for(int h=span.floorBelow;h<c.ground;++h)
        put(field,baseZ+h,masonry?land_paint::builtFace(g,theme,p.seed,x,y,h,mat,false,0):rock(h));
    // A pier stands on timber piles down to the lake bed.
    if((c.more&L::Ferry) && !(c.flags&L::Wet))
        for(int h=std::max(span.floorBelow,c.ground-4);h<c.ground;++h)
            put(field,baseZ+h,stone(variation(Color(96,72,52),caverns::hash(hue,h,3),4),BlockBuilding));
    bool steep=false;
    for(const auto &d:{std::array<int,2>{1,0},std::array<int,2>{-1,0},std::array<int,2>{0,1},std::array<int,2>{0,-1}}) {
        const auto &n=G.at(x+d[0],y+d[1]);
        if((n.flags&L::Open) && n.ground<=c.ground-2){steep=true;break;}
    }
    put(field,baseZ+c.ground,steep?rock(c.ground):
                                   stone(land_paint::ground(g,theme,G,c,x,y,hue),(c.more&(L::Street|L::Ferry))?BlockRoad:BlockRock));
    {
        // 2.2.12: a built or grown floor, and the hollow under a deck (a bridge, a floating island's
        // underside, the water under a frozen lake's ice).
        Block top;
        if(!(c.more&(L::Town|L::Street|L::Ferry)) && land_paint::builtGround(g,c,x,y,hue,top))put(field,baseZ+c.ground,top);
        if(c.under!=-128 && c.under<c.ground-1) {
            const bool frozen=mat==L::DecoIceSheet;
            const int pool=c.water==-128?-99:int(c.water);
            for(int h=std::max(span.floorBelow,int(c.under)+1);h<c.ground;++h)put(field,baseZ+h,(frozen || h<=pool)?water():air());
            // A stone or root deck is two blocks thick at least; an island's underside tapers.
            if(mat==L::DecoStoneDeck || mat==L::DecoRootDeck || mat==L::DecoPlanks || mat==L::DecoIceDeck) {
                if(c.ground-1>c.under && !(mat==L::DecoPlanks))put(field,baseZ+c.ground-1,top);
            }
        }
    }
    // 2.2.17: a pool of the floor's liquid: its smooth surface, a block under the rim (CavernRoute.inl).
    if(art&L::ArtPool)put(field,baseZ+c.ground,stone(land_paint::designLiquid(*D)));
    if(D && cover>=1 && cover<=4) {
        const auto *region=L::underland(G.look);
        Color soil=land_paint::dcol(D->second);
        if(cover==4)soil=land_paint::mix(soil,land_paint::dcol(D->main),6+land_paint::ramp(L::vnoise(p.seed^0x7731u,x/5.f,y/5.f),-.3f,.4f,5));
        if(region && region->water==L::MudWater){
            const bool deep=cover==2,bank=cover==3;
            soil=deep?Color(75,61,40):bank?Color(112,91,52):cover==4?Color(106,102,65):Color(83,98,57);
            soil=land_paint::mix(soil,land_paint::dcol(D->second),2);
        } else if(cover==2 || cover==3)soil=land_paint::mix(soil,land_paint::dcol(D->dark),cover==2?8:4);
        const bool wooded=G.look==0 || G.look==12 || G.look==18 || G.look==33 || G.look==65 || G.look==72 || G.look==99;
        if(G.look==8 && !(c.more&(L::Town|L::Trail))){
            const float peat=L::vnoise(p.seed^0x559du,x/23.f,y/23.f);
            soil=cover==2?Color(47,68,75):cover==3?land_paint::mix(Color(68,90,86),Color(129,135,115),peat>.10f?9:3):
                 cover==4?Color(130,143,142):land_paint::mix(Color(63,86,79),Color(114,127,118),int(7.f+5.f*peat));
        }
        if(wooded && cover!=2 && !(c.more&(L::Town|L::Trail))) {
            const float moss=L::vnoise(p.seed^0x683du,x/11.f,y/11.f);
            const bool rooted=(L::habitatsAt(G,x,y)&L::HabitatRoots)!=0;
            const float edge=rooted?-.23f:.04f;
            soil=land_paint::mix(soil,land_paint::mix(Color(76,109,65),Color(107,133,69),land_paint::ramp(moss,edge+.1f,edge+.35f,16)),
                                 land_paint::ramp(moss,edge-.08f,edge+.14f,rooted?10:7));
        }
        if(G.look==9 || G.look==10) {
            soil=land_paint::designGround(*D,G,c,x,y,hue);
            if(cover==2)soil=land_paint::mix(soil,Color(75,119,118),5);
            if(cover==3)soil=land_paint::mix(soil,Color(166,153,119),4);
        }
        put(field,baseZ+c.ground,stone(land_paint::mottle(soil,p.seed,x,y,4)));
    }
    if(!cover && G.wonders>0) {
        // 2.2.8: the gorge's molten floor, the bright beds of the glow pools, and the rope
        // bridge's deck of planks over the open chasm.
        const L::Wonder *deck=nullptr;
        const int k=L::wonderAt(G,x,y);
        if(L::bridgeDeck(G,x,y,&deck)) {
            const int floorAt=std::max<int>(deck->deep,deck->level-24);
            for(int h=std::max(span.floorBelow,floorAt+1);h<c.ground;++h)put(field,baseZ+h,air());
            put(field,baseZ+c.ground,stone(variation(((x+y+512)%2)?Color(139,105,73):Color(113,82,61),hue,3),BlockRoad));
        } else if(k>=0 && G.wonder[k].kind==L::Gorge) {
            float along,off;L::cleft(G.wonder[k],x,y,along,off);
            if(off<=2.5f && std::fabs(along)<=float(G.wonder[k].r)-4.f)put(field,baseZ+c.ground,stone(Color(255,128,48),13));
        } else if(k>=0 && G.wonder[k].kind==L::Glowpools && (c.flags&L::Wet))
            put(field,baseZ+c.ground,stone(D?land_paint::dcol(D->shine):Color(78,216,196),13));
    }
    // The floor's own pale mineral set flush into the exit tread.
    if(D && (art&L::ArtWaymark) && !(c.flags&L::Wet))
        put(field,baseZ+c.ground,stone(variation(land_paint::dcol(D->shine),hue,6),BlockRoad));
    if(D && std::binary_search(G.spalls.begin(),G.spalls.end(),(y-G.y0)*G.w+x-G.x0)){
        const int strength=caverns::hash(p.seed,x,y)%3u?10:6;
        const auto chalk=land_paint::mix(land_paint::dcol(D->second),Color(183,169,131),strength);
        put(field,baseZ+c.ground,stone(variation(chalk,hue,7)));
    }
    const bool moving=L::hasRun(G,x,y);
    const int pool=c.water==-128?-99:(moving?L::streamSurface(G,x,y):int(c.water));
    Block liquid=water();
    if(cover==2)if(const auto *region=L::underland(G.look)){
        if(region->water==L::MudWater)liquid.color=Color(90,99,73);
        else if(region->water==L::Resin)liquid.color=Color(173,111,42);
        else if(region->water==L::Brine)liquid.color=Color(84,148,141);
        else if(region->water==L::DeepWater)liquid.color=Color(49,99,128);
    }
    for(int h=c.ground+1;h<roof;++h) {
        Block b=h<=pool?liquid:air();
        const auto piece=moving && h<=pool?L::Part::None:L::piece(G,x,y,h);
        if(piece!=L::Part::None) {
            const bool meadowCap=G.look==9 && (piece==L::Part::CapRust || piece==L::Part::CapOchre ||
                piece==L::Part::CapViolet || piece==L::Part::Gill || piece==L::Part::Stalk);
            b=land_paint::part(piece,g,theme,caverns::hash(hue,h,7),meadowCap?nullptr:D);
            land_paint::grovePart(piece,G.look,caverns::hash(hue,h,7),b);   // patch 712: the floor's own wood
        }
        put(field,baseZ+h,b);
    }
    // Patch 754: a cracked wall (CrackedWalls.h: any blow wears it down; a bomb still opens it at once). It stands
    // in the rock's own colour, a breath paler and dustier, with one jagged fissure down its middle, a short branch
    // off it and crumbled lips (CavernCracks.inl crackOf: read from the wall itself, so its columns agree and the
    // fissure shows on both of its faces). Its blocks are ground that is destructible and interior, a type nothing
    // else has. (Before: a seven-block zigzag by x+y in a fixed blue, which a three-block wall often missed.)
    if(art&L::ArtSeal) {
        constexpr int plug=BlockGround|(1<<BlockFlagDestructible)|(1<<BlockFlagInterior);
        const L::Crack crack=L::crackOf(G,x,y);
        for(int h=c.ground+1;h<roof;++h) {
            if(baseZ+h<field.m_baseZ || baseZ+h>=field.m_baseZ+field.m_size)continue;   // 2.2.224: a dug cell's roof may pass the span
            Block wall=land_paint::toned(rock(h),look,D!=nullptr);   // put() leaves a destructible block untoned
            const int shade=L::crackShade(crack,x,y,h);
            const int lum=(int(wall.color[0])*3+int(wall.color[1])*6+int(wall.color[2]))/10;
            for(int k=0;k<3;++k) {
                const int own=int(wall.color[k]);
                const int tint=shade==2?own*11/20-14:shade==1?own-17:own+(lum-own)/5+7;
                wall.color[k]=static_cast<unsigned char>(std::clamp(tint,14,244));
            }
            wall.type=plug;
            put(field,baseZ+h,wall);
        }
    }
    for(int h=roof;h<=std::max(span.roofAbove,roof+2);++h)
        put(field,baseZ+h,masonry?land_paint::builtFace(g,theme,p.seed,x,y,h,mat,false,0):rock(h));
    if(c.under==-128 && mat!=L::DecoLava && mat<L::DecoIceSheet && !(art&(L::ArtPool|L::ArtSeal)))
        veinSeam(field,baseZ,p,G,g,x,y,span.floorBelow,c.ground);
    poiVoxels();
}

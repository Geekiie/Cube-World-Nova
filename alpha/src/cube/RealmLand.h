#pragma once
#include "RealmPlan.h"
namespace cube::wollay::realms::country {
constexpr int Sea=60, Grade=74;
struct Ground {
    int top, road, parcel;
    float wet;
    bool causeway;
    int water=Sea;
};
inline float ramp(float n) {n=std::clamp(n,0.f,1.f);return n*n*(3.f-2.f*n);}
inline float field(unsigned key,int x,int y,int size) {
    int i=(x+8192)/size,j=(y+8192)/size;
    const float u=ramp(float(x+8192-i*size)/size),v=ramp(float(y+8192-j*size)/size);
    auto sample=[&](int a,int b){return float(dice(key,a,b)>>16)/32767.f-1.f;};
    return (1-v)*((1-u)*sample(i,j)+u*sample(i+1,j))+v*((1-u)*sample(i,j+1)+u*sample(i+1,j+1));
}
inline int nearest(const int *grid,int x) {
    int k=0;
    while(k<4 && 2*x>(grid[k]+grid[k+1])*256)++k;
    return k;
}
// A bend ends in a straight run at each village. Number the span from
// its lower endpoint, even where a zone border passes through the curve.
inline int bend(const int *grid,int k,int x,unsigned salt) {
    if(x<grid[0]*256 || x>grid[4]*256)return 0;
    if(x<grid[k]*256)--k;
    if(k==4)return 0;
    const int span=(grid[k+1]-grid[k])*256;
    const float t=std::clamp(float(x-grid[k]*256-128)/(span-256),0.f,1.f);
    const unsigned h=dice(salt,k,118);
    const float belly=4.f*t*(1-t);
    return int(std::round(((h&1)?1.f:-1.f)*(41+int(h%69))*belly*belly*
        ((h&2)?(2.f*t-1.f)*2.6f:1.f)));
}
inline int plotSize(int site) {return site==0?102:site==1?74:site==2?56:site<10?62:0;}
// Floor identity stays fixed between seeds. Relief and plant community
// are independent: for example a flooded woodland need not have the shape
// of a wooded island, even if a few of their trees are alike.
enum Relief { Meadows,Tables,Groves,Braids,Fold,Rift,Shoals,Marsh,Crags,
              Moraine,Spires,Caldera,Cascades,Atoll,Dunes,Rootland };
enum Cover { Green,Straw,Mist,Palm,Cedar,Amber,Blossom,Snow,Coal,
             Reed,Crystal,Fungus,Heather,Thorn,Dark,Ancient };
struct Profile {
    Relief relief;
    Cover cover;
    int rise,cut; // dominant relief, incision below terraces
};
inline const Profile &profile(int floor) {
    static constexpr Profile land[]={
        // 1..10. Upland pastures, acacia tables, cloud forest, river braids,
        // weathered foundations, slot ravines, chalk coves and the wet woods.
        {Meadows,Green,124,21},{Tables,Straw,94,32},{Groves,Mist,78,19},{Braids,Reed,45,22},{Fold,Heather,83,27},
        {Rift,Cedar,111,86},{Shoals,Palm,72,23},{Marsh,Ancient,62,14},{Groves,Dark,86,37},{Fold,Amber,94,22},
        // 11..20
        {Crags,Green,103,49},{Marsh,Reed,46,16},{Braids,Dark,69,20},{Shoals,Amber,84,34},{Groves,Fungus,87,23},
        {Rift,Heather,91,52},{Spires,Crystal,128,49},{Dunes,Straw,70,24},{Atoll,Reed,81,29},{Rootland,Mist,116,43},
        // 21..30
        {Fold,Coal,93,34},{Moraine,Cedar,150,46},{Tables,Reed,61,29},{Shoals,Ancient,70,25},{Rift,Thorn,88,57},
        {Cascades,Heather,105,35},{Crags,Crystal,170,66},{Dunes,Palm,74,29},{Braids,Dark,86,36},{Groves,Amber,78,30},
        // 31..40
        {Marsh,Amber,63,23},{Crags,Thorn,131,58},{Meadows,Straw,96,23},{Groves,Thorn,77,28},{Rift,Mist,77,45},
        {Cascades,Cedar,124,47},{Marsh,Mist,49,18},{Spires,Straw,97,34},{Fold,Straw,118,44},{Rift,Dark,153,98},
        // 41..50
        {Tables,Heather,114,46},{Atoll,Crystal,75,25},{Dunes,Green,64,18},{Meadows,Heather,105,24},{Caldera,Coal,133,63},
        {Rift,Straw,116,95},{Meadows,Blossom,85,16},{Cascades,Mist,115,32},{Tables,Amber,86,31},{Spires,Fungus,93,37},
        // 51..60
        {Marsh,Thorn,65,18},{Caldera,Dark,157,80},{Spires,Heather,134,54},{Dunes,Crystal,88,26},{Crags,Coal,161,69},
        {Rift,Coal,126,73},{Braids,Mist,68,25},{Moraine,Snow,167,58},{Fold,Dark,81,43},{Caldera,Straw,121,69},
        // 61..70
        {Atoll,Blossom,96,30},{Rootland,Cedar,133,42},{Marsh,Dark,67,22},{Tables,Crystal,124,51},{Fold,Dark,102,41},
        {Crags,Dark,112,33},{Spires,Amber,119,45},{Rift,Thorn,142,85},{Crags,Cedar,148,69},{Meadows,Amber,122,24},
        // 71..80
        {Shoals,Crystal,88,18},{Groves,Blossom,111,26},{Marsh,Fungus,70,22},{Rootland,Green,118,36},{Caldera,Cedar,138,54},
        {Shoals,Dark,93,33},{Spires,Snow,163,63},{Caldera,Coal,165,76},{Fold,Heather,108,39},{Tables,Coal,121,58},
        // 81..90
        {Atoll,Amber,123,37},{Crags,Straw,159,67},{Rootland,Ancient,131,47},{Cascades,Crystal,139,38},{Dunes,Amber,83,22},
        {Braids,Thorn,104,36},{Meadows,Cedar,137,32},{Tables,Dark,120,52},{Crags,Coal,135,54},{Spires,Blossom,157,57},
        // 91..100
        {Braids,Green,107,27},{Rift,Snow,163,112},{Groves,Heather,132,46},{Moraine,Blossom,169,55},{Caldera,Amber,161,71},
        {Moraine,Snow,196,72},{Shoals,Cedar,123,32},{Rift,Crystal,151,84},{Spires,Dark,158,56},{Rootland,Ancient,211,68}
    };
    static_assert(sizeof(land)/sizeof(land[0])==Count);
    return land[std::clamp(floor,1,Count)-1];
}
inline Ground ground(const Plan &p,int a,int b) {
    auto q=p.local(a,b);
    int x=q.x,y=q.y;
    const int rim=(std::max)(std::abs(x),std::abs(y));
    const int i=nearest(p.rows,x),j=nearest(p.cols,y);
    const int u=x-p.rows[i]*256,v=y-p.cols[j]*256,r=(std::max)(std::abs(u),std::abs(v));
    const int site=p.kind(i,j),size=plotSize(site);
    int along=std::abs(v-bend(p.rows,i,x,p.key+j));
    int across=std::abs(u-bend(p.cols,j,y,p.key+71+i));
    // No straight tracks leading off the map. The outer loop links the
    // headlands and the inner highway visits two satellite settlements.
    along=(std::max)(along,std::abs(x)-2048);across=(std::max)(across,std::abs(y)-2048);
    const int dist=(std::min)(along,across);
    int road=j==2 && along<=5?2:dist<=3?1:0;
    const auto &land=profile(p.floor);
    const unsigned seed=p.key;
    // Warp the large drainage lines before sampling smaller rock outcrops.
    // Working in absolute realm coordinates keeps both sides of a seam equal.
    const float wet=field(seed+3,a,b,137),broad=field(seed+4,a,b,728);
    const int wa=a+int(64*broad+26*wet),wb=b+int(38*wet-81*broad);
    const float hill=field(seed,wa,wb,336),valley=field(seed+1,wa,wb,196);
    const float rough=field(seed+2,a,b,51),grit=field(seed+5,a,b,17);
    const float ridge=1.f-std::abs(hill+.25f*valley);
    const float line=std::abs(valley+.19f*rough+.08f*broad);
    const float cut=1-ramp((line-.035f)*6.f);
    const float f=land.rise,c=land.cut;
    const float lump=.58f*hill+.29f*broad+.13f*rough;
    float level=0;
    int water=Sea;
    switch(land.relief) {
    case Meadows: {
        const float high=ramp((lump-.1f)*2.6f);
        level=17+17*lump+f*high*(.86f+.2f*rough)-c*cut+3*wet;break;
    }
    case Tables: {
        const float terrace=std::floor((lump+.42f)*4);
        level=14+terrace*f*.18f+f*.32f*ramp((lump-.32f)*12)-c*cut+4*rough;break;
    }
    case Groves:
        level=23+f*(.53f*lump+.13f*wet)+13*ramp((rough-.29f)*6)-c*cut;break;
    case Braids:
        level=7+f*.35f*lump+11*ramp((wet-.12f)*3)-c*(1-ramp((line-.085f)*8))
            -13*(1-ramp(std::abs(wet-.16f*hill)*8));break;
    case Fold:
        level=17+f*(.4f*lump+.29f*ridge*ridge)+14*std::floor((rough*.35f+wet)*1.6f)-c*cut;break;
    case Rift:
        level=22+f*(.34f+.38f*lump)+9*rough-c*(1-ramp((line-.065f)*12))
            -24*(1-ramp(std::abs(wet+.35f*hill)*8));break;
    case Shoals:
        level=-12+f*ramp((lump+.14f)*2.3f)*(.85f+rough*.17f)-c*.4f*cut+5*wet;break;
    case Marsh:
        level=3+11*wet+f*.26f*lump-c*cut+17*ramp((rough-.4f)*6);break;
    case Crags:
        level=9+f*ridge*ridge*ridge*(.68f+.34f*valley)+30*broad+16*rough-c*.45f*cut;break;
    case Moraine:
        level=11+f*ramp((ridge+.35f*broad-.48f)*1.65f)*(.8f+.14f*rough)-c*cut+10*wet;break;
    case Spires:
        level=12+34*lump+f*ramp((rough*.7f+hill*.3f-.21f)*4.5f)-c*.6f*cut;break;
    case Caldera: case Atoll: {
        const float bowl=std::sqrt(float(x*x+y*y))*.001f+.12f*rough+.19f*hill;
        const float ring=ramp((bowl-.86f)*3.f)*(1-ramp((bowl-1.45f)*2));
        const float island=land.relief==Atoll?ramp((.58f-bowl)*3.2f)*.7f:0.f;
        level=-12+f*(ring*(.58f+wet*.25f)+island)+21*lump-c*.33f*cut;break;
    }
    case Cascades: {
        // Successive hanging pools drop in broad steps down the river.
        // The water line descends to sea level before reaching a road.
        const float shore=ramp((line-.046f)*9);
        const float fall=ramp((dist-18)*.012f)*ramp((2120-rim)*.008f)*
                         (size?ramp((r-size-6)*.014f):1.f);
        const int stair=int((y+2600+int(broad*90))/360);
        const int terrace=int(fall*std::clamp(stair,0,12)*4);
        level=terrace-5+shore*(std::max)(21.f,20+f*(.28f+.41f*lump)+9*rough)-cut*4;
        if(line<.115f)water=Sea+terrace;
        break;
    }
    case Dunes: {
        const float crest=1-std::abs(field(seed+8,wa+wb/2,wb/3,49));
        level=5+f*(.48f*lump+.33f*crest*crest)-c*.6f*cut;break;
    }
    case Rootland: {
        const float root=ramp((ridge-.62f)*3.1f);
        level=19+f*(root*(.65f+.28f*broad)+.43f*lump)-c*cut+10*wet;break;
    }
    }
    level+=1.4f*grit+rough*2.4f;
    // Outer waters, then a weathered rim above the sea. The ring is a
    // geographic boundary even at maximum glider height (see stayInside).
    level+=( -12.f-level)*ramp(float(rim-2370)/430);
    level+=(180+58*hill+31*rough)*ramp(float(rim-2830)/240);
    const float clear=size?ramp(float(r-size)/60):1.f;
    const float edge=ramp(float(dist-6)/76);
    const int ground=std::clamp(Sea+int(std::round(level)),36,310);
    // Every road, bridge and market runs at the same engineering grade.
    // The verges follow the local landscape and never force a jump.
    const bool bridge=ground<Sea-2 && dist<=6 && (size==0 || r>size+18);
    // Keep the channel open beside a bridge instead of growing a pair
    // of sheer banks along the deck. A dry approach stays flush with it.
    const float erode=ramp(float(Sea+1-ground)/4);
    const int top=bridge?ground:int(std::round(Grade+(ground-Grade)*clear*
        ((dist<=6 || r<=size+18)?edge:(std::max)(edge,erode))));
    return {top,road,size && r<=size?site:10,wet,bridge,water};
}
}

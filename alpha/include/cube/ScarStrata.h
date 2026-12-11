#pragma once
#include "cube/CavernRelief.h"
#include "plasma/Vector.h"

namespace cube::scar_strata {
using Color=plasma::Vector<3,unsigned char>;
inline constexpr int FirstVoice=0x6a30,VoiceCount=10,Hearing=27;
inline constexpr const char *Voice[]={"scar-capstan-ratchet.wav","scar-wharf-timber.wav",
    "scar-aqueduct-drip.wav","scar-flue-draught.wav","scar-weathered-ribs.wav","scar-lens-tick.wav",
    "scar-pilgrim-bowl.wav","scar-conductor-discharge.wav","scar-gate-tooth.wav","scar-vault-embers.wav"};
// A point selected on each actual standing work. It is displaced to the air
// beside the nearest wholly generated face before becoming an emitter.
inline constexpr int Fitting[10][3]={{-13,3,6},{-8,3,5},{-12,2,8},{-6,2,8},{-3,-10,9},
    {-7,1,11},{0,9,2},{0,-2,7},{12,2,7},{-10,-8,9}};
inline Color blend(Color first,Color second,int amount,int shade=0) {
    Color result;
    for(int i=0;i<3;++i)result[i]=static_cast<unsigned char>(
        (std::clamp)((int(first[i])*(16-amount)+int(second[i])*amount)/16+shade,0,255));
    return result;
}
inline Color ground(const caverns::ScarBasin &s,const caverns::Column &c,int x,int y,
                    const Color &base,const Color &bedrock,const Color &mineral) {
    // Long narrow beds turn with the terrain; only the water-bearing forms
    // receive silt, and only near their actual water gets a damp strand.
    const int cross=x+2*y+caverns::wave(x+s.rock.offset,73)/2+c.ground*3;
    int stratum=(cross+1152+int(s.rock.seed%24))%24;
    const int shade=caverns::wave(x-y+s.rock.bend,41)/5;
    if(c.water>c.ground)return blend(base,{60,93,98},7,shade-6);
    if(c.water> -90 && c.ground<=c.water+2) {
        const auto wet=[&](int dx,int dy) {
            auto n=caverns::scarColumn(s,x+dx,y+dy);
            return n.open && n.water>n.ground;
        };
        if(wet(-2,0)||wet(2,0)||wet(0,-2)||wet(0,2))
            return blend(base,{125,117,89},7,shade-2);
    }
    const int u=x>=0?(x+1)/2:(x-1)/2,v=y>=0?(y+1)/2:(y-1)/2;
    const int distance=s.rock.landscape?9:caverns::rimDistance(u,v);
    if(distance<=1) { // Boot-worn shoulders on the split approach to the hoist.
        const int joint=(x+3*y+int(s.rock.seed%11)+880)%11;
        return blend(base,{155,140,117},joint<2?2:5,shade);
    }
    if(stratum<4)return blend(base,mineral,4,shade+2);
    if(stratum<11)return blend(base,bedrock,5,shade);
    return blend(base,bedrock,1,shade);
}
inline unsigned interval(unsigned key,int district) {return 14600+(key%7501)+unsigned(district)*341;}
inline unsigned offset(unsigned key,int district) {return (key/11)%interval(key,district);}
}

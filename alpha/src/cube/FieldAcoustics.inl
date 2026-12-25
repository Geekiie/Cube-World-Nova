// Included by WollayCampMusic.cpp. Read finished field columns, so the sound follows
// the water that was painted, including when the listener approaches from a dry bank.
namespace field_audio {
inline int waterTop(const Field &field,int ear,int above,int below) {
    const int top=(std::min)(field.m_size-1,ear+above-field.m_baseZ);
    const int bottom=(std::max)(0,ear-below-field.m_baseZ);
    for(int i=top;i>=bottom;--i)
        if(field.m_blocks[i].blockType()==BlockWater &&
           (i+1==field.m_size || field.m_blocks[i+1].blockType()==BlockAir))
            return field.m_baseZ+i;
    return -32768;
}
inline int openDrop(World &w,int x,int y,int surface) {
    int drop=0;
    const auto *sheet=w.getField(x,y);
    if(!sheet)return 0;
    static constexpr int sides[][2]={{1,0},{0,1},{-1,0},{0,-1}};
    for(const auto &d:sides) {
        const Field *other=w.getField(x+d[0],y+d[1]);
        if(!other)continue;
        if(!sheet->m_size || !other->m_size)continue;
        // Use the same effective blocks as swimming. The receiving pool at sea level
        // can be implicit, and an enclosed dry pocket must never be heard as a plunge.
        for(int k=0;k<=18;++k) {
            const int z=surface-k;
            if(w.getBlock(x,y,z,nullptr).blockType()!=BlockWater)break;
            const auto &b=w.getBlock(x+d[0],y+d[1],z,nullptr);
            if(b.blockType()==BlockWater){drop=(std::max)(drop,k);break;}
            if(b.isSolid() || b.isInterior())break;
        }
    }
    return drop;
}
// Several walkable campaign beds use a tinted surface instead of swimming
// water. Sample the loaded floor on the same lattice as the native survey.
// A lower bank should fade under a bridge, and a distant vault stays dry.
struct PaintedWater {
    acoustics::Source seep,bank;
    void sample(int i,const Field &column,int x,int y,int ear,int dx,int dy) {
        const int z=column.m_groundZ,k=z-column.m_baseZ;
        if(k<0 || k>=column.m_size || std::abs(z-ear)>28)return;
        const auto &site=vigil::sites[i];
        const int u=x-site.x(),v=y-site.y(),h=z+1-site.z;
        if(std::abs(u)>=vigil::Reach || std::abs(v)>=vigil::Reach)return;
        const int tile=column.m_blocks[k].blockType();
        const float a=float(dx),b=float(dy),c=float(z-ear);
        switch(i) {
        case 6:case 12:case 22: // marsh edges and open cracks in the ice
            if(tile==BlockBuilding && vigil::hazard(i,x,y)) {
                if(i==12)seep.offer(a,b,c,23.f,.52f);
                else bank.offer(a,b,c,27.f,.19f);
            }
            break;
        case 8: // the lake road, excluding the hot rock and ballista shelf
            if(tile==BlockRock && h>=-2 && h<=5 && v>=-156 && v<=152 &&
               u*u+(v+48)*(v+48)>32*32 && vigil::onFootpath(i,u,v)) {
                bank.offer(a,b,c,34.f,.36f);
                seep.offer(a,b,c,17.f,.18f);
            }
            break;
        case 9: // the river below the long bridge, away from the upper city
            if(tile==BlockRock && v>208 && h<=-24 && vigil::onFootpath(i,u,v))
                bank.offer(a,b,c,36.f,.19f);
            break;
        case 26: // flooded streets and the painted pool under the mausoleum
            if((u>=-47 && u<=51 && v>=-70 && v<=-35 && h==0 && tile==BlockBuilding) ||
               (h<=-5 && v>=-128 && v<=72 && tile==BlockRock && vigil::onFootpath(i,u,v)))
                bank.offer(a,b,c,27.f,.19f);
            break;
        case 28: // glints in the wet stone of the chasm
            if(tile==BlockRock && h==0 && u*u+(v+48)*(v+48)<30*30)
                seep.offer(a,b,c,24.f,.38f);
            break;
        }
    }
};
inline void survey(GameController &g,acoustics::Soundscape &s) {
    auto &w=g.m_world;
    const auto &p=g.m_player->m_entityData.position;
    const int x=int(p[0]),y=int(p[1]),ear=int(p[2])+1;
    const Field *foot=w.getField(x,y);
    Zone *zone=w.zone(x/256,y/256);
    s.brook={};s.falls={};s.shore={};s.stream={};s.rapids={};s.trickle=0;s.station=false;s.look=-1;s.underground=false;s.outdoors=false;s.submerged=false;
    s.pool={};s.green={};s.greenLevel=0;s.family=-1;
    if(!foot || !zone)return;
    const auto &earBlock=w.getBlock(x,y,ear,zone);
    s.submerged=earBlock.blockType()==BlockWater;
    if(!s.submerged && ear<0 && earBlock.isInterior())
        s.station=tidewatch::deskDepth(w,*zone,x,y,ear)>0;
    int floor=-1;
    int headroom=0;
    for(int i=ear-foot->m_baseZ;i<foot->m_size && i<ear-foot->m_baseZ+110;++i) {
        if(i<0)continue;
        const auto &b=foot->m_blocks[i];
        if(b.isSolid() && b.blockType()!=BlockLeaves && b.blockType()!=BlockTree){headroom=foot->m_baseZ+i-ear+1;break;}
    }
    if(zone->m_cavernLandscape && zone->m_depthTownX>=0 && !zone->m_depthTrimmed && (headroom || ear+8<foot->m_groundZ)) {
        for(int f=0;f<zone->m_depthPlan.count;++f) {
            const auto cell=town_depths::environmentAt(*zone,f,x,y);
            if(cell.look>=0 && ear>=cell.ground-1 && ear<=cell.roof+1){floor=f;s.look=cell.look;break;}
        }
    }
    // The Sepulchre's ground surface is the floor beneath the vault.
    // Keep its stone reflections even in the open shafts by the stair.
    const bool sepulchre=w.m_wick && wick::where(p)==6;
    s.underground=sepulchre || floor>=0 || (headroom && ear+8<foot->m_groundZ);
    if(floor>=0 && s.look>=0 && s.look<deep_floors::Count)s.family=deep_floors::themes[s.look].base;
    s.outdoors=!s.underground && !g.m_player->m_ecoCovered && !headroom;
    if(s.underground)s.calls=acoustics::floorVoices(s.look);
    else {
        const int hour=int(w.m_time/World::MillisecondsPerHour)%24;
        if(foot->firelands>.5f)s.calls={acoustics::Ember,acoustics::Gravel,acoustics::Ember};
        else if(foot->temperature<.25f)s.calls={acoustics::Ice,acoustics::Bird,acoustics::Wing};
        else if(hour<6 || hour>=20)s.calls={acoustics::Insects,acoustics::Wing,acoustics::Insects};
        else s.calls={acoustics::Bird,acoustics::Insects,acoustics::Bird};
    }
    // Fixed sample lattice, plus a dense cross at the feet for narrow tributaries.
    // Block-only scans never survey, stream or generate a missing zone.
    const bool coast=s.outdoors && !s.submerged && std::abs(ear)<=24 && w.m_livingGeography &&
        sea::column(w.m_generationSeed,x,y).c<sea::Line+.08f;
    const int district=w.m_vigil?vigil::where(p):-1;
    PaintedWater painted;
    auto probe=[&](int dx,int dy) {
        const int sx=x+dx,sy=y+dy;
        auto *local=w.zone(sx/256,sy/256);
        const Field *column=local?w.getField(sx,sy,local):nullptr;
        if(!column || !column->m_size)return;
        if(district>=0 && !s.submerged)painted.sample(district,*column,sx,sy,ear,dx,dy);
        // Only a meeting of real salt water and dry land makes a breaker. An
        // unloaded neighbor, an inland stream, or the middle of the sea stays quiet.
        if(coast && !local->riverWater(sx,sy) && w.getBlock(sx,sy,0,local).blockType()==BlockWater &&
           w.getBlock(sx,sy,1,local).blockType()==BlockAir) {
            static constexpr int offsets[][2]={{4,0},{-4,0},{0,4},{0,-4}};
            for(const auto &o:offsets) {
                const int ax=sx+o[0],ay=sy+o[1];
                const auto *land=w.getField(ax,ay);
                if(!land || !land->m_size)continue;
                const auto &bank=w.getBlock(ax,ay,0,nullptr);
                if(bank.isSolid() && !bank.isInterior()){
                    s.shore.offer(float(dx),float(dy),float(ear),37.f);break;
                }
            }
        }
        int water=-32768,flow=0;float vigor=1.f;
        if(floor>=0) {
            if(local->m_depthTownX!=zone->m_depthTownX || local->m_depthTownY!=zone->m_depthTownY)return;
            const auto h=town_depths::environmentAt(*local,floor,sx,sy);
            if(h.look!=s.look)return;
            // Patch 712: a cave floor's water is quiet and close. The player: "all of the water here is stationary,
            // and I'm in a cave. right now it sounds like I'm at a beach" and "the water sound hasn't gone away
            // even though I'm not near water": a cave's run played as rapids from 44 blocks away. Now a spill
            // of two blocks or more is a brook heard within 18 blocks, level water with a current a soft
            // stream within 13, and still water is heard as drips; grown ground nearby brings the insects.
            if(h.cover==1 || h.cover==3 || h.cover==4)s.green.offer(float(dx),float(dy),float(h.ground-ear),28.f);
            if(h.water==-32768)return;
            const int index=h.water-column->m_baseZ;
            if(index<0 || index>=column->m_size || column->m_blocks[index].blockType()!=BlockWater)return;
            const float dz=float(h.water-ear);
            if(h.flow>=2)s.brook.offer(float(dx),float(dy),dz,18.f,.45f);
            else if(h.flow==1)s.stream.offer(float(dx),float(dy),dz,13.f,.40f);
            else s.pool.offer(float(dx),float(dy),dz,24.f);
            return;
        } else {
            water=waterTop(*column,ear,21,32);
            if(!s.underground && ear>=-21 && ear<=32 &&
               (water==-32768 || water<=0) && w.getBlock(sx,sy,0,local).blockType()==BlockWater &&
               w.getBlock(sx,sy,1,local).blockType()==BlockAir) water=0;
            if(water==-32768 || (!s.underground && water+12<column->m_groundZ) ||
               (s.underground && water+5>=column->m_groundZ))return;
            const int grade=openDrop(w,sx,sy,water);
            // Steepness: level river water only murmurs; each block of drop adds to it; a spill of
            // three blocks is a small fall and one of ten or more a full one.
            if(grade>=7){flow=2;vigor=std::clamp(.5f+.07f*float(grade-7),.5f,1.f);}
            else if(grade>=3){flow=3;vigor=.45f+.12f*float(grade-3);}
            else if(grade>0){flow=1;vigor=grade==1?.45f:.7f;}
            else if(!s.underground && water>=0 && local->riverWater(sx,sy)){flow=4;vigor=.5f;}
        }
        if(flow==1)s.brook.offer(float(dx),float(dy),float(water-ear),34.f,vigor);
        else if(flow==4)s.stream.offer(float(dx),float(dy),float(water-ear),30.f,vigor);
        else if(flow==3)s.rapids.offer(float(dx),float(dy),float(water-ear),44.f,vigor);
        else if(flow==2)s.falls.offer(float(dx),float(dy),float(water-ear),30.f+30.f*vigor,vigor);
    };
    const auto &reach=travelways::riverRun();
    if(!s.underground && reach.river && reach.falls && g.m_player->m_entityData.currentAbility==AbilitySailBoat)
        s.falls.offer(float(reach.lipX-double(p[0])),float(reach.lipY-double(p[1])),float(reach.lipTop-ear),38.f);
    for(int d=-6;d<=6;d+=2){probe(d,0);if(d)probe(0,d);}
    for(int dy=-32;dy<=32;dy+=8)for(int dx=-32;dx<=32;dx+=8)probe(dx,dy);
    {
        // A thread of water trickles; a broad reach of the same grade is the stream or the brook.
        const float brookPeak=s.brook.strength,streamPeak=s.stream.strength;
        const float thinBrook=s.brook.settle(.12f),thinStream=s.stream.settle(.12f);
        const float fromBrook=brookPeak*thinBrook,fromStream=.6f*streamPeak*thinStream;
        s.trickle=(std::max)(fromBrook,fromStream);
        const auto &thread=fromBrook>=fromStream?s.brook:s.stream;
        s.trickleDx=thread.dx;s.trickleDy=thread.dy;
        s.rapids.settle();s.falls.settle();   // before the great falls below, which are heard whole
        s.greenLevel=std::clamp(s.green.mass/5.f,0.f,1.f); // patch 712: several grown samples near make a chorus
    }
    if(!s.underground && wollay::falls::active(w)) {
        for(int v=-1;v<=1;++v)for(int u=-1;u<=1;++u) {
            wollay::falls::Site site;
            if(!wollay::falls::known(w,x/wollay::falls::Cell+u,y/wollay::falls::Cell+v,site) || !site.valid)continue;
            const float dz=float(ear-std::clamp(ear,site.low,site.top));
            const float range=std::clamp(80.f+1.6f*(site.top-site.low),115.f,212.f);
            s.falls.offer(float(site.x-x)-3*site.du,float(site.y-y)-3*site.dv,dz,range);
        }
    }
    if(district>=0) {
        if(vigil::vault(district)||district==8||district==12) {
            s.underground=true;s.family=-1;
        }
        // Native water owns its bearing and mix whenever the survey found it.
        if(!s.shore.strength && !s.pool.strength && !s.trickle && !s.stream.strength &&
           !s.brook.strength && !s.rapids.strength && !s.falls.strength) {
            s.shore=painted.bank;
            s.trickle=painted.seep.strength;
            s.trickleDx=painted.seep.dx;s.trickleDy=painted.seep.dy;
            if(s.underground)s.pool=painted.seep;
        }
    }
}
inline void step(GameController &g,int ms) {
    auto &s=g.m_fieldSoundscape;
    const bool live=g.m_player && g.m_audio && g.m_gameScreen && g.m_gameScreen->isVisible() &&
        g.m_options.soundVolume>0 && g.m_player->m_entityData.hp>0;
    if(!live) {
        // 2.2.222 (polish): no hard stop here (ambience(...,0) cuts the loop with a click on death or a
        // menu); the engine fades a loop its owner stops refreshing over about 0.6 s.
        if(g.m_audio)g.m_audio->echo(0.f); // patch 712
        s={};return;
    }
    const auto &p=g.m_player->m_entityData.position;
    const int seed=g.m_world.getSeed();
    if(!s.active || s.seed!=seed){
        s={};s.active=true;s.seed=seed;s.random=unsigned(seed)^unsigned(int(p[0]))^0x90f734abu;
    }
    s.poll-=ms;
    if(s.poll<=0){
        s.poll=520;survey(g,s);
    }
    const float master=.01f*g.m_options.soundVolume;
    const float gain=master*(s.submerged?.22f:1.f);
    const float blend=1.f-std::exp(-float((std::min)(ms,250))/670.f);
    // The rougher water covers the gentler: a fall is heard over its rapids, the rapids over the brook.
    // Patch 700 (the player: "really loud even when the water isn't really flowing that much at all"): level
    // river water beside the listener now plays at about a quarter of what every river played at before
    // (.30 x its .5 vigor against the old .65), and each bed is its own kind of water
    // (.nova-work/races/water-sounds.py: bubbles for the gentle ones, white water for the rough).
    const float rough=(std::max)(s.rapids.strength,s.falls.strength);
    const float lively=(std::max)(rough,s.brook.strength);
    const float running=(std::max)(lively,s.stream.strength);
    const float targets[]={gain*.50f*s.brook.strength*(1.f-.7f*rough),
        gain*.85f*s.falls.strength,s.underground?gain*.11f*(1.f-.65f*running):0.f,
        master*.42f*s.shore.strength*(1.f-.7f*running),s.submerged?master*.30f:0.f,
        gain*.34f*s.trickle*(1.f-.8f*rough),
        gain*.30f*s.stream.strength*(1.f-.7f*lively),
        gain*.70f*s.rapids.strength*(1.f-.5f*s.falls.strength)};
    static const char *const beds[]={"field-brook.wav","field-falls.wav","field-vault.wav","shore-wash.wav","water-below.wav",
        "field-trickle.wav","field-stream.wav","field-rapids.wav"};
    struct Bearing { float strength,dx,dy; };
    const Bearing from[]={{s.brook.strength,s.brook.dx,s.brook.dy},{s.falls.strength,s.falls.dx,s.falls.dy},{0,0,0},
        {s.shore.strength,s.shore.dx,s.shore.dy},{0,0,0},{s.trickle,s.trickleDx,s.trickleDy},
        {s.stream.strength,s.stream.dx,s.stream.dy},{s.rapids.strength,s.rapids.dx,s.rapids.dy}};
    static constexpr int panOf[]={0,1,-1,2,-1,3,4,5};
    for(int i=0;i<8;++i){
        s.current[i]+=blend*(targets[i]-s.current[i]);
        if(s.current[i]<.0006f)continue;
        float pan=0;
        if(panOf[i]>=0){
            const int index=panOf[i];
            if(from[i].strength>0.f)s.pan[index]+=blend*(fieldsound::bearing(from[i].dx,from[i].dy,g.m_cameraRotation[2])-s.pan[index]);
            pan=s.pan[index];
        }
        g.m_audio->positionedAmbience(4+i,g.m_audio->soundId(beds[i]),s.current[i],pan);
    }
    // Patch 712: a cave's own beds and its echo. The insects sing where the floor is grown.
    // Patch 713 (the player: "there's the echo cave drips in the mudroot burrows. this is like dirt ... there's no water
    // drops and it's not a cave"): drips fell and the walls answered everywhere under rock. Now drips fall only in
    // a wet cave (acoustics::dripping), and beside still water in the other stone floors; a floor of earth, roots,
    // fungus or a works has none. The echo is a hard-walled floor's (acoustics::resonance): none in earth, roots
    // or fungus, half in a works, a little in a plain rock passage with no themed floor.
    {
        const bool wetNow=s.underground && (s.pool.strength>0.f || running>0.f);
        s.damp+=blend*((wetNow?1.f:0.f)-s.damp);
        const float answer=!s.underground?0.f:s.family<0?.6f:acoustics::resonance(s.family);
        const float drips=!s.underground || s.family<0?0.f:acoustics::dripping(s.look)?.16f+.42f*s.pool.strength:
                          acoustics::resonance(s.family)>=1.f?.45f*s.pool.strength:0.f;
        const float caveTargets[]={gain*drips*(1.f-.5f*rough),
                                   s.underground?gain*.28f*s.greenLevel:0.f}; // patch 729: quieter, and the bed itself is sparse calls
        static const char *const caveBeds[]={"field-cave-drips.wav","field-cave-insects.wav"};
        for(int i=0;i<2;++i) {
            s.cave[i]+=blend*(caveTargets[i]-s.cave[i]);
            if(s.cave[i]<.0006f)continue;
            g.m_audio->ambience(12+i,g.m_audio->soundId(caveBeds[i]),s.cave[i]);
        }
        g.m_audio->echo(s.underground && !s.submerged?answer*(.22f+.50f*s.damp):0.f);
    }
    // 2.2.222g (the player: "The shitty bird sound effects and chirps still happen in the main menu and
    // its annoying"): these one-shot field calls (birds, crickets, wings) never passed the menu
    // world's hush in playSound, and the game screen counts as shown behind some menus. Behind the
    // title the field keeps its water beds above and nothing else.
    if(menu_backdrop::live().load())return;
    s.nextCall=(std::max)(0,s.nextCall-ms);
    if(s.nextCall>0)return;
    if(s.station){
        s.nextCall=11000+int(s.draw()%13000u);
        const int sound=g.m_audio->soundId("bell-hull.wav");
        if(sound)g.m_audio->play(sound,master*.24f,0.f,.95f+float(s.draw()%11)*.01f,false);
        return;
    }
    if(s.submerged){
        s.nextCall=7200+int(s.draw()%9600u);
        float nearest=26.f*26.f;int voice=-1;float pan=0;
        for(const auto &entry:g.m_world.m_creatures) {
            const auto *animal=entry.second;
            if(!animal || animal->m_entityData.hp<=0)continue;
            const int kind=reef::kind(animal->m_entityData.questZone[2]);
            if(kind<0)continue;
            const plasma::Vector<3,float> d(animal->m_entityData.position-p);
            const float distance=d.squaredLength();
            if(distance>=nearest)continue;
            const auto &where=animal->m_entityData.position;
            if(g.m_world.getBlock(where[0],where[1],where[2],nullptr).blockType()!=BlockWater)continue;
            nearest=distance;voice=acoustics::reefVoice(kind);
            pan=fieldsound::bearing(d[0],d[1],g.m_cameraRotation[2]);
        }
        if(voice>=0){
            static const char *const voices[]={"reef-shell.wav","reef-low.wav","reef-tick.wav"};
            const int sound=g.m_audio->soundId(voices[voice]);
            if(sound)g.m_audio->play(sound,master*.30f*(1.f-std::sqrt(nearest)/26.f),pan,.94f+float(s.draw()%13)*.01f,false);
        }
        return;
    }
    // Patch 713 (the player, 2026-12-08: "I still hear those stupid ambience sound effects that sound like things
    // breaking or something. Same with the shitty bird sound effect. You didn't fix them. Idk what they're
    // supposed to be"): every few seconds this timer played a call that nothing in the world made: a made-up
    // cricket chirp or a flutter of wings above ground, a wingbeat or a drop of water with an echo under it. All
    // of them are gone, above ground and below. What is left is what something in the world makes: Alpha's own
    // birds, owls and crickets in the trees and grass, the water beds above, a wet cave's drips, and the two
    // placed calls before this (a tide desk's bell, a reef animal's voice under water).
}
}

// Included by GameControllerRender.cpp after RegionLight.inl. Client only.
// On a meteor-shower night (sky::Weather::Meteor, 20:00-04:00) the whole sky
// carries an occasional shooting star high over the traveler, and every
// fallen-star vault in the loaded country shows its fragments' fall and then
// a faint warm glow at the impact until dawn. A far traveler can see where the
// stars came down and walk there; the server's near-site fall and relics are
// unchanged. Timing follows sky::impactMinute, the same clock the server uses.
namespace meteor_sky {
static void spawn(GameController &g,bool cavernAir,bool underwater) {
    World &w=g.m_world;
    if(!w.m_livingGeography || !w.m_hasMarketWard || !g.m_player || g.m_mapOpen || g.m_drawPlayerOnly || cavernAir || underwater)return;
    const auto s=sky::at(w.m_generationSeed,w.m_day,w.m_time);
    if(s.weather!=sky::Weather::Meteor)return;
    const int minute=sky::showerMinute(s);
    if(minute<20*60 || minute>=28*60)return;
    static int lastTick=0;
    const int tick=w.m_clock/250;
    if(tick==lastTick)return;
    lastTick=tick;
    const auto &body=g.m_player->m_entityData;
    const float px=float(body.position[0]),py=float(body.position[1]),pz=float(body.position[2]);
    region_light::Dice dice{wollay::landHash(w.m_generationSeed^0x6d657465u,tick,sky::showerDay(s))};
    // Shooting stars: about one every three seconds, crossing high overhead.
    if(dice.unit()<.085f) {
        const float heading=6.2831853f*dice.unit();
        const float dx=std::cos(heading),dy=std::sin(heading);
        const float x=px+140.f*dice.signedUnit(),y=py+140.f*dice.signedUnit(),z=pz+110.f+40.f*dice.unit();
        const plasma::Vector<3,float> velocity(dx*70.f,dy*70.f,-18.f);
        for(int i=0;i<5;++i)
            region_light::emit(g,x-dx*1.6f*i,y-dy*1.6f*i,z+.45f*i,velocity,{.92f,.94f,1.f,.95f-.15f*i},.55f-.08f*i,700);
    }
    // The vault falls and their landing glow, for every loaded vault site.
    const int zx=int(px)/256,zy=int(py)/256;
    for(int ax=zx-6;ax<=zx+6;++ax) for(int ay=zy-6;ay<=zy+6;++ay) {
        Zone *zone=w.zone(ax,ay);
        if(!zone)continue;
        const auto &f=zone->m_skyFeature;
        if(f.kind!=sky::Site::FallVault)continue;
        if(sky::nearFallVault(body.position,f))continue; // The host draws these nearby.
        const float away=std::hypot(float(f.x)-px,float(f.y)-py);
        for(int part=sky::Cinder;part<sky::Meridian;++part) {
            const int left=sky::untilImpact(s,w.m_time,sky::impactMinute(part));
            if(left>180000 || (left<=0 && (tick+part)%4!=0))continue;
            const auto &hue=sky::shardColors[part];
            sky::StarPoint impact;
            if(left>0) {
                if(!sky::fragmentSeat(w,*zone,part,impact))continue;
                const float span=std::clamp(away/320.f,1.f,2.1f);
                for(int tail=0;tail<6;++tail) {
                    const auto p=sky::fragmentPath(impact,part,left,tail);
                    region_light::emit(g,float(p[0]),float(p[1]),float(p[2]),{0,0,0},
                        {hue[0],hue[1],hue[2],.94f-tail*.10f},(.68f-.09f*tail)*span,500);
                }
            } else {
                // After the first heat fades, an empty seat casts no light.
                const auto item=std::find_if(zone->m_items.begin(),zone->m_items.end(),[&](const Zone::ZoneItem &piece) {
                    return std::abs(int(piece.position[0])-f.x)<=16 && std::abs(int(piece.position[1])-f.y)<=16 &&
                           sky::relicIndex(piece.item)==part;
                });
                const float heat=sky::coolingLight(left);
                if(item!=zone->m_items.end())impact=item->position;
                else if(heat<=0.f || !sky::fragmentSeat(w,*zone,part,impact))continue;
                region_light::emit(g,float(impact[0]),float(impact[1]),float(impact[2])+.45f,{0,0,.35f},
                    {hue[0],hue[1],hue[2],.45f+.40f*heat},.38f+.72f*heat,1200);
            }
        }
    }
}
} // namespace meteor_sky

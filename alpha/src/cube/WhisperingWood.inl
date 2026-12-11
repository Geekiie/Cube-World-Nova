// The whispering wood. Around each spirit roost the trees carry a voice: a
// traveller who stops under the canopy and keeps still hears the leaves
// rustle from one side, and loose leaves drift the same way. Followed, the
// rustle leads to the real roost, where the hart or the moth may come to a
// quiet listener. Nothing is announced. Only one roost in four has a
// whispering wood (about 1 open zone in 88), it reaches one zone around the
// roost, and it speaks only under leaves to someone standing still for six
// seconds, so most woods stay ordinary. Host only.
// <unordered_map> is included by WollayEcology.cpp.
namespace {
struct Listener { int stillMs=0, nextMs=0; };
std::unordered_map<long long,Listener> &listeners() {
    static std::unordered_map<long long,Listener> state;
    return state;
}
bool underCanopy(World &w,Zone &zone,int x,int y,int z) {
    constexpr int probes[][2]={{0,0},{3,0},{-3,0},{0,3},{0,-3}};
    int covered=0;
    for(const auto &p:probes) {
        const int px=x+p[0],py=y+p[1];
        if(px/256!=zone.m_position[0] || py/256!=zone.m_position[1]) continue;
        for(int h=z+2;h<=z+14;++h) if(w.getBlock(px,py,h,&zone).blockType()==BlockLeaves){++covered;break;}
    }
    return covered>=3;
}
void whisperWood(World &w,Creature &c,Zone &here,int period,ServerUpdates &out) {
    auto &e=c.m_entityData;
    auto &me=listeners()[c.m_id];
    const bool still=e.velocity.squaredLength()<.16f &&
        (e.currentAbility==AbilityNone || e.currentAbility==AbilitySit || e.currentAbility==AbilitySneak);
    if(!still){me.stillMs=0;me.nextMs=0;return;}
    me.stillMs+=period;
    if(me.stillMs<6000 || me.stillMs<me.nextMs) return;
    const int x=int(e.position[0]),y=int(e.position[1]),z=int(e.position[2]);
    if(!underCanopy(w,here,x,y,z)) {me.nextMs=me.stillMs+4000;return;}
    // The nearest whispering roost within one zone of this one.
    const int zx=x/256,zy=y/256;
    bool found=false;Pos roost{};float best=640.f*640.f;
    for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy) {
        Zone *other=w.zone(zx+dx,zy+dy);
        if(!other) continue;
        const auto &a=other->m_ecology;
        if(a.site!=Roost || a.first<0 || a.first>=int(other->m_spawns.size()) || a.spiritSlot[0]<0 || a.spiritSlot[1]<0) continue;
        if(wollay::landHash(unsigned(w.m_generationSeed)^0x77687370u,zx+dx,zy+dy)%4u) continue;
        const Pos home=other->m_spawns[a.first]->position;
        const float d=distance(home,e.position);
        if(d<best){best=d;roost=home;found=true;}
    }
    if(!found || best<36.f*36.f) {me.nextMs=me.stillMs+4000;return;}
    me.nextMs=me.stillMs+9000;
    Vec toward(roost-e.position);toward[2]=0;
    const float length=std::sqrt(toward.squaredLength());
    if(length<.5f) return;
    toward/=length;
    // The rustle comes from the trees a dozen blocks off toward the roost.
    ServerUpdates::SoundPacket rustle{};
    rustle.position=Vec(e.position)+toward*12.f+Vec(0,0,4.f);
    rustle.sound=MothVoice;rustle.volume=.26f;
    rustle.pitch=.66f+.05f*float(wollay::landHash(unsigned(w.m_generationSeed),me.stillMs/1000,zx)%4u);
    out.sounds.push_back(rustle);
    // A few loose leaves drift past, carried the same way.
    ServerUpdates::ParticlePacket leaves{};
    leaves.type=ParticleLeaf;leaves.position=e.position+Pos(0,0,3);
    leaves.color={.47f,.58f,.33f,.9f};leaves.count=4;leaves.size=.07f;leaves.spread=1.4f;
    leaves.acceleration={toward[0]*.9f,toward[1]*.9f,-.18f};
    out.particles.push_back(leaves);
}
}

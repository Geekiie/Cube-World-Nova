// Patch 748: the brewed potions on the host (Elixirs.h). Compiled with WorldUpdate.cpp inside namespace
// cube, before TravelRemedies.inl, whose drink watch grants a finished potion.
namespace elixir {
// What still works when a traveler leaves, by the wall clock, so crossing a menu or rejoining neither
// ends a potion nor starts its time again (as the remedies keep theirs).
struct Saved { long long expires[Count]={}; int signature=0x31584c45; };
static long long wallClock() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}
static BuffPacket packetOf(const Creature &who,int k,int left) {
    BuffPacket packet{};
    packet.buff.type=static_cast<unsigned char>(FirstBuff+k);packet.buff.strength=1.f;
    packet.buff.sourceId=who.m_id;packet.buff.timeRemaining=left;
    packet.targetId=packet.sourceId=who.m_id;
    return packet;
}
static void publish(Creature &who,int k,int left,ServerUpdates &out) {
    const BuffPacket packet=packetOf(who,k,left);
    who.setBuff(packet.buff);
    out.buffs.push_back(packet);
}
static void remember(World &world,Creature &who) {
    if(who.m_legacySeal==traveler::Seal{} || !world.m_database.isOpen())return;
    Saved saved;
    const long long now=wallClock();
    for(int k=0;k<Count;++k)if(const int ms=left(who,k);ms>0)saved.expires[k]=now+ms;
    const auto key=traveler::key("nova/elixirs/v1/",who.m_legacySeal.data());
    world.m_database.write(key,reinterpret_cast<const char *>(&saved),sizeof(saved));
}
void grant(World &world,Creature &who,int k,ServerUpdates &out,bool uncork) {
    if(world.m_client || k<0 || k>=Count)return;
    publish(who,k,durationMs(k),out);
    if(uncork) {
        ServerUpdates::SoundPacket cue{};
        cue.position=who.sightPosition();cue.sound=remedies::CorkSound;cue.pitch=.9f+.03f*k;
        out.sounds.push_back(cue);
    }
    remember(world,who);
}
void advance(World &world,Creature &who,int elapsed,ServerUpdates &out) {
    auto &e=who.m_entityData;
    if(e.hostilityType!=HostilityPlayer)return;
    // Every peer that simulates this traveler reads the same replicated buff, so a slow never takes hold
    // on the drinker's own process, where its movement is decided.
    if(e.slowedTime>0 && active(who,Frostward))e.slowedTime=0;
    if(world.m_client)return;
    const int clock=world.getClock();
    // Supply a late observer with the time actually left.
    if(!who.m_buffs.empty() && clock/4000!=(clock-elapsed)/4000)
        for(const auto &b:who.m_buffs)
            if(const int k=buffKind(b.type);k>=0 && b.timeRemaining>0)out.buffs.push_back(packetOf(who,k,b.timeRemaining));
    // Once for a traveler who has just come in, on the tick the remedies restore theirs (they close the gate).
    if(who.m_doseRestored || who.m_legacySeal==traveler::Seal{} || !world.m_database.isOpen() ||
       clock/600==(clock-elapsed)/600)return;
    const auto key=traveler::key("nova/elixirs/v1/",who.m_legacySeal.data());
    BytesIO bytes;bool found=false;
    if(!world.m_database.readOptional(key,bytes,found) || !found || bytes.size()!=sizeof(Saved))return;
    Saved saved;bytes.read(&saved,sizeof(saved));
    if(saved.signature!=0x31584c45)return;
    const long long now=wallClock();
    for(int k=0;k<Count;++k) {
        const long long ms=saved.expires[k]-now;
        if(ms>0 && ms<=durationMs(k) && left(who,k)<=0)publish(who,k,int(ms),out);
    }
}
}

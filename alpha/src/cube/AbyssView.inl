// 2.2.39 the Abyss: the traveler's side (Abyss.h, notes2239/abyss.md). Included in GameController.cpp
// inside namespace cube. The host's passages: the weight (its stage drives the light, the music and the
// health share), a shrine rested at, a cache opened, a fall carried back to the last shrine. Every line is
// spoken over the traveler's own head, as the Scar's other lines are; nothing new is drawn on the screen.
namespace wollay { namespace abyss {
namespace {
const wchar_t *heavier(int stage)
{
    switch(stage) {
    case 1: return L"The air down here leans on you. The lamp seems to light less of the floor.";
    case 2: return L"Every breath comes a little heavier. You would not take a blow as well as you did above.";
    case 3: return L"The dark has got into your hands. A sealed shrine, or daylight, would lift it.";
    case 4: return L"The Abyss has hold of you. Climb, or find a sealed shrine, before it keeps you.";
    default: return nullptr;
    }
}
int moteClock=0;
std::wstring provisions(unsigned stock) {
    const unsigned bottles=stock&3u;
    std::wstring words=bottles==1?L"one life draught":bottles==2?L"two life draughts":bottles==3?L"three life draughts":L"";
    if(stock&4u) {if(!words.empty())words+=L" and ";words+=L"a pot of glowcap broth";}
    return words;
}
// 2.2.223 (the player: no option card on objects): the host answers a touch at a shrine or a cache with
// its page; the traveler acts on it at once, without a card. A shrine is rested at; a cache gives
// one thing a touch (a life draught first, then the broth), and the rest keeps for the next touch.
// One answer per page and landing, so a changed page cannot set the traveler acting twice.
struct Touch { plasma::Vector<3,Fixed> spot{}; std::int64_t depth=0; unsigned long long at=0; };
Touch &lastTouch(){static Touch t;return t;}
}

bool receive(GameController &g,const ServerUpdates::ScarPassage &e)
{
    if(!page(e.reply)) return false;
    Creature *p=g.m_player;
    if(!p) return true;
    if(e.reply==StationPage) {
        if(e.depth<Start || e.layer!=layerOf(e.depth) ||
           (e.move!=int(ScarStation::Cache) && e.move!=int(ScarStation::Shrine)) ||
           (e.move==int(ScarStation::Cache) && (e.discoveries==0 || e.discoveries>FullStores)))return true;
        const plasma::Vector<3,int> address{int(e.position[0])/BlocksPerZone,int(e.position[1])/BlocksPerZone,e.archiveDone};
        const auto *o=g.m_world.object(address);
        if(e.player!=p->m_id || e.worldSeed!=g.m_world.getSeed() || p->m_entityData.hp<=0.f || !o ||
           o->unused38!=(ScarMark|e.move) || o->position!=e.position || !g.m_world.canTouch(p->sightPosition(),*o,5.f))return true;
        auto &last=lastTouch();const auto now=GetTickCount64();
        if(last.spot==e.position && last.depth==e.depth && now-last.at<400)return true;
        last={e.position,e.depth,now};
        const bool cache=e.move==int(ScarStation::Cache);
        const int id=!cache?RestHere:(e.discoveries&3u)?TakeDraught:TakeBroth;
        const int stock=cache?int(e.discoveries):0;
        if(cache && !takeStores(stock,id))return true;
        Interaction a;a.type=InteractionUseObject;a.position=address;a.homeRevision=StationMark+id;
        a.pickupKey=stationStamp(e.depth,id,stock);
        if(wollay::signHomeAction(g,a))p->m_interactions.push_back(a);
        return true;
    }
    if(e.reply==WeightPage) {
        const int stage=std::clamp(e.layer,0,Stages-1);
        viewStage()=stage;
        p->m_abyssStage=static_cast<unsigned char>(stage);
        const int before=int(e.anchor);
        if(e.move && stage>before) {
            if(const wchar_t *line=heavier(stage)) g.speakNearby(p->m_id,line,true);
        } else if(e.move && stage==0 && before>=1) {
            g.speakNearby(p->m_id,L"The weight of the deep has lifted.",true);
        }
        return true;
    }
    if(e.reply==ShrinePage) {
        if(e.move==4){g.speakNearby(p->m_id,L"The lamps burn steadily. You are already rested.",true);return true;}
        if(e.move==3){g.speakNearby(p->m_id,L"The stone did not answer. Try the shrine again.",true);return true;}
        if(e.move==2) { g.speakNearby(p->m_id,L"The shrine stays sealed. Its stone does not know your descent.",true); return true; }
        if(e.move==1) {
            g.speakNearby(p->m_id,L"The shrine is sealed. Its seal hangs from the keeper's counterweight, as the lift's does.",true);
            return true;
        }
        std::wstring line=L"You rest at the shrine. The deep lets go of some of its weight. The lift will bring you back to landing "+
            std::to_wstring(e.anchor)+L".";
        if(e.archiveDone>0 && e.archiveDone<Layers) {
            const Item gift=relic(e.archiveDone,1);
            line+=std::wstring(L" The shrine left the ")+relicName(gift)+
                L" at your feet. Worn, it keeps a fifth of the weight off.";
        }
        // A rest is a full one, measured on the lifted weight (its WeightPage follows this passage).
        viewStage()=stageOf(int(e.discoveries));
        p->m_abyssStage=static_cast<unsigned char>(viewStage());
        if(p->m_entityData.hp>0) p->m_entityData.hp=p->maxHP();
        g.speakNearby(p->m_id,line,true);
        if(nova::active(nova::FieldRecord)) {
            const auto &at=p->m_entityData.position;
            nova::fire(nova::FieldRecord,0,{&g.m_world,p,nullptr,&g},
                {{"record","abyss-shrine"},{"landing",static_cast<long long>(e.depth)},{"layer",e.layer},
                 {"marks",e.archiveDone},{"day",g.m_world.m_day},{"px",int(at[0])},{"py",int(at[1])},{"pz",int(at[2])}});
        }
        return true;
    }
    if(e.reply==CachePage) {
        if(e.move==3)g.speakNearby(p->m_id,L"The latch sticks. The stores are still inside.",true);
        else if(e.move==2) g.speakNearby(p->m_id,L"The cache is tied with a lift crew's knot. It was left for whoever stands this landing in their own descent.",true);
        else if(e.move==1) g.speakNearby(p->m_id,L"The cache is empty. You took what the crew left here.",true);
        else {
            if(nova::active(nova::FieldRecord))
                nova::fire(nova::FieldRecord,0,{&g.m_world,p,nullptr,&g},
                    {{"record","abyss-cache"},{"landing",static_cast<long long>(e.depth)},{"day",g.m_world.m_day},
                     {"px",int(e.position[0])},{"py",int(e.position[1])},{"pz",int(e.position[2])}});
            std::wstring line=L"You set "+provisions(e.discoveries?e.discoveries:FullStores)+L" at your feet.";
            if(e.archiveDone>0 && e.archiveDone<=FullStores)line+=L" The rest will keep here.";
            g.speakNearby(p->m_id,line,true);
        }
        return true;
    }
    if(e.reply==WokePage) {
        if(e.move && g.m_world.m_client) {
            auto &body=p->m_entityData;
            body.position=e.position; body.velocity={0.f,0.f,0.f}; body.acceleration={0.f,0.f,0.f};
            p->m_fallStartHeight=float(e.position[2]);
        }
        std::wstring line=L"You wake on landing "+std::to_wstring(e.depth)+L". The Abyss kept the landings below it.";
        if(shrine(crownPlan(g.m_world.m_generationSeed,true).key,e.depth)) line+=L" The shrine's lamps are still lit.";
        g.speakNearby(p->m_id,line,true);
        return true;
    }
    return true;
}

// Each frame: a heavily weighted traveler below the Hush sheds a few dark motes now and then.
void view(GameController &g,int ms)
{
    Creature *p=g.m_player;
    // Outside a revision-7 world no host keeps the weight: none is left on the traveler from another world.
    if(!p || !world(g.m_world)) { viewStage()=0; moteClock=0; if(p) p->m_abyssStage=0; return; }
    if(p->m_entityData.hp<=0 || viewStage()<3) { moteClock=0; return; }
    const auto &at=p->m_entityData.position;
    const Zone *z=g.m_world.zone(int(at[0])/BlocksPerZone,int(at[1])/BlocksPerZone);
    if(!z || z->m_scarBasin<=0 || !town_depths::inScarChamber(z,at)) return;
    moteClock+=ms;
    const int every=viewStage()>=4?1100:1700;
    if(moteClock<every) return;
    moteClock=0;
    const unsigned seed=unsigned(g.m_world.getClock());
    for(int i=0;i<3;++i) {
        const unsigned h=mix(seed,i,int(p->m_id));
        const float a=float(h%628u)*.01f,r=.35f+float((h>>10)%40u)*.01f;
        Particle mote{};
        mote.type=ParticleGlow; mote.age=0; mote.lifetime=1600+int((h>>16)%600u); mote.size=.11f;
        mote.position=at+plasma::Vector<3,Fixed>(plasma::Vector<3,float>(r*std::cos(a),r*std::sin(a),-.6f+.1f*float(i)));
        mote.startPosition=mote.position;
        mote.velocity={0.f,0.f,.22f};
        mote.color={.36f,.30f,.48f,1.f};
        mote.matrix.identity();
        g.m_particles.push_back(mote);
    }
}
}}

// 2.2.40 the Endless Tower: the traveler's side (EndlessTower.h, notes2240/endless-tower.md). Included in
// GameController.cpp inside namespace cube, after AbyssView.inl. The host's pages (a floor reached, the long stair down,
// a sealed stair, a crystal, the climbers' wall, carved words, a guardian's fall, the topmost stone) are spoken over the
// traveler's own head, as the Scar's are; the Chronicle keeps the climb. Each frame: the wind folds a traveler who
// leaves a floor by a window or a balcony back onto its landing, the storm floors thunder now and then, and the spire
// stands on the skyline from far off (drawFar, GameControllerRender.cpp).
namespace endless_tower {
namespace {
const wchar_t *firstSight(int kind)
{
    switch(kind) {
    case Garden: return L"Someone still tends these beds. The soil is damp, and nobody is here.";
    case Library: return L"Every book on these shelves ends on the same torn page.";
    case Clockwork: return L"The gears are turning. Nothing they drive has moved in a long time.";
    case Wind: return L"No roof. The wind up here smells of rain that has not fallen yet.";
    case Mirror: return L"Your reflection reaches each panel a moment after you do.";
    case Storm: return L"Thunder, close by. The weather up here seems to come from below.";
    case Arena: return L"A round hall, and in the middle of it something that has waited a long time for the stair to bring someone.";
    case Top: return L"No roof, and no stair above. Only the sky, and the stones drifting up into it.";
    default: return L"";
    }
}
const char *carved(int kind,int line)
{
    static const char *const words[Kinds][3]={
        {"Whoever planted these never came down to eat from them.","Count the floors by the flowers. They change every ten.",
         "The sap runs upward here. So do we."},
        {"Every book here ends where the next floor begins.","I read the last page of the last book on this floor. It was the first page of the next.",
         "Return the books. They are counted."},
        {"The gears turn the stair. Nobody turns the gears.","Wound the year the tower was finished. Not finished yet.",
         "Do not oil the engine. It does not like it."},
        {"From here the land looks finished. It is not.","The wind never blows down. Remember that if you fall.",
         "Count the clouds below you. Then stop."},
        {"The reflections climb faster than we do.","One of us went back down. The other is still here.","Do not wave."},
        {"The storm rises from the floors below and goes on up without us.","These rods were struck before there were towns to see it.",
         "If the thunder answers you, stop talking."}};
    return kind>=0 && kind<Kinds?words[kind][std::clamp(line,0,2)]:"";
}
void chronicle(GameController &g,const char *record,int floor,int kind,int marks,const char *words)
{
    if(!nova::active(nova::FieldRecord) || !g.m_player) return;
    const Site s=site(g.m_world);
    if(!s.on) return;
    // The record stands where the tower stands, never at the floor's own far-off zone.
    nova::fire(nova::FieldRecord,0,{&g.m_world,g.m_player,nullptr,&g},
        {{"record",record},{"floor",floor},{"layer",kind},{"marks",marks},{"words",words},{"day",g.m_world.m_day},
         {"px",s.x},{"py",s.y},{"pz",s.grade}});
}
void carry(GameController &g,const ServerUpdates::ScarPassage &e)
{
    Creature *p=g.m_player;
    if(!p || !e.move) return;
    if(g.m_world.m_client) {
        auto &body=p->m_entityData;
        body.position=e.position; body.velocity={0.f,0.f,0.f}; body.acceleration={0.f,0.f,0.f};
    }
    p->m_fallStartHeight=float(e.position[2]);
}
const char *guardianName(World &w,int floor)
{
    const Floor f=floorPlan(towerKey(w.m_generationSeed),floor);
    if(const auto *boss=dungeon_bosses::bossFor(f.look,towerKey(w.m_generationSeed),floor)) return boss->body.foe.name;
    if(f.look>=0 && f.look<deep_floors::Count) return deep_floors::themes[f.look].keepers[floor/Every%3].name;
    return "";
}
struct Watch {
    int floor=0, zx=-1, zy=-1;
    bool known=false;
    Point landing;
    float floorZ=0.f;
    unsigned long long lastFold=0, nextThunder=0;
};
Watch &watch() { static Watch w; return w; }
}

// 2.2.223 (the player: no option card on objects): the crystal and the climbers' wall answer at once.
// A touch on the crystal carries an attuned climber to the highest floor it remembers for them. A
// touch on the wall reads the climber's own mark aloud; while they stay at it, each further touch
// reads the next of their rubbings. The relic and hall lists of the old wall card are gone.
namespace {
struct Wall {
    plasma::Vector<3,int> address{-1,-1,-1};
    Point spot{};
    long long player=0;
    int seed=0,next=0;
    unsigned rubbings=0;
    unsigned long long at=0;
};
Wall &wall(){static Wall w;return w;}
bool atWall(GameController &g,const Wall &w) {
    if(!g.m_player || g.m_player->m_entityData.hp<=0 || g.m_player->m_id!=w.player || g.m_world.getSeed()!=w.seed ||
       w.address[2]<0 || GetTickCount64()-w.at>60000)return false;
    const auto *o=g.m_world.object(w.address);
    return o && o->unused38==(StationMark|Tally) && o->position==w.spot && g.m_world.canTouch(g.m_player->sightPosition(),*o,5.f);
}
}
void forgetWall(){wall()=Wall{};}
// Called as a touch is sent: a touch at the wall the traveler is reading asks for their next rubbing.
void shapeUse(GameController &g,int tag,const plasma::Vector<3,int> &address,Interaction &use) {
    auto &w=wall();
    if(tag!=(StationMark|Tally) || w.address!=address || !w.rubbings || !atWall(g,w))return;
    for(int n=0;n<rubbings::Count;++n) {
        const int i=(w.next+n)%rubbings::Count;
        if(w.rubbings&(1u<<i)){use.homeRevision=rubbings::Request;use.pickupKey=unsigned(i);w.next=(i+1)%rubbings::Count;w.at=GetTickCount64();return;}
    }
}
bool receive(GameController &g,const ServerUpdates::ScarPassage &e)
{
    if(!page(e.reply)) return false;
    Creature *p=g.m_player;
    if(!p || e.player!=p->m_id || e.worldSeed!=g.m_world.getSeed())return true;
    if(e.reply==RubbingPage) {
        auto &w=wall();
        if(e.layer>=0 && e.layer<rubbings::Count && atWall(g,w) && e.move==w.address[2]+1 && e.position==w.spot &&
           e.depth>0 && e.depth<Floors && e.deepest>=0 && e.deepest<=INT_MAX &&
           rubbings::verse(floorPlan(towerKey(g.m_world.m_generationSeed),int(e.depth)))==e.layer) {
            const std::string words=carved(e.layer/3,e.layer%3);
            g.speakNearby(p->m_id,std::wstring(L"My rubbing from floor ")+std::to_wstring(e.depth)+L": "+
                std::wstring(words.begin(),words.end()),true);
        }
        return true;
    }
    if(e.reply==TallyPage && e.move>0) {
        Wall next;next.player=e.player;next.seed=e.worldSeed;next.spot=e.position;next.at=GetTickCount64();
        next.address={int(e.position[0])/BlocksPerZone,int(e.position[1])/BlocksPerZone,e.move-1};
        TallyRecord t;
        if(!t.read(e) || !atWall(g,next))return true;
        next.rubbings=(e.discoveries&rubbings::Listed)?e.discoveries&((1u<<rubbings::Count)-1):0;
        // A wall of marks, not a checklist: only what this climber has done is cut here.
        std::wstring line;
        if(!t.highest)line=L"Climbers have cut their counts into this wall, hundreds of them. I haven't added mine.";
        else {
            line=L"My mark is cut at floor "+std::to_wstring(t.highest)+L".";
            if(t.attuned>0)line+=L" A crystal remembers me at floor "+std::to_wstring(t.attuned)+L".";
        }
        if(next.rubbings)line+=L" I can read my rubbings against the wall.";
        wall()=next;
        g.speakNearby(p->m_id,line,true);
        return true;
    }
    if(e.reply==FloorsPage) {
        if(e.anchor<0 || e.anchor>INT_MAX)return true;
        const auto marks=Attunements::unpack(e.depth,e.deepest);
        if(!marks.fits(Floors))return true;
        const auto floors=marks.floors();
        const plasma::Vector<3,int> address{e.layer,e.archiveDone,int(e.anchor)};
        const auto *o=g.m_world.object(address);
        if(floors.empty() || p->m_entityData.hp<=0 || !o || o->unused38!=(StationMark|Crystal) || o->position!=e.position ||
           !g.m_world.canTouch(p->sightPosition(),*o,5.f))return true;
        Interaction a;a.type=InteractionUseObject;a.position=address;a.homeRevision=ChooseFloor;a.pickupKey=unsigned(floors.front());
        if(wollay::signHomeAction(g,a))p->m_interactions.push_back(a);
        return true;
    }
    const int n=int(e.depth);
    switch(e.reply) {
    case ArrivePage: {
        carry(g,e);
        watch().known=false;
        const unsigned flags=e.discoveries;
        std::wstring line;
        if(flags&FirstClimb) line=L"The stair inside is longer than the Tower is tall. You lose count somewhere past four hundred steps. ";
        if(flags&ByCrystal) line+=L"The crystal remembers you. ";
        line+=L"Floor "+std::to_wstring(n)+L". "+kindName(e.layer)+L".";
        if(flags&NewKind) line+=std::wstring(L" ")+firstSight(e.layer);
        else if(e.layer==Arena) line+=L" Something waits in the middle of the round hall.";
        if(flags&NewHighest) {
            if(n==50) line+=L" Fifty floors. The stair has not got any shorter.";
            if(n==100) line+=L" A hundred floors. The country under the windows is not the country you walked in from.";
            if(n==250) line+=L" The air is thin enough to taste.";
            if(n==500) line+=L" Five hundred. Up here the count is yours alone.";
        }
        g.speakNearby(p->m_id,line,true);
        if(flags&NewHighest) chronicle(g,"tower",n,e.layer,0,"");
        return true;
    }
    case LeavePage:
        carry(g,e);
        watch().known=false;
        g.speakNearby(p->m_id,L"The stair opens into the ground hall.",true);
        return true;
    case SealedPage:
        g.speakNearby(p->m_id,L"The stair up will not open while the guardian stands.",true);
        return true;
    case AttunePage: {
        if(e.move==1) { g.speakNearby(p->m_id,L"The crystal is dark. It will not wake while the guardian stands.",true); return true; }
        if(g.m_world.m_client && p->m_entityData.hp>0) p->m_entityData.hp=p->maxHP();
        if(e.move==3){g.speakNearby(p->m_id,L"The ground crystal can find this floor again.",true);return true;}
        if(e.move==2) { g.speakNearby(p->m_id,L"The crystal already knows you. Its light steadies your breathing.",true); return true; }
        std::wstring line=L"You lay a hand on the crystal and it learns you. The crystal in the ground hall will bring you back to floor "+
            std::to_wstring(n)+L".";
        if(e.archiveDone>0)
            if(const wchar_t *name=relicNameAt(e.archiveDone-1)) line+=std::wstring(L" The light leaves the ")+name+L" at your feet.";
        g.speakNearby(p->m_id,line,true);
        chronicle(g,"tower-attune",n,Arena,e.archiveDone,"");
        return true;
    }
    case CrystalPage:
        g.speakNearby(p->m_id,L"The crystal hums, but it knows no floor of yours. Another, somewhere above, has to learn you first.",true);
        return true;
    case TallyPage: {
        if(e.deepest<=0) {
            g.speakNearby(p->m_id,L"Climbers have cut their counts into this wall, hundreds of them. You have not added yours.",true);
            return true;
        }
        std::wstring line=L"Climbers have cut their counts into this wall. Yours reads "+std::to_wstring(e.deepest);
        if(e.anchor>0) line+=L", attuned at "+std::to_wstring(e.anchor);
        line+=L". The highest marks are too far up the wall to read.";
        g.speakNearby(p->m_id,line,true);
        return true;
    }
    case WordsPage: {
        if(e.layer<0 || e.layer>=Kinds || e.discoveries>2) return true;
        const std::string line=carved(e.layer,int(e.discoveries));
        std::wstring spoken(line.begin(),line.end());
        if(e.archiveDone<0)spoken+=L" The rubbing has smudged. Try the stone again.";
        g.speakNearby(p->m_id,spoken,true);
        chronicle(g,"tower-carving",n,e.layer,int(e.discoveries),line.c_str());
        return true;
    }
    case GuardianPage:
        g.speakNearby(p->m_id,L"The guardian falls. Above it a seal on the stair gives, and the crystal on this floor wakes.",true);
        chronicle(g,"tower-guardian",n,Arena,0,guardianName(g.m_world,n));
        return true;
    case TopmostPage: {
        std::wstring line=L"There is nothing above. The stone is warm, as if someone touched it a moment ago.";
        if(e.archiveDone>0)
            if(const wchar_t *name=relicNameAt(e.archiveDone-1)) line+=std::wstring(L" The ground crystal will bring you back here. At your feet lies the ")+name+L".";
        if(!e.archiveDone) line+=L" Below, the ground crystal holds this last landing.";
        g.speakNearby(p->m_id,line,true);
        chronicle(g,"tower-summit",Floors,Top,e.archiveDone,"");
        return true;
    }
    case WaitingPage:
        g.speakNearby(p->m_id,L"The stair will not take you yet. Try it again in a moment.",true);
        return true;
    default: return true;
    }
}

// Each frame: the wind folds a traveler who leaves a floor back onto its landing; the storm floors thunder.
void view(GameController &g,int ms)
{
    (void)ms;
    Creature *p=g.m_player;
    auto &v=watch();
    if(!p || !world(g.m_world)) { v=Watch{}; return; }
    const auto &at=p->m_entityData.position;
    const int zx=int(at[0])/BlocksPerZone, zy=int(at[1])/BlocksPerZone;
    const int n=floorOfZone(zx,zy);
    if(!n) { v.floor=0; v.known=false; return; }
    if(v.floor!=n || v.zx!=zx || v.zy!=zy) { v.floor=n; v.zx=zx; v.zy=zy; v.known=false; v.nextThunder=0; }
    if(!v.known) {
        const Zone *z=g.m_world.zone(zx,zy);
        if(!z) return;
        for(const auto &o:z->m_objects) if(o.unused38==(StationMark|Leave)) {
            v.landing=o.position; v.landing[0]+=Fixed(4); v.landing[1]-=Fixed(3); v.landing[2]+=Fixed(.2f);
            v.floorZ=float(o.position[2]);
            v.known=true;
            break;
        }
        if(!v.known) return;
    }
    const unsigned long long now=GetTickCount64();
    if(p->m_entityData.hp>0) {
        const float lx=float(at[0]-Fixed(zx*256+128)), ly=float(at[1]-Fixed(zy*256+128));
        const bool out=std::fabs(lx)>float(Reach) || std::fabs(ly)>float(Reach) || float(at[2])<v.floorZ-9.f;
        if(out) {
            auto &body=p->m_entityData;
            body.position=v.landing; body.velocity={0.f,0.f,0.f}; body.acceleration={0.f,0.f,0.f};
            p->m_fallStartHeight=float(v.landing[2]);
            if(now-v.lastFold>8000)
                g.speakNearby(p->m_id,L"The wind takes you, turns you over once, and sets you down on the landing. The Tower does not let anyone leave by the windows.",true);
            v.lastFold=now;
        }
    }
    // A storm floor's thunder: now and then, never on a beat, from somewhere below the windows.
    const Floor f=floorPlan(towerKey(g.m_world.m_generationSeed),n);
    if(f.kind==Storm && g.m_audio) {
        if(!v.nextThunder) v.nextThunder=now+4000+mix(unsigned(now),n,3)%9000u;
        else if(now>=v.nextThunder) {
            const unsigned h=mix(unsigned(now),n,7);
            v.nextThunder=now+14000+h%26000u;
            const float gain=g.m_options.soundVolume*.01f;
            const int roll=gain>0.f?spellsound::load(*g.m_audio, spellsound::StormRoll):0;
            if(roll) g.m_audio->play(roll,gain*(.22f+float(h%20u)*.01f),float(int((h>>8)%81u)-40)*.01f,.72f+float((h>>16)%14u)*.01f,false);
        }
    }
}

// The spire on the skyline: past the edge of the drawn country a stand-in of the tower (a voxel model at a quarter of
// its size, scaled back up) is drawn nearer than it stands at its true angular size, hazed by its real distance.
void drawFar(GameController &g,const plasma::Matrix<float> &view)
{
    if(!g.m_player || g.m_drawPlayerOnly || !world(g.m_world) || !g.m_world.m_hasMarketWard || !g.m_cubeSprite) return;
    const auto &eye=g.m_cameraPosition;
    if(floorOfZone(int(eye[0])/BlocksPerZone,int(eye[1])/BlocksPerZone)) return;
    const Site s=site(g.m_world);
    if(!s.on) return;
    const float dx=float(Fixed(s.x)-eye[0]), dy=float(Fixed(s.y)-eye[1]);
    const float d=std::sqrt(dx*dx+dy*dy);
    constexpr float Sight=5200.f, Shown=1350.f;
    if(d>Sight || d<1.f) return;
    auto smooth=[](float t){ t=std::clamp(t,0.f,1.f); return t*t*(3.f-2.f*t); };
    // Inside the drawn country the tower's own blocks stand there.
    const float appear=smooth((d-g.m_loadedMeshRadius-30.f)/90.f)*smooth((Sight-d)/1500.f);
    if(appear<.01f) return;
    // Kept for the session (never destroyed at exit, after the device is gone); remade for another world.
    static Sprite *model=nullptr;
    static int modelSeed=INT_MIN;
    constexpr int Cells=26, Tall=Crown/4+2;
    if(!model || modelSeed!=g.m_world.m_generationSeed) {
        modelSeed=g.m_world.m_generationSeed;
        delete model;
        model=nullptr;
        auto *made=new Sprite(g.m_device,false);
        made->resize(Cells,Cells,Tall);
        for(int k=0;k<Tall;++k) for(int j=0;j<Cells;++j) for(int i=0;i<Cells;++i) {
            const int x=-52+4*i+2, y=-52+4*j+2;
            plasma::Vector<3,unsigned char> c(0,0,0);
            if(octagon(x,y)<=Apron+2) {
                int stone=0,trim=0;
                for(int h=4*k;h<4*k+4;++h) {
                    const Part part=towerPart(x,y,h,s.key,s.door);
                    if(part==Trim) ++trim; else if(part==Stone || part==Glow || part==Dark || part==Step || part==Fill) ++stone;
                }
                if(trim>=2) c=plasma::Vector<3,unsigned char>(118,104,156);
                else if(stone+trim>0) c=plasma::Vector<3,unsigned char>(172,170,184);
            }
            made->voxel(i,j,k)=c;
        }
        made->updateMesh();
        model=made;
    }
    const float k=d>Shown?Shown/d:1.f, scale=4.f*k;
    const float baseZ=float(eye[2])+(float(s.grade)-float(eye[2]))*k;
    plasma::Matrix<float> place;
    place.identity();
    place.translate(float(eye[0]+Fixed(dx*k-Cells*.5f*scale)+g.m_drawOriginX),float(eye[1]+Fixed(dy*k-Cells*.5f*scale)+g.m_drawOriginY),baseZ);
    place.scale(scale,scale,scale);
    // The haze of the real distance: a pale needle a few kilometres off, a faint one at the edge of sight.
    const float fogBefore=g.m_shader->fogReciprocal();
    const float haze=.42f+.42f*std::clamp(d/Sight,0.f,1.f);
    g.m_shader->setFogScale((std::min)(d,Shown)/haze);
    const float hour=float(g.m_world.m_time)/3600000.f;
    const float day=hour>=7.f && hour<=18.f?1.f:hour<5.f || hour>20.5f?.34f:hour<7.f?.34f+.66f*(hour-5.f)/2.f:.34f+.66f*(20.5f-hour)/2.5f;
    g.m_shader->setAlpha(.92f*appear);
    g.m_shader->setMaterialColor(plasma::Vector<4,float>(day,day,day*1.03f,1.f));
    g.m_shader->setMatrices(place,view,g.m_projectionMatrix);
    model->draw();
    g.m_shader->setAlpha(1.f);
    if(fogBefore>0.f) g.m_shader->setFogScale(1.f/fogBefore);
    else g.m_shader->setFogScale(g.m_loadedMeshRadius);
    g.m_shader->setMaterialColor(plasma::Vector<4,float>(1.f,1.f,1.f,1.f));
}
}

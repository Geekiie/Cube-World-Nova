std::string oreDesk(const TownPlan &p) {
    return "nova/ward-ore/v1/"+std::to_string(p.cx)+"_"+std::to_string(p.cy);
}
Point mineStep(const TownPlan &p,int base,int i) {
    if(i>=int(std::size(orework::flights)))return place(p,base,{16,28});
    const auto &step=orework::flights[i];
    return {Fixed(p.cx+step.x)+.5f,Fixed(p.cy+step.y)+.5f,Fixed(base+step.z+1)};
}
bool oreShiftHour(const World &w,const TownPlan &p) {
    // The dawn round, or (when no ore came up at dawn) an afternoon round.
    // The ledger still allows one cut per day, so the forge is never doubled.
    return w.m_livingGeography && p.compact &&
           ((w.m_time>=5*Hour && w.m_time<9*Hour) || (w.m_time>=13*Hour && w.m_time<16*Hour));
}
void showMineEvent(const World &w,const TownPlan &p,const char *event,const Creature &worker,const orework::Ledger &book) {
    static const wchar_t *prefix=_wgetenv(L"NOVA_FIELD_SURVEY");
    if(!prefix || !*prefix)return;
    static std::ofstream file{std::filesystem::path(std::wstring(prefix)+L".ore-shift.tsv"),std::ios::app};
    if(!file)return;
    if(file.tellp()==std::streampos(0))file<<"tick_ms\tday\tclock\ttown_x\ttown_y\tactor\tx\ty\tz\tevent\tiron\n";
    const auto &q=worker.m_entityData.position;
    file<<GetTickCount64()<<'\t'<<w.m_day<<'\t'<<w.m_time<<'\t'<<p.cx<<'\t'<<p.cy<<'\t'<<worker.m_id<<'\t'
        <<int(q[0])<<'\t'<<int(q[1])<<'\t'<<int(q[2])<<'\t'<<event<<'\t'<<book.iron<<'\n'<<std::flush;
}
Creature *fellowAt(World &w,const TownPlan &p,const Creature &c,WardRole role,float radius) {
    for(const auto &entry:w.m_creatures) {
        auto *other=entry.second;
        if(!other || other->m_entityData.hp<=0 || other->m_opponentId || wardRole(*other)!=role)continue;
        const auto &e=other->m_entityData;
        if(e.questZone[0]==p.cx && e.questZone[1]==p.cy && beside(c.m_entityData.position,e.position,radius))return other;
    }
    return nullptr;
}
void dressMineRack(World &w,const TownPlan &p,int base,int units,ServerUpdates &out) {
    const plasma::Vector<3,unsigned char> wood(113,76,49),iron(111,110,105),vein(154,134,100);
    for(int i=0;i<3;++i) {
        const WardPoint pile{69+i,52};
        paint(w,out,p,base,pile,1,BlockBuilding,wood);
        paint(w,out,p,base,pile,2,units>i*2?BlockBuilding:BlockAir,i==1?vein:iron);
        paint(w,out,p,base,pile,3,units>6+i*2?BlockBuilding:BlockAir,iron);
    }
}
bool Routine::mineCrew(Creature &c,World &w,ServerUpdates &out) {
    if(!w.m_livingGeography || !p.compact)return false;
    if(role==Smith && !mineLoaded && w.m_clock>=nextMineRead) {
        nextMineRead=w.m_clock+3000;
        mineLoaded=readOrder(w,oreDesk(p),mineBook);
        if(mineLoaded && mineBook.day>=0)dressMineRack(w,p,base,mineBook.iron,out);
    }
    if(role!=PitPorter && role!=Apprentice)return false;
    constexpr int last=int(std::size(orework::flights));
    const auto &pos=c.m_entityData.position;
    const bool below=int(pos[2])<base-2 && std::abs(int(pos[0])-p.cx)<=16 && std::abs(int(pos[1])-p.cy)<=16;
    const bool dawn=oreShiftHour(w,p);
    // A shift that ends while the apprentice is below ground still needs the actual return stairs.
    if(!dawn && !(role==Apprentice && (below || (onStairs && stairIndex<last)))) {
        onStairs=false;stairIndex=-1;return false;
    }
    if(w.m_clock>=nextMineRead || nextMineRead-w.m_clock>2000 || !mineLoaded) {
        nextMineRead=w.m_clock+1500;
        mineLoaded=readOrder(w,oreDesk(p),mineBook);
    }
    if(!mineLoaded)return false;
    const bool cutting=mineBook.stage==orework::BeforeCut ||
        (mineBook.stage==orework::AtTheForge && w.m_day>mineBook.day && mineBook.iron<=10);
    const bool needed=role==Apprentice?(cutting || mineBook.stage==orework::FromTheMine):
        (cutting || mineBook.stage==orework::FromTheMine || mineBook.stage==orework::InThePortersHands);
    if(!needed && !(role==Apprentice && (below || onStairs)))return false;
    auto &e=c.m_entityData;
    const bool loaded=(role==Apprentice && mineBook.stage==orework::FromTheMine) ||
                      (role==PitPorter && mineBook.stage==orework::InThePortersHands);
    e.questZone[2]=ResidentTag|role|((loaded?HasLoad:0)<<8);
    auto change=[&](int action) {
        orework::Ledger next;
        if(!w.m_database.writeAtomically([&]{
            if(!readOrder(w,oreDesk(p),next))return false;
            const bool moved=action==0?orework::cut(next,w.m_day):action==1?orework::pass(next):orework::deliver(next);
            return moved && writeOrder(w,oreDesk(p),next);
        }))return false;
        mineBook=next;showMineEvent(w,p,action==0?"cut-iron":action==1?"handed-to-porter":"iron-to-forge",c,next);
        workSound(out,c,action==0?SoundCraft:SoundMenuDropItem,.27f);return true;
    };
    if(role==PitPorter) {
        if(!dawn)return false;
        const bool toForge=mineBook.stage==orework::InThePortersHands;
        const bool arrived=approach(c,w,&out,toForge?WardPoint{76,43}:WardPoint{18,28});
        if(arrived && toForge && fellowAt(w,p,c,Smith,4) && change(2)) {
            puff(out,e.position+Point(0,0,1),{.57f,.47f,.38f,.6f});
            dressMineRack(w,p,base,mineBook.iron,out);
        }
        return true;
    }
    const bool descend=dawn && cutting;
    if(!onStairs) {
        if(!below && !approach(c,w,&out,{16,28}))return true;
        onStairs=true;stairIndex=below?0:last;
        if(below) {
            float distance=1e8f;
            for(int i=0;i<last;++i) {
                const auto delta=plasma::Vector<3,float>(pos-mineStep(p,base,i));
                const float d=delta.squaredLength();
                if(d<distance){distance=d;stairIndex=i;}
            }
        }
        c.clearPath();
    }
    Point next=mineStep(p,base,stairIndex);
    if(beside(pos,next,1.30f)) {
        if(stairIndex==0 && descend) {
            e.questZone[2]=ResidentTag|role|(AtWork<<8);
            mineSwing+=200;
            if(mineSwing>=2200) {
                mineSwing=0;
                if(change(0))puff(out,pos+Point(0,0,1),{.64f,.55f,.43f,.65f});
            }
            return true;
        }
        if(stairIndex==last && !descend) {
            if(loaded && dawn) {
                if(fellowAt(w,p,c,PitPorter,3.7f))change(1);
                return true;
            }
            onStairs=false;stairIndex=-1;return false;
        }
        stairIndex+=descend?-1:1;c.clearPath();next=mineStep(p,base,stairIndex);
    }
    WalkPathBehavior walk(1.f);walk.m_timer=0;walk.m_path.push_back(next);walk.Update(&c,&w,200,&out);
    return true;
}

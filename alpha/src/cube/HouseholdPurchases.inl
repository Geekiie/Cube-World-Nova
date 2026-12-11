// Written only when an opt-in acceptance run observes a completed, durable exchange.
void recordHouseOrder(const TownPlan &town,long long household,long long seller,const char *event,
                     int day,const orders::House &house,int beforeUnits=-1,int afterUnits=-1) {
    static const wchar_t *prefix=_wgetenv(L"NOVA_FIELD_SURVEY");
    if(!prefix || !*prefix)return;
    static std::ofstream file{std::filesystem::path(std::wstring(prefix)+L".ward-sales.tsv"),std::ios::app};
    if(!file)return;
    if(file.tellp()==std::streampos(0))
        file<<"tick_ms\ttown_x\ttown_y\thousehold\tseller\tevent\tday\tpurse\tvisits\tdelivered\tshelf\tstock_before\tstock_after\n";
    file<<GetTickCount64()<<'\t'<<town.cx<<'\t'<<town.cy<<'\t'<<household<<'\t'<<seller<<'\t'<<event<<'\t'<<day<<'\t'
        <<house.purse<<'\t'<<house.visits<<'\t'<<house.delivered<<'\t'<<house.shelf<<'\t'<<beforeUnits<<'\t'<<afterUnits<<'\n';
    file.flush();
}

class HomeOrder {
public:
    HomeOrder(const TownPlan &town,const WardHouse &home,int trade,int nameCode):town(town),trade(trade),code(nameCode) {
        const int x=wardX(town,{home.u,home.v}),y=wardY(town,{home.u,home.v});
        customerId=0x484f000000000000LL+(static_cast<long long>(x)<<24)+y;
    }
    bool buyer() const {return trade==Gardener || trade==Cooper;}
    // 2.2.9 (house-interiors): a home with rooms keeps its dining table where its layout put it.
    void tableAt(int x,int y) {tableX=x;tableY=y;}
    bool carrying() const {return ready && state.carrying();}
    bool done(int day) const {return ready && state.paidDay>=day;}
    bool prepared(int day) const{return ready && state.preparedDay==day;}
    bool stocked() const{return ready && state.shelf>0;}
    bool regularly() const{return ready && state.visits>1;}
    bool servedAt(int day) const{return ready && state.mealDay==day;}
    bool read(World &w) {
        if(!buyer())return false;
        if(!ready)ready=readOrder(w,customerKey(customerId),state);
        return ready;
    }
    void prepare(World &w,int day) {
        auto next=state;
        if(ready && packForWork(next,day) && writeOrder(w,customerKey(customerId),next))state=next;
    }
    bool transact(World &w,Creature &buyer,ServerUpdates &out,int day) {
        if(!ready || state.preparedDay!=day || done(day) || carrying())return false;
        const int role=trade==Cooper?Smith:Merchant;
        auto available=[&](Creature *a) {
            if(!a || wardRole(*a)!=role)return false;
            const auto &e=a->m_entityData;
            if(e.hp<=0 || e.questZone[0]!=town.cx || e.questZone[1]!=town.cy || a->m_opponentId ||
               !beside(e.position,buyer.m_entityData.position,3.75f))return false;
            const int actions=wardActions(*a);
            return (actions&AtWork) && (role!=Merchant || ((actions&HasStock) && !(actions&Sheltered)));
        };
        Creature *seller=knownSeller?w.creatureByID(knownSeller):nullptr;
        if(!available(seller)) {
            const unsigned now=unsigned(w.m_clock);
            if(sellerCheck && int(now-sellerCheck)<0)return false;
            seller=nullptr;knownSeller=0;sellerCheck=now+600+(unsigned(customerId)&127u);
            for(const auto &entry:w.m_creatures)if(available(entry.second)) {
                seller=entry.second;knownSeller=entry.first;break;
            }
        }
        if(!seller)return false;
        Zone *batch=role==Merchant?stockZone(w,town):nullptr;
        if(role==Merchant && (!batch || batch->m_market.place!=OnDisplay || batch->m_market.units<1))return false;
        const auto counter=counterKey(town.cx,town.cy,role);
        orders::Counter ledger;orders::House customer;
        orework::Ledger ore;bool usedOre=false;
        const int priorUnits=batch?batch->m_market.units:0;
        town_work::Measure transactionTime(town_work::Purchase,buyer.m_id);
        if(!w.m_database.writeAtomically([&]{
            if(role==Smith && w.m_livingGeography && town.compact && !readOrder(w,oreDesk(town),ore))return false;
            usedOre=role==Smith && ore.iron>0;
            if(!readOrder(w,customerKey(customerId),customer) || !readOrder(w,counter,ledger) ||
                !exchange(customer,ledger,code,role==Merchant?orders::Supper:CooperHoop,day,marketWatch(day,w.m_time),priorUnits,usedOre))
                return false;
            if(usedOre){--ore.iron;if(!writeOrder(w,oreDesk(town),ore))return false;}
            if(batch && !market_sale::store(w.m_database,batch->m_position[0],batch->m_position[1],
                    batch->m_market.delivery,priorUnits-1))return false;
            return writeOrder(w,customerKey(customerId),customer) && writeOrder(w,counter,ledger);
        }))return false;
        if(batch){batch->m_market.units=priorUnits-1;batch->m_modified=true;}
        if(usedOre) {
            showMineEvent(w,town,"hoop-from-mined-iron",buyer,ore);
            dressMineRack(w,town,int(std::round(float(seller->m_entityData.position[2])))-1,ore.iron,out);
        }
        state=customer;
        recordHouseOrder(town,customerId,seller->m_id,role==Merchant?"bought-supper":"bought-hoop",day,state,
                        batch?priorUnits:-1,batch?int(batch->m_market.units):-1);
        seller->m_entityData.questZone[2]=rememberedTag(code,ledger.repeated!=0)|(wardActions(*seller)<<8)|role;
        ServerUpdates::SoundPacket sound{};
        sound.sound=role==Smith?SoundCraft:SoundDropCoin;sound.volume=.35f;sound.pitch=role==Smith?.83f:1.08f;
        sound.position=plasma::Vector<3,float>(seller->m_entityData.position);out.sounds.push_back(sound);
        return true;
    }
    bool arrive(World &w,int day,bool dinner) {
        if(!ready)return false;
        auto next=state;
        const bool brought=bringHome(next);
        const auto delivered=next; // Record the table before anyone takes the first serving.
        const bool ate=dinner && trade==Gardener && serveSupper(next,day);
        if(!brought && !ate)return false;
        town_work::Measure storageTime(town_work::HouseStorage,customerId);
        if(!writeOrder(w,customerKey(customerId),next))return false;
        state=next;
        if(brought)recordHouseOrder(town,customerId,0,trade==Cooper?"repaired-cask":"laid-table",day,delivered);
        if(ate)recordHouseOrder(town,customerId,0,"ate-supper",day,state);
        return brought;
    }
    void dressHome(World &w,ServerUpdates &out,const WardHouse &house) {
        if(!ready || !state.delivered)return;
        const auto now=GetTickCount64();
        if(dressedShelf==state.shelf && now<nextTableCheck)return;
        nextTableCheck=now+3500;dressedShelf=state.shelf;
        const WardPoint p=houseSpot(house,{house.u+house.halfU-3,house.v+house.front});
        const int x=tableX!=INT_MIN?tableX:wardX(town,p),y=tableX!=INT_MIN?tableY:wardY(town,p);
        auto *zone=w.zone(x/256,y/256);if(!zone)return;
        const int mark=trade==Cooper?WorkshopBarrel:PantryDish;
        for(size_t i=0;i<zone->m_objects.size();++i) {
            auto &table=zone->m_objects[i];
            if(table.type!=StaticObjectTable || int(table.position[0])!=x || int(table.position[1])!=y ||
               (table.unused38 && table.unused38!=mark))continue;
            int wanted=state.shelf?mark:0;
            if(table.unused38!=wanted) {
                table.unused38=wanted;
                out.objects.emplace_back(plasma::Vector<3,int>(x/256,y/256,int(i)),table);
            }
            return;
        }
    }
private:
    TownPlan town;int trade,code;bool ready=false;orders::House state;long long customerId=0;
    long long knownSeller=0;unsigned sellerCheck=0;
    int dressedShelf=-1;ULONGLONG nextTableCheck=0;
    int tableX=INT_MIN,tableY=INT_MIN;
};

using orders::TakingOrder;
using orders::AtTheCounter;
using orders::CarryingGoods;
using orders::RegularBringingGoods;
using orders::Unpacked;
using orders::EatingSupper;
using orders::rememberedTag;
using orders::CooperHoop;
using orders::PantryDish;
using orders::WorkshopBarrel;
// 2.2.14 (freezes): the residents' routines read their ledgers from the world database on the host's
// frame, each every 1.5-3 s. While the zone thread saved a zone (or any write held the file) the read
// waited in SQLite's busy handler, up to 2 s on a slow disk: the "creature_behavior" freezes. The rows
// are kept in memory once read. Only writeOrder writes these keys; it forgets the key, so a write
// (committed or rolled back with its group) is read again from the file next time.
struct OrderMemory {
    const World *world=nullptr;std::string name;int seed=0;
    std::map<std::string,std::pair<bool,std::string>> rows;   // key -> (found, bytes)
};
inline OrderMemory &orderMemory(const World &w) {
    static OrderMemory m;
    if(m.world!=&w || m.seed!=w.getSeed() || m.name!=w.getName()) {
        m=OrderMemory{};m.world=&w;m.name=w.getName();m.seed=w.getSeed();
    }
    return m;
}
inline std::mutex &orderMemoryLock() {static std::mutex lock;return lock;}
template<class T> bool readOrder(World &w,const std::string &key,T &row) {
    bool found=false,known=false;std::string bytes;
    {
        std::lock_guard<std::mutex> hold(orderMemoryLock());
        auto &m=orderMemory(w);
        auto at=m.rows.find(key);
        if(at!=m.rows.end()){known=true;found=at->second.first;bytes=at->second.second;}
    }
    if(!known) {
        BytesIO raw;
        if(!w.m_database.readOptional(key,raw,found))return false;
        if(found)bytes.assign(raw.m_data.begin(),raw.m_data.end());
        std::lock_guard<std::mutex> hold(orderMemoryLock());
        auto &m=orderMemory(w);
        if(m.rows.size()>4096)m.rows.clear();
        m.rows[key]={found,bytes};
    }
    if(!found){row=T{};return true;}
    if(bytes.size()!=sizeof(T))return false;
    T value{};std::memcpy(&value,bytes.data(),sizeof(value));if(!value.sound())return false;row=value;return true;
}
template<class T> bool writeOrder(World &w,const std::string &key,const T &row) {
    {
        std::lock_guard<std::mutex> hold(orderMemoryLock());
        orderMemory(w).rows.erase(key);
    }
    return w.m_database.write(key,reinterpret_cast<const char*>(&row),sizeof(row));
}
std::string customerKey(long long id){return "nova/house-order/v1/"+std::to_string(id);}
std::string counterKey(int x,int y,int role) {
    return "nova/counter-custom/v1/"+std::to_string(x)+"_"+std::to_string(y)+"_"+std::to_string(role);
}
int lastSeller(World &w,const TownPlan &p,int role) {
    orders::Counter book;
    if(!readOrder(w,counterKey(p.cx,p.cy,role),book))return -1;
    return book.last<0?ResidentTag:rememberedTag(book.last,book.repeated!=0);
}
std::string buyerName(const World &w,int x,int y,int code) {
    if(regionalWard(w,x,y))return wardKinName(wardKinKey(w.m_generationSeed,x,y),unsigned(code));
    const char *given[]={"Eda","Oren","Tilda","Fen","Onno","Siv","Nyra","Jori","Asta","Rami","Bren","Leni"};
    const char *family[]={"Reed","Alder","Knott","Rill","Moss","Fenwick","Birch","Lark","Ash","Dale"};
    return code>=0 && code<120 ? std::string(given[code%12])+" "+family[code/12] : std::string();
}
const wchar_t *counterTalk(const World &w,const Creature &seller,int role,int flags) {
    const auto &tag=seller.m_entityData.questZone;
    if(!orders::remembers(tag[2]) || !(flags&AtWork))return nullptr;
    const auto name=buyerName(w,tag[0],tag[1],orders::lastCustomer(tag[2]));
    if(name.empty())return nullptr;
    thread_local std::wstring line;line.assign(name.begin(),name.end());
    if (role==Smith)line+=orders::regular(tag[2])?L" comes most mornings for cask hoops.":
                                          L" brought offcuts for my fire, for a new hoop.";
    else if(flags&HasStock)line+=orders::regular(tag[2])?L" comes for mushroom supper. Bring me one and I'll roast it.":
                                                L" took a skewer home. Bring me a mushroom to roast.";
    else line+=L" took the last skewer. The trays wait on the next cart.";
    return line.c_str();
}

// The successor's trail ends at the elder (2.2.5). Included by
// LivingLegacy.cpp inside cube::legacy, before tick().
//
// The inherited ribbon already carries the elder's unfinished route (spirit
// slots 28-30). It now also carries where the elder rests or settled (slots
// 24-27: phase, x, y, z), so the successor's guest can say, at the route's
// end, which way the trail goes on. A successor who reaches the elder's
// stone (or their retired seat) with the ribbon held finds the elder's
// keepsake there: a neck token bearing the elder's name, once per elder.
constexpr int GravePhase=24,GraveX=25,GraveY=26,GraveZ=27;
constexpr unsigned MementoMark=0x4d454d00u;
void markGrave(Item &ribbon,const Life &elder) {
    ribbon.spirits[GravePhase].level=elder.phase;
    ribbon.spirits[GraveX].level=elder.x;ribbon.spirits[GraveY].level=elder.y;ribbon.spirits[GraveZ].level=elder.z;
}
Item memento(const Life &elder,int index) {
    Item item;
    item.category=ItemCategoryNeck;item.id=0;item.material=ItemMaterialSilver;item.rarity=3;
    item.level=short((std::max)(1,elder.level));
    item.modifier=int(MementoMark|unsigned(index&255));
    for(int i=0;i<16 && elder.name[i];++i)item.spirits[i].material=static_cast<unsigned char>(elder.name[i]);
    return item;
}
void visitGrave(World &w,Creature &c,ServerUpdates &out) {
    const Item &held=c.m_entityData.equipment.special;
    if(!wollay::campTool(held,Ribbon) || !held.modifier || !w.m_database.isOpen())return;
    const int n=int(held.modifier)-1;
    if(n<0 || n>=int(w.m_legacy.lives.size()) || n==c.m_legacyIndex)return;
    const Life &elder=w.m_legacy.lives[n];
    if(!terminal(elder.phase))return;
    const auto &p=c.m_entityData.position;
    if(std::abs(int(p[0])-elder.x)>9 || std::abs(int(p[1])-elder.y)>9 || std::abs(int(p[2])-elder.z)>8)return;
    static const char hexDigits[]="0123456789abcdef";
    std::string key="nova/legacy/memento/";
    for(unsigned char b:c.m_legacySeal){key+=hexDigits[b>>4];key+=hexDigits[b&15];}
    key+="/"+std::to_string(n);
    BytesIO saved;bool found=false;
    if(!w.m_database.readOptional(key,saved,found) || found)return;
    if(!w.m_database.write(key,reinterpret_cast<const char*>(&w.m_day),sizeof(w.m_day)))return;
    std::set<Zone*> changed;
    const Pos at(Fixed(elder.x)+.5f,Fixed(elder.y)+.5f,Fixed(elder.z+1));
    w.dropReservedItem(memento(elder,n),at,0.f,1.f,&changed,&c);
    for(auto *z:changed){z->m_modified=true;out.items.emplace_back(*z);}
    cue(out,at,SoundMagic0256,.78f);
}

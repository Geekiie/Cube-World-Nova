namespace {
struct SurveyBook {int first=-1,last=-1,returned=-1;};
std::string surveyKey(const Road &r){return "nova/road-rubbing/1/"+std::to_string(r.identity);}
bool surveyBook(World &w,const Road &r,SurveyBook &s) {
    BytesIO row;bool found=false;
    if(!w.m_database.readOptional(surveyKey(r),row,found))return false;
    if(!found)return true;
    if(row.size()!=sizeof(s))return false;
    row.read(&s,sizeof(s));return s.first>=0 && s.last>=s.first && s.returned<=s.last && s.returned>=-1;
}
bool signSurvey(World &w,const Road &r,bool home) {
    SurveyBook s;if(!surveyBook(w,r,s))return false;
    if(home){if(s.last!=w.m_day)return false;if(s.returned==s.last)return true;s.returned=s.last;}
    else {if(s.last==w.m_day)return true;if(s.first<0)s.first=w.m_day;s.last=w.m_day;}
    return w.m_database.write(surveyKey(r),reinterpret_cast<const char*>(&s),sizeof(s));
}
int nature(World &w,Zone &z,const Point &where) {
    const int x=int(where[0]),y=int(where[1]),floor=int(where[2])-1;
    int rock=0,trees=0;bool water=false;
    for(int j=-24;j<=24;j+=3)for(int i=-24;i<=24;i+=3) {
        const int sx=x+i,sy=y+j;
        if(sx/256!=z.m_position[0] || sy/256!=z.m_position[1])continue;
        auto *field=w.getField(sx,sy,&z);if(!field)continue;
        const int top=field->getBaseZ()+field->size()-1;
        const auto block=w.getBlock(sx,sy,top,&z).blockType();
        trees+=block==BlockTree || block==BlockLeaves;
        rock+=block==BlockRock;
        if(top>=floor-12 && top<=floor+3 && (block==BlockWater || block==BlockWet ||
            (top<=0 && w.getBlock(sx,sy,0,&z).blockType()==BlockWater)))water=true;
    }
    return water?TollBeam:trees>4 && trees*2>rock?CharcoalHearth:HaulStone;
}
int witness(World &w,const Road &r,const Creature &p) {
    const auto token=traveler::hex(p.m_legacySeal.data());if(token.empty())return -1;
    const auto key=surveyKey(r)+"/reader/"+token;BytesIO raw;bool found=false;
    if(!w.m_database.readOptional(key,raw,found))return -1;
    int day=w.m_day;
    if(found){if(raw.size()!=sizeof(day))return -1;raw.read(&day,sizeof(day));return day>=0?day:-1;}
    return w.m_database.write(key,reinterpret_cast<const char*>(&day),sizeof(day))?day:-1;
}
const Fixture *remains(Zone &z,const Road &r) {
    for(const auto &site:z.m_countryPlaces)if(site.route==r.identity && relic(z.m_objects[site.index].unused38))return &site;
    return nullptr;
}
void readRelic(World &w,Zone &z,Creature &p,const Road &r,const Zone::Object &o,bool copy,ServerUpdates &out) {
    SurveyBook memory;if(!surveyBook(w,r,memory))return;
    ServerUpdates::ScarPassage e{};e.player=p.m_id;e.worldSeed=w.getSeed();e.reply=Rubbing;e.position=o.position;
    e.move=o.unused38;e.layer=copy?witness(w,r,p):-1;e.depth=memory.first;e.deepest=memory.returned;
    e.discoveries=r.salt;e.anchor=r.firstSeed;out.scarPassages.push_back(e);
}
}
std::wstring oldWords(int tag) {
    if(tag==TollBeam)return L"Two ferry rings. The lower groove is smooth where the old rope ran to the water.";
    if(tag==CharcoalHearth)return L"The stacked stone vents are black inside. Someone cut a firing tally into the oak.";
    return L"An iron staple sits below two parallel scores. Haulers let the stone sleds down on a rope here.";
}
std::wstring author(unsigned salt) {
    const auto first=personName(salt,Reader);return std::wstring(first.begin(),first.end());
}

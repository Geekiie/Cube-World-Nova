// Eight-by-eight ink cells mark the seen portions of each 256-block zone.
using ChartBits=unsigned long long;
constexpr ChartBits WholeChart=~ChartBits(0);
struct VistaMark { short height=0;unsigned char r=0,g=0,b=0,reserved=0; };
struct VistaSheet { ChartBits seen=0;std::array<VistaMark,64> cells{}; };
static_assert(sizeof(VistaMark)==6 && sizeof(VistaSheet)==392,"Personal chart sample layout");
struct ChartEntry { ChartBits ink=0; bool dirty=false; std::shared_ptr<VistaSheet> vista; };
static void encodeSheet(BytesIO &bytes,const ChartEntry &sheet) {
    bytes.write(&sheet.ink,sizeof(sheet.ink));
    if(sheet.vista && sheet.vista->seen)bytes.write(sheet.vista.get(),sizeof(VistaSheet));
}
struct ChartTrail {
    std::map<std::pair<int,int>,ChartEntry> sheets;
    bool firstOpen=true,retainEarlierTiles=false;
    bool reading=false;
    float mini=1.f,miniTarget=1.f,large=1.f,largeTarget=1.f;
    size_t horizonCursor=0;
    unsigned horizonAt=0,sweep=0,flushed=0;
    std::set<std::pair<int,int>> pending;
    // Sheets the main thread asked for that are not cached yet (key -> oldVisit). The map
    // thread reads them from the database (WorldMap::loadChartSheets), never the frame.
    std::map<std::pair<int,int>,bool> wanted;
    struct Fall {ChartBits mask;unsigned noted,start;bool shown;};
    std::map<std::pair<int,int>,std::vector<Fall>> falls;
    int lastX=-10000,lastY=-10000,lastZ=-10000;
};
static std::map<const WorldMap*,ChartTrail> trailOwners;
struct CroppedChart {
    ChartBits ink=0;
    Sprite *source=nullptr;
    std::unique_ptr<Sprite> drawing;
};
static std::map<ZoneTile*,CroppedChart> croppedCharts;
static std::mutex chartDrawMutex;
static void forgetShape(ZoneTile *tile) {
    std::lock_guard<std::mutex> hold(chartDrawMutex);
    croppedCharts.erase(tile);
}
static Sprite *visibleShape(IDirect3DDevice9 *device,ZoneTile *tile,ChartBits ink) {
    Sprite *source=tile->m_sprite;
    if(!source || !ink)return nullptr;
    if(ink==WholeChart)return source;
    std::lock_guard<std::mutex> hold(chartDrawMutex);
    auto &cached=croppedCharts[tile];
    if(cached.source==source && cached.ink==ink && cached.drawing)return cached.drawing.get();
    auto copy=std::make_unique<Sprite>(device,false);
    int sx=source->sizeX(),sy=source->sizeY(),sz=source->sizeZ();
    if(sx<=0 || sy<=0 || sz<=0)return nullptr;
    copy->resize(sx,sy,sz);
    for(int y=0;y<sy;++y)for(int x=0;x<sx;++x) {
        if(!(ink & (1ull<<((y*8/sy)*8+x*8/sx))))continue;
        for(int z=0;z<sz;++z)copy->voxel(x,y,z)=source->voxel(x,y,z);
    }
    copy->updateMesh();
    cached.ink=ink;cached.source=source;cached.drawing=std::move(copy);
    return cached.drawing.get();
}
static std::string chartSheetKey(int zx,int zy){
    return "footsteps/"+std::to_string(zx)+"_"+std::to_string(zy);
}
// The cached sheet, or null after queueing it for the map thread. Without a personal chart
// prefix nothing is read from the database, so the sheet is made at once as before.
static ChartEntry *readSheet(ChartTrail &trail,const PersonalMap &owner,Database &db,int zx,int zy,bool oldVisit);
static ChartEntry *cachedSheet(ChartTrail &trail,const PersonalMap &owner,Database &db,int zx,int zy,bool oldVisit) {
    auto it=trail.sheets.find({zx,zy});
    if(it!=trail.sheets.end())return &it->second;
    if(owner.prefix.empty())return readSheet(trail,owner,db,zx,zy,oldVisit);
    trail.wanted.emplace(std::make_pair(zx,zy),oldVisit);
    return nullptr;
}
static ChartEntry *readSheet(ChartTrail &trail,const PersonalMap &owner,Database &db,int zx,int zy,bool oldVisit) {
    const auto key=std::make_pair(zx,zy);
    auto it=trail.sheets.find(key);
    if(it!=trail.sheets.end())return &it->second;
    bool found=false;
    BytesIO data;
    if(!owner.prefix.empty() && (!db.readOptional(owner.prefix+chartSheetKey(zx,zy),data,found) ||
        (found && data.size()!=sizeof(ChartBits) && data.size()!=sizeof(ChartBits)+sizeof(VistaSheet))))return nullptr;
    ChartEntry fresh;
    if(found) {
        data.read(&fresh.ink,sizeof(fresh.ink));
        if(data.size()==sizeof(ChartBits)+sizeof(VistaSheet)) {
            fresh.vista=std::make_shared<VistaSheet>();data.read(fresh.vista.get(),sizeof(VistaSheet));
            fresh.vista->seen&=fresh.ink;
        }
    }
    else if(oldVisit && trail.retainEarlierTiles)fresh.ink=WholeChart;
    return &trail.sheets.emplace(key,fresh).first->second;
}

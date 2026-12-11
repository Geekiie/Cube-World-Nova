// These samples are from the surfaces submitted for the current exterior view.
// A coarse ridge prints its measured color and elevation on the personal map.
// The detailed zone model takes its place when the traveler eventually arrives.
using VistaSamples=std::map<std::pair<int,int>,VistaSheet>;
static bool submittedSample(World &w,const country_view::View &scene,int x,int y,VistaMark &mark) {
    if(x<0 || y<0 || x>=BlocksPerWorld || y>=BlocksPerWorld)return false;
    const int u=x&255,v=y&255;
    const auto found=scene.tiles.find({x/256,y/256});
    if(found==scene.tiles.end() || !scene.frame)return false;
    const auto &tile=found->second;
    if(tile.nativeFrame==scene.frame && (tile.nativeMask&(1ull<<((u/32)+(v/32)*8)))) {
        auto *field=w.getField(x,y);
        if(!field || !field->m_size)return false;
        const auto column=country_view::readField(*field);
        mark={short(column.top),column.red,column.green,column.blue,0};
        return true;
    }
    if(tile.coverFrame==scene.frame && tile.drawnSurface) {
        const auto &col=tile.drawnSurface->columns[(u/8)+(v/8)*country_view::samples];
        mark={short(col.top),col.red,col.green,col.blue,0};return true;
    }
    if(tile.groundFrame!=scene.frame)return false;
    const int step=tile.refined?32:128,side=256/step+1;
    const int i=u/step+(v/step)*side;
    const float tx=float(u%step)/step,ty=float(v%step)/step;
    const int diagonal=i+side+1,third=tx>=ty?i+1:i+side;
    const float d=(std::min)(tx,ty),b=std::abs(tx-ty),a=1.f-b-d;
    auto height=[&](int k){return tile.refined?tile.heights[k]:tile.roughHeights[k];};
    auto color=[&](int k,int c){return tile.refined?tile.paints[k][c]:tile.roughPaints[k][c];};
    auto channel=[&](int c){return static_cast<unsigned char>(std::lround(a*color(i,c)+b*color(third,c)+d*color(diagonal,c)));};
    mark={short(std::lround(a*height(i)+b*height(third)+d*height(diagonal))),channel(0),channel(1),channel(2),0};
    return true;
}

static void traceDrawnCountry(World &w,const country_view::View &scene,const plasma::Vector<3,Fixed> &eye,
    float reach,unsigned turn,VistaSamples &visible) {
    // Traverse a set of straight sightlines from near to far. A higher ridge,
    // a roof or the crown of a tree hides all lower angles farther along it.
    // Unknown gaps terminate the line; no new terrain is generated to fill the chart.
    const int x=int(eye[0]),y=int(eye[1]);const float z=float(eye[2]);
    for(unsigned i=0;i<12;++i) {
        const unsigned spoke=((turn*12u+i)*97u)%512u;
        const float angle=spoke*.0122718463f,dx=std::cos(angle),dy=std::sin(angle);
        float horizon=-1.e6f;
        for(float dist=4.f;dist<=reach;dist+=dist<100.f?4.f:dist<420.f?8.f:16.f) {
            const int tx=x+int(std::lround(dx*dist)),ty=y+int(std::lround(dy*dist));
            VistaMark mark{};
            if(!submittedSample(w,scene,tx,ty,mark))break;
            const float slope=(mark.height-z)/dist;
            if(slope+.65f/dist>=horizon) {
                auto &sheet=visible[{tx/256,ty/256}];const int cell=(tx%256)/32+(ty%256)/32*8;
                const ChartBits bit=1ull<<cell;
                if(!(sheet.seen&bit) || mark.height>sheet.cells[cell].height)sheet.cells[cell]=mark;
                sheet.seen|=bit;
            }
            horizon=(std::max)(horizon,slope);
        }
    }
}

struct PaintedVista {
    ChartBits mask=0;
    int base=0,step=1;
    std::unique_ptr<Sprite> sprite;
};
static PaintedVista *vistaSprite(WorldMap &map,int zx,int zy,const VistaSheet &sheet,ChartBits ink) {
    const ChartBits mask=ink&sheet.seen;
    if(!mask)return nullptr;
    auto &cache=blueBoards[&map].land;
    const auto key=std::make_pair(zx,zy);
    if(cache.size()>=160 && !cache.count(key))cache.clear();
    auto &ptr=cache[key];
    if(!ptr)ptr=std::make_unique<PaintedVista>();
    auto &brush=*ptr;
    if(brush.sprite && brush.mask==mask)return &brush;
    int low=32767,high=-32768;
    for(int i=0;i<64;++i)if(mask&(1ull<<i)) {
        low=(std::min)(low,int(sheet.cells[i].height));high=(std::max)(high,int(sheet.cells[i].height));
    }
    brush.mask=mask;brush.base=low-8;brush.step=(std::max)(8,(high-low+8+46)/47);
    const int levels=(high-brush.base)/brush.step+1;
    brush.sprite=std::make_unique<Sprite>(map.m_device,false);auto &s=*brush.sprite;s.resize(8,8,levels);
    for(int i=0;i<64;++i)if(mask&(1ull<<i)) {
        const auto m=sheet.cells[i];const int top=(m.height-brush.base)/brush.step;
        for(int j=0;j<=top;++j)s.voxel(i%8,i/8,j)={m.r,m.g,m.b};
    }
    s.updateMesh();return &brush;
}

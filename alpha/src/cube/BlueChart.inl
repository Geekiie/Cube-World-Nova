struct PaintedVista;
struct BlueBoard {
    std::map<std::pair<int,int>,std::unique_ptr<PaintedVista>> land;
};
static std::map<const WorldMap*,BlueBoard> blueBoards;
static const std::vector<std::pair<int,int>>& horizonOffsets() {
    static const auto cells=[] {
        std::vector<std::pair<int,int>> list;
        for(int y=-17;y<=17;++y)for(int x=-17;x<=17;++x)
            if(x*x+y*y<=17*17)list.emplace_back(x,y);
        std::sort(list.begin(),list.end(),[](auto a,auto b) {
            const int da=a.first*a.first+a.second*a.second,db=b.first*b.first+b.second*b.second;
            return da==db?a<b:da<db;
        });
        return list;
    }();
    return cells;
}

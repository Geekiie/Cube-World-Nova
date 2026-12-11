// Local street coordinates. The carriageway gates, basins, central tower and
// settled house addresses stay fixed. Secondary streets wind between them.
inline int streetBay(int u,int spacing)
{
    return u<0 ? -1-((-1-u)/spacing) : u/spacing;
}
inline int houseRowCenter(const TownPlan &p,int u,int rowV)
{
    if(!p.houseLanes || !rowV || magnitude(rowV)>p.spacing*2)return rowV;
    const int bay=streetBay(u,p.spacing),run=u-bay*p.spacing;
    const int clear=(run<p.spacing-run?run:p.spacing-run)-10;
    if(clear<=0 || magnitude(u)>p.extent-9)return rowV;
    const unsigned h=landHash(p.key^0x87c1u,bay,rowV/p.spacing);
    const int summit=p.spacing/3+int((h>>8)%(p.spacing/3));
    const int arch=run<summit ? (run-10)*100/(summit-10) :
        (p.spacing-10-run)*100/(p.spacing-10-summit);
    int ease=arch*arch*(300-2*arch)/10000;
    int amplitude=3+int((h>>11)%5);
    if(p.size==TradingVillage && ((bay+rowV/p.spacing)&1))amplitude=2;
    int gate=(p.extent-9-magnitude(u))/2;
    if(amplitude>gate)amplitude=gate;
    return rowV+(h&1?1:-1)*(amplitude*ease+50)/100;
}

// A yard lane rejoins the two bordering avenues. Its curved branches leave
// room for the roof eaves of both rows and never enter either civic quarter.
struct YardLane {
    bool open=false;
    int bay=0,row=0,span=0;
    unsigned grain=0;
    int center(int u,bool fork=false) const {
        const int run=u-bay*span,mid=span/2;
        int bend=(span-62)/2;
        if(bend>8)bend=8;
        if(bend<2)bend=2;
        const int split=span/4+int((grain>>8)%7);
        const int end=span-split;
        const int nearEnd=run<span-run?run:span-run;
        int rise=nearEnd>mid?mid:nearEnd;
        if(rise<0)rise=0;
        int shape=int((grain>>16)%3);
        int offset;
        if(shape==0)offset=bend*rise/mid;
        else if(shape==1)offset=(run<mid?1:-1)*bend*(nearEnd<mid-nearEnd?nearEnd:mid-nearEnd)*2/mid;
        else offset=bend*(rise<split?rise:split)/split;
        if(fork && run>split && run<end) {
            const int waist=(run-split<end-run)?run-split:end-run;
            offset-=2*bend*waist/(mid-split);
        }
        if(offset < -bend)offset=-bend;
        if(offset > bend)offset=bend;
        return row*span+mid+((grain&1)?offset:-offset);
    }
    bool divided() const { return ((grain>>4)%3)==0; }
    int distance(int u,int v) const {
        int d=magnitude(v-center(u));
        if(divided()) {int other=magnitude(v-center(u,true));if(other<d)d=other;}
        return d;
    }
};
inline YardLane householdLane(const TownPlan &p,int u,int row)
{
    YardLane lane;
    if(!p.houseLanes)return lane;
    const int s=p.spacing,bay=streetBay(u,s);
    const int left=bay*s,right=left+s,mid=row*s+s/2;
    const int limit=p.extent-(magnitude(mid)+10>p.extent*2/3?32:0);
    if(magnitude(mid)+12>=p.extent || left < -limit+4 || right > limit-4)return lane;
    if(row==-1 && !openMarketTown(p.size))return lane; // shipping canal and basins
    if(row==0 && ((right>0 && left<=111) || bay==-1))return lane; // inn quarter and garden
    if(p.size==Capital && row==0 && left<0 && right>=-67)return lane;
    if(startingCapital(p) && left<=65 && right>=29 &&
       magnitude(mid-(-p.extent+62))<=25)return lane;
    const unsigned h=landHash(p.key^0x38518u,bay,row);
    // An open hamlet has working footpaths in its two lower fields. Trade
    // towns keep more through routes; fortified outer wards interleave closes.
    const bool active=p.size==Village || p.size==TradingVillage || h%5!=0;
    return {active,bay,row,s,h};
}

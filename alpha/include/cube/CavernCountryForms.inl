// Sections through the walk from the arrival gallery to the den. Sizes in native blocks.
// Each section has an open traveling shelf, a closing headwall, and occasional side basins.
enum SectionShape {Grove,Grotto,Fen,Strata,Ravine,Delta,Terrace,Shoal,Earthwork,Hive,Playa,
                   RootBank,Geode,Crypt,LavaTube,Icefield,Reef,Dune,Karst,Caldera,Archive};
struct CountrySection {int look;SectionShape shape;int throat,bay,reach,wander;};
inline const CountrySection &countrySection(int look) {
    static constexpr CountrySection sections[]={
        {0,Grove,32,66,5,64},{4,Grotto,18,37,6,49},{8,Fen,23,54,5,85},{9,Grove,38,76,4,73},
        {10,Strata,31,48,4,62},{11,Ravine,19,46,5,76},{12,Delta,37,58,5,81},{13,Terrace,27,63,5,67},
        {17,Earthwork,30,66,4,56},{18,Shoal,38,79,4,84},{24,Earthwork,21,48,6,80},{25,Karst,23,52,4,72},
        {26,Hive,23,43,7,65},{27,Playa,41,68,4,63},{28,Delta,28,65,5,91},{33,RootBank,21,58,6,78},
        {34,Geode,25,74,4,58},{35,Crypt,22,52,5,71},{44,LavaTube,19,58,6,63},{45,Icefield,29,63,5,75},
        {47,Reef,34,61,5,66},{49,Grotto,24,75,5,89},{52,Earthwork,18,55,6,60},{53,Dune,33,60,5,86},
        {64,Reef,22,59,6,82},{65,Fen,35,72,4,70},{67,Strata,26,66,6,63},{68,Karst,17,50,7,81},
        {71,RootBank,18,52,6,66},{72,Ravine,24,56,5,92},{76,Geode,24,82,4,72},{77,Caldera,32,73,6,74},
        {78,Crypt,23,55,5,51},{81,Strata,22,61,6,75},{85,Terrace,27,68,4,63},{87,Archive,21,50,7,60},
        {95,Icefield,23,57,5,87},{96,Reef,28,77,6,71},{98,Caldera,33,74,4,90},{99,RootBank,34,79,5,65}
    };
    for(const auto &s:sections)if(s.look==look)return s;
    return sections[0];
}
inline float countrySpine(const Grid &g,const CountrySection &s,float progress) {
    const float t=std::clamp(progress,0.f,1.f),fade=std::sin(t*3.141593f);
    const unsigned h=hash(g.seed,s.look,33);
    const float frequency=(s.reach+.5f)*3.141593f;
    return ((g.top || g.linked)?0.f:-49.f)*(1.f-t)+g.lairX*t+(h&1?1.f:-1.f)*g.wide*(s.wander*.01f)*
        std::min(1.f,fade*3.1f)*std::sin(t*frequency+float((h>>5)%25)*.02f);
}
inline float countryBay(const CountrySection &s,float t) {
    const float wave=.5f-.5f*std::cos((t*s.reach+.2f)*6.283185f);
    return s.throat+(s.bay-s.throat)*wave;
}
// Continuous low frequencies and half-rounded ridges are measured from the traveling valley.
// Separate side basins approach it through a narrow saddle, leaving a readable forward opening.
inline float sectionRelief(const CountrySection &s,float side,float along,float offset,float bend) {
    const float shelf=ease((side-7.f)/45.f),wave=.5f+.5f*std::sin(along*.045f+offset*.036f);
    const float rise=ease((side-15.f)/62.f);
    switch(s.shape){
    case Grove:return 9.f*shelf+6.f*wave*rise;
    case Grotto:return 9.f*rise*wave-4.f*ease(1.f-side/25.f);
    case Fen:return 3.f*shelf-5.f*(1.f-ease(std::fabs(offset-bend*14.f)/19.f));
    case Strata:return 5.f*(ease((side-16.f)/13.f)+ease((side-44.f)/16.f))+2.f*wave;
    case Ravine:return 18.f*rise+5.f*ease((side-55.f)/20.f);
    case Delta:return -4.f*(1.f-ease(std::fabs(side-15.f-8.f*bend)/17.f))+4.f*rise;
    case Terrace:return 6.f*(ease((side-14.f)/12.f)+ease((side-42.f)/15.f));
    case Shoal:return 3.f*wave-5.f*ease((side-25.f)/30.f);
    case Earthwork:return 7.f*ease((side-23.f)/9.f)+5.f*rise*wave;
    case Hive:return 9.f*wave*rise+5.f*ease((side-25.f)/13.f);
    case Playa:return 3.f*rise+2.f*wave*wave;
    case RootBank:return 13.f*rise+5.f*wave*ease((side-18.f)/14.f);
    case Geode:return 13.f*rise*(.4f+wave)-4.f*(1.f-ease(side/22.f));
    case Crypt:return 7.f*ease((side-18.f)/7.f)+4.f*ease((side-47.f)/10.f);
    case LavaTube:return 11.f*rise+4.f*wave*wave;
    case Icefield:return 7.f*rise*wave+6.f*ease((side-29.f)/19.f);
    case Reef:return 7.f*rise-3.f*(1.f-ease(std::fabs(side-23.f-10.f*bend)/12.f));
    case Dune:return 14.f*wave*wave*rise;
    case Karst:return 17.f*rise*(.55f+wave*.6f);
    case Caldera:return 13.f*ease((side-20.f)/19.f)*(1.f-ease((side-70.f)/29.f));
    case Archive:return 5.f*(ease((side-15.f)/8.f)+ease((side-35.f)/9.f)+ease((side-59.f)/11.f));
    }
    return 0.f;
}
// A blocked cell is the untouched rock shell, solid for the full stratum. Before putting
// any landmarks down, bring the vault and the talus together along a curved contact.
// Surveyed door sleeves and tower treads keep their authored clearances; their outside
// face also has a low, sloping rock shoulder.
inline void settleCountry(Grid &g,const std::vector<float> &secret,const std::vector<float> &valley) {
    const int w=g.w,n=int(g.cells.size());
    std::vector<float> stoneDistance(n,1e5f);
    for(int i=0;i<n;++i)if(!(g.cells[i].flags&Open))stoneDistance[i]=0.f;
    chamfer(stoneDistance,w,g.h);
    std::vector<int> grade(n);
    for(int i=0;i<n;++i)grade[i]=g.cells[i].ground;
    for(int i=w+1;i<n-w-1;++i){
        auto &c=g.cells[i];if(!(c.flags&Open) || (c.flags&Kept) || secret[i]<6.f)continue;
        const int x=g.x0+i%w,y=g.y0+i/w;
        const int along=grand_stair::along(g.north,y);
        if(g.top && (grand_stair::underTower(x,along) || grand_stair::lane(x,along)))continue;
        if(g.linked && (c.flags&Pad) && (c.more&Street))continue;   // patch 712: a linked floor's stairs and halls
        const float d=stoneDistance[i];
        if(d<21.f && !(c.flags&Lair)){
            const float tooth=vnoise(g.seed^0x1359u,x/21.f,y/21.f);
            // Patch 701 (the player: "so many cramped spots with low ceilings"): the vault meets a wall two blocks higher.
            const int cap=int(std::lround(9.f+d*(.80f+.55f*(1.f+tooth))+.024f*d*d));
            c.roof=static_cast<signed char>(std::min(int(c.roof),std::max<int>(c.ground,c.water)+cap));
        }
    }
    // Average only dry walkable ground within the same natural surface. A primary road
    // must keep its approach to a fixture; a nearby jagged cell is free to relax into it.
    for(int pass=0;pass<2;++pass) {
        for(int i=2*w+2;i<n-2*w-2;++i) {
            auto &c=g.cells[i];const int x=i%w;
            if(x<2 || x>=w-2 || !g.landCover[i] || (c.flags&(Kept|Wet|Lair)) || (c.more&(Town|Camp|Ferry)) ||
               c.under!=-128 || secret[i]<9.f || !(c.flags&Open) || g.landCover[i]>=5)continue;
            int sum=0,weight=0;
            for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx){
                const int j=i+dy*w+dx;const auto &b=g.cells[j];
                if(!(b.flags&Open) || b.under!=-128 || (b.flags&Wet) || secret[j]<7.f)continue;
                const int k=(3-std::abs(dx))*(3-std::abs(dy));
                sum+=std::clamp(grade[j]-grade[i],-8,8)*k;weight+=k;
            }
            if(weight>0){
                const int change=int(std::round(float(sum)/weight));
                c.ground=static_cast<signed char>(std::clamp(grade[i]+change,-120,int(c.roof)-6));
            }
        }
        for(int i=0;i<n;++i)grade[i]=g.cells[i].ground;
    }
    // Project narrow dry spikes back onto the hillside. One-block risers cross the walking
    // country. Rocky outer bluffs still get two-block ledges and actual decks retain their drop.
    std::vector<unsigned char> slope(n,0);
    for(int i=w+1;i<n-w-1;++i){
        const auto &c=g.cells[i];
        if(!(c.flags&Open) || (c.flags&(Kept|Wet|Lair)) || (c.more&(Town|Camp|Haven|Ferry)) ||
           c.under!=-128 || !g.landCover[i] || g.landCover[i]>=5 || secret[i]<8.f)continue;
        slope[i]=g.landCover[i]==4 && valley[i]>34.f && !g.lanes[i]?2:1;
    }
    for(int pass=0;pass<2;++pass)for(int direction:{1,-1}){
        const int end=direction==1?n-w-1:w;
        for(int i=direction==1?w+1:n-w-2;i!=end;i+=direction){
            if(!slope[i])continue;
            int level=grade[i],bank=-128;
            for(int d:{-1,1,-w,w}){
                const auto &b=g.cells[i+d];if(!(b.flags&Open) || b.under!=-128 || secret[i+d]<6.f)continue;
                if(b.flags&Wet)bank=std::max(bank,int(b.water));
                else level=std::min(level,grade[i+d]+slope[i]);
            }
            grade[i]=std::min(grade[i],std::max(level,bank));
        }
    }
    for(int i=0;i<n;++i)if(slope[i])g.cells[i].ground=static_cast<signed char>(grade[i]);
}
// A low roof beside a tall room is also a rock face. Fit the final vaults to the full
// neighboring surface, including legacy fixtures and the seam/arena survey's last repairs.
inline void finishCountryVault(Grid &g) {
    if(g.landCover.empty())return;
    const int w=g.w,n=int(g.cells.size());
    std::vector<int> cap(n,200);
    for(int i=w+1;i<n-w-1;++i){
        const auto &c=g.cells[i];if(!(c.flags&Open))continue;
        cap[i]=c.roof;
        const int foot=std::max<int>(c.ground,c.water);
        for(int d:{-w,w,-1,1})if(!(g.cells[i+d].flags&Open))cap[i]=std::min(cap[i],foot+11);
    }
    for(int direction:{1,-1})for(int j=1;j<g.h-1;++j)for(int k=1;k<w-1;++k){
        const int i=direction==1?j*w+k:(g.h-1-j)*w+(w-1-k);
        if(!(g.cells[i].flags&Open))continue;
        cap[i]=std::min({cap[i],cap[i-direction]+2,cap[i-w*direction]+2,cap[i-direction*(w+1)]+3});
    }
    for(int i=0;i<n;++i){
        auto &c=g.cells[i];if(!(c.flags&Open) || (g.art[i]&(ArtLow|ArtSeal|ArtHidden)))continue;
        const int x=g.x0+i%w,y=g.y0+i/w;
        if(g.top && grand_stair::lane(x,grand_stair::along(g.north,y)))continue;
        if(g.linked && (c.flags&Pad) && (c.more&Street))continue;   // patch 712
        const int foot=std::max<int>(c.ground,c.water),minimum=c.flags&Lair?16:(c.more&Town)?12:10;
        c.roof=static_cast<signed char>(std::min<int>(c.roof,std::max(cap[i],foot+minimum)));
    }
}

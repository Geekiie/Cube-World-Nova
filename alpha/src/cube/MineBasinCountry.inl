// Beyond the town workings, each excavated face belongs to the local bed.
// Treads, the keeper's fighting ground and water passages remain unobstructed.
void outerWorking(Field &field,int bed,const caverns::Plan &p,const mine_country::Country &land,
                  const mine_country::Ground &cut,const caverns::Column &c,int x,int y,int floor) {
    using namespace mine_country;
    const auto &g=galleries[p.theme];
    const unsigned grain=caverns::hash(p.seed,x/3,y/3);
    const int depth=land.depthY(y);
    const int seams=std::abs((2*x+depth+int(p.seed&31)+768)%29-14);
    Color ground=cut.region==HighWork?g.vein:g.ground;
    if(cut.region==Watercourse && (c.water>c.ground || seams<3))
        ground=p.theme==4?Color(105,76,64):Color(93,116,123);
    if(cut.region==Den)ground=seams<3?g.vein:g.wall;
    if(cut.road && (x+depth+290)%8<=1)ground=g.wall;
    const int court=deep_work::which(floor,p.theme);
    const auto &lair=land.nodes[9].p;
    const int localDenX=x-lair.x,localDenY=depth-lair.y;
    if(cut.region==Den && court>=0 && deep_work::emblem(court,localDenX,localDenY+11))
        ground=g.glow;
    // The keeper's spoor: trampled, darkened ground and scattered leavings
    // thicken over the last two chambers before its lair.
    const int lairRange=std::max(std::abs(x-lair.x),std::abs(depth-lair.y));
    const unsigned spoor=caverns::hash(p.seed^0x5b0e1u,x,y);
    const bool trail=!cut.road && cut.region!=Den && lairRange>=15 && lairRange<=44 && c.water<=c.ground;
    if(trail && lairRange<=34 && (spoor&7)==0)
        for(int i=0;i<3;++i)ground[i]=static_cast<unsigned char>(ground[i]*3/5);
    put(field,bed+c.ground,stone(variation(ground,grain,8),cut.road?BlockRoad:BlockRock));
    int wick=-1,marks=99;
    for(int i=2;i<=10;++i){
        const auto lamp=mine_country::wick(land,i);
        const int k=std::abs(x-lamp.x)+std::abs(y-lamp.y);
        if(k<marks){marks=k;wick=i;}
    }
    const int center=std::max(std::abs(x-lair.x),std::abs(depth-lair.y));
    const bool furniture=!cut.road && marks>2 && (cut.region!=Den || center>14);
    const int localX=((x+560)%17)-8,localY=((depth+510)%19)-9;
    // Fungal floors: most lattice cells grow one level-capped giant on the
    // ground at its own stalk, so the caps read as a forest past each bend.
    int capTop=-99,capRadius=0;bool lantern=false;
    if(p.theme==4) {
        const unsigned kind=caverns::hash(p.seed^0x4ca9u,(x+560)/17,(depth+510)/19);
        if(kind%3) {
            const auto mid=mine_country::column(land,x-localX,land.worldY(depth-localY));
            if(mid.region!=None && !mid.road && mid.region!=Den) {
                capTop=mid.ground+7+int((kind>>3)%5);capRadius=3+int((kind>>7)%3);lantern=(kind>>10)%3==0;
                if(capTop+3>=mid.roof)capTop=-99;
            }
        }
    }
    for(int h=c.ground+1;h<c.roof;++h){
        const int k=h-c.ground;
        auto material=h<=c.water?water():air();
        if(furniture){
            switch(p.theme){
            case 0: { // Faceted fingers formed on the two high mineral benches.
                const int width=std::abs(localX)+std::abs(localY);
                if(width<=2 && k<=6-width*2+(int(grain&3)))material=stone(variation(k>4?g.glow:g.vein,grain,6),k>5?13:BlockRock);
                break;}
            case 1: // A gantry above the spent rack and its toothed drum.
                if(std::abs(localY)==5 && localX==0 && k<=8)material=stone(k==4?g.vein:Color(107,83,60),BlockBuilding);
                if(localX==0 && std::abs(localY)<=5 && k==8)material=stone(g.vein,BlockBuilding);
                break;
            case 2: // Waterworn pillars and reed clumps below the shore.
                if(std::abs(localX)+std::abs(localY)<3 && k<=4-std::abs(localX))material=stone({107,135,134});
                if(localX==3 && std::abs(localY)<2 && k<=3)material=stone({102,145,111},BlockBuilding);
                break;
            case 3: { // Pale-root trunks and broad russet cap clusters.
                const int reach=std::max(std::abs(localX),std::abs(localY));
                if(reach==0 && k<6)material=stone({143,125,105},BlockBuilding);
                if(reach<=3 && k==6-(reach>1))material=stone(variation({168,104,91},grain,9),BlockBuilding);
                break;}
            case 4: // Worked clinker with isolated, truly local furnace light.
                if(capTop>-99) {
                    if(localX*localX+localY*localY<=1 && h<capTop)material=stone(variation({199,187,162},grain,5),BlockBuilding);
                    break;
                }
                if(std::abs(localX)<=2 && std::abs(localY)<=2 && k<=6-std::abs(localX)-std::abs(localY))
                    material=stone(k==4 && !localX?g.glow:Color(116,80,71),k==4 && !localX?13:BlockRock);
                break;
            case 5: // Housed fragments of sealed ledgers against the margins.
                if(std::abs(localY)==1 && std::abs(localX)<=3 && (k==2 || k==5))material=stone({108,79,62},BlockBuilding);
                if(std::abs(localY)<=1 && std::abs(localX)==3 && k<=5)material=stone(g.wall,BlockRock);
                break;
            }
        }
        if(capTop>-99 && cut.region!=Den && h<c.roof && h>c.ground+3) {
            const int r2=localX*localX+localY*localY,R=capRadius;
            const int dome=(R*R-r2)*3/(R*R),bottom=capTop-(r2>=(R-1)*(R-1)?1:0);
            if(r2<=R*R && h>=bottom && h<=capTop+dome) {
                const bool gill=h==capTop && r2>=4 && r2<(R-1)*(R-1);
                if(gill)material=lantern?stone(g.glow,13):stone({229,205,146},BlockBuilding);
                else material=stone(variation(lantern?Color(106,90,152):Color(164,72,61),grain,6),BlockBuilding);
            }
        }
        if(trail && marks>2 && (spoor>>4)%unsigned(9+lairRange/2)==0 && (k==1 || (k==2 && (spoor&1)))) {
            constexpr unsigned char leavings[ThemeCount][3]={{150,142,196},{126,104,72},{196,190,170},
                {98,76,60},{52,41,38},{214,206,184}};
            const auto &l=leavings[p.theme];
            material=stone(variation(Color(l[0],l[1],l[2]),spoor,6),BlockBuilding);
        }
        if(marks==0 && wick>=0 && k<=4)material=k==4?stone(g.glow,13):stone(k==3?g.vein:g.wall,BlockBuilding);
        if(marks==1 && k==1)material=stone(g.vein);
        // A pair of surveyors' refuges flanks the two country work lights.
        // The battered red pack and rolled linen face the path, two blocks off the lamp.
        if(wick==4 || wick==5) {
            const auto lamp=mine_country::wick(land,wick);
            const int inward=wick==4?1:-1, u=(x-lamp.x)*inward, v=y-lamp.y;
            if(k==1 && u>=2 && u<=4 && v==1)
                material=stone(u==4?Color(185,177,139):u==3?Color(98,72,58):wick==4?Color(144,75,62):Color(72,105,137),BlockBuilding);
            if(k==2 && u==2 && v==1)material=stone({183,156,112},BlockBuilding);
        }
        if(cut.region==Den && court>=0 && localDenY==11 && std::abs(localDenX)<=3 && h>=c.roof-8){
            const auto &t=deep_work::courts[court].light;
            if(deep_work::emblem(court,localDenX,h-(c.roof-8)))material=stone({t[0],t[1],t[2]},13);
            else if(std::abs(localDenX)==3)material=stone(g.vein,BlockBuilding);
        }
        if(material.blockType()==BlockAir)material.color[0]=static_cast<unsigned char>(
            std::clamp(113+std::max(0,104-marks*7-std::abs(k-4)*8),107,217));
        put(field,bed+h,material);
    }
    put(field,bed+c.roof,stone(variation(g.wall,grain,7)));
}

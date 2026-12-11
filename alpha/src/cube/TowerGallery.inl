// Standing on the shaft's south lip, the bridge ahead reaches the opposite
// street. Following the worn edge to the right reaches the first tread.
void streetGallery(Field &field,int grade,int x,int y) {
    if(std::abs(x)>12 || std::abs(y)>9)return;
    const bool across=x>=-6 && x<=-1;
    const bool sideStreet=y>=0 && y<=5;
    const bool bridge=(across && std::abs(y)<=8) || sideStreet;
    if(bridge) {
        const bool plank=across && !sideStreet?((y+9)%3)==0:((x+12)%3)==0;
        put(field,grade,stone(plank?Color(151,122,91):Color(165,137,100),BlockRoad));
        if(x==-6 || x==-1 || y==0 || y==5)
            put(field,grade-1,stone({109,82,60},BlockBuilding));
    }
    const bool side=std::abs(y)==8 && (x< -6 || (x>=0 && x<=6));
    const bool along=(x==-6 || x==-1) && std::abs(y)<8 && !sideStreet;
    const bool cross=(y==0 || y==5) && x<=7 && !across;
    if(side || along || cross) {
        const bool peg=along?y%4==0:x%4==0;
        if(peg)put(field,grade+1,stone({110,78,52},BlockBuilding));
        put(field,grade+2,stone(peg?Color(121,115,101):Color(162,117,69),BlockBuilding));
    }
    if(y==-8 && x==6) {
        put(field,grade+1,stone({112,86,62},BlockBuilding));
        put(field,grade+3,stone({93,89,80},BlockBuilding));
        put(field,grade+4,stone({252,194,104},13));
        put(field,grade+5,stone({110,99,78},BlockBuilding));
    }
}

// The second landing was only four blocks deep between the noses and a
// waist-high wall. This bay is supported by a tapering corbel and ends at a
// cut opening into the upper cavern. Its openings never cross the next floor.
void landingBay(Field &field,int grade,int x,int y,int caveBed) {
    if(x<12 || x>25 || std::abs(y)>8)return;
    const int bed=grade-18;
    if(x<=18) {
        const bool edge=x==18 || (std::abs(y)==8 && x>=13);
        for(int h=bed+1;h<=bed+7;++h)put(field,h,air());
        const int brackets=(std::abs(y)==6)?std::max(1,8-(x-12)):1;
        for(int h=bed-brackets;h<bed;++h)put(field,h,stone({103,94,88},BlockBuilding));
        put(field,bed,stone((x+y)%6==0?Color(169,150,119):Color(139,127,113),BlockRoad));
        if(edge) {
            if(y%3==0 || std::abs(y)==8)put(field,bed+1,stone({103,81,61},BlockBuilding));
            put(field,bed+2,stone(y%3==0?Color(146,135,112):Color(148,106,68),BlockBuilding));
        }
        if(x==18 && y==-5) {
            put(field,bed+3,stone({110,101,88},BlockBuilding));
            put(field,bed+4,stone({240,179,99},13));
            put(field,bed+5,stone({109,94,75},BlockBuilding));
        }
    } else if(std::abs(y)<=std::max(2,8-(x-18)/2)) {
        const int top=bed+7-std::max(0,std::abs(y)-3);
        for(int h=std::min(bed+2,caveBed+2);h<=top;++h)put(field,h,air());
    }
}

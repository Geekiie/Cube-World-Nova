// Beds and shoulders outside the actual walking surfaces. Preserve the
// seams, physical hazard beds and rear stairs. A wing of a building can
// sit on a different terrace from the adjacent alley or causeway.
if(i>=11 && f<338 && !scars(i,x,y) && !spans(v.kind) && v.kind!=Crypt &&
   (!hasBoss(i) || sq(x)+sq(y+48)>sq(39))) {
    constexpr int unset=-1024;
    int base=unset;
    // A dark silt trough at the foot of the cell galleries. Walls
    // flanking the bridge belong to each gallery, not to a solid ridge.
    switch(i) {
    case 11:
        if(x>=-252 && x<=-73 && y>=-82 && y<=81)
            base=(x>=-202 && x<=-113 && y>-56 && y<25)?-19+fold(x,y,11,27)/16:2;
        else if(x>-39 && x<128 && y>4 && y<116)
            base=-9-min(10,max(0,38-abs(x-46)-abs(y-48))/3);
        else if(x>=132&&x<=261&&y>=-152&&y< -84)base=-7;
        break;
    case 12:
        if(x>=-226&&x< -85&&y>=-175&&y<=-72)
            base=abs(y+131)<19 && abs(x+174)<21 ? 20 : y< -122?13:4;
        else if(x> -165&&x<159&&y>=66&&y<=210)
            base=x>45 && y>86 ? 3 : -11+fold(x,y,23,18)/32;
        break;
    case 13:
        if(y>51 && y<270 && x>24 && x<193) {
            const int terrace=y<100?19:y<177?27:y<216?22:14;
            base=terrace-max(0,abs(x-106)-51)/4;
        } else if(x> -224 && x<42 && y< -113&&y> -269)
            base=24-5*(max(0,-x-112)/35)-max(0,-224-y)/4;
        break;
    case 14:
        if(x> -211 && x<=-48&&y>=27&&y<166)
            base=(x< -134&&y<79?1:11)+min(12,max(0,y-81)/4);
        else if(x> -146&&x< -15 && y>=185 && y<=281)
            base=34-max(0,y-210)/4;
        else if(x>24&&x<158&&y>43&&y<=182)
            base=(y>124?22:y>77?11:4)-max(0,x-121)/4;
        break;
    case 15:
        // The stacks have a low central well below the reading galleries.
        if(x>=-210&&x<=108&&y>=98&&y<262) {
            base=x< -111 ? (y>214?0:11) : -19;
            if(y<146&&x> -78)base=-24;
        } else if(x>=111&&x<=230&&y>=1&&y<=163)base=15+max(0,y-59)/9;
        break;
    case 16:
        if(x>=-171&&x<=177&&y> -211&&y<=145) {
            int row=abs(x+61+y/6);
            base=-19+fold(x,y,17,31)/28;
            if(x>96)base+=min(13,max(0,(-y-32)/7));
            if(row<32&&y> -152&&y< -95)base+=3;
        }
        break;
    case 17:
        if(x>37&&x<213&&y>97&&y<=226)base=-12+fold(x,y,12,71)/18;
        else if(x< -58&&x> -227&&y>0&&y<239) {
            int cleft=abs(y-115-(x+143)/5);
            base=13+clamp(cleft-11,-9,11)+fold(x,y,26,41)/7;
        } else if(x> -75&&x<56&&y< -145&&y>=-249)base=13;
        break;
    case 18:
        if(x> -130&&x<=226&&y>68&&y<=284) {
            const int axis=abs(x-10-y/3);
            base=axis<45 && y<177 ? -25 : (y<147?12:y<215?21:14)-axis/8;
        } else if(x> -201&&x< -63&&y< -127&&y>=-228)base=22;
        break;
    case 19:
        if(x>=-222&&x<=-87&&y>=15&&y<=197)
            base=abs(y-100)<50?31:19;
        else if(x>120&&x<222&&y<=-70&&y>=-178)
            base=32+clamp(-y-88,0,70)/4;
        break;
    case 20:
        if(a<222&&y>23&&y<282) {
            // Ash gathers in bays behind the broken masonry. The
            // ridgeline never interrupts the sight line to the ash bowl.
            const int d=abs(x+y/4+fold(x,y,38,47)/2);
            base=clamp((y-12)/10,0,17)+min(14,d/7)+fold(x,y,29,21)/11;
        }
        break;
    case 21:
        if(x>33&&x<271&&y>32&&y<268) {
            const int bank=max(0,x-87+y/5)/6;
            base=bank+fold(x,y,34,32)/4+max(0,128-y)/3;
        } else if(x> -210&&x< -21&&y>17&&y<144)
            base=8+((x+210)/46)*3-max(0,y-76)/6;
        break;
    case 22:
        if(x> -159&&x<=186&&y> -186&&y<=235) {
            const int wall=max(abs(x-17),abs(y+11))-119;
            base=clamp(wall/2,-3,35)+fold(x,y,19,31)/18;
            if(y>120&&x>40)base+=max(0,55-abs(x-137)-abs(y-212))/3;
        }
        break;
    case 23:
        if(y>18&&y<=156&&x> -98&&x<174)
            base=x< -27 || x>76 ? -8 : -4;
        else if(x> -231&&x<158&&y>162&&y<=266)
            base=25+fold(x,y,26,21)/6+max(0,177-y);
        break;
    case 24:
        // Distinct tilted blocks of the former street continue the
        // slopes of broken buildings, descending north and then east.
        if(y>=-101&&y<=237&&x> -253&&x<=49) {
            base=(y+39)/4 + clamp((-x-137)/6,-12,11);
            if(y<61&&y> -87&&x< -61)base=max(3,(-x-38)/12);
        } else if(x>50 && x<249&&y<=0&&y>=-156)
            base=-7-min(19,(x-51)/6)+fold(x,y,18,27)/13;
        break;
    case 25:
        if(y>=-37&&y<=189&&x> -241&&x<215) {
            base=-12+fold(x,y,11,74)/22;
            if(y<42&&x< -102)base+=max(0,45-y)/5;
            if(x>126)base+=min(17,(x-126)/4);
        }
        break;
    case 26:
        // The lookout and arrow run are separate from the foundation
        // ledge. The lower market opens onto the flooded street.
        if(y>=164&&y<=263&&x< -61&&x> -291)base=x< -188?43:15;
        else if(x> -165&&x<118&&y> -87&&y<=160) {
            base=x< -83?15:x< -39?8:y>109?23:y>63?10:y>19?0:-8;
            if(x>88)base-=13;
        } else if(x>22&&x<254&&y> -169&&y<69)
            base=-11+fold(x,y,13,26)/24;
        break;
    case 27:
        if(x> -229&&x<165&&y>=33&&y<246)
            base=y>144?13:y>=71?10:3;
        else if(x< -77&&x>=-226&&y< -106&&y>=-285)
            base=23+min(16,max(0,-x-100)/4);
        break;
    case 28:
        if(x< -133&&x> -268&&y>=-111&&y<=147) {
            const int shaft=max(abs(x+213),abs(y-91));
            base=shaft<23?-39:y>57?22:y>7?9:-11;
        } else if(x> -122&&x<155&&y>52&&y<219)
            base=-11+fold(x,y,18,26)/6;
        break;
    case 29:
        if(a<226&&y> -198&&y<254) {
            const int crest=abs(2*x+y+fold(x,y,38,2));
            base=max(0,y-32)/17+max(0,55-abs(crest-203))/5+fold(x,y,43,57)/9;
        }
        break;
    }
    if(base!=unset) {
        int goal=max(4,z+base);
        if(v.edge<11) {
            // v.h over an unwalked shoulder is a one-block envelope
            // above its low neighbor. Ease out from that neighbor.
            int edge=int(v.edge),nearby=max(4,int(v.h)-edge);
            goal=(nearby*(11-edge)+goal*edge)/11;
        }
        return goal;
    }
}

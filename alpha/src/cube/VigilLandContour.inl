// Piecewise ridgeline and eroded slope. These are native solids all the
// way to the next ridge, even in gaps outside the actual journey.
int fold(int a,int b,int scale,int n) {
    const int x=(a+1024)/scale,y=(b+1024)/scale;
    int f=(a+1024)%scale,g=(b+1024)%scale;
    auto v=[&](int u,int w){return int(grain(x+u,y+w,n)&127u)-64;};
    int lo=v(0,0)*(scale-f)+v(1,0)*f,hi=v(0,1)*(scale-f)+v(1,1)*f;
    return (lo*(scale-g)+hi*g)/(scale*scale);
}
int hinterland(int x,int y) {
    // Long folded rock beneath a second line of distant sawteeth.
    int a=fold(x,y,129,318),b=fold(x,y,48,89);
    return 30+abs(a)*3/2+max(0,b-7)+abs(fold(x,y,21,57))/7;
}
int relief(int i,int x,int y) {
    const int u=x+3*y/8,v=y-x/5;
    const int a=fold(x,y,73,i+17),b=fold(u,v,31,i+6),c=fold(x,y,12,11);
    auto ridge=[&](int axis,int crest,int reach,int rise) {
        int w=max(0,reach-abs(axis-crest+a/6));
        return rise*w/reach;
    };
    const int clump=abs(b)/4+c/9;
    int h;
    switch(i) {
    case 0:case 17:
        // The graves sit between two bare bluffs. The exposed north-west
        // face falls away below the cliff fire instead of meeting a wall.
        h=12+a/3+b/6+ridge(u,118,77,40)+ridge(v,261,69,24)
            +ridge(x,-276,71,96)-ridge(x,-222,41,94)-ridge(y,59,46,27);
        if(x< -184&&y<170&&y>10)h-=min(-184-x,49);
        if(y< -78)h+=ridge(x,9,122,27)+ridge(u,-29,91,34);
        if(i==17)h-=11;
        break;
    case 1:h=15+a/4+clump+ridge(v,161,77,25)+ridge(x,-215,63,70)+ridge(x,145,80,56)-ridge(y,-162,91,82);break;
    case 2:h=-22+a/3+clump+ridge(x,-135,110,38)+ridge(u,69,69,46)-ridge(x,0,45,42)+ridge(y,260,75,21);break;
    case 3:h=4+a/4+b/6+ridge(x,-126,157,18)-ridge(x,25,65,74)-ridge(v,151,47,66)-ridge(x,228,44,53);break;
    case 4:h=-3+a/5+b/8+ridge(v,-141,90,40)+ridge(u,-199,71,27)+ridge(x,43,89,21);break;
    case 5:h=6+clump+ridge(u,-192,71,38)+ridge(y,142,75,30)-ridge(y,-129,49,32);break;
    case 6:h=-10+b/22+ridge(v,-206,52,49)+ridge(u,-266,50,50)+ridge(u,99,32,11);break;
    case 7:h=33+abs(a)/3+clump-ridge(y,84,37,79)-ridge(x,98,48,69);break;
    case 8:h=min(29,4+max(0,abs(v)-102)/2)+clump/2+ridge(x,248,45,42)+ridge(y,-201,61,21);break;
    case 9:h=5+a/5+ridge(v,-141,152,34)-ridge(y,219,83,69)+ridge(x,-182,84,23);break;
    case 10:h=-29+clump+ridge(x,-117,97,42)+ridge(x,138,56,34)-ridge(v,224,60,37);break;
    case 11:h=34+clump+ridge(u,-241,91,29)-ridge(y,-12,68,73)-ridge(x,158,33,66);break;
    case 12:h=12+a/3+clump-ridge(v,95,98,49)+ridge(x,-180,84,21)+ridge(u,202,68,27);break;
    case 13:h=10+a/4+ridge(v,-228,83,39)+ridge(x,133,64,36)-ridge(u,-171,58,66);break;
    case 14:h=-6+a/3+ridge(x,-179,85,44)+ridge(u,137,95,34)-ridge(v,81,28,61);break;
    case 15:h=-24+clump+ridge(v,158,46,39)+ridge(x,-184,84,35)+ridge(u,181,92,36)-ridge(y,-64,67,49);break;
    case 16:h=-24+a/7+ridge(x,211,42,44)+ridge(v,-186,51,20)+ridge(u,-243,68,41);break;
    case 18:h=-33+a/2+clump+ridge(x,247,87,92)+ridge(v,213,31,48)+ridge(x,-225,74,99)-ridge(y,-117,74,48);break;
    case 19:h=-31+a/2+clump+ridge(u,-187,63,90)+ridge(x,214,70,102)-ridge(y,-97,61,60);break;
    case 20:h=2+a/6+b/9+ridge(v,173,53,13)+ridge(u,241,59,77)+ridge(x,-224,68,49)-ridge(u,6,151,10);break;
    case 21:h=9+a/2+b/5+ridge(x,170,122,45)+ridge(v,-211,55,44)-ridge(y,-250,39,88)-ridge(x,-196,59,48);break;
    case 22:h=-8+abs(a)/4+ridge(x,173,45,68)+ridge(u,-115,54,76)+ridge(y,-171,30,59);break;
    case 23:h=12+a/3+clump+ridge(v,215,70,60)-ridge(y,87,43,52)+ridge(x,-132,53,58);break;
    case 24:h=clump+v/4+a/3+ridge(x,-194,102,29)-ridge(u,74,62,53)-ridge(v,108,27,58);break;
    case 25:h=-16+a/8+ridge(u,-172,57,24)+ridge(v,-139,87,52)-ridge(x,82,63,28);break;
    case 26:h=-17+b/7+ridge(x,-159,62,38)+ridge(y,226,59,52)-ridge(u,105,78,18)+ridge(v,-181,42,61);break;
    case 27:h=-24+a/3+clump+ridge(u,-190,75,51)+ridge(v,-191,76,54)+ridge(x,154,65,39);break;
    case 28:h=28+a/4+clump+ridge(y,111,58,42)+ridge(x,-227,83,57);break;
    default:h=a/5+b/7+ridge(v,97,68,16)+ridge(u,-118,64,21)+ridge(x,215,91,16);break;
    }
    const int z=sites[i].z;
    int value=clamp(z+h,4,408);
    const int edge=max(abs(x),abs(y));
    if(edge>268) {
        int weight=clamp(edge-300+b/2,0,54);
        if(weight>0)value=(value*(54-weight)+hinterland(sites[i].x()+x,sites[i].y()+y)*weight)/54;
    }
    return value;
}
// Adjacent areas agree on the height of a join. The central landing keeps
// the same local datum as each end before the first actual tread.
int sideOf(const Road &r,int x,int y) {return abs((r.dx?y:x)-seam(r.number));}
int height(int i,const Ways &ways,int x,int y) {
    const int z=sites[i].z,a=abs(x),b=abs(y),f=max(a,b);
    if(f>=345) {
        const Road &r=ways.at(x,y);
        int s=sideOf(r,x,y),d=f-256;
        if(walk(z,r,d,s))return stair(z,r,d,s);
        if(r.id>=0&&s<=21&&bent(r,z)&&f>363)
            return stair(z,r,d,14)-clamp(13-s,0,3);
    }
    if(i==3&&(pit(x,y)||stairwell(x,y)||outlet(x,y)))return z;
    if(hasBoss(i)&&court(x,y))return z;
    if(i==18 && y<=-44 && y>=-52 && x>=35 && x<=49)return z+8;
    if(i==1&&abs(x+41)<=4&&y>=18&&y<=49)return z+clamp(49-y,0,13);
    if(i==1&&abs(x+4)<=6&&y>=6&&y<=33)return z+14;
    if(i==1&&abs(x+4)<=5&&y>=-6&&y<=5)return z+4;
    if(i==1&&abs(x+4)<=5&&y>=34&&y<=38)return z;
    if(i==15&&abs(x-42)<=9&&y>=9&&y<=47)return z+clamp(47-y,0,16);
    if(i==25&&gallery(i,x,y)>=0)return z+gallery(i,x,y);
    const Trace v=chart(i).read(x,y);
    if(v.edge<=0)return v.h;
#include "VigilLandLateHeight.inl"
    if(i==0&&x>=-197&&x<=-62&&y>=272&&y<360) {
        // The lizard has a real hollow, with a lip above the clear
        // wading floor and a curtain of eroded crags on the far side.
        int wall=int(std::sqrt(float(sq(x+112)+sq(y-314))))-16;
        if(v.edge<10)wall=min(wall,int(v.edge));
        int bed=v.edge<10?int(v.h)-v.edge:z+4;
        int out=clamp(359-y,0,16);
        int bank=bed+min(33,max(0,wall)*(wall>6?3:2))+fold(x,y,11,69)/14;
        if(v.edge<10||wall<=19)return (bank*out+relief(i,x,y)*(16-out))/16;
    }
    if(i==0&&x>=-229&&x<=-163&&y>=243&&y<=329) {
        // Cup the silt between two low banks, then fall toward the
        // ravine. The cliff lookout opens much later on the west side.
        const int d=min(int(std::sqrt(float(sq(x+220)+sq(y-285))))-17,
                        int(std::sqrt(float(sq(x+210)+sq(y-279))))-12);
        if(d<24) {
            const int k=clamp(max(d-3,3*(-222-x)),0,21);
            int lip=z+13+min(3,d)+fold(x,y,9,17)/24;
            if(v.edge<7)lip=min(lip,int(v.h)+min(3,int(v.edge)));
            return (lip*(441-k*k)+relief(i,x,y)*k*k)/441;
        }
    }
    if(i==2) {
        // The banner looks over a void to the valley. The other side
        // of this chamber is a steep rise through inhabited battlements.
        if(y<=-86&&x>=-85&&x<=73&&y>=-237) {
            const int d=abs(x)+max(0,-y-111);
            int h=max(5,z-86+fold(x,y,27,72)/5);
            if(d<15&&y>=-118)return z-min(5,max(0,d-10));
            if(d<26&&y>=-124)return z-12-max(0,d-15)*3;
            return h;
        }
        if(y>=-86&&y<=-5&&a<=38)return z;
        if(v.edge<8&&v.kind==Wall)return v.h-v.edge-min(53,int(v.edge)*7);
        if(v.edge<8&&v.kind==Roof)return v.h-v.edge-3*v.edge;
    }
    if(i==10&&x>=-31&&x<=35&&y>=138&&y<=226) {
        // Between the grand staircases the retaining wall descends in
        // broad terraces. Hide the raw escarpment beneath the landing.
        int t=clamp(208-y,0,66);
        int top=16+(t/10)*6+max(0,t%10-6);
        return z+min(top,16+(222-y)*3/5);
    }
    if(i==9&&abs(x+51)<12&&y>=113&&y<=165) {
        int landing=2+(165-y)/5;
        return z+min(landing,5+abs(x+51)/2);
    }
    if(i==25&&x>=-258&&x<=-178&&y>=-108&&y<=-45) {
        int d=max(abs(x+216),abs(y+76));
        if(d<28) {
            int skirt=z+5+fold(x,y,14,28)/22;
            int k=clamp(d-13,0,15);
            return (skirt*(15-k)+relief(i,x,y)*k)/15;
        }
    }
    if(scars(i,x,y))return max(4,z-(i==6?10:i==12||i==25?12:i==8?2:1));
    if(f<138&&i!=1&&i!=28&&i!=25&&i!=7&&i!=11&&i!=24) {
        // Keep the nave, basin or garden level. Let rock rise earlier on
        // the sheltered side and follow spurs as they leave the building.
        int along=abs(y+16+(i%2?x/6:-x/7));
        int across=abs(x+(i%3-1)*y/5);
        int lateral=i==4||i==17||i==20||i==29?across*4/5:across;
        int d=max(lateral,along)+min(lateral,along)/3+fold(x,y,32,i)/8;
        int t=clamp(d-69,0,26);
        if(!t)return z;
        if(t<26)return (z*(26-t)+relief(i,x,y)*t)/26;
    }
    if(i==1&&x>=-64&&x<=73&&y>=-94&&y<=81) {
        int h=z+shrineGrade(x,y);
        if(v.edge<8&&abs(x+4)>6)h=clamp(h,int(v.h)-2*v.edge,int(v.h));
        return h;
    }
    if(i==28&&b<=84&&a<=47&&y< -12)return z;
    if(v.edge<11) {
        if(v.kind==Crypt)return v.h-v.edge+clamp(3*int(v.edge),0,15);
        if(spans(v.kind))return max(4,v.h-v.edge-min(49,11*v.edge));
        int t=int(v.edge);
        int h=relief(i,x,y);
        if(v.kind==Wall||v.kind==Roof)h=min(h,v.h-15);
        if(v.kind==Silt||v.kind==Ice||v.kind==Ash||v.kind==Earth||v.kind==Snow)
            return (h*t+(v.h-t)*(11-t))/11;
        return (h*t*t+(v.h-t)*(121-t*t))/121;
    }
    return relief(i,x,y);
}

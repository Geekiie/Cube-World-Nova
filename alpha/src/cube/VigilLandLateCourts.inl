// Contiguous elevations shared by the rooms on either side of a lane.
// A changing height does not lift the ends of a parapet off the ground.
auto returnWall=[&](Pad a,Pad b,int height,int period,int damage,
                    RGB facing,RGB coping,bool perforated=false) {
    const int dx=b.x-a.x,dy=b.y-a.y,n=max(abs(dx),abs(dy));
    if(!n||!contains((a.x+b.x)/2,(a.y+b.y)/2,n/2+4))return;
    const int ax=abs(dy)>abs(dx),ay=!ax;
    for(int k=0;k<=n;++k) {
        int x=a.x+dx*k/n,y=a.y+dy*k/n;
        if(!contains(x,y,2)||max(abs(x),abs(y))>=339||!pierGround(*this,x,y))continue;
        const unsigned g=grain(k/3,a.y,i),g2=grain(k/12,a.x,i);
        int z=level(x,y),wear=damage?int(g%unsigned(damage+1)):0;
        int h=z+height-wear-min(height/3,int(g2%3)),j=k%period;
        if(h<=z)continue;
        const bool corner=k==0||j==0||k==n;
        post(x,y,z-2,z,p.rock);
        if(perforated&&!corner&&j>1&&j<period-1&&h-z>=6) {
            post(x,y,z+1,z+2,facing);
            if(j%3==0)post(x,y,z+3,h-1,iron);
            post(x,y,h-1,h,facing);
        } else post(x,y,z+1,h,facing);
        dot(x,y,h+1,coping);
        if(corner) {
            box(x,y,z-1,ax,ay,h-z+4,facing);
            box(x,y,h+2,ax,ay,1,coping);
            if(height>=12)box(x,y,h-4,ax,ay,1,coping);
        }
    }
};
auto gabledRoof=[&](int x,int y,int w,int l,int shoulder,int fall,bool east) {
    if(!contains(x,y,w+l+5))return;
    // The near eave is founded as one continuous wall along the roof,
    // and the two end gables carry the ridge across any lower walk.
    for(int t=-l;t<=l;++t)for(int a=-w;a<=w;++a) {
        int u=x+(east?t:a),v=y+(east?a:t);
        if(!contains(u,v))continue;
        int base=level(u,v),h=shoulder+w-abs(a)+(t+l)*fall/(2*l);
        bool eave=abs(a)==w,end=abs(t)==l;
        if(end||eave) {
            post(u,v,min(base-2,h-2),h-1,abs(t)%9==3?p.rock:p.wall);
            if(h>base+8&&end&&abs(a)%6==3)post(u,v,h-7,h-4,iron);
        }
        const RGB roof=(a%4==0)?0x364552:grain(u/4,v/4)%3?0x49515f:0x505b6a;
        post(u,v,h-1,h+1,end?p.edge:eave?p.rock:roof);
        if(!a)dot(u,v,h+2,iron);
    }
    for(int k:{-1,1}) {
        const int t=k*l*2/3,a=k*w/2;
        int u=x+(east?t:a),v=y+(east?a:t);
        const int h=shoulder+w-abs(a)+(t+l)*fall/(2*l);
        box(u,v,h-2,1,1,8,p.rock);
        box(u,v,h+5,2,2,1,p.edge);
        box(u,v,h+6,1,1,3,glaze(p.wall,0x793735));
        dot(u,v,h+8,iron);
    }
};
const RGB soot=glaze(p.rock,iron),dressed=glaze(p.wall,p.edge);
switch(i) {
case 11:
    // Broken guardwalk built into the back of the flanking cells. Its
    // two landings face the vault, not the floor on the far side.
    for(int j=0;j<5;++j) {
        int x=-200+j*12,y=-121+j*2,z=level(x,y);
        post(x,y,z-1,z+10,timber);
        post(x,y+1,min(z,level(x,y+1)),z+10,iron);
        beam(x,y,z+4,x+7,y+2,z+10,oak);
        if(j<4)for(int k=0;k<=12;++k) {
            int t=y+k/6;
            int high=z+10+(level(x+12,y+2)-z)*k/12;
            if(j!=1||k<6)box(x+k,t,high,0,2,1,k%3?timber:oak);
            else post(x+k,t,high-4,high,iron);
        }
    }
    returnWall({-85,76},{-47,93},11,9,3,soot,p.wall,true);
    returnWall({-151,101},{-114,76},9,11,1,p.wall,p.rock,true);
    returnWall({65,13},{109,27},7,9,1,glaze(soot,0x3b504e),p.wall,true);
    break;
case 12:
    // The end of the ambulatory has slumped into the poison.
    returnWall({-153,118},{-122,168},9,12,7,p.wall,dressed);
    returnWall({-88,151},{-73,176},8,8,6,p.rock,p.wall);
    returnWall({-130,189},{-43,191},6,10,5,soot,p.wall);
    for(int n=0;n<5;++n) {
        const int x=-136+n*8,y=114+n*12,z=level(x,y);
        if(!pierGround(*this,x,y))continue;
        box(x,y,z-2,2,1,5,p.wall);
        beam(x,y,z+3,x+3,y+4,z+1,dressed,1);
    }
    break;
case 13:
    returnWall({31,249},{32,184},8,11,3,p.wall,dressed,true);
    returnWall({57,172},{66,116},5,8,2,p.wall,dressed);
    returnWall({-40,-186},{-93,-192},12,9,2,p.wall,dressed,true);
    returnWall({-95,-191},{-118,-154},18,12,3,p.rock,p.wall,true);
    build.shell(-112,-183,13,40,true,1);
    for(int side:{-1,1}) {
        const int x=87+side*15,y=266,z=level(x,y);
        disk(x,y,z-3,4,5,p.rock);
        disk(x,y,z+2,4,1,p.edge);
        box(x,y,z+3,2,3,4,p.wall);
        box(x,y-2,z+6,2,2,3,dressed);
        box(x,y-4,z+6,1,1,2,p.wall);
        for(int d:{-1,1}) {
            box(x+d,y-4,z+3,0,1,2,dressed);
            dot(x+d,y-2,z+9,p.rock);
        }
    }
    break;
case 14:
    // Stagger the line of battlements above the switchback. A lower
    // guardroom ties the two towers together above the open walkway.
    returnWall({-103,324},{-44,311},13,12,4,p.wall,p.edge,true);
    gabledRoof(-70,323,10,29,23,3,true);
    gabledRoof(101,98,9,18,35,-3,false);
    returnWall({78,-184},{136,-210},8,10,1,p.rock,dressed);
    break;
case 15:
    // Blue slate drops below the walk on both turns of the upper run.
    // The staggered ridges continue up to the foot of a taller lantern.
    gabledRoof(158,-14,15,32,15,-12,false);
    gabledRoof(219,-24,12,34,16,7,false);
    gabledRoof(152,79,17,38,22,-3,true);
    gabledRoof(115,-125,13,22,8,3,true);
    gabledRoof(42,-152,10,27,-5,-2,false);
    monument(227,-69,10,44,1);
    build.shell(249,6,10,35,true,-1);
    returnWall({195,-42},{217,6},4,9,2,p.rock,p.edge);
    returnWall({83,-116},{45,-147},4,7,2,p.wall,dressed);
    break;
case 16:
    // At the garden's lower level the walls change from a blind base
    // to iron tracery. Broken sections reveal the orchard beyond them.
    returnWall({-267,-154},{-72,-219},26,13,6,0x424951,0x767578,true);
    returnWall({-74,-219},{49,-232},18,10,4,0x485058,0x7a8283,true);
    returnWall({-259,-21},{-196,54},21,12,6,0x444752,0x737578,true);
    returnWall({-197,54},{-84,96},24,14,5,0x575852,0x89876d,true);
    returnWall({-79,97},{14,143},16,11,5,0x444c50,0x737c7a,true);
    returnWall({48,172},{112,121},17,12,4,0x485453,0x77817a,true);
    returnWall({112,121},{142,24},19,11,6,0x4c524f,0x79827e,true);
    returnWall({271,-178},{312,-158},15,11,4,0x4c524f,0x79827e,true);
    build.shell(-179,55,13,37,true,1);
    build.shell(-85,101,11,28,true,-1);
    break;
case 17:
    returnWall({-233,208},{-198,159},7,9,5,soot,dressed);
    returnWall({-19,198},{27,177},6,10,4,p.rock,p.wall);
    for(int side:{-1,1}) {
        build.fan(303,153+side*34,31,33,side*5);
        for(int n=0;n<5;++n) {
            int x=11+n*3,y=-119+side*17+n*2;
            if(pierGround(*this,x,y))grave(x,y,4+n%3,side);
        }
    }
    break;
case 18:
    for(int side:{-1,1}) {
        int x=74+side*38;
        build.fan(x,-298,32,39+side*13,side*5,false,true);
        ridge(x+side*46,-318,26,73+side*17,side*11);
        returnWall({74+side*10,-333},{69+side*13,-286},5,9,3,p.wall,dressed);
    }
    break;
case 19:
    returnWall({-207,200},{-207,107},5,9,2,p.wall,dressed);
    returnWall({-196,117},{-163,60},5,8,3,p.wall,dressed);
    for(int side:{-1,1}) {
        int x=72+side*21;
        build.shell(x,303,8,30+8*side,true,1);
    }
    break;
case 21:
    for(int j=0;j<3;++j) {
        int x=-147+j*29,y=84+int(grain(j,i)%19),z=level(x,y);
        build.run(L::SnowRoof,6+j,14+j,{{x,y-9},{x,y+12}});
        post(x+4,y-7,z,z+23,timber);
        box(x+4,y-7,z+23,1,1,2,p.edge);
    }
    break;
case 23:
    returnWall({-89,202},{-131,207},9,11,4,soot,dressed);
    returnWall({109,59},{169,14},14,11,2,p.wall,dressed,true);
    for(int side:{-1,1}) {
        screen(side*39,-54,6,8,26,true,0x998674);
        disk(side*41,-76,0,5,27,soot,2);
        disk(side*41,-76,26,6,2,dressed,2);
    }
    break;
case 24:
    returnWall({-208,208},{-167,156},7,8,6,p.rock,dressed);
    returnWall({-140,139},{-179,90},9,12,7,p.rock,dressed);
    break;
case 26:
    returnWall({-127,180},{-79,197},5,10,3,p.rock,p.wall);
    returnWall({-122,80},{-147,-8},11,11,3,p.rock,dressed,true);
    break;
case 27:
    returnWall({-165,35},{-113,45},7,12,3,p.rock,p.wall);
    returnWall({-167,-116},{-120,-123},9,12,3,p.rock,dressed,true);
    for(int side:{-1,1}) {
        int x=210+side*17;
        build.shell(x,294,7,26,true,1);
    }
    break;
case 28:
    returnWall({-281,131},{-249,164},11,10,2,p.wall,dressed,true);
    for(int side:{-1,1})for(int j=0;j<5;++j) {
        const int x=side*(42+j%2*3),y=-81+16*j;
        int z=level(x,y);
        for(int d=0;d<4;++d) {
            int h=3+int(grain(x,d,j)%14);
            box(x+side*d,y+2*d,z-3,1,1,h+4,glaze(0x314570,p.rock,d),BlockRock);
            dot(x+side*d,y+2*d,z+h+1,0x6384ac,BlockRock);
        }
    }
    break;
case 29:
    // Ruined arcade ends just break the silhouette at the edge of the
    // plain. Keep the long central sightline above the ash free.
    for(int j=0;j<3;++j) {
        const int x=123+j*52,y=-184-j*18;
        ridge(x,y,33,18+j*8,-13);
        spire(x,y,7+j*2,46+j*18,12-j*11);
        build.tipped(x+13,y+21,18,20+j*6,-13);
    }
    returnWall({104,-184},{196,-201},12,15,9,p.rock,p.wall,true);
    break;
}

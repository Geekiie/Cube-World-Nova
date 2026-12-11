// 2.2.224 points of interest, CONTENT C: Coral Grotto (look 64). A dry-fallen reef: coral forests in shallow lagoons,
// giant fans. Rose rock, pink and violet coral, white sand, the pale pink light; the floor's water in the lagoons.
namespace coral {
using namespace ckit;
inline Rgb sandBase(){return rgb(222,206,176);}
// the reef's sand, warmed toward the floor's own colour so it never reads as a white plate
inline Rgb sand(const Build &b){return mix(sandBase(),b.second(),5);}
inline Rgb orange(){return rgb(232,126,84);}
inline Rgb violet(){return rgb(150,96,190);}
inline Rgb bone(){return rgb(236,228,214);}
inline Rgb kelp(){return rgb(72,128,96);}
inline Rgb coralTint(const Build &b,int k){switch(k%4){case 0:return b.accent();case 1:return orange();case 2:return violet();default:return mix(b.accent(),b.shine(),8);}}
// a fan coral: a short trunk, then a lattice half-disc standing in the plane at angle `a`, holes through it
inline void fan(const Build &b,int u0,int v0,int rad,int trunk,float a,Rgb c,int salt){
    const int g=gnd(b,u0,v0),top=lowRoof(b,2,u0,v0);
    rad=std::min(rad,top-g-trunk-2);if(rad<3)return;
    for(int h=1;h<=trunk;++h)b.put(u0,v0,g+h,shade(c,-20));
    const float ca=std::cos(a),sa=std::sin(a);
    for(int s=-rad;s<=rad;++s)for(int z=0;z<=rad;++z){
        const float d=std::sqrt(float(s*s+z*z));if(d>float(rad)+.3f)continue;
        if(std::abs(s)>z+1)continue;   // a wedge opening up from its stalk
        // ribs radiate from the foot, the rim scalloped; a sparse mesh between them, full of holes
        const float ang=std::atan2(float(z),float(s));
        const bool rim=d>float(rad)-1.f && ((s+salt)%3)!=0;
        const bool rib=std::fabs(std::sin(ang*6.f))<.16f || rim;
        const bool mesh=((s+z+salt)&1)==0 && (b.hash(s,z,salt)%3u)==0;
        if(!rib && !mesh)continue;
        const int U=u0+int(std::lround(ca*float(s))),V=v0+int(std::lround(sa*float(s)));
        b.put(U,V,g+trunk+z,rib?shade(c,-10):b.vary(c,U,V,z,6),Built);
    }
    b.glow(u0,v0,g+trunk+rad,b.shine());
}
// a staghorn branch: forking tines from (u0,v0)
inline void staghorn(const Build &b,int u0,int v0,int height,Rgb c,int salt){
    const int g=gnd(b,u0,v0);
    for(int k=0;k<5;++k){
        const float a=float(b.hash(k,salt)%628u)*.01f,l=.35f+.3f*b.frac(k,salt);
        const int hh=std::max(2,height-int(k%3));
        rod(b,float(u0),float(v0),float(g+1),float(u0)+std::cos(a)*l*float(hh),float(v0)+std::sin(a)*l*float(hh),float(g+hh),.4f,c,Built,4);
        b.put(u0+int(std::lround(std::cos(a)*l*float(hh))),v0+int(std::lround(std::sin(a)*l*float(hh))),g+hh+1,shade(c,24));
    }
}
// a brain coral: a squat dome, its grooves a darker colour
inline void brain(const Build &b,int u0,int v0,float rad,Rgb c){
    const int g=gnd(b,u0,v0);
    b.blob(float(u0),float(v0),float(g),rad,rad,rad*.8f,[&](int u,int v,int h,Rgb &col,unsigned char &){
        if(h<=g)return false;col=((u*3+v*5+h*2)%7<2)?shade(c,-30):b.vary(c,u,v,h,5);return true;});
}
// a giant clam, hinge to -v: a lower shell and the lid; open lifts the lid back
inline void clam(const Build &b,int u0,int v0,int rad,bool open,Rgb shell,Rgb lip){
    const int g=gnd(b,u0,v0);
    b.blob(float(u0),float(v0),float(g+1),float(rad),float(rad)*.8f,2.2f,[&](int u,int v,int h,Rgb &c,unsigned char &){
        if(h>g+2)return false;const bool edge=std::abs(u-u0)>=rad-1 || std::abs(v-v0)>=int(float(rad)*.8f)-1;
        if(h==g+2 && !edge)return false;c=((u-u0+64)%2)?shell:shade(shell,-14);return true;});
    for(int u=-rad+1;u<=rad-1;++u)b.put(u0+u,v0+int(float(rad)*.8f)-1,g+2,lip);
    if(open){for(int u=-rad+1;u<=rad-1;++u)for(int h=g+3;h<=g+3+rad/2;++h)b.put(u0+u,v0-int(float(rad)*.8f)+1,h,((u+64)%2)?shell:shade(shell,-14));}
}
// ---------------------------------------------------------------- L1 The Great Fan Forest
inline void fanForest(Build &b){
    recenter(b,10,b.r/2,6,1);
    const int g=b.g0,R=std::min(b.r-6,24);
    // shallow lagoons between white sand paths
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u){
        const float d=std::sqrt(float(u*u+v*v));if(d>float(R))continue;
        const bool path=std::abs(u-int(std::lround(std::sin(float(v)*.18f)*4.f)))<=1 || std::abs(v+int(std::lround(std::sin(float(u)*.2f)*3.f)))<=1;
        Cell *c=b.cell(u,v);if(!c || !(c->flags&Open) || c->under!=-128)continue;
        if(path){b.level(u,v,g);b.put(u,v,g,b.vary(sand(b),u,v,g,5));}
        else if(d<float(R)-2.f)b.pool(u,v,g,1);
    }
    // the giant fans, the tallest at the back, faced across the paths
    for(int k=0;k<9;++k){
        const float a=float(k)*.698f+.3f,d=float(R)*(.35f+.45f*b.frac(k,4));
        const int u=int(std::lround(std::cos(a)*d)),v=int(std::lround(std::sin(a)*d));
        if(std::abs(u-int(std::lround(std::sin(float(v)*.18f)*4.f)))<=2 || std::abs(v)<=2)continue;
        b.level(u,v,g);
        fan(b,u,v,6+int(b.hash(k,2)%5u)+(v<0?2:0),2,a+1.57f,coralTint(b,k),k);
    }
    for(int k=0;k<14;++k){const float a=b.frac(k,9)*6.283f,d=float(R)*b.frac(k,10);const int u=int(std::cos(a)*d),v=int(std::sin(a)*d);
        if(b.wet(u,v))staghorn(b,u,v,3+int(k%3),coralTint(b,k+1),k);}
    b.chest(2,-3,0);
}
// ---------------------------------------------------------------- L2 The Fan Coral Golem's Reef
inline void golemReef(Build &b){
    recenter(b,12,b.r/2,6,2);
    const int g=b.g0,R=std::min(b.r-8,17);
    b.flatten(R,g,6);
    // a ring reef round a sandy arena: brain corals, staghorn and fans make its wall, two gaps to walk through
    for(int k=0;k<22;++k){
        const float a=float(k)*.2856f;if(std::fabs(std::sin(a))>.93f)continue;
        const int u=int(std::lround(std::cos(a)*float(R))),v=int(std::lround(std::sin(a)*float(R)));
        if(k%3==0)fan(b,u,v,5+int(k%4),1,a+1.57f,coralTint(b,k),k);
        else if(k%3==1)brain(b,u,v,2.4f,coralTint(b,k+2));
        else staghorn(b,u,v,4,coralTint(b,k+1),k);
    }
    for(int v=-R+3;v<=R-3;++v)for(int u=-R+3;u<=R-3;++u)if(u*u+v*v<(R-3)*(R-3))b.put(u,v,g,b.vary(sand(b),u,v,g,5));
    // the coral throne at the back, the hoard before it
    const int tv=-R+5;
    footing(b,-2,tv-1,2,tv+1,g+1,b.accent());
    box(b,-2,tv-2,2,tv-2,g+2,g+6,shade(b.accent(),-12));
    for(int su:{-1,1})box(b,2*su,tv-1,2*su,tv+1,g+2,g+3,shade(b.accent(),-6));
    fan(b,0,tv-3,4,4,0.f,b.shine(),3);
    b.chest(0,tv+2,2);
    b.guard(0,2,2);
}
// ---------------------------------------------------------------- L3 The Giant Clam Lagoon (puzzle)
const wchar_t *const clamTexts[]={L"Open the one-spot clam",L"Open the two-spot clam",L"Open the three-spot clam",L"Open the four-spot clam",
    L"Read the shell slab",L"One, then three, then two, then four. The great one wakes for no other count."};
inline void clamLagoon(Build &b){
    recenter(b,12,b.r/2,6,3);
    const int g=b.g0,R=std::min(b.r-8,16);
    b.flatten(R,g,6);
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u){const float d=std::sqrt(float(u*u+v*v));
        if(d<float(R)-3.f && d>4.f && !(std::abs(u)<=1 && v>0))b.pool(u,v,g,1);}
    // four clams in a ring, each marked with its spots, and the great clam on its island in the middle
    static const int slots[4]={2,0,3,1};
    for(int k=0;k<4;++k){
        const float a=float(k)*1.5708f+.785f;const int u=int(std::lround(std::cos(a)*9.f)),v=int(std::lround(std::sin(a)*9.f));
        for(int dv=-3;dv<=3;++dv)for(int du=-3;du<=3;++du)if(du*du+dv*dv<=10)b.level(u+du,v+dv,g);
        clam(b,u,v,2,true,rgb(206,190,200),b.shine());
        for(int s=0;s<=slots[k];++s)b.glow(u-1+s,v+1,g+1,b.shine());
        b.part(u,v-2,slots[k],46,slots[k]);
    }
    for(int dv=-4;dv<=4;++dv)for(int du=-4;du<=4;++du)if(du*du+dv*dv<=17)b.level(du,dv,g);
    clam(b,0,0,4,false,rgb(214,196,210),b.shine());
    for(int u=-3;u<=3;++u)for(int h=g+3;h<=g+4;++h)b.door(u,0,h,rgb(214,196,210));
    b.chest(0,0,2,Locked,g+2);
    // the slab by the shore with its count
    box(b,-1,R-2,1,R-2,g+1,g+3,b.main());
    b.read(0,R-1,45,4);
}
// ---------------------------------------------------------------- L4 The Sunken Wreck
inline void wreck(Build &b){
    recenter(b,13,b.r/2,6,4);
    const int g=b.g0;
    b.flatten(14,g,6);
    const Rgb hull=rgb(104,74,56),plank=rgb(132,98,70);
    // a hull 24 long lying along u, keeled over a little, a hole torn in its side
    for(int u=-12;u<=12;++u){
        const float t=float(u)/12.f,half=4.f*std::sqrt(std::max(0.f,1.f-t*t*t*t))+.5f;
        const int H=5+(u>8?2:0);
        for(int h=0;h<=H;++h){
            const float w=half*(.55f+.45f*float(h)/float(H));
            for(int v=-int(w)-1;v<=int(w)+1;++v){
                const bool skin=std::fabs(float(v))>=w-1.f && std::fabs(float(v))<=w;
                const bool bottom=h==0 && std::fabs(float(v))<w;
                if(!skin && !bottom)continue;
                if(v>0 && h>=1 && h<=3 && u>=-2 && u<=1)continue;   // the hole in her side
                b.put(u,v,g+1+h-(v>0?1:0),b.vary(((h+u)%3)?hull:plank,u,v,h,5),Wood);
            }
        }
    }
    box(b,-10,-2,6,2,g+5,g+5,plank,Wood,4);                  // the deck
    for(int v=-1;v<=1;++v)for(int u=-3;u<=0;++u)b.put(u,v,g+5,{},Air);   // its hatch
    rod(b,-3.f,0.f,float(g+6),2.f,6.f,float(g+18),.6f,shade(hull,-10),Wood,4);   // the mast, leaning out
    for(int k=0;k<6;++k){const int u=-11+k*4;staghorn(b,u,(k%2)?4:-4,3,coralTint(b,k),k);}
    fan(b,10,-5,5,1,.4f,b.accent(),9);
    b.chest(-1,0,1,0,g+2);
    b.guard(6,8,0);
}
// ---------------------------------------------------------------- L5 The Merfolk Shrine Atoll
const wchar_t *const shrineTexts[]={L"Read the conch altar",L"Blow softly, ask plainly. The sea answers the polite."};
inline void atoll(Build &b){
    recenter(b,14,b.r/2,6,5);
    const int g=b.g0,R=std::min(b.r-6,18);
    b.flatten(R,g,6);
    // a ring of coral sand round a still lagoon, the shrine on its island, a coral causeway to it
    for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u){const float d=std::sqrt(float(u*u+v*v));
        if(d>float(R))continue;
        if(d>float(R)-4.f){b.put(u,v,g,b.vary(sand(b),u,v,g,5));continue;}
        if(d<5.f || (std::abs(u)<=1 && v>0))continue;
        b.pool(u,v,g,2);
    }
    for(int v=5;v<=R-4;++v)for(int u=-1;u<=1;++u)b.put(u,v,g,b.vary(mix(b.accent(),sand(b),8),u,v,g,6));
    const Rgb st=mix(b.main(),sand(b),9);
    footing(b,-3,-3,3,3,g+1,st);
    for(int su:{-1,1})for(int sv:{-1,1})b.pillar(3*su,3*sv,g+2,g+7,.7f,st);
    box(b,-4,-4,4,4,g+8,g+8,shade(st,-6));box(b,-2,-2,2,2,g+9,g+9,shade(st,6));
    // the conch on the altar
    box(b,0,-1,0,-1,g+2,g+2,st);
    b.blob(0.f,-1.f,float(g+3),1.6f,1.f,1.f,[&](int u,int v,int h,Rgb &c,unsigned char &){c=((u+h)&1)?b.shine():rgb(240,200,190);return true;});
    lantern(b,0,0,g+6,g+7,st,b.shine());
    for(int k=0;k<8;++k){const float a=float(k)*.785f;fan(b,int(std::cos(a)*float(R-2)),int(std::sin(a)*float(R-2)),4,1,a+1.57f,coralTint(b,k),k);}
    b.read(0,2,45,0,g+2);
    b.chest(1,-2,1,0,g+2);
}
// ---------------------------------------------------------------- M1 The Shell Bed
inline void shellBed(Build &b){
    const int g=b.middle(8);b.flatten(8,g,4);
    for(int k=0;k<40;++k){const float a=b.frac(k,1)*6.283f,d=b.frac(k,2)*7.f;const int u=int(std::cos(a)*d),v=int(std::sin(a)*d);
        const int G=gnd(b,u,v);b.put(u,v,G+1,(k%3)?bone():mix(b.accent(),bone(),8));if(k%4==0)b.put(u,v,G+2,mix(b.shine(),bone(),8));}
    // one empty shell, big enough to stand in
    b.blob(-3.f,-3.f,float(g+1),3.f,2.5f,2.5f,[&](int u,int v,int h,Rgb &c,unsigned char &){
        if(h<=g)return false;const float x=float(u+3)/3.f,y=float(v+3)/2.5f,z=float(h-g-1)/2.5f;if(x*x+y*y+z*z<.55f || v>-2)return false;
        c=((u+h)%2)?rgb(206,128,100):rgb(180,104,86);return true;});
    b.chest(-3,-3,1);
    b.guard(3,2,1);
}
// ---------------------------------------------------------------- M2 The Brain Coral Garden
inline void brainGarden(Build &b){
    const int g=b.middle(8);b.flatten(8,g,4);
    for(int row=-1;row<=1;++row)for(int k=-2;k<=2;++k){
        const int u=k*3+(row&1),v=row*4;
        brain(b,u,v,1.4f+b.frac(u,v)*.8f,coralTint(b,k+row+4));
    }
    for(int k=0;k<12;++k){const int u=int(b.hash(k,3)%15u)-7,v=int(b.hash(k,4)%13u)-6;if(std::abs(v)%4==0)continue;
        const int G=gnd(b,u,v);b.put(u,v,G+1,kelp(),Leaf);if(k%2)b.put(u,v,G+2,shade(kelp(),14),Leaf);}
}
// ---------------------------------------------------------------- M3 The Anemone Bed
inline void anemones(Build &b){
    const int g=b.middle(7);b.flatten(7,g,4);
    for(int k=0;k<10;++k){
        const float a=float(k)*.628f+b.frac(k,1),d=2.f+b.frac(k,2)*5.f;
        const int u=int(std::lround(std::cos(a)*d)),v=int(std::lround(std::sin(a)*d)),G=gnd(b,u,v);
        const Rgb col=k%2?b.accent():orange();
        b.put(u,v,G+1,shade(col,-30));b.put(u,v,G+2,shade(col,-20));
        for(int t=0;t<4;++t){const int du=t==0?1:t==1?-1:0,dv=t==2?1:t==3?-1:0;b.put(u+du,v+dv,G+3,col);}
        b.glow(u,v,G+3,b.shine());
    }
    b.chest(0,0,1);
    b.guard(2,3,0);
}
// ---------------------------------------------------------------- M4 The Pearl Diver's Camp
const wchar_t *const diverTexts[]={L"Read the diver's tally",L"Forty shells today, two pearls, one of them worth the cold. The deep pool goes on further than my rope."};
inline void diverCamp(Build &b){
    const int g=b.middle(5);b.flatten(6,g,4);
    // a deep pool at the front, a rope ladder over its edge
    for(int v=4;v<=8;++v)for(int u=-3;u<=3;++u)if(u*u+(v-6)*(v-6)<=9)b.pool(u,v,g,5);
    for(int h=g-3;h<=g;++h){b.put(-1,4,h,rgb(170,140,96));b.put(1,4,h,rgb(170,140,96));if(h%2==0)b.put(0,4,h,rgb(140,110,76),Wood);}
    // a lean-to of driftwood and cloth, shell baskets
    for(int h=g+1;h<=g+4;++h){b.put(-5,-3,h,rgb(150,120,90),Wood);b.put(-1,-3,h,rgb(150,120,90),Wood);}
    for(int u=-6;u<=0;++u)for(int v=-4;v<=-1;++v)b.put(u,v,g+5-(v+4)/2,rgb(196,176,150));
    for(int k=0;k<3;++k){const int u=2+k*2,v=-2;b.put(u,v,g+1,rgb(150,120,80),Wood);b.put(u,v,g+2,(k%2)?bone():mix(b.accent(),bone(),8));}
    b.read(-3,-1,44,0);
    b.chest(-4,-2,1);
}
// ---------------------------------------------------------------- M5 The Coral Arch
inline void coralArch(Build &b){
    const int g=b.middle(4);b.flatten(6,g,4);
    for(int v=-1;v<=1;++v)for(int u=-5;u<=5;++u)b.pool(u,v,g,2);
    arch(b,0,0,5,std::min(11,lowRoof(b,5)-g-3),2,3,b.accent(),0);
    for(int k=0;k<10;++k){const int u=-6+int(b.hash(k,1)%13u),v=(k%2)?2:-2;b.put(u,v,gnd(b,u,v)+1,coralTint(b,k));}
    for(int k=0;k<4;++k)b.glow(-4+k*3,0,g+std::min(11,lowRoof(b,5)-g-3)+1,b.shine());
}
// ---------------------------------------------------------------- M6 The Tide Pool Terraces
inline void tidePools(Build &b){
    const int g=b.middle(6);b.flatten(7,g+1,4);
    // four rimmed pools stepping down toward the front, each fed over its lip from the last
    for(int k=0;k<4;++k){
        const int v=-6+k*4,surf=g+1-k;
        for(int u=-4;u<=4;++u){b.level(u,v-2,surf);b.level(u,v+1,surf);b.put(u,v+1,surf+1,mix(b.accent(),b.main(),6));}
        for(int u=-3;u<=3;++u)for(int dv=-1;dv<=0;++dv)b.pool(u,v+dv,surf,1);
        b.put(0,v+1,surf+1,{},Air);
        b.glow(4,v,surf+1,b.shine());
    }
    b.chest(-5,6,1);
}
// ---------------------------------------------------------------- M7 The Bleached Reef
inline void bleached(Build &b){
    const int g=b.middle(7);b.flatten(8,g,4);
    for(int k=0;k<9;++k){const float a=float(k)*.698f,d=3.f+b.frac(k,1)*4.f;staghorn(b,int(std::cos(a)*d),int(std::sin(a)*d),4+int(k%3),bone(),k);}
    for(int k=0;k<3;++k)brain(b,-5+k*5,5,1.3f,shade(bone(),-12));
    // the ship's bell lying in the white coral
    b.blob(0.f,0.f,float(g+1),1.5f,1.5f,2.f,[&](int u,int v,int h,Rgb &c,unsigned char &){if(h<=g)return false;c=rgb(150,124,70);return true;});
    b.scenery(0,2,46);
}
// ---------------------------------------------------------------- small finds
inline void conch(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    for(int h=g+1;h<=g+3;++h)b.put(0,0,h,rgb(150,120,90),Wood);
    b.blob(0.f,0.f,float(g+4),1.6f,1.f,1.f,[&](int u,int v,int h,Rgb &c,unsigned char &){(void)v;c=((u+h)&1)?b.shine():rgb(240,200,190);return true;});
    b.scenery(0,1,46);
}
inline void starfish(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    b.blob(0.f,0.f,float(g),2.5f,2.f,2.f,[&](int u,int v,int h,Rgb &c,unsigned char &){if(h<=g)return false;c=b.vary(b.main(),u,v,h,6);return true;});
    static const signed char at[5][3]={{-1,0,2},{1,1,2},{0,-1,2},{2,0,1},{-2,1,1}};
    for(int k=0;k<5;++k)b.put(at[k][0],at[k][1],g+at[k][2]+1,k%2?orange():(k%3?violet():b.accent()));
}
inline void pearlClam(Build &b){
    const int g=b.middle(2);b.flatten(2,g,2);
    clam(b,0,0,2,true,rgb(206,190,200),b.shine());
    b.glow(0,0,g+2,rgb(250,240,250));
    b.chest(0,2,0);
}
inline void throne(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    footing(b,-1,-1,1,1,g+1,b.accent());
    box(b,-1,-2,1,-2,g+2,g+5,shade(b.accent(),-10));
    b.put(-1,-1,g+2,shade(b.accent(),-6));b.put(1,-1,g+2,shade(b.accent(),-6));
    b.glow(0,-2,g+6,b.shine());b.glow(-1,-2,g+5,orange());b.glow(1,-2,g+5,violet());
}
inline void anchor(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    const Rgb ir=rgb(86,82,90);
    for(int h=g+1;h<=g+7;++h)b.put(0,0,h,ir);
    for(int u=-2;u<=2;++u)b.put(u,0,g+6,ir);
    b.put(-2,0,g+1,ir);b.put(2,0,g+1,ir);b.put(-1,0,g+1,ir);b.put(1,0,g+1,ir);b.put(-2,0,g+2,ir);b.put(2,0,g+2,ir);
    b.put(0,0,g+8,shade(ir,10));b.put(0,1,g+8,shade(ir,10));
    for(int k=0;k<5;++k)b.put(1+k/2,1+k,gnd(b,1+k/2,1+k)+1,shade(ir,-8));
    staghorn(b,-2,-2,2,b.accent(),3);
}
inline void polypPool(Build &b){
    const int g=b.middle(2);b.flatten(3,g,2);
    for(int v=-1;v<=1;++v)for(int u=-1;u<=1;++u)b.pool(u,v,g,1);
    for(int k=0;k<8;++k){const float a=float(k)*.785f;const int u=int(std::lround(std::cos(a)*2.f)),v=int(std::lround(std::sin(a)*2.f));b.glow(u,v,gnd(b,u,v)+1,k%2?b.shine():b.accent());}
}
const wchar_t *const tridentTexts[]={L"Read the scratched shell",L"Here sleeps a spear of the reef, who held the channel until the tide went out for good."};
inline void trident(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    heap(b,0,0,2.f,1,b.accent(),orange(),3);
    const Rgb br=rgb(176,140,80);
    for(int h=g+1;h<=g+8;++h)b.put(0,0,h,br);
    for(int u=-1;u<=1;++u)b.put(u,0,g+7,br);
    b.put(-1,0,g+8,br);b.put(1,0,g+8,br);b.put(-1,0,g+9,shade(br,20));b.put(1,0,g+9,shade(br,20));b.put(0,0,g+9,shade(br,20));
    b.read(0,2,45,0);
}
inline void kelpCurtain(Build &b){
    const int g=b.middle(3);b.flatten(3,g,2);
    // dried kelp hanging from the roof in a curtain, the strands stopping short of the floor
    for(int u=-3;u<=3;++u){
        const int top=b.roof(u,0);if(top<=-999)continue;
        const int len=std::max(2,top-g-3-int(b.hash(u,1)%3u));
        for(int k=1;k<=len;++k)b.put(u,(u&1),top-k,(k%3)?kelp():shade(kelp(),-16),Leaf);
        b.glow(u,(u&1),top-len-1,b.shine());
    }
}
constexpr Def set[]={
    {"coral.fanforest",L"The Great Fan Forest","Fan coral as tall as trees stands in the shallows between white sand paths.",
     Large,FitRegion,34,18,10,0,&fanForest,{},nullptr},
    {"coral.golemreef",L"The Living Reef","A ring of reef round a sandy floor, and part of the reef gets up and walks.",
     Large,FitRegion,34,14,8,2,&golemReef,{},nullptr},
    {"coral.clams",L"The Giant Clam Lagoon","Giant clams lie open round a lagoon, and a slab by the shore counts them.",
     Large,FitRegion,34,12,9,0,&clamLagoon,{PuzzleOrder,4,"0213",0,L"The clams snap shut together. The count was wrong.",L"The great clam yawns open."},clamTexts},
    {"coral.wreck",L"The Sunken Wreck","A ship that sank when this was sea still lies where it settled.",
     Large,FitRegion,34,20,9,1,&wreck,{},nullptr},
    {"coral.atoll",L"The Merfolk Atoll","A merfolk shrine stands on an island inside a ring of coral.",
     Large,FitRegion,34,14,9,0,&atoll,{},shrineTexts},
    {"coral.shellbed",L"The Shell Bed","Old shells lie piled high, and the biggest one is lived in.",
     Medium,FitFloor,9,8,8,1,&shellBed,{},nullptr},
    {"coral.braingarden",L"The Brain Coral Garden","Brain corals grow in rows like a tended garden.",
     Medium,FitFloor,9,6,8,0,&brainGarden,{},nullptr},
    {"coral.anemones",L"The Anemone Bed","Anemones sway on the reef, and something larger hides among them.",
     Medium,FitFloor,8,6,8,0,&anemones,{},nullptr},
    {"coral.diver",L"The Pearl Diver's Camp","A diver's camp beside a deep pool, the baskets full of shells.",
     Medium,FitFloor,9,8,7,0,&diverCamp,{},diverTexts},
    {"coral.arch",L"The Coral Arch","A coral arch spans a channel in the reef.",
     Medium,FitFloor,7,13,7,0,&coralArch,{},nullptr},
    {"coral.tidepools",L"The Tide Pool Terraces","Pools step down the reef, each fed by the one above.",
     Medium,FitFloor,8,7,7,0,&tidePools,{},nullptr},
    {"coral.bleached",L"The Bleached Reef","The coral here died white, and a ship's bell lies among it.",
     Medium,FitFloor,8,8,7,0,&bleached,{},nullptr},
    {"coral.conch",L"The Conch Horn","A great conch rests on a driftwood stand.",
     Small,FitFloor,3,6,8,0,&conch,{},nullptr},
    {"coral.starfish",L"Starfish Rock","Starfish of every colour crowd a single rock.",
     Small,FitFloor,3,6,8,0,&starfish,{},nullptr},
    {"coral.pearl",L"The Pearl Clam","A lone clam lies open with a pearl inside.",
     Small,FitFloor,3,5,7,0,&pearlClam,{},nullptr},
    {"coral.throne",L"The Coral Throne","A seat has grown out of the reef.",
     Small,FitFloor,3,8,7,0,&throne,{},nullptr},
    {"coral.anchor",L"The Lost Anchor","A ship's anchor stands driven into the sand, far from any ship.",
     Small,FitFloor,3,10,7,0,&anchor,{},nullptr},
    {"coral.polyps",L"The Polyp Pool","A tiny pool is lit pink by the polyps round its rim.",
     Small,FitFloor,3,5,7,0,&polypPool,{},nullptr},
    {"coral.trident",L"The Trident Grave","A trident is planted upright in the coral as a grave marker.",
     Small,FitFloor,3,11,7,0,&trident,{},tridentTexts},
    {"coral.kelp",L"The Kelp Curtain","Dried kelp hangs from the roof like a curtain.",
     Small,FitFloor,4,8,7,0,&kelpCurtain,{},nullptr},
};
}   // namespace coral

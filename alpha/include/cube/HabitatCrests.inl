// Joint-local secondary anatomy. Included by VigilRosterArt.h.
// Work from the actual hide at the root of each growth, not a sprite size.
// The same feature can follow a free-standing head or a beetle's single
// combined shell, without painting over the eyes or cinematic jaw.
namespace crests {
enum Shape {
    Bare, Fern, Bracken, Blossom, Buds, Thorns, Tuft, Branch, Holly, Husk, Wingnuts, Conk, Morel,
    Quartz, Shale, IceFan, Sleet, Coal, Clinker, Ember, Spur, Scythe, Horns, Ivory, Mace, Comb,
    Crown, Cairn, Sun, Crescent, Watch, Lantern, Bell, Spire, Sail, Fins, Antennae, Braid,
    Hood, Feather, Turban, Helm, Tricorn, Visor, Tines, Gear, Links, Pins, Spike, Collar, Quills,
    EarTuft, Pollen, Flukes, Pennant, Scroll, Flask, Shell, Grate, ShapeCount
};
struct Mount {
    Clay &g;
    int x,y,z;
    // Highest occupied cell close to the anchor, preferring the centre
    // over projecting snouts, horns and ear tips.
    static Mount on(Clay &part,int cx=0,int cy=0) {
        for(int r=0;r<=5;++r)for(int dx=-r;dx<=r;++dx)for(int dy=-r;dy<=r;++dy) {
            if((std::max)(std::abs(dx),std::abs(dy))!=r)continue;
            const int x=cx+dx+part.w/2,y=cy+dy+part.d/2;
            if(x<0 || y<0 || x>=part.w || y>=part.d)continue;
            for(int z=part.h-1;z>=0;--z) {
                const auto &v=part.cells[(z*part.d+y)*part.w+x];
                if(v[0] || v[1] || v[2])return {part,cx+dx,cy+dy,z-part.h/2};
            }
        }
        return {part,0,0,part.h};
    }
    void sprout(Shape what,Pigment dye,int n=4) const {
        if(what==Bare || z>=g.h/2)return;
        n=(std::min)(n,g.h-1-g.h/2-z);
        if(n<1)return;
        const Ink dark=dye.cloth,mid=dye.metal,edge=dye.edge,light=dye.fire;
        auto put=[&](int a,int b,int c,Ink col){g.put(x+a,y+b,z+c,col);};
        auto fill=[&](int a,int b,int c,int i,int j,int k,Ink col){g.block(x+a,y+b,z+c,x+i,y+j,z+k,col);};
        auto pen=[&](int a,int b,int c,int i,int j,int k,Ink col,int r=0){g.stroke(x+a,y+b,z+c,x+i,y+j,z+k,col,r);};
        auto bulb=[&](int a,int b,int c,int r,Ink col){g.bevel(x+a,y+b,z+c,r,r,r,col);};
        auto ring=[&](int a,int b,int c,int r,Ink col){g.rim(x+a,y+b,z+c,r,col);};
        auto leaf=[&](int a,int b,int c,int i,int j,int k,Ink col){
            pen(a,b,c,i,j,k,col);
            pen(a,b,c,(a+i)/2,(b+j)/2,(c+k)/2,col,1);
            pen(a,b+1,c,i,j+1,k,shade(col,129));
        };
        switch(what) {
        case Fern: case Thorns: case Bracken:
            pen(0,0,0,0,-3,n,mid,1);
            for(int s:{-1,1})for(int u=1;u<=(what==Bracken?4:2);++u) {
                int i=s*(u+1),j=what==Thorns?-u:u-4,k=what==Thorns?n-u:n-u/2;
                if(what==Thorns)pen(0,-1,1,i,j,k,edge);
                else leaf(0,-1,1,i,j,k,u%2?mid:edge);
                if(what==Bracken)put(i,j,k+1,light);
            }break;
        case Blossom: case Buds: case Holly: case Pollen:
            for(int s:{-1,1})leaf(0,0,0,3*s,-2,n-2,0x719149);
            if(what==Blossom) {
                for(int i=-2;i<=2;i+=2)for(int j=-2;j<=2;j+=2)
                    if((i==0)!=(j==0))bulb(i,j,n-1,1,edge);
                fill(-1,-1,0,1,1,n-1,mid);bulb(0,0,n,1,light);
            } else {
                int buds=what==Pollen?5:3;
                for(int i=0;i<buds;++i) {
                    int a=i-buds/2,h=n-1-std::abs(a);
                    pen(0,0,0,a,a%2,h,mid);
                    bulb(a,a%2,h,1,what==Holly?0xb63b44:light);
                    put(a,a%2,h+1,edge);
                }
            }break;
        case Tuft:case Husk:case Feather:case Wingnuts:
            for(int i=-1;i<=1;++i) {
                int a=what==Husk?i*2:what==Wingnuts?i*6:i+3;
                int b=what==Tuft?-5:what==Husk?0:-3;
                int h=n-(what==Feather?i+1:std::abs(i));
                leaf(0,0,0,a,b,h,i==0?mid:edge);
                if(what==Wingnuts)bulb(a/2,b,h-1,1,light);
            }
            if(what==Feather)pen(-1,1,0,3,-2,n,light);
            break;
        case Branch:case Tines:case Ivory:
            for(int s:{-1,1}) {
                int side=what==Ivory?3:5;
                pen(0,0,0,side*s,-1,n-1,what==Ivory?bone:mid,1);
                pen(2*s,0,1,2*s,1,n-1,edge);
                pen(side*s,-1,n-1,(side-1)*s,1,n+1,edge);
                if(what==Branch) {
                    leaf(3*s,0,2,6*s,1,n-1,0x91af51);
                    bulb(2*s,2,n-2,1,0xc66541);
                }
            }break;
        case Conk:case Morel:
            fill(-1,-1,0,1,1,n-2,bone);
            if(what==Morel) {
                g.bevel(x,y,z+n-2,2,2,3,mid);
                for(int i=-1;i<=1;++i)for(int j=-1;j<=1;++j)
                    put(i,2,n-2+j,((i+j)%2)?edge:dark);
            } else {
                for(int i=-3;i<=3;++i)for(int j=-3;j<=3;++j) {
                    int r=i*i+j*j;if(r>10)continue;
                    put(i,j,n-3,edge);put(i,j,n-r/4-1,r<2?light:mid);
                }
            }break;
        case Quartz:case IceFan:case Sleet:case Shale:case Coal:case Clinker:case Cairn:
            for(int i=-1;i<=1;++i) {
                int a=i*(what==IceFan?5:what==Shale?3:2);
                int h=n-std::abs(i)*(what==Sleet?3:1);
                if(what==Coal || what==Shale || what==Clinker)h-=i==0?2:0;
                h=(std::max)(1,h);
                pen(i,0,0,a,-1,h-1,mid,1);
                pen(i,1,0,a,0,h-1,what==Coal?light:edge);
                put(a,-1,h,light);
            }
            if(what==Cairn || what==Shale) {
                fill(-4,-1,1,4,1,2,dark);fill(-3,-1,3,2,1,3,mid);
                fill(-1,-1,4,1,0,4,edge);
            }
            if(what==Clinker)pen(-3,1,0,2,1,n-2,light);
            break;
        case Ember:case Spur:case Scythe:case Spike:case Mace:
            pen(0,0,0,0,what==Spur?2:-1,n-2,mid,1);
            if(what==Mace) {
                bulb(0,0,n-1,2,mid);
                for(int i:{-1,1})pen(0,0,n-1,3*i,0,n-1,edge);
            } else if(what==Scythe) {
                pen(0,-1,n-2,0,2,n,edge,1);pen(0,2,n,0,5,n-2,edge);
            } else if(what==Ember) {
                for(int s:{-1,1})pen(s,0,0,s*2,-1,n-1,light);
                pen(0,1,1,0,-2,n,edge);
            } else pen(0,0,1,0,what==Spur?4:-2,n,edge);
            break;
        case Horns:case EarTuft:case Fins:case Flukes:case Quills:
            for(int s:{-1,1}) {
                int tip=s*(what==EarTuft?4:6),y2=what==Flukes?-4:what==Horns?2:-1;
                pen(0,0,0,tip,y2,n-1,mid,1);
                pen(s,1,0,tip,y2+1,n,edge);
                if(what==Fins || what==Flukes)
                    for(int i=1;i<=3;++i)pen(s,0,0,tip-i*s,y2-i,n-i,shade(mid,80+8*i));
                if(what==Quills || what==EarTuft)
                    for(int i=0;i<=2;++i)pen(s,0,0,tip-i*s,1-i,n+1-i,light);
                if(what==Horns)pen(tip,y2,n-1,tip-s,y2+1,n+1,edge);
            }break;
        case Comb:case Sail:case Braid:case Grate:
            for(int b=-4;b<=3;++b) {
                int h=(std::max)(1,what==Sail?n-std::abs(b+1):what==Braid?2+(b&1):n-(b&1)*2);
                fill(-1,b,0,1,b,h-1,mid);put(0,b,h,b&1?light:edge);
                if(what==Grate)fill(-2,b,1,2,b,1,b&1?dark:edge);
            }break;
        case Crown:case Watch:case Visor:case Helm:case Turban:case Hood:case Tricorn:
            for(int a=-4;a<=4;++a)for(int b=-3;b<=3;++b) {
                int r=a*a+b*b;
                if(r>19)continue;
                int h=(n-1)*(20-r)/21;
                if(what==Crown)h=r>=10?(a%2?2:n-1):0;
                if(what==Tricorn)h=b<0?1:1+std::abs(a)/2;
                fill(a,b,0,a,b,h,(what==Hood || what==Tricorn)?dark:mid);
                if(r>=10 || what==Turban)put(a,b,h,what==Turban && (a+b)%2?mid:edge);
            }
            if(what==Hood)pen(0,0,2,0,-4,n,mid,1);
            if(what==Watch)pen(-1,0,2,-3,-1,n,light,1);
            if(what==Visor)fill(-4,2,0,4,4,0,dark);
            if(what==Tricorn)pen(-4,0,1,0,-4,n-1,edge,1);
            if(what==Helm)fill(-1,-3,n-1,1,2,n-1,light);
            bulb(0,3,1,1,light);break;
        case Sun:case Crescent:case Gear:case Links:case Shell:
            pen(0,0,0,0,0,1,edge);if(what!=Crescent)ring(0,0,3,2,mid);
            if(what==Shell) {
                bulb(0,0,3,2,dark);ring(0,1,3,2,edge);ring(0,2,3,1,mid);put(1,2,4,light);
            } else if(what==Crescent) {
                pen(0,0,1,-2,0,3,edge);pen(-2,0,3,0,0,5,edge);
                pen(-1,0,2,-1,0,4,mid);put(0,1,1,light);
            } else if(what==Links) {
                ring(-2,1,2,1,edge);ring(2,1,2,1,edge);
            } else {
                for(int a:{-1,1})for(int b:{-1,1})pen(a,0,3+b,2*a,0,3+2*b,edge);
                if(what==Sun)bulb(0,0,3,1,light);
                else for(int s:{-1,1})put(3*s,0,3,mid);
            }break;
        case Lantern:case Bell:case Spire:case Scroll:case Flask:
            pen(0,0,0,0,0,3,mid,1);
            if(what==Bell) {
                fill(-2,-1,1,2,1,1,edge);ring(0,0,4,1,dark);
                put(0,1,0,light);pen(-1,1,2,-1,1,3,light);
            } else if(what==Spire) {
                pen(0,0,2,0,0,n,light);fill(-2,0,2,2,0,2,edge);bulb(0,0,3,1,light);
            } else if(what==Scroll) {
                fill(-3,-1,1,3,1,2,bone);fill(-1,-1,1,1,1,2,mid);
                pen(-3,0,3,3,0,3,edge);put(0,2,2,light);
            } else if(what==Flask) {
                bulb(0,0,2,2,light);bulb(0,0,4,1,mid);put(0,1,5,bone);
            } else {
                fill(-1,-1,1,1,1,3,light);
                for(int s:{-1,1})fill(s,1,1,s,1,3,dark);
                fill(-2,0,4,2,1,4,edge);put(0,0,5,dark);
            }break;
        case Pennant:
            pen(0,0,0,0,0,n,edge);
            for(int i=1;i<=5;++i)pen(0,-i,n-i/3,0,-i,n-2-i/3,i==4?light:mid);
            break;
        case Antennae:case Pins:
            for(int s:{-1,1}) {
                int a=what==Pins?2:4;pen(0,0,0,s*a,-1,n-1,mid);bulb(a*s,-1,n,1,edge);
                put(a*s,0,n,light);
            }break;
        case Collar:
            fill(-3,-2,0,3,2,1,dark);fill(-3,1,1,3,2,1,mid);
            for(int s:{-1,1})bulb(3*s,1,2,1,edge);
            put(0,2,1,light);break;
        default:break;
        }
    }
};

// Relatives that share a skeleton need to read at fighting distance even
// in silhouette. Keep the jaw free and move the dorsal growth with the rib
// cage. The articulated wings, feet and antlers are left to each species.
struct Pair { Shape head,back; };
inline Pair traits(int k) {
    switch(k) {
    case 32:return {Tuft,Shale};          // Barrow Mole
    case 33:return {Husk,Quills};
    case 34:return {EarTuft,Ivory};
    case 35:return {Quartz,IceFan};
    case 36:return {Buds,Husk};
    case 37:return {Bare,Grate};
    case 38:return {Thorns,Comb};
    case 39:return {Bare,Clinker};
    case 40:return {Pins,Lantern};
    case 42:return {Bare,Gear};
    case 44:return {Hood,Shale};
    case 45:return {Comb,Bare};
    case 46:return {Helm,Collar};
    case 49:return {EarTuft,Cairn};
    case 50:return {Holly,Branch};        // Orchard Stag
    case 51:return {Tuft,Buds};
    case 52:return {Husk,Holly};
    case 53:return {Spur,Ember};
    case 54:return {Holly,Bare};
    case 55:return {Mace,Links};
    case 56:return {Shale,Bare};
    case 60:return {Sleet,IceFan};
    case 61:return {Coal,Clinker};
    case 62:return {Tuft,Bare};
    case 63:return {Feather,Bell};
    case 65:return {Horns,Branch};
    case 66:return {Cairn,Shale};
    case 67:return {Bare,Husk};
    case 68:return {Fern,Sail};
    case 69:return {Braid,Tuft};
    case 70:return {Bracken,Fern};
    case 71:return {Bare,Coal};
    case 73:return {Tuft,Wingnuts};
    case 74:return {Feather,Bracken};
    case 75:return {Braid,Husk};
    case 77:return {Pins,Conk};
    case 78:return {Quartz,Pins};
    case 79:return {Fins,Sail};
    case 80:return {Tuft,Thorns};
    case 81:return {Sleet,Quartz};
    case 82:return {Spire,Grate};
    case 83:return {Antennae,Bell};
    case 84:return {Bare,Bell};
    case 85:return {Fins,Shell};
    case 86:return {Bare,Shale};
    case 87:return {Bare,Shell};
    case 89:return {Fins,Pollen};
    case 90:return {Husk,Spur};
    case 91:return {Ivory,Quills};
    case 92:return {Scythe,Bare};
    case 93:return {Ivory,Tines};
    case 94:return {Scythe,Comb};
    case 97:return {Ember,Clinker};       // Kiln Newt
    case 98:return {Bare,Spike};
    case 101:return {Coal,Ember};
    case 103:return {Quartz,Sleet};
    case 104:return {IceFan,Spike};
    case 105:return {Bare,Ember};
    case 106:return {Sleet,Husk};
    case 107:return {Bare,IceFan};
    case 109:return {Spire,Sun};
    case 110:return {Pins,Crescent};
    case 111:return {Bare,Sun};
    case 112:return {Pins,Flukes};
    case 113:return {Pins,Gear};
    case 114:return {Bare,Grate};
    case 116:return {Spur,Gear};
    case 118:return {Bracken,Bare};
    case 119:return {Bare,Flukes};
    case 120:return {Watch,Scroll};
    case 121:return {EarTuft,Crescent};
    case 122:return {Visor,Grate};
    case 123:return {Sun,Feather};
    case 124:return {Pollen,Tuft};
    case 125:return {Ember,Conk};
    case 126:return {Spike,Quartz};
    case 127:return {Bare,Tuft};
    case 128:return {Pins,Scroll};
    case 130:return {Bare,Links};
    case 131:return {Pins,Comb};
    case 133:return {Bare,Flukes};
    case 134:return {Clinker,Shale};
    case 136:return {Husk,Buds};
    case 137:return {Holly,Sleet};
    case 138:return {Husk,Ember};
    case 139:return {Bare,Fern};
    case 140:return {EarTuft,Quills};
    case 141:return {Tuft,Gear};
    case 142:return {Thorns,Branch};
    case 143:return {Buds,Bare};
    case 144:return {Spike,Quills};
    case 145:return {Feather,Quills};
    case 147:return {Antennae,Buds};
    case 148:return {Clinker,Husk};
    case 149:return {Husk,Cairn};
    case 150:return {Bare,Cairn};
    case 151:return {Braid,Pennant};
    case 153:return {Fern,Husk};
    case 154:return {Crown,Links};
    case 155:return {Bare,Sun};
    case 156:return {Sun,Scythe};
    case 157:return {Collar,Links};
    case 158:return {Antennae,Fern};
    // Reflections and doubles deliberately share the principal's shape.
    case 163:return {Fins,Bare};
    case 164:return {Spire,Bare};
    case 165:return {Husk,Shell};
    case 166:return {Tuft,Fern};
    case 167:return {EarTuft,Crown};
    case 172:return {Shale,Thorns};
    case 173:return {EarTuft,Sleet};
    case 174:return {Horns,Bell};
    case 175:return {Pins,Husk};
    case 176:return {Sun,Comb};
    case 177:return {Crescent,Flukes};
    case 178:return {Bare,Fins};
    case 179:return {Bare,Antennae};
    case 180:return {Shale,Cairn};
    case 181:return {Bare,Sun};
    case 182:return {Scythe,Spur};
    case 183:return {Helm,Spike};
    case 184:return {Sleet,Pins};
    case 185:return {Thorns,Conk};
    case 186:return {Quartz,Flukes};
    case 187:return {Spike,Husk};
    case 188:return {Crown,Buds};
    case 189:return {Bare,Antennae};
    default:return {Bare,Bare};
    }
}
inline void kin(Clay &face,Clay &body,int k,Pigment color) {
    const auto t=traits(k);
    if(t.head!=Bare)Mount::on(face,0,-1).sprout(t.head,color);
    if(t.back!=Bare)Mount::on(body,0,-3).sprout(t.back,color,5);
}
}

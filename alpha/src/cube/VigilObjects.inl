// Device-owned, native voxel meshes reused by ground drops, the belt and the item page.
#include "cube/VigilRosterArt.h"
namespace cube::vigil {
using ObjectShelf=std::map<Relic,art::Piece>;
static std::map<IDirect3DDevice9 *,ObjectShelf>& shelves() {
    static std::map<IDirect3DDevice9 *,ObjectShelf> data;
    return data;
}
void discardModels(IDirect3DDevice9 *device) {shelves().erase(device);}
static Sprite *objectModel(IDirect3DDevice9 *device,Relic id) {
    using art::Clay;
    if(!device||id==Relic::Total)return nullptr;
    auto &cache=shelves()[device];
    if(auto it=cache.find(id);it!=cache.end())return it->second.get();
    constexpr unsigned brass=0xb47635,gilt=0xffcd6a,ivory=0xffefc1,steel=0x8793ae,coal=0x302331,
        wood=0x713b20,linen=0xd0b792,silver=0xcbdef5,gore=0x831d26,fire=0xf6571a;
    #include "VigilFurnishings.inl"
    Clay m(23,17,25);
    auto band=[&](int z,int radius,unsigned ink,int inner=0) {
        for(int a=-radius;a<=radius;++a)for(int b=-radius;b<=radius;++b) {
            int r=a*a+b*b;
            if(r<=radius*radius+radius && r>=inner*inner)m.put(a,b,z,ink);
        }
    };
    auto orb=[&](int x,int y,int z,int size,unsigned color) {
        for(int dx=-size;dx<=size;++dx)for(int dy=-size;dy<=size;++dy)for(int dz=-size;dz<=size;++dz)
            if(dx*dx+dy*dy+dz*dz<=size*(size+1))m.put(x+dx,y+dy,z+dz,color);
    };
    auto disc=[&](int x,int y,int z,int radius,unsigned ink) {
        for(int a=-radius;a<=radius;++a)for(int b=-radius;b<=radius;++b)
            if(a*a+b*b<=radius*(radius+1))m.put(x+a,y,z+b,ink);
    };
    #include "VigilGoodsArt.inl"
    switch(id) {
    case Relic::Cordial:case Relic::EmptyFlask:case Relic::Azure: {
        const bool frost=id==Relic::Azure,empty=id==Relic::EmptyFlask;
        const unsigned amber=empty?0x64563e:frost?0x317bde:0xff8b10;
        const unsigned glint=empty?0x857862:frost?0x91efff:0xffe337;
        constexpr int r[]={4,5,6,7,7,7,7,7,6,6,5,4,3,3,3,4,4,3,3,3};
        for(int n=0;n<20;++n) {
            auto pigment=n==0||n==10||n==15?brass:n==16?gilt:n>16?wood:n==3||n==4?glint:amber;
            band(n-10,r[n],pigment);
        }
        for(int d:{-1,1}) {
            m.stroke(3*d,7,-7,5*d,6,-4,glint);
            m.stroke(5*d,6,-4,d,6,0,glint);
            m.stroke(0,7,-9,3*d,7,-6,brass);
            m.stroke(-4*d,-6,0,4*d,-6,-7,glint);
        }
        m.stroke(-3,7,-4,-2,6,-1,ivory);m.put(-2,5,1,ivory);
        for(int z=1;z<5;++z)m.put(-2,4,z,glint);
        band(9,2,0xbb8151);
        break;
    }
    case Relic::FlaskShard: {
        // Two curved walls of a flask, an open broken lip, gold caught in a fracture.
        constexpr int teeth[]={-1,2,4,9,10,6,4,5,2,4,7,4,1,0};
        for(int j=0;j<14;++j) {
            int x=j-7,y=3-x*x/10;
            for(int z=-9+std::abs(x)/2;z<=teeth[j];++z) {
                unsigned tone=z==teeth[j]?ivory:z>3?gilt:z<=-6?0xbd5013:
                    ((j+z+10)%7<=1)?0xffcf2c:0xf78818;
                m.block(x,y-2,z,x,y,z,tone);
            }
        }
        m.stroke(-6,1,-5,-3,4,-3,ivory);
        m.stroke(-3,4,-3,1,4,-1,gilt);m.stroke(1,4,-1,-1,4,3,ivory);
        m.stroke(-1,4,3,3,3,4,gilt);m.block(-4,3,-8,4,4,-8,brass);
        break;
    }
    case Relic::OrchardBell: {
        // Flared, hollow lip and seed clapper. The suspension loop stays open.
        constexpr int width[]={7,7,6,5,5,5,5,5,5,5,4,4,3,2};
        for(int n=0;n<14;++n) {
            const int w=width[n];
            band(n-7,w,n==0||n==3||n==11?gilt:brass,w-1);
            if(n>=4&&n<=9)m.put(-2,w-1,n-7,ivory);
        }
        m.block(-1,-1,-8,1,1,6,wood);
        orb(0,0,-8,2,0xe97d2a);
        for(int side:{-1,1})m.block(2*side,-1,6,2*side,1,9,gilt);
        m.block(-2,-1,10,2,1,10,brass);
        m.stroke(1,1,8,6,1,5,0x649254,1);
        m.stroke(1,1,8,5,1,8,0x91b64e);
        break;
    }
    case Relic::Standard:case Relic::Envoy:case Relic::Scrap: {
        bool scrap=id==Relic::Scrap;
        unsigned cloth=scrap?0x848899:id==Relic::Standard?0x992531:0xdfd4c0;
        if(!scrap) {
            m.block(-8,-1,-11,-7,0,10,wood);orb(-7,0,10,2,gilt);m.block(-8,-1,7,9,0,8,brass);
        }
        for(int x=-7;x<=8;++x) {
            const int y=int(1.6f*std::sin(x*.7f));
            for(int z=-7+(x*x+5)%5;z<=7;++z) {
                auto c=scrap?(z< -std::abs(x)/2?0x464056u:z<1?0x9491a0u:silver):
                    ((std::abs(x)+std::abs(z-2)==4||x==0||std::abs(x)==7)?brass:cloth);
                m.block(x,y,z,x,y+1,z,c);
            }
        }
        if(!scrap)m.stroke(-4,3,1,4,3,1,gilt);
        break;
    }
    case Relic::Doll:case Relic::Gesture: {
        const unsigned coat=id==Relic::Doll?0x7a81ae:0x53615b;
        orb(0,0,5,4,silver);m.bevel(0,2,5,3,3,3,linen);
        for(int d:{-1,1}) {
            m.put(2*d,5,5,coal);m.stroke(d,0,1,6*d,1,-3,steel,1);
            m.stroke(6*d,1,-3,4*d,4,-2,ivory,1);
            if(id==Relic::Gesture)m.stroke(d,0,7,5*d,-1,10,gilt,1);
        }
        for(int z=-9;z<=1;++z)band(z,3-z/3,z==-8?gilt:coat);
        m.put(0,4,0,brass);
        break;
    }
    case Relic::Basin:case Relic::Bell:case Relic::Goblet: {
        bool bell=id==Relic::Bell;
        int flip=bell?-1:1;
        for(int z=-9;z<8;++z) {
            int r=z<-7?5:z<0?2:4+z/2;
            if(id==Relic::Basin&&z<0)r=4;
            band(z*flip,r,z==7||z==-9||z==0||z==4?gilt:brass,z>0?r-1:0);
        }
        if(bell)orb(0,0,-8,2,coal);
        else band(5,5,id==Relic::Basin?0x451d2e:gore);
        break;
    }
    case Relic::Cell:case Relic::Prison:case Relic::Archives:case Relic::Key: {
        unsigned metal=id==Relic::Prison?0x99472c:id==Relic::Archives?gilt:id==Relic::Key?silver:steel;
        int n=int(id)%3;
        for(int y=-1;y<=1;++y) {
            m.rim(0,y,6,4,metal);m.rim(0,y,6,3,metal);
            if(id==Relic::Archives){m.rim(4,y,7,2,brass);m.rim(-4,y,7,2,brass);}
        }
        m.block(-1,-1,-10,1,1,1,metal);m.block(-2,-1,0,2,1,1,brass);
        m.block(2,0,-9,5+n,1,-8,metal);m.block(2,0,-6,4-n,1,-5,metal);break;
    }
    case Relic::Watchers:case Relic::Orra:case Relic::Brann:case Relic::Princes:case Relic::Ash: {
        if(id==Relic::Ash) {
            for(int z=-8;z<-4;++z)band(z,7-(z+8),z==-6?0x935036:coal);
            break;
        }
        // A pair of folded ribbons and the wax impression of each guild.
        const int n=int(id)-int(Relic::Watchers);
        constexpr unsigned wax[]={0x42885b,0x92ced2,0xbf6432,0x7360b2};
        const unsigned shade=art::shade(wax[n],60),lip=art::shade(wax[n],126);
        for(int side:{-1,1})for(int z=0;z<=11;++z) {
            const int x=side*(2+z/3);
            for(int dx=-2;dx<=2;++dx)if(z<10+std::abs(dx))
                m.block(x+dx,-1,-z,x+dx,0,-z,std::abs(dx)==2?gilt:shade);
        }
        for(int y=-2;y<=2;++y)disc(0,y,2,8-std::abs(y)/2,y<0?shade:wax[n]);
        for(int side:{-1,1}) {
            const int y=side*3;
            m.rim(0,y,2,7,lip);
            m.rim(0,y,2,6,shade);
            if(n==0) {
                for(int d:{-1,1}) {
                    m.stroke(d,y,-2,d*2,y,5,ivory);
                    m.stroke(d*2,y,1,d*4,y,3,ivory);
                    m.block(d*2,y,4,d*3,y,6,gilt);
                }
            } else if(n==1) {
                m.rim(0,y,2,4,0x285f75,1);
                m.stroke(4,y,2,1,y,4,0x285f75);
                m.stroke(1,y,4,-1,y,3,0x285f75);
                m.stroke(-1,y,3,0,y,1,0x285f75);
                m.put(1,y,1,0x285f75);
            } else if(n==2) {
                for(int d:{-1,1}) {
                    m.block(d,y,-2,d*3,y,-1,gilt);
                    m.stroke(d*3,y,-1,d*4,y,4,ivory);
                    m.put(d*4,y,0,gilt);m.put(d*2,y,4,gilt);
                }
                m.stroke(0,y,1,0,y,6,gilt);m.put(1,y,3,gilt);
            } else {
                for(int d:{-1,1}) {
                    m.stroke(-d*3,y,-2,d*4,y,5,ivory);
                    m.stroke(0,y,2,d*3,y,6,ivory);
                    m.stroke(d*2,y,2,d*4,y,4,linen);
                }
            }
        }
        break;
    }
    case Relic::Bone: {
        // Merrin's locket, a silver case with a pressed cider blossom.
        m.rim(0,0,6,2,brass);
        for(int d:{-1,1}) {
            m.stroke(d,0,7,7*d,0,11,brass);
            for(int j=1;j<=3;++j)m.put(2*d*j,0,7+j,gilt);
        }
        for(int y=-2;y<=2;++y)disc(0,y,-3,7-std::abs(y)/2,y?steel:silver);
        for(int d:{-1,1}) {
            const int y=d*3;
            disc(0,y,-3,6,0x403455);m.rim(0,y,-3,6,silver);
            m.stroke(-2,y,-7,0,y,-3,0x74a848);
            m.stroke(-2,y,-6,-4,y,-5,0xadca64);
            for(int x:{-1,1}) {
                m.block(x*2,y,-4,x*3,y,-3,0xf89eae);
                m.block(x,y,-1,x*2,y,0,0xffc8cf);
            }
            m.block(-1,y,-5,1,y,-4,0xf7adcb);
            disc(0,y,-2,1,gilt);
        }
        m.block(-7,-1,-5,-6,1,-1,brass);m.block(6,-1,-4,7,1,-2,gilt);
        break;
    }
    case Relic::Armour:
        for(int z=-8;z<=7;++z)band(z,int(8-std::abs(z)*.55f),z%4?steel:silver);
        m.block(-5,6,2,5,7,3,coal);
        for(int x=-4;x<=4;x+=2)m.block(x,7,2,x,8,3,brass);
        orb(0,0,8,2,brass);break;
    case Relic::Eyes:
        // Smoke glass with brass rims, a sprung bridge and folded arms.
        m.block(-2,-1,2,2,1,3,gilt);
        for(int d:{-1,1}) {
            const int x=d*5;
            m.stroke(d*9,-1,2,d*8,-5,1,brass);
            m.stroke(d*8,-5,1,-d*3,-6,-3,brass);
            m.stroke(-d*3,-6,-3,-d*6,-6,-2,wood);
            for(int y=-1;y<=1;++y) {
                disc(x,y,1,4,0x292846);m.rim(x,y,1,4,y==1?gilt:brass);
            }
            disc(x,2,1,3,0x364974);
            m.stroke(x-2,2,1,x,2,3,silver);
            m.stroke(x-1,2,0,x+1,2,2,0x619ed0);
            m.put(x+1,2,-1,0x8774b8);
            m.block(9*d,-1,1,10*d,0,3,brass);m.put(10*d,1,2,ivory);
        }
        break;
    case Relic::Blood: {
        // An open, squat inkwell with one loaded brush propped in the lip.
        constexpr unsigned ink=0x222484,glaze=0x365ac2;
        band(-9,5,brass);band(-8,6,gilt);
        for(int z=-7;z<=-2;++z)band(z,z==-2?6:7,z==-3?ink:glaze);
        band(-1,5,brass);band(0,5,gilt,4);band(0,3,ink);
        band(1,5,brass,4);band(1,3,0x3549cd);
        for(int d:{-1,1}) {
            m.stroke(-4,d*6,-6,-4,d*6,-4,silver);
            m.stroke(-3,d*7,-5,-3,d*7,-3,0x82ceff);
            m.stroke(1,d*7,-5,3,d*7,-4,0x849bff);
        }
        m.put(-2,1,1,silver);m.put(-1,2,1,0x7aa7ff);
        m.stroke(1,0,1,3,0,4,ink,1);
        m.stroke(3,0,4,4,0,5,linen,1);
        m.stroke(4,0,5,5,0,6,brass,1);
        m.stroke(5,0,6,9,0,11,wood,1);
        m.stroke(5,1,5,9,1,11,gilt);
        break;
    }
    case Relic::Egg:
        for(int z=-8;z<10;++z) {
            int r=z>0?7-2*z/3:7-z*z/12;
            band(z,r,linen);
            m.put(-r/2,r,z,z<0?brass:ivory);
        }
        art::fracture(m,1,7,3,coal);
        break;
    default:
        m.bevel(0,0,-5,6,5,4,0x453e4e);band(-3,5,brass);
        for(int a:{-1,1})m.stroke(0,0,-4,a*3,0,4,silver,1);
        orb(0,0,4,3,ivory);m.stroke(0,0,5,1,0,10,silver);break;
    }
    auto &piece=cache[id];piece=m.bake(device);
    return piece.get();
}
Sprite *supplySprite(IDirect3DDevice9 *device,int n){return objectModel(device,objectId(n));}
Sprite *model(GameController &g,Relic id) {return objectModel(g.m_device,id);}
Sprite *heldCordial(Sprite *ordinary,bool azure) {
    return drawingCampaign&&ordinary?objectModel(ordinary->m_device,azure?Relic::Azure:Relic::Cordial):ordinary;
}
}

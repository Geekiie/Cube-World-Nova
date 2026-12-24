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
    #include "VigilGoodsArt.inl"
    switch(id) {
    #include "VigilHearth.inl"
    case Relic::Estus:case Relic::EmptyFlask:case Relic::Ashen: {
        const bool frost=id==Relic::Ashen,empty=id==Relic::EmptyFlask;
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
    case Relic::Coil:
        for(int n=-11;n<=4;++n) {
            int a=int(std::round(1.5f*std::sin(.9f*n)));
            m.block(a-1,-1,n,a+1,1,n,coal);
            m.put(a,1,n,n%3?fire:gilt);m.put(-a,-1,n,brass);
        }
        m.block(-6,-1,4,6,1,5,steel);
        for(int side:{-1,1})m.stroke(6*side,0,4,7*side,0,2,brass,1);
        m.block(-1,-1,6,1,1,10,wood);orb(0,0,11,1,gilt);break;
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
    case Relic::Watchers:case Relic::Aldrich:case Relic::Yhorm:case Relic::Princes:case Relic::Ash: {
        if(id==Relic::Ash) {
            for(int z=-8;z<-4;++z)band(z,7-(z+8),z==-6?0x935036:coal);
            break;
        }
        int n=int(id)-int(Relic::Watchers);
        orb(0,0,-2,6,coal);band(-8,7,wood);
        for(int d:{-1,1}) {m.block(2*d,5,-3,3*d,6,-2,fire);m.put(d,6,-2,gilt);}
        for(int z=0;z<3;++z)band(2+z,6,n==2?steel:n?brass:0x544e52);
        for(int x=-5;x<=5;x+=2) {
            int height=n==0?10-std::abs(x):n==1?6+x%3:n==2?5:5+std::abs(x);
            m.stroke(x,3,3,x,4,height,n==2?steel:gilt);
            if(n==3)m.put(x,4,height,fire);
        }
        break;
    }
    case Relic::Bone:
        m.stroke(-5,0,-7,5,0,7,ivory,1);
        for(int a:{-1,1})for(int b:{-1,1})orb(5*a+2*b,0,7*a-b,2,linen);
        break;
    case Relic::Armour:
        for(int z=-8;z<=7;++z)band(z,int(8-std::abs(z)*.55f),z%4?steel:silver);
        m.block(-5,6,2,5,7,3,coal);
        for(int x=-4;x<=4;x+=2)m.block(x,7,2,x,8,3,brass);
        orb(0,0,8,2,brass);break;
    case Relic::Eyes:
        for(int a:{-1,1}) {
            orb(a*4,0,1,3,linen);orb(a*4,3,1,2,coal);m.put(4*a+1,5,2,silver);
            m.stroke(a*5,0,-2,2*a,0,-7,gore);
        }
        break;
    case Relic::Egg:case Relic::Blood:
        for(int z=-8;z<10;++z) {
            int r=z>0?7-2*z/3:7-z*z/12;
            band(z,r,id==Relic::Egg?linen:z>-4?gore:0x481429);
            m.put(-r/2,r,z,z<0?brass:ivory);
        }
        if(id==Relic::Egg)art::fracture(m,1,7,3,coal);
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
Sprite *heldEmber(Sprite *source) {
    return drawingCampaign&&endingMs>0&&source?objectModel(source->m_device,Relic::Wisp):nullptr;
}
Sprite *heldEstus(Sprite *ordinary,bool ashen) {
    return drawingCampaign&&ordinary?objectModel(ordinary->m_device,ashen?Relic::Ashen:Relic::Estus):ordinary;
}
}

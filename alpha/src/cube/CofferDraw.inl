// Each chest shares its shell with its sleeping mimic and retains the
// original object's network slot, loot and lid clock. Only the two meshes
// change. Cache lifetime follows the other client-only voxel bodies.
namespace coffer {
using namespace vigil::art;
constexpr int W=24,D=16,H=12,L=8;
enum Style { Riveted, Smuggler, Pearl, Ossuary, Forge, Ice, Root, Reliquary, Count };
struct Finish { Ink wood,rim,stud,lining,gem; };
constexpr Finish palette[]={
    {0x845336,0x434955,0xb69a68,0x482f26,0xde5631},
    {0x745338,0x55412d,0xc2a26a,0x373125,0x92c456},
    {0x487882,0xaccac5,0xffd4a6,0x263958,0xff849a},
    {0x493b46,0xb8a68d,0xffe3b4,0x29202d,0x83c460},
    {0x543937,0x33333b,0xb17a4a,0x321b1c,0xff792f},
    {0x41648a,0x93b5c9,0xd6ebe6,0x203054,0x76ece7},
    {0x5b4027,0x455b36,0xa58b4a,0x35271d,0xb8d769},
    {0x692f3a,0xb38943,0xf7d598,0x381c33,0x9a9cef}
};
inline int choose(int look,int x,int y,int z) {
    const unsigned seed=unsigned(x)*0x9e3779b1u ^ unsigned(y)*0x85ebca6bu ^ unsigned(z)*0xc2b2ae35u;
    const auto n=(seed^(seed>>16))%11u;
    const char *name=look>=0 && look<deep_floors::Count ? deep_floors::themes[look].name:"";
    const auto has=[&](const char *s){return std::strstr(name,s)!=nullptr;};
    if(n==0)return Reliquary;
    if(n<3)return n==1?Riveted:Smuggler;
    if(has("Coral") || has("Tide") || has("Flood") || has("Pearl"))return Pearl;
    if(has("Goblin") || has("Warren"))return n%2?Smuggler:Riveted;
    if(has("Crypt") || has("Bone") || has("Grave") || has("Tomb"))return Ossuary;
    if(has("Ice") || has("Snow") || has("Frost") || has("Glaci"))return Ice;
    if(has("Forge") || has("Ember") || has("Magma") || has("Ash"))return Forge;
    if(has("Root") || has("Moss") || has("Fern") || has("Wood"))return Root;
    return int((unsigned(look)*13u+n/3)%Count);
}
template<class Box>
void sculpt(int style,Box &box) {
    const Finish &p=palette[style];
    const auto dark=shade(p.wood,72), light=shade(p.wood,117);
    // Routed interiors, low corner feet, individually bound boards.
    box(1,1,1,22,14,2,dark);
    box(3,3,3,20,12,3,p.lining);
    for(int j=0;j<3;++j) {
        int z=3+j*3;
        Ink plank=j==1?p.wood:light;
        for(int y:{1,13})box(1,y,z,22,y+1,z+2,plank);
        for(int x:{1,21})box(x,3,z,x+1,12,z+2,plank);
        if(j!=2)for(int y:{1,14})box(1,y,z+2,22,y,z+2,dark);
    }
    for(int x:{1,19})for(int y:{1,11}) {
        box(x,y,0,x+3,y+3,2,p.rim);
        box(x,y,10,x+3,y+3,11,p.rim);
    }
    const int band=style==Smuggler?5:style==Reliquary?2:3;
    for(int x:{band,22-band}) {
        for(int y:{0,14}){
            box(x,y,2,x+1,y+1,11,p.rim);
            for(int z:{3,9})box(x,y,z,x+1,y+1,z,p.stud);
        }
    }
    // The roof profile is stepped across the hinge for a vaulted trunk,
    // flat with a raised panel for a strongbox, or fluted like a scallop.
    for(int y=1;y<=14;++y) {
        int a=(std::min)(y-1,14-y);
        int top=style==Pearl?14+a/2:style==Riveted||style==Smuggler||style==Forge?14:14+(std::min)(a,4);
        box(1,y,12,22,y,top,y%3?light:p.wood);
        for(int x:{band,22-band})box(x,y,12,x+1,y,top+1,p.rim);
        if(style==Pearl)for(int x:{6,11,16})box(x,y,top,x+1,y,top+1,p.stud);
    }
    for(int x:{4,17})box(x,15,12,x+2,15,13,p.rim);
    box(10,0,9,13,1,11,p.stud);
    box(10,0,12,13,1,14,p.rim);
    box(11,0,10,12,0,11,p.lining);
    box(11,0,12,12,0,13,p.gem);
    switch(style) {
    case Riveted:
        for(int x:{0,21})for(int y:{1,12}) {
            box(x,y,12,x+2,y+2,15,p.rim);
            box(x+1,y,14,x+1,y,14,p.stud);
        }
        box(8,6,15,15,9,15,p.rim);
        for(int x:{9,13})box(x,7,16,x+1,8,17,p.rim);
        box(9,7,18,14,8,18,p.stud);
        break;
    case Smuggler:
        for(int i=0;i<14;++i) {
            box(i+5,i+1,15,i+6,i+1,16,p.stud);
            box(17-i,i+1,15,18-i,i+1,16,p.rim);
        }
        box(8,4,17,12,11,17,p.gem);
        box(9,6,18,11,8,18,p.lining);
        break;
    case Pearl:
        for(int x:{3,7,11,15,19}) {
            int z=7+std::abs(11-x)/2;
            box(x,0,z,x+1,1,z,p.gem);
            box(x+1,0,z+1,x+2,1,z+1,p.stud);
        }
        box(10,6,18,13,9,18,0xfdeedc);
        box(11,7,19,12,8,19,0xfff9ee);
        break;
    case Ossuary:
        box(8,0,12,15,1,16,p.rim);
        for(int x:{9,13})box(x,0,13,x+1,0,14,p.lining);
        for(int x:{9,11,13})box(x,0,11,x,0,11,p.stud);
        for(int x:{6,16})for(int j=0;j<3;++j)box(x,0,4+2*j,x+1,1,4+2*j,p.rim);
        break;
    case Forge:
        box(1,2,15,22,13,15,p.rim);
        for(int x=6;x<19;x+=3) {
            box(x,4,16,x+1,11,16,p.lining);
            box(x,5,16,x,10,16,p.gem);
            box(x,0,4,x,1,7,p.rim);
        }
        break;
    case Ice:
        for(int x:{2,5,8,14,17,20}) {
            int z=12-(x*7%4);
            box(x,0,z,x+1,1,14,p.stud);
            box(x,0,z-1,x,0,z,p.gem);
            box(x,5,18,x+1,10,19,p.stud);
        }
        break;
    case Root:
        for(int j=0;j<9;++j) {
            box(2+j,0,3+j,3+j,1,3+j,p.rim);
            box(18-j/2,0,3+j,19-j/2,1,3+j,p.rim);
        }
        for(int x:{3,15}) {
            box(x,6,18,x+5,8,18,p.rim);
            box(x+2,7,19,x+4,9,19,p.gem);
        }
        break;
    case Reliquary:
        for(int x:{0,21})for(int y:{0,13}) {
            box(x,y,1,x+2,y+2,11,p.rim);
            box(x,y,12,x+2,y+2,15,p.rim);
            box(x+1,y+1,16,x+1,y+1,17,p.stud);
        }
        for(int j=-3;j<=3;++j) {
            const int r=3-std::abs(j);
            box(11-r,7+j,18,12+r,7+j,18,p.stud);
            if(r)box(12-r,7+j,19,11+r,7+j,19,p.gem);
        }
        break;
    }
}
inline const Body *at(World &world,const plasma::Vector<3,Fixed> &pos,Sprite *source) {
    if(!source || !source->m_device)return nullptr;
    int look=-1,tier=0;
    if(!town_depths::floorMusic(world,pos,look,tier) && !endless_tower::floorMusic(world,pos,look,tier))return nullptr;
    const int k=choose(look,int(pos[0]),int(pos[1]),int(pos[2]));
    auto &set=shelf()[source->m_device][6000+k];
    if(set.chest)return &set;
    Clay tub(W,D,H),lid(W,D,L),closed(W,D,H+L);
    auto box=[&](int x,int y,int z,int u,int v,int t,Ink c) {
        for(int h=z;h<=t;++h) {
            auto &part=h>=H?lid:tub;
            const int alt=h>=H?h-H-L/2:h-H/2;
            part.block(x-W/2,y-D/2,alt,u-W/2,v-D/2,alt,c);
            closed.block(x-W/2,y-D/2,h-(H+L)/2,u-W/2,v-D/2,h-(H+L)/2,c);
        }
    };
    sculpt(k,box);
    set.chest=tub.bake(source->m_device);
    set.skull=lid.bake(source->m_device);
    set.lower=closed.bake(source->m_device);
    return &set;
}
}

// Model-space geometry for the Deepway. Every added piece lives on the
// original actor's animated joint. All peers pick the same cut by roster row.
namespace cube::vigil::art::deep {
namespace db=dungeon_bosses;

// Amberstone's cat. The sockets on the wolf skeleton put the shoulder a
// long way behind the head, so the high withers extend into the skull.
inline const Body *sabre(IDirect3DDevice9 *device) {
    if(!device)return nullptr;
    auto &model=shelf()[device][12000];
    if(model.skull)return &model;
    constexpr Ink amber=0xbc682c, russet=0x84442d, jet=0x36202a, ochre=0xd38738;
    constexpr Ink shale=0x765449, root=0xb79670, ivory=0xffe4b7, flash=0xffb532;
    Clay skull(17,17,21),jaw(17,17,21),torso(17,27,17);
    Clay fore(9,11,13),hind(9,11,13),tail(9,15,11);
    torso.bevel(0,-4,-1,5,6,4,russet,2);
    torso.bevel(0,4,0,6,7,5,amber,2);
    torso.bevel(0,8,2,5,4,4,ochre,2);
    torso.bevel(0,0,-2,4,7,2,jet);
    torso.stroke(0,-8,2,0,9,5,shale,1);
    for(int y=-8;y<=9;y+=2) {
        const int z=y<=-4?4:y<1?5:6;
        torso.block(-1,y,z-2,1,y,z,root);
        torso.put(0,y,z+1,ivory);
    }
    skull.bevel(0,-2,0,6,5,5,russet,2);
    skull.bevel(0,0,1,5,5,4,bone,2);
    skull.bevel(0,3,0,4,3,3,root);
    skull.block(-1,1,4,1,3,5,ivory);
    skull.block(-1,5,0,1,6,2,ivory);
    skull.block(-1,6,-1,1,7,0,jet);
    skull.put(0,7,-2,jet);
    skull.put(0,1,5,shale);skull.put(1,2,5,shale);
    jaw.bevel(0,3,-4,3,3,1,root);
    jaw.block(-2,1,-3,2,5,-3,jet);
    jaw.block(-1,3,-3,1,4,-3,0xad5143);
    for(int side:{-1,1}) {
        // Ears, shaggy cheek tufts, fractured zygoma and an amber eye
        // buried under a sloping rim of fossil bone.
        skull.bevel(side*4,-2,4,2,2,2,shale);
        skull.block(side*4,-3,5,side*5,-1,7,amber);
        skull.block(side*5,-2,6,side*5,-1,7,jet);
        skull.stroke(side*5,-2,1,side*6,-3,-3,ochre,1);
        skull.stroke(side*6,-2,1,side*7,-4,-1,jet);
        skull.block(side*2,3,0,side*4,5,2,jet);
        skull.block(side*5,1,0,side*5,4,2,jet);
        skull.block(side*3,5,1,side*4,5,1,flash);
        skull.put(side*3,5,2,pearl);
        skull.stroke(side*2,5,3,side*5,3,4,ivory);
        skull.stroke(side*5,4,0,side*6,0,-1,bone);
        skull.bevel(side*2,5,-1,2,2,1,bone);
        skull.block(side*3,5,-2,side*4,6,-5,ivory);
        skull.block(side*3,6,-3,side*3,6,-7,pearl);
        skull.block(side*3,5,-7,side*3,5,-9,ivory);
        skull.put(side*3,4,-9,pearl);
        jaw.put(side*2,5,-2,pearl);
        // Individual swept ribs, with dark spaces between and shoulder
        // blades visible at both sides even in profile.
        torso.bevel(side*4,5,0,3,3,5,russet,2);
        torso.stroke(side*5,4,4,side*6,6,-1,bone,1);
        for(int y=-5;y<=3;y+=2) {
            int z=y<0?4:5;
            torso.stroke(side,y,z,side*5,y-1,z-2,ivory);
            torso.stroke(side*5,y-1,z-2,side*6,y-1,-2,bone);
            torso.stroke(side*6,y-1,-2,side*4,y,-4,root);
        }
        for(int y:{-7,-4,7})torso.stroke(side*2,y,3,side*5,y-2,0,jet);
    }
    for(Clay *limb:{&fore,&hind}) {
        const bool front=limb==&fore;
        limb->bevel(0,front?0:-1,3,3,3,3,front?amber:russet);
        limb->bevel(0,0,-1,2,2,3,shale);
        limb->block(-1,2,2,1,2,-3,bone);
        limb->block(-2,-1,1,2,1,1,jet);
        limb->bevel(0,1,-4,3,3,2,ochre);
        for(int x:{-2,0,2}) {
            limb->block(x,3,-5,x,4,-4,root);
            limb->put(x,5,-5,ivory);
        }
    }
    for(int t=0;t<15;++t) {
        const int z=t<9?-(t/3):t-11;
        const int x=t<8?0:(t-7)/3;
        const Ink c=t<3?amber:t%3==1?shale:bone;
        tail.block(x-1,7-t,z-1,x+1,7-t,z+1,c);
        tail.put(x,7-t,z+1,t%3==1?root:ivory);
    }
    model.skull=skull.bake(device);model.lower=jaw.bake(device);
    model.chest=torso.bake(device);model.hands=fore.bake(device);
    model.feet=hind.bake(device);model.tail=tail.bake(device);
    return &model;
}

// Names here are the authored labels. Resolution goes through the same
// 15-byte lookup as summon and boss equipment and only happens once.
enum class Anatomy : unsigned char {
    Moth,Wasp,Bat,Crab,Scorpion,Salamander,Frog,Shell,Pod,Eel,Mite,Beetle,Grub,
    Goo,Jelly,Orb,Haunt,Stone,Tome,Feral,Stag,Gargoyle,Rat,Miner,Reef,Warband,Crypt,Order
};
struct CutList {const char *name; Anatomy species; int pattern; int dye;};
inline constexpr CutList cuts[]={
#include "DeepwayCuts.inl"
};

inline const CutList *find(const db::Body &actor) {
    static const auto index=[]() {
        std::unordered_map<const db::Body *,const CutList *> table;
        for(const auto &cut:cuts)if(const auto *row=db::bodyNamed(cut.name))table.emplace(row,&cut);
        return table;
    }();
    auto it=index.find(&actor);
    return it==index.end()?nullptr:it->second;
}

inline void paint(const CutList &style,Clay &g,int left,int right,int back,int front,int bottom,int top) {
    using A=Anatomy;
    const int v=style.pattern;
    const auto &p=pigments[style.dye];
    const Ink dark=p.cloth,mid=p.metal,light=p.edge,fire=p.fire;
    const int X=(left+right)/2, Y=(back+front)/2, Z=(top+bottom)/2;
    const int w=(std::max)(1,(right-left)/2),d=(std::max)(1,(front-back)/2);
    // A cap, horn or antenna must start on the sculpt itself. Seek the
    // nearest surface below the crest rather than the outer canvas.
    auto crown=[&](int x,int y) {
        for(int z=top;z>=bottom;--z) {
            int i=x+g.w/2,j=y+g.d/2;
            if(i<0 || i>=g.w || j<0 || j>=g.d)break;
            const auto &q=g.cells[((z+g.h/2)*g.d+j)*g.w+i];
            if(q[0] && q[1] && q[2])return z;
        }
        return Z;
    };
    const int zc=crown(X,Y);
    auto spine=[&](int x,int y,int dx,int dy,int length,Ink c) {
        const int z=crown(x,y);
        g.stroke(x,y,z,x+dx/2,y+dy/2,z+length/2,c,1);
        g.stroke(x+dx/2,y+dy/2,z+length/2,x+dx,y+dy,z+length,light);
    };
    auto wipe=[&]() {std::fill(g.cells.begin(),g.cells.end(),Pixel(0,0,0));};
    switch(style.species) {
    case A::Scorpion: {
        // Torso socket lies low between the claws. The metasoma bends
        // forward above the eyes and narrows to the recurved telson.
        const int h=top+9+v, arc=back-4-v%3;
        auto link=[&](int y,int z,int yy,int zz,int n) {
            g.stroke(X,y,z,X,yy,zz,dark,1);
            g.bevel(X,yy,zz,2,2,2,n%2?mid:light);
            g.put(X,yy,zz+2,fire);
        };
        link(Y,Z,back+1,top,0);link(back+1,top,arc,top+3,1);
        link(arc,top+3,arc,h-3,2);link(arc,h-3,arc+3,h,3);
        link(arc+3,h,Y-1,h+1,4);link(Y-1,h+1,Y+2,h,5);
        g.stroke(X,Y+3,h,X,Y+5,h-2,dark,1);
        g.stroke(X,Y+5,h-2,X,Y+4,h-5,fire);
        for(int s:{-1,1})for(int y=back+2;y<=Y;y+=3) {
            g.stroke(X+s*3,y,Z,X+s*(w+2),y-2,top+1,mid);
            g.stroke(X+s*(w+2),y-2,top+1,X+s*(w+4),y-3,bottom-2,dark);
        }
        break;
    }
    case A::Crab: {
        // Forms include stone terraces, tubeworms, fan coral, vents, a
        // clockwork escapement, the tide shell and a broken cave-in slab.
        if(v==22) {
            g.rim(X,Y,zc+3,4,mid);g.rim(X,Y+1,zc+3,3,gold);
            for(int i=-3;i<=3;i+=3)g.block(X+i,Y-1,zc+2,X+i,Y+1,zc+4,dark);
            g.block(X,Y-2,zc+2,X,Y+2,zc+4,light);
        } else if(v==23) {
            // Old Shellmaw carries an open scallop. A fan of fluted ribs
            // rises from the rear hinge behind the pearl it shoots.
            g.bevel(X,Y,zc,7,5,2,dark,2);
            g.bevel(X,Y,zc+1,6,4,1,0xdcb495);
            for(int i=-6;i<=6;++i) {
                const int x=X+i, edge=std::abs(i), y=Y-2+edge/3;
                const int h=9-edge/2-(edge%2);
                g.block(x,y-1,zc+1,x,y,zc+h-1,mid);
                g.block(x,y+1,zc+2,x,y+1,zc+h-1,0xc88064);
                if(!(edge%2)) {
                    g.stroke(X+i/2,Y,zc+2,x,y+2,zc+h-1,light);
                    g.block(x,y-2,zc+3,x,y-2,zc+h-1,light);
                }
                g.block(x,y-1,zc+h,x,y+1,zc+h,bone);
                g.put(x,Y+4-edge/3,zc+1,pearl);
            }
            g.bevel(X,Y+2,zc+4,2,2,2,0x9dd1db);
            g.bevel(X,Y+2,zc+5,2,2,1,pearl);
            g.put(X-1,Y+4,zc+4,pearl);
        } else if(v==26) {
            // The Crater Guard's armour cups a meteor. Jagged plates
            // flare back on each side of a recessed, glowing impact ring.
            g.bevel(X,Y,zc,8,5,2,dark,2);
            for(int i=-6;i<=6;++i)for(int j=-5;j<=5;++j) {
                const int r=i*i+j*j;
                if(r>34)continue;
                const int h=r<10?1:r<17?3:r<25?5:3;
                const bool split=(i==j || i==-j || (!i && j<0));
                g.block(X+i,Y+j,zc,X+i,Y+j,zc+h,split?dark:mid);
                g.put(X+i,Y+j,zc+h,split || (r>=6 && r<10)?ember:h==5?light:dark);
            }
            g.bevel(X,Y,zc+2,2,2,2,coal);
            g.stroke(X-1,Y+1,zc+3,X+1,Y,zc+4,fire);
            for(int s:{-1,1})for(int j=-1;j<=1;++j) {
                const int x=X+6*s,y=Y+3*j,h=5-2*j;
                g.stroke(x,y,zc+1,x+2*s,y-2,zc+h-1,dark,1);
                g.stroke(x+s,y,zc+2,x+3*s,y-3,zc+h,mid,1);
                g.block(x+3*s,y-3,zc+h,x+3*s,y-3,zc+h+1,light);
            }
        } else if(v==2 || v==0 || v==20) {
            const int tiers=v==0?4:v==2?2:3;
            for(int j=0;j<tiers;++j)g.bevel(X+(v==2?j*2:0),Y-j/2,zc+j*2,
                (std::max)(2,w-j-1),(std::max)(2,d-1-j),1,j%2?light:mid);
            if(v!=0)spine(X,Y-1,v==20?1:0,0,2+v%4,dark);
        } else if(v==3 || v==10 || v==25 || v==27) {
            for(int s:{-1,1}) {
                const int x=X+s*w/2, k=4+(v==3?3:v==10?0:v==25?2:1);
                spine(x,Y,2*s,-1,k,mid);
                g.stroke(x,Y,zc+2,x+s*4,Y,zc+3,mid);
                g.block(x+s*4,Y,zc+3,x+s*4,Y,zc+k-1,light);
                g.stroke(x,Y,zc+1,x-s,Y+2,zc+k-1,fire);
            }
        } else {
            for(int j=-1;j<=1;++j) {
                int x=X+j*w/2, y=Y+((j+1)*(v/3)%3)-1, h=3+(v+j*(1+v/4)+14)%6;
                if(v==4 || v==6 || v==9 || v==17 || v==21 || v==24) {
                    int z=crown(x,y);g.block(x-1,y-1,z,x+1,y+1,z+h-1,mid);
                    g.bevel(x,y,z+h,1+(v==4),1+(v==4),1,(v==4 || v==17)?pearl:light);
                    g.put(x,y,z+h+1,v==4?pearl:dark);
                } else spine(x,y,j*(1+v/6),-v%3,h,mid);
            }
        }
        break;
    }
    case A::Frog: {
        // Replace the onion bulb completely. Frogs squat on two bent
        // hind legs with their wrists planted against a pale throat sac.
        wipe();
        const int radius=v==4?8:5+(v==1), height=v==4?5:3;
        g.bevel(0,-2,-1,radius-1,5,height+1,dark,2);
        g.bevel(0,2,0,radius,4,height,mid,2);
        g.bevel(0,3,-2,radius-1,3,2,light);
        for(int s:{-1,1}) {
            g.bevel(s*(radius-1),-2,-2,2,4,3,mid);
            g.stroke(s*radius,-3,-3,s*(radius-1),0,-5,dark,1);
            g.stroke(s*(radius-2),2,0,s*radius,4,-5,mid,1);
            for(int i=-1;i<=1;++i)g.stroke(s*radius,4,-5,s*radius+i,6,-5,light);
            g.bevel(s*(radius-2),3,height,2,2,2,mid);
            g.block(s*(radius-3),5,height-1,s*(radius-1),5,height+1,fire);
            g.block(s*(radius-3),6,height,s*(radius-1),6,height,shadow);
            g.put(s*(radius-2),6,height+1,pearl);
            g.put(s,6,1,shadow);
        }
        g.block(-radius+2,6,-1,radius-2,6,-1,shadow);
        if(!v || v==3)g.bevel(0,5,-3,v?2:3,2,2,v?0xb8633d:0xfada65);
        if(v==4 || v==1)for(int x:{-2,0,2})g.bevel(x,-3,height,1,1,1,light);
        break;
    }
    case A::Salamander: case A::Eel: case A::Grub:
        if(style.species==A::Grub) {
            for(int j=-2;j<=2;++j) {
                int y=Y+j*d/3;
                g.bevel(X,y,Z,w+1,2,top-Z+1+(v+j+2)%2,j%2?mid:light);
                for(int s:{-1,1})g.stroke(X+s*w,y,Z,X+s*(w+2),y+1,bottom,dark);
            }
            if(v>=2)spine(X,Y-2,0,-v,2+v,dark);
        } else if(style.species==A::Salamander) {
            for(int s:{-1,1})for(int k=-1;k<=1;++k) {
                int z=Z+k, x=X+s*(w+2+v%3);
                g.stroke(X+s*(w-2),Y,z,x,Y-2-v/2,z+2*k,mid,1);
                g.stroke(x,Y-2-v/2,z+2*k,x+s*2,Y-3-v/2,z+3*k,fire);
            }
        } else {
            for(int j=back+2;j<front-1;++j) {
                const int height=1+((j-back)+v/3)%(3+v%4);
                const int z=crown(X,j);
                g.block(X,j,z,X,j,z+height,mid);
                g.put(X,j,z+height,light);
            }
            for(int s:{-1,1})for(int i=0;i<=v%5;++i)
                g.stroke(X+s*(w-1),Y+i,Z,X+s*(w+1+v%3),Y-4+i,Z+2,light);
        }
        break;
    case A::Shell:
        for(int j=0;j<3;++j) {
            const int ry=(std::max)(2,d-j*2);
            g.bevel(X,Y,Z+j*2,w-j+1,ry,2,j%2?mid:dark,2);
            g.stroke(X-w+j,Y,Z+2*j,X+w-j,Y,Z+2*j,light);
        }
        for(int j=-1;j<=1;++j)spine(X,Y+j*d/2,0,-1,v+1,mid);
        break;
    case A::Moth: case A::Bat: case A::Wasp: {
        for(int s:{-1,1}) {
            const int x=X+s*(w/2), z=crown(x,Y), h=4+v%6;
            if(style.species==A::Moth) {
                // Feathered antennae, silk ruff and the two long plumes
                // of the lunar and canopy forms.
                int lean=2+v/6;
                g.stroke(x,Y,z,x+s*lean,Y+2,z+h,mid);
                for(int j=2;j<=h;j+=2) {
                    int ax=x+s*lean*j/h;
                    g.stroke(ax,Y+2*j/h,z+j,ax+s*(2+v/6),Y+2*j/h,z+j+1,light);
                }
                g.bevel(X+s*w,Y-1,Z,1+v/9,2,2,light);
            } else if(style.species==A::Bat) {
                const int width=2+v/6;
                for(int j=0;j<h;++j) {
                    int r=(std::max)(0,width-width*j/(h-1)), ax=x+s*(j*width/h);
                    g.block(ax-r,Y-1,z-1+j,ax+r,Y,z+j,dark);
                    if(r)g.block(ax-r+1,Y+1,z+j,ax+r-1,Y+1,z+j,mid);
                    if(j==h-1)g.put(ax,Y,z+j,light);
                }
                g.stroke(X+s,front-1,Z-1,X+s,front,bottom-1-v%3,bone);
                if(v>=12)g.stroke(X+s,front,Z,X+s*2,front+1,Z+2,mid);
            } else {
                g.stroke(x,Y,z,x+s*2,Y-2,z+h,dark);
                g.bevel(x+s*2,Y-2,z+h,1+v/9,1,1,v<5?light:fire);
                g.stroke(X+s*(w-1),front-1,Z,X+s*(w+1),front+1,Z-2,mid);
                g.stroke(X+s*(w+1),front+1,Z-2,X+s,front+2+v/6,bottom-1,dark);
            }
        }
        break;
    }
    case A::Mite: case A::Beetle: {
        // The front and rear limb pairs still swing. Add independently
        // bent middle legs to the carapace, plus spinnerets or a horn.
        const bool spider=style.species==A::Mite;
        for(int s:{-1,1}) {
            for(int j=0;j<=(spider?1:0);++j) {
                int y=Y+j*4-2,k=X+s*(w+2+v%4),elbow=Z+1+v/4;
                g.stroke(X+s*w/2,y,Z,k,y+(j?2:-2),elbow,dark,1);
                g.stroke(k,y+(j?2:-2),elbow,k+s*2,y+(j?4:-4),bottom-2,mid);
                g.put(k,y+(j?2:-2),elbow+1,light);
            }
            if(spider) {
                g.stroke(X+s*2,back+2,Z,X+s*(3+v/5),back-2,Z-1,mid,1);
                g.put(X+s*(3+v/5),back-3,Z-1,fire);
            } else spine(X+s*w/2,Y,-s,-2,3+v%4,mid);
        }
        if(!spider)spine(X,Y,0,3+v/5,3+v%5,dark);
        if(v%2)g.bevel(X,Y,zc,2,2,2,fire);
        break;
    }

    case A::Pod: {
        // Petals grow from a common calyx, while gillcaps have a ring
        // of cream gills under a layered umbrella.
        if(v==3 || v==6 || (v>=18 && v<=20)) {
            int r=4+v%5;
            g.block(X-1,Y-1,zc,X+1,Y+1,zc+3,light);
            g.bevel(X,Y,zc+3,r,r,1,bone);
            g.bevel(X,Y,zc+4,r+1,r+1,1,dark);
            g.bevel(X,Y,zc+5,r-1,r-1,2,mid);
            for(int s:{-1,1})g.bevel(X+s*2,Y+1,zc+6,1,1,1,light);
        } else {
            const int n=3+v%5,h=3+v/5;
            g.block(X-1,Y-1,zc,X+1,Y+1,zc+h,mid);
            for(int i=0;i<n;++i) {
                const float a=6.2831853f*i/n;
                int dx=int(std::round(4*std::sin(a))),dy=int(std::round(4*std::cos(a)));
                g.stroke(X,Y,zc+h-2,X+dx,Y+dy,zc+h+1,mid,1);
                g.put(X+dx,Y+dy,zc+h+2,light);
            }
            g.bevel(X,Y,zc+h,2,2,2,fire);
        }
        break;
    }
    case A::Goo: {
        // Fruit, mud bubbles, a sap drip, guano spines, brine crystals,
        // fumaroles, icicles, blood droplets and writhing ink tendrils.
        switch(v) {
        case 0: g.bevel(X,Y,zc+1,2,2,2,pearl);g.put(X-1,Y+2,zc+2,ice);break;
        case 1: case 3: case 12: case 15:
            for(int j=-1;j<=1;++j) {
                int x=X+j*3,z=crown(x,Y-j);
                g.bevel(x,Y-j,z,1+int(v>9),2,1+(v+j+1)%3,j==0?light:mid);
                if(v==3 || v==12)g.stroke(x,Y-j,z,x+j,Y-2,z+(v==3?3:5),light);
            }
            break;
        case 2: case 8:
            g.stroke(X,Y,zc,X+1,Y-1,zc+3,mid,1);
            g.bevel(X+1,Y-1,zc+4,1,1,1,light);
            if(v==8)for(int s:{-1,1})g.bevel(X+s*4,Y,Z,2,2,2,mid);
            break;
        case 4: case 6: case 13: case 14:
            for(int j=-1;j<=1;++j)spine(X+2*j,Y-j,j,0,(v>10?3:2)+(j==0?1:0)+(v%3),mid);
            if(v==6 || v==13)g.block(X-1,Y,zc+1,X+1,Y,zc+2,ice);
            break;
        case 5: case 7: case 10: case 11:
            for(int j=-1;j<=1;j+=v==5?2:1) {
                int x=X+j*2,z=crown(x,Y),h=1+(v+j+1)%3;
                g.block(x-1,Y-1,z,x+1,Y+1,z+h,dark);
                g.put(x,Y,z+h+1,fire);
            }
            if(v==10 || v==11)spine(X,Y-2,v==10?3:-2,-2,4,mid);
            break;
        default:
            for(int s:{-1,1}) {
                g.stroke(X+s*2,Y,Z,X+s*6,Y+1,Z+1,dark,1);
                g.stroke(X+s*6,Y+1,Z+1,X+s*7,Y-2,Z+4,mid);
                g.put(X+s*7,Y-2,Z+5,fire);
            }
        }
        break;
    }
    case A::Jelly: {
        int h=4+v%6;
        for(int i=-2;i<=2;++i) {
            int x=X+i*w/3,y=Y-(i*i%3),bend=(i>0?1:-1)*(1+v/6);
            g.stroke(x,y,Z,x+bend,y,bottom-h/2,mid,1);
            g.stroke(x+bend,y,bottom-h/2,x,y+2,bottom-h+std::abs(i),light);
            g.put(x,y+2,bottom-h+std::abs(i)-1,fire);
        }
        for(int s:{-1,1})spine(X+s*w/2,Y,s*(1+v/6),0,2+v%3,mid);
        break;
    }
    case A::Orb: {
        int r=2+v%4;
        if(v>=7) {
            g.rim(X,front,Z,r,light);g.rim(X,front+1,Z,r-1,mid);
            g.bevel(X,front,Z,r-1,1,r-1,fire);
            g.block(X,front+1,Z-r+1,X,front+2,Z+r-1,shadow);
            g.put(X-1,front+2,Z+1,pearl);
            for(int i=0;i<=v-7;++i)spine(X+(i-(v-7)/2)*2,Y,0,0,3,mid);
        } else {
            g.rim(X,Y,zc+r,r,light);
            g.block(X,Y,zc+r-1,X,Y,zc+r+1,fire);
            for(int s:{-1,1})g.stroke(X+s*w/2,Y,Z,X+s*(w+v/3),Y-2,bottom-3-v%4,mid);
        }
        break;
    }
    case A::Haunt: {
        // Cowl, veil and forked trails. The eyes and jaw stay clear.
        int height=2+v%5;
        for(int s:{-1,1}) {
            int x=X+s*w;
            g.stroke(x,Y,Z,X+s*(w/2),Y,zc+height,dark,1);
            g.stroke(x,Y,Z,x+s,Y-1,bottom-2-v/5,mid,1);
            g.stroke(x+s,Y-1,bottom-2-v/5,x+2*s,Y+1,bottom-4-v/5,light);
            if(v>5)spine(X+s*w/2,Y,s*(1+v/5),-1,height+3,mid);
        }
        g.stroke(X-w/2,Y,zc+height,X+w/2,Y,zc+height,dark,1);
        g.put(X,Y+1,zc+height,fire);
        break;
    }
    case A::Stone: {
        int h=3+v%4,t=1+v/4;
        if(v==2 || v==3) {
            for(int s:{-1,1}) {
                int x=X+s*w/2,y=Y-d/2,z=crown(x,y);
                g.block(x-2,y-2,z,x+2,y+2,z+h+1,dark);
                g.block(x-1,y-1,z+h,x+1,y+1,z+h+2,mid);
                g.put(x,y,z+h+2,shadow);
                if(v==3)g.rim(x,y+2,z+h,3,gold);
            }
        } else {
            for(int j=0;j<t;++j) {
                int x=X+(2*j-t+1)*w/(t+1),y=Y-j%2;
                spine(x,y,j*2-t+1,-2,h+(j%2),mid);
            }
            if(v==6 || v==7) {
                g.bevel(X,Y,zc+1,3,2,3,bone);
                for(int s:{-1,1})g.block(X+s,Y+2,zc+1,X+2*s,Y+2,zc+2,shadow);
            }
        }
        break;
    }
    case A::Tome: {
        wipe();
        int r=v==1?9:7;
        for(int layer=0;layer<2;++layer) {
            for(int j=-5;j<=5;++j) {
                int z=layer?(v?(j+5)/2:2):-2;
                g.block(-r,j,z,r,j,z+1,mid);
                g.block(-r+1,j,z+(layer?-1:2),r-1,j,z+(layer?-1:2),bone);
                if(v && j>0 && j%2)g.block(-r+1,j,z-2,r-1,j,z-2,pearl);
                if(j==-5 || j==5)g.block(-r,j,z,r,j,z,gold);
            }
        }
        g.block(-r,-6,-2,r,-5,2,dark);
        g.block(-1,3,0,1,8,0,blood);g.block(-1,8,-3,1,8,0,blood);
        if(v) {
            for(int x=-r+2;x<=r-2;x+=2) {
                g.block(x,5,2,x,5,3,pearl);
                g.block(x,5,0,x,5,1,pearl);
            }
            for(int s:{-1,1}) {
                g.bevel(s*3,1,5,2,2,2,dark);
                g.block(s*3,3,5,s*3,3,6,fire);
            }
        }
        break;
    }
    case A::Feral: case A::Stag: {
        const bool antlers=style.species==A::Stag;
        for(int s:{-1,1}) {
            int x=X+s*w/2,z=crown(x,Y),spread=2+v%3;
            if(antlers) {
                g.stroke(x,Y,z,x+s*spread,Y-1,z+3,mid,1);
                g.stroke(x+s*spread,Y-1,z+3,x+s*(spread+2),Y-3,z+7+v/3,light);
                for(int j=0;j<=v/3;++j)
                    g.stroke(x+s*spread,Y-1-j,z+3+j,x+s*(spread-1),Y+2-j,z+6+j,light);
            } else {
                g.stroke(x,Y,z,x+s*spread,Y-1-v/6,z+3+v%4,dark,1);
                g.stroke(x,Y+1,z,x+s*spread,Y-v/6,z+3+v%4,light);
                g.stroke(X+s*w/2,Y-1,Z,X+s*(w+v/4),Y-3,bottom-1,mid,1);
                if(v<15)g.block(X+s*2,front-1,bottom+1,X+s*2,front,bottom-1-v%3,pearl);
            }
        }
        break;
    }
    case A::Gargoyle: {
        for(int s:{-1,1}) {
            int x=X+s*w/2;
            g.stroke(x,Y-1,Z,x+s*4,back-2,top+3+v,mid,1);
            for(int i=0;i<=5;++i) {
                int u=x+s*(4+i),z=top+3+v-i;
                g.block(u,back-2,z,u,back-2,Z-i%2-v,dark);
                if(!(i%2))g.block(u,back-1,z,u,back-1,Z-i%2-v,mid);
            }
        }
        break;
    }
    case A::Rat: {
        if(v==0) {
            g.rim(X,Y,zc+3,3,gold);g.rim(X,Y-1,zc+3,3,dark);
            g.block(X-3,Y,zc+3,X+3,Y,zc+3,mid);g.block(X,Y,zc,X,Y,zc+6,mid);
        } else if(v==1) {
            // A pair of stolen seed pouches strapped to the warren rat.
            for(int s:{-1,1})g.bevel(X+s*w,Y,Z,2,2,2,0xb9834b);
            g.stroke(X-w,Y,zc-2,X,Y,zc,dark);g.stroke(X+w,Y,zc-2,X,Y,zc,dark);
        } else if(v==2) {
            for(int s:{-1,1})for(int y=Y-3;y<Y+3;y+=2)
                g.stroke(X,y,crown(X,y),X+s*w,y,Z,bone);
        } else if(v==3) {
            g.block(X-2,Y-2,zc,X+2,Y+1,zc+2,dark);
            g.block(X-1,Y+1,zc+1,X+1,Y+2,zc+2,fire);
        } else {
            for(int j=-1;j<=1;++j)spine(X,Y+3*j,0,-2,4-std::abs(j),mid);
        }
        break;
    }

    case A::Miner: {
        // Leather cap with a lit brass reflector or a smoked work lens.
        int r=(std::max)(3,w),h=1+v%3;
        g.bevel(X,Y,zc,r,d,h+1,dark);
        g.block(X-r-1,Y+1,zc-1,X+r+1,front+1,zc,mid);
        if(v==4 || v==6 || v==8) {
            for(int s:{-1,1})g.rim(X+2*s,front+1,zc+v%2,2,gold);
        } else {
            g.rim(X,front,zc+h,2,gold);
            g.bevel(X,front,zc+h,1,1,1,fire);
        }
        for(int j=0;j<v/3;++j)g.block(X-2+2*j,Y-2,zc+h,X-2+2*j,Y,zc+h+2,light);
        break;
    }
    case A::Reef: {
        // Cartilaginous crest and cheek fans on the shore clans.
        for(int i=0;i<=v%5+1;++i) {
            int y=Y-i/2;
            g.stroke(X,y,zc,X,Y-2-i,zc+1+v/5+i,mid);
            g.put(X,Y-2-i,zc+1+v/5+i,light);
        }
        for(int s:{-1,1})for(int i=-1;i<=1;++i) {
            int x=X+s*(w+2+v/5);
            g.stroke(X+s*(w-1),Y,Z,x,Y-3,Z+i*(2+v%3),mid);
            g.put(x,Y-3,Z+i*(2+v%3),fire);
        }
        break;
    }
    case A::Warband: {
        // Rank and weapon duty determine the cut. Open-sided helms
        // leave the ears and face of the original race in view.
        const int h=2+v%4;
        if(v==1 || v==6 || v==14 || v==24) {
            g.block(left,Y,zc-1,right,Y+1,zc,mid);
            const int count=v==1?1:v==6?2:v==14?3:4;
            for(int i=0;i<count;++i)
                g.stroke(X+i,Y,zc,X+i+2,Y-3,zc+5-i,light);
        } else if(v==7 || v==8 || v==11 || v==19) {
            for(int s:{-1,1}) {
                spine(X+s*w/2,Y,s*(v==8?1:3),0,h+1,bone);
                g.bevel(X+s*w,Y,Z-1,1,1,1,fire);
            }
            g.bevel(X,Y+1,zc,1+(v==19),1,2,mid);
            if(v==11)g.stroke(X,Y,zc,X,Y-4,zc+3,fire,1);
        } else if(v>=17 && v<=21) {
            for(int s:{-1,1})spine(X+s*w/2,Y,s*(v-15),-2,5,mid);
            g.bevel(X,Y,zc,2,1,1,fire);
        } else {
            g.bevel(X,Y,zc,w+1,d,h,dark);
            g.block(left,Y,zc,right,front,zc,mid);
            for(int j=0;j<=v/4;++j) {
                int x=X+j-v/8;
                g.stroke(x,Y+1,zc+h-1,x,Y-3,zc+h+2,light);
            }
            g.put(X,front+1,zc,fire);
        }
        break;
    }
    case A::Crypt: {
        const int h=2+v%5;
        if(v>=12 && v<=16) {
            g.bevel(X,Y,zc,w+2,d,1,dark);
            g.bevel(X,Y,zc+1,w,d-1,h-1,mid);
            g.rim(X,front,zc+1,2,gold);
            if(v==13 || v==16)spine(X+1,Y,3,-2,h+2,bone);
        } else {
            for(int s:{-1,1}) {
                int x=X+s*w/2;
                g.stroke(x,Y,zc,X+s*w,Y-1,zc+h,mid);
                g.stroke(X+s*w,Y-1,zc+h,X+s*(w+v/5),Y-1,zc+h+1,bone);
                g.block(X+s*w,Y-1,Z,X+s*w,Y,Z-v/5,dark);
            }
            if(v>4)g.block(left,Y,zc,right,Y+1,zc,bone);
            if(v==18)g.bevel(X,Y,zc+h,2,2,2,fire);
        }
        break;
    }
    case A::Order: {
        // Open-faced cowls, pointed hoods and diadems. Preserve the
        // portrait, hair and all hand-held class equipment.
        const int h=2+v%5;
        int width=1+v/5;
        if(v==2 || v==4 || v==7 || v==19 || v==20) {
            g.bevel(X,Y,zc,w+1,d,h,mid);
            g.block(left,Y,zc,right,front,zc,light);
            g.block(X-width/2,Y-d,zc+h-1,X+width/2,Y+1,zc+h+1,dark);
            if(v==7 || v==20)spine(X,Y-2,0,-3,h,light);
        } else if(v>=14 && v<=16) {
            g.bevel(X,Y,zc,w+3,d+2,1,dark);
            for(int j=1;j<=h+2;++j)g.bevel(X+j/3,Y-j/2,zc+j,(std::max)(1,w-j/2),(std::max)(1,d-j/2),1,mid);
        } else {
            int span=(std::max)(1,w-width/2);
            for(int s:{-1,1}) {
                g.stroke(X+s*w,Y,Z,X+s*span,Y,zc+1,dark,1);
                g.stroke(X+s*span,Y,zc+1,X,Y-width,zc+h,mid,1);
                g.block(X+s*w,Y,Z,X+s*w,Y+1,Z-width,light);
            }
            g.stroke(X,Y-width,zc+h,X,Y,zc,dark,1);
            g.put(X,Y+1,zc+1,fire);
        }
        break;
    }
    }
}

// A separate pair of pages is attached at the base of the original
// wing joints. Their pivot is at y=0, not the middle of the canvas.
inline Sprite *leaves(IDirect3DDevice9 *device) {
    auto &model=shelf()[device][12001];
    if(model.wings)return model.wings.get();
    Clay pages(13,15,7);
    for(int j=-7;j<=7;++j) {
        int z=j>2?(j-2)/2:0;
        pages.block(-6,j,z,6,j,z,0x6e4140);
        pages.block(-5,j,z+1,5,j,z+1,bone);
        if(j>-6 && j<6 && !(j%2))pages.block(-4,j,z+1,j>0?2:4,j,z+1,0x77554c);
        if(j==7)pages.block(-6,j,z,6,j,z,gold);
    }
    model.wings=pages.bake(device);
    return model.wings.get();
}

inline void fit(const db::Body &actor,Sprite *&head,Sprite *&chest,Sprite *&feet,Sprite *&wings) {
    const auto *cut=find(actor);
    if(!cut)return;
    using A=Anatomy;
    const auto a=cut->species;
    const bool face=a==A::Bat || a==A::Moth || a==A::Wasp || a==A::Salamander || a==A::Orb ||
        a==A::Haunt || a==A::Feral || a==A::Stag || a==A::Miner || a==A::Reef || a==A::Warband ||
        a==A::Crypt || a==A::Order;
    // Do not attach to another part while the selected sprite streams.
    const bool useHead=actor.shape.own ?
        ((actor.shape.parts&db::PHead) && (face || !(actor.shape.parts&db::PBody))) :
        (head && (face || !chest));
    Sprite *&target=useHead?head:chest;
    if(a==A::Tome && !cut->pattern) {
        head=feet=nullptr;
        wings=chest?leaves(chest->m_device):nullptr;
    }
    const int pad=a==A::Scorpion?16:a==A::Jelly?11:a==A::Crab?10:a==A::Goo?6:9;
    target=fitted(target,200000+int(cut-cuts),pad,[&](Clay &g,int l,int r,int b,int f,int lo,int hi) {
        paint(*cut,g,l,r,b,f,lo,hi);
    });
}
} // namespace cube::vigil::art::deep

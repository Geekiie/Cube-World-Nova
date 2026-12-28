// Shared street courses. Shops keep their door addresses on the old survey,
// but the paved space now follows the buildings, water, main avenues and walks.
namespace citystreets {
constexpr unsigned glow=0xfbe4aa, oak=0x64493a, timber=0x876048, trim=0xd5c7ac;
// Both banks of a lane consult the same two intersections. A bend can
// cross a parcel boundary, while the seven walkable columns under it stay
// on their original survey. Wheel tracks wear through on the cart routes,
// quieter lanes have a single earthen footpath or slabs in the grass.
struct Trail {
    int priority=0;
    unsigned color=0;
    void sample(unsigned salt,int across,int along) {
        const int line=floorLand(across+32,64),dist=across-line*64;
        if(magnitude(dist)>4)return;
        const int segment=floorLand(along,64),t=along-segment*64;
        const unsigned path=landHash(salt,line,segment);
        const int bend=nearer(t,64-t);
        const int turn=(path&4)?(t<32?1:-1)*nearer(bend,32-bend)/10:bend/11;
        const int offset=dist-((path&8)?turn:-turn);
        const int side=magnitude(offset),style=path%7;
        const unsigned stone=landHash(path,floorLand(t,3),offset);
        const int width=style<2?2:1;
        if(side>width || magnitude(dist)>3)return;
        const int grade=6-side*2+(style<2);
        if(grade<=priority)return;
        if(style<2) {
            color=side==1?0x958367:side==2?0x9c926d:0xb2a082;
        } else if(style<5) {
            color=!side?0xb5a082:stone%3?0xa28e69:0x938958;
        } else {
            if((side && stone%3) || (!side && t%5==0))return;
            color=stone%2?0x9c967f:0xaaa48e;
        }
        priority=grade;
    }
};
struct Plan {
    enum Feature {None, Grove, Booth, Well, Lamp, Hedge, Outcrop, Heath};
    int height=0,x=0,y=0,reach=0,spread=0;
    unsigned ground=0,key=0;
    bool sod=false;
    Feature feature=None;
    void tree(int dx,int dy,int size,unsigned salt) {
        if(largest(magnitude(dx),magnitude(dy))>size+1)return;
        feature=Grove; x=dx;y=dy;key=salt;
        reach=size+3+int((salt>>8)%4);spread=size;height=reach+size+3;
    }
    Plan()=default;
    Plan(const CrownPlan &p,const RoyalLot &lot,int u,int v,bool garden,bool verge) {
        const int gx=floorLand(u,64),gy=floorLand(v,64);
        const int i=u-gx*64-32,j=v-gy*64-32;
        const int a=magnitude(i),b=magnitude(j),street=32-largest(a,b);
        const int au=magnitude(u),av=magnitude(v),r=largest(au,av),lane=nearer(au,av);
        const int bank=magnitude(v-canalBank(u));
        const int along=au>av?i:j;
        key=landHash(p.key^0x77a21u,gx,gy);
        const unsigned block=landHash(p.key^0x771b5u,floorLand(u,5),floorLand(v,5));
        // Split limestone along the central walks. Soil and leaves elsewhere
        // use fixed material colours, avoiding random world-biome grass bands.
        const unsigned meadow[]={0x608244,0x6e9050,0x799751,0x70894e,0x799653,0x7d9a57};
        ground=meadow[block%6];sod=true;
        if(lane<=8 || bank<=18 || (r>=379 && r<=386) || r>=404) {
            sod=false;
            const bool border=lane==7 || lane==8 || r==379 || r==386;
            const bool joint=(v+512)%4==0 || (u+512+(v+512)/4%2*3)%8==0;
            ground=border?0x918b7b:joint?0xb2a58d:lane<=8?0xd0c2a7:0xbeb39d;
        } else if(!verge && street<=6) {
            Trail trail;
            trail.sample(p.key^0x77616c6bu,u,v);
            trail.sample(p.key^0x70617468u,v,u);
            // Connect the actual doors and the square to the meandering
            // trail. At a junction prefer the worn center over either lip.
            if(trail.priority){sod=false;ground=trail.color;}
            else if(b>=26 && magnitude(garden?i:u-lot.x)<=1 && bank>22) {
                sod=false;ground=0xa89674;
            }
        }
        // Tree crowns stay on one plane even where the roots are on a
        // bank. Measure the trunk's actual base, never the canopy column.
        auto plant=[&](int x0,int y0,int size,unsigned salt) {
            if(largest(magnitude(u-x0),magnitude(v-y0))>size+1)return;
            tree(u-x0,v-y0,size,salt);
            const int dz=crownland::rise(p,x0,y0)-crownland::rise(p,u,v);
            reach+=dz;height=largest(0,height+dz);
        };
        if(r>=408 || bank<=16 || (!verge && street<=3))return;
        if(verge) {
            // The inside of the wall has alternating orchards and low garden
            // walks, with breaks at the four gates and at the towpath.
            int cross=au>av?v:u;
            int n=floorLand(cross,32);
            int ds=cross-32*n-16;
            if(lane<=12 || bank<28) return;
            unsigned h=landHash(p.key^0x535433u,n,au>av?u/382:v/382);
            if(r>=387 && lane<=384 && lane>=32) {
                if((h&7)!=0)tree(ds,r-396,6+(h%4),h);
                if(!height && magnitude(r-396)<=7 && magnitude(ds)<=13) {
                    feature=Hedge; height=2+int((h>>4)&1);
                }
            }
            return;
        }
        if(garden && magnitude(lot.y-canalBank(lot.x))>=50) {
            // The four trades in CrownMarket face the well. Each stall has
            // the same counter line, a clear working aisle and its own roof.
            const int ring=largest(a,b)+nearer(a,b)/2;
            const bool terrace=a>=6 && a<=22 && b>=7 && b<=18;
            const bool aisle=a<=2 || (a>=8 && a<=21 && b<=7 && (b>=4 || a>=19));
            if(ring<=10 || terrace || aisle) {
                sod=false;
                ground=ring<=7?0xd4c5ab:ring==10?0x968870:
                    terrace?0xb9aa8a:0xb7a385;
            }
            if(largest(a,b)<=6 && a+b<=10) {
                feature=Well;x=a;y=b;height=7;
            } else if(magnitude(a-14)<=7 && magnitude(b-13)<=4) {
                feature=Booth;x=i<0?i+14:i-14;y=b-13;
                key=(key&0x3fffffffu)|((unsigned(i>0)+2u*unsigned(j>0))<<30);
                static constexpr int roofs[]={12,10,14,13};
                height=roofs[key>>30];
            } else if(a>=17 && b>=17) {
                const unsigned seed=landHash(key,i<0,j<0);
                const int x0=21+int(seed%4),y0=22+int((seed>>5)%3);
                plant(u-i+(i<0?-x0:x0),v-j+(j<0?-y0:y0),5+int((seed>>10)%3),seed);
            }
            return;
        }
        if(garden) {
            // Small groves along the water, planted in groups on dry ground.
            if(lane<=8 || bank<=18)return;
            for(int k=0;k<3 && !height;++k) {
                int cx=k==0?-14:k==1?11:18;
                int cy=k==0?-11:k==1?12:-16;
                int ox=gx*64+32+cx,oy=gy*64+32+cy;
                if(magnitude(oy-canalBank(ox))>=28 && nearer(magnitude(ox),magnitude(oy))>=16)
                    plant(ox,oy,k==2?6:8,key^(k*23));
            }
            return;
        }
        const int fx=u-lot.x,fy=(v-lot.y)*lot.front;
        const int side=magnitude(fx);
        // Frontage paving follows the varying width and turn of the shop.
        if(fy>lot.depth && side<=lot.width+1) {
            if(street>=4 && lane>8 && (side<=3 || fy<=lot.depth+6)) {
                sod=false;ground=side<=3?0xc8b999:0xb9ac93;
            }
            int back=lot.depth+10;
            if(fx<0 && side>=4 && side<=12 && fy>=back-4 && fy<=back+4 && lane>7) {
                if(((key>>10)&3u)!=0)plant(lot.x-8,lot.y+back*lot.front,4,key);
                else if(side>=6 && side<=10 && magnitude(fy-back)<=1){feature=Hedge;height=2;}
            }
        }
        // The unwalled sides have orchard clusters and tall hill pines.
        // Plant with reference to each shop's actual offset and roofline.
        // Never occupy a door route, trade station or the lamp footing.
        if(!height && street>3 && lane>8 && bank>18 && side>5) {
            const int hand=fx<0?-1:1;
            const unsigned home=crownland::household(p,lot);
            const crownland::Wings layout(lot,home,hand,u-i,v-j);
            if(!layout.wing) {
                const int room=32-(lot.x-u+i)*hand-lot.width;
                if(room>=10) {
                    const int row=lot.x+hand*(lot.width+room/2);
                    const int rowY=lot.y+(int((layout.side>>3)%9)-4)*lot.front;
                    plant(row,rowY,nearer(9,room/2+2),home^(hand>0?21u:36u));
                    if(!height && room>=14)
                        plant(row-hand*2,rowY+12*lot.front,5,home^0x587u);
                }
            }
            if(!height && !layout.returnWing && fy< -lot.depth) {
                const int row=lot.x+hand*(10+int((layout.side>>1)%6));
                const int back=v-j-20*lot.front;
                plant(row,back,6+int(layout.side%3),home^0x5e13u);
            }
            if(!height && sod && street>=6 && side>7 && (block&3)==1) {
                int dx=u-5*floorLand(u,5)-2,dy=v-5*floorLand(v,5)-2;
                int size=magnitude(dx)+magnitude(dy);
                if(size<=2 && block%7==0) {
                    feature=Outcrop;height=3-size;x=dx;y=dy;
                } else if(size<=1 && (block&16)!=0) {
                    feature=Heath;height=1+(size==0);x=dx;y=dy;
                }
            }
        }
        if(lane>5 && lane<=9 && magnitude(along-6)<=2 && bank>24 && side>4) {
            x=lane-7;y=along-6;
            if(x==0 || y==0) {feature=Lamp; height=8;}
        }
    }
    unsigned surface() const { return ground; }
    bool wood(unsigned rgb)const {return rgb==oak || rgb==timber || rgb==0x533e31;}
    unsigned voxel(int h) const {
        const int a=magnitude(x),b=magnitude(y);
        if(h<1 || h>height)return 0;
        switch(feature) {
        case Heath:
            return h==2?(key&1?0xcdb06a:0xc4a6a4):(a+b?0x6b8d42:0x4a703a);
        case Outcrop:
            return h==height?(x<0?0x9c9780:0x888879):0x736e63;
        case Grove:{
            // Three overlapping stepped crowns, a fork and a hefty trunk.
            const int l=spread,lean=key&1?1:-1;
            const int z=h-reach;
            if(((a<=1 && b<=1 && l>=6) || (a==0 && b==0)) && h<=reach+1)
                return a==0?oak:0x533e31;
            if(l>=6 && (key%5)==1) {
                // Narrow, tiered evergreens among the broadleaf orchards.
                if(z< -l || z>l+2)return 0;
                const int branch=(z+l)%4,rad=largest(0,(l+4-z)/3-branch/2);
                if(largest(a,b)+(nearer(a,b)+1)/2>rad)return 0;
                return branch==0?0x345342:branch<3?0x3c694e:0x548358;
            }
            if(z< -l/2-1)return 0;
            if(z>=-l/2 && z<=0 && b==0 && a<=l/2)return timber;
            int t=99;
            auto lobe=[&](int dx,int dy,int dz,int r) {
                int m=magnitude(x-dx),n=magnitude(y-dy);
                int q=largest(m,n)+(nearer(m,n)+1)/3;
                int dv=magnitude(z-dz);
                if(dv<=r && q+(dv*dv+r/2)/r<=r)t=nearer(t,dv+q);
            };
            lobe(lean,-1,3,l-1);lobe(-l/2,1,0,l/2+2);lobe(l/2,2,1,l/2+1);
            if(t==99)return 0;
            if(z<1)return key&8?0x365841:0x415f42;
            if((key%7)==2)return z<3?0x82834c:z<6?0xaba654:0xc7b661;
            if((key%8)==3)return z<3?0x809054:z<6?0xc29c91:0xd8bba2;
            return key&4?(z>=5?0x6e9050:0x527446):(z>=4?0x63865a:0x456b4d);
        }
        case Hedge:
            return h==1?0x566b42:0x7b9056;
        case Lamp:
            if(!a && !b)return h==1?0x978976:h>=7?0x4c4740:oak;
            if(a+b==1 && h==6)return glow;
            return a+b==1 && (h==7 || h==5)?0x5e5244:0;
        case Well:{
            int r=largest(a,b)+(a+b>9?1:0);
            if(h==1)return r>=6?trim:0x599092;
            if(h==2)return r>=6?0xc3b69a:r<5?0x6d9d9d:0;
            if(h==5 && r<=3 && a+b<=4)return trim;
            if(h==6 && r<=2 && a+b<=3)return 0x7cb2b0;
            return r<=1?(h==7?0xc2d0c7:0xa19783):0;
        }
        case Booth:{
            // y=-4 faces the shopper, (0,-2) is the vendor's position.
            // Low fixtures fit on the old back shelf at y=3.
            const unsigned trade=key>>30;
            if(a==6 && b==3 && h<=7)return h==1?trim:timber;
            if(y==-4 && a<=6 && h<=2)return h==2?timber:oak;
            if(y==-4 && a<=5 && h==3 && a%3!=0) {
                static constexpr unsigned display[][3]={{0xddb76b,0xc79245,0xefd49c},{0x73913a,0x8d4d65,0xaa653e},
                    {0x686762,0x9f7454,0x9ea9ab},{0xe5ae5e,0xfbe4aa,0xa36e37}};
                return display[trade][x<0?0:x<=2?1:2];
            }
            if(y==3 && a<6 && h<=2)return timber;
            if(trade==0) {
                // Bakery. Bent hoops under striped canvas, scalloped hem,
                // and a warm brick oven with a limestone spring line.
                const int arch=11-b*b/4;
                const unsigned canvas=((x+7)/3)%2?0xeace9e:0xb35a3e;
                if(h==arch || (b==4 && h==6 && a%3))return canvas;
                if(h==12 && !b)return 0x844934;
                if(h==arch-1 && (a%3==0 || b>=3))return oak;
                if(b==4 && h==8)return trim;
                if(y==3 && h>=3 && h<=7 && a<=7-h) {
                    if(a<=1 && h<=4)return h==3?0xdf8134:!a?glow:0x5d3726;
                    return h==5?0xe3c49d:h%2?0x99593f:0xb47550;
                }
            } else if(trade==1) {
                // Herbalist. Daylight through an open trellis, hanging
                // baskets and potted herbs in front of the back rail.
                if(h==8 && b==3)return oak;
                if(h==9 && !(a%3))return timber;
                if(h==10 && a<=6 && (a%3==0 || b==3) && (a+b)%4!=0)return 0x577d45;
                if(h==7 && y==-3 && a==3)return 0x457043;
                if(h==6 && y==-3 && a==3)return 0xa26349;
                if(y==3 && a<=5 && !(a%2)) {
                    if(h==3)return 0xb07351;
                    if(h==4 || (h==5 && a==2))return x>0?0x76a056:0x477645;
                    if(h==6 && a==2)return x>0?0xd2b44c:0xb68cbc;
                }
            } else if(trade==2) {
                // Smith. High-backed lean-to, iron straps, hot firebox
                // and a square flue projecting above the slate.
                const int eave=7+(y+4)/2;
                if(y==3 && x>=2 && x<=5) {
                    if(h<=5)return x==3 || x==4?h==3?glow:h==4?0xc56532:0x4d4543:0x78635a;
                    if(h==6 || h==13)return 0x484441;
                    if(x==3 || x==4)return h==14?0x453d37:h%3?0x876958:0x70574b;
                }
                if(h==eave)return a==6?0x3e4449:0x5e6770;
                if(h==eave-1 || (b==3 && h==7))return oak;
                if(a==6 && y==3 && h<=9)return timber;
                if(y==3 && x<0 && a<=5 && h==3)return a==3?0x71695f:0x8e8983;
            } else {
                // Chandler. Golden pavilion, twin suspended lanterns
                // and rows of dipped wax tapers of different heights.
                const int cap=12-largest(b,a-3);
                if(h==13 && !b && a<=3)return 0x99612f;
                if(h==cap)return a+b>=9?0xc17e35:0xd6a44f;
                if(h==cap-1)return b==4?trim:oak;
                if(b==3 && h==7)return oak;
                if(y==-3 && a==3 && h==6)return glow;
                if(y==-3 && a==3 && h==8)return timber;
                if(y==3 && a<=5 && h<=3+a%3)return a%2?0xffdfa5:0xe2ab5d;
            }
            return 0;
        }
        default:return 0;
        }
    }
};
} // namespace citystreets

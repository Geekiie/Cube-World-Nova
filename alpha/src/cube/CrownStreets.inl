// Shared street courses. Shops keep their door addresses on the old survey,
// but the paved space now follows the buildings, water, main avenues and walks.
namespace citystreets {
constexpr unsigned glow=0xfbe4aa, oak=0x64493a, timber=0x876048, trim=0xd5c7ac;
struct Plan {
    enum Feature {None, Grove, Booth, Well, Lamp, Hedge};
    int height=0,x=0,y=0,reach=0,spread=0;
    unsigned ground=0,key=0;
    Feature feature=None;
    void tree(int dx,int dy,int size,unsigned salt) {
        if(largest(magnitude(dx),magnitude(dy))>size+1)return;
        feature=Grove; x=dx;y=dy;key=salt;
        reach=size+3+int((salt>>8)%4);spread=size;height=reach+size+3;
    }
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
        ground=block%3==0?0x788854:0x7e8b59;
        if(street<5 || lane<=8 || bank<=18 || (r>=379 && r<=386) || r>=404) {
            const bool border=lane==7 || lane==8 || (lane>10 && street==4 && bank>=19);
            const bool joint=(v+512)%4==0 || (u+512+(v+512)/4%2*3)%8==0;
            ground=border?0x918b7b:joint?0xb2a58d:lane<=8?0xd0c2a7:0xbeb39d;
        } else if(street<=7 || (block&7)==0) ground=street<=7?0xb4a88e:0x889363;
        if(r>=408 || bank<=16)return;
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
            // The shopkeepers face one another under four folded canopies
            // with a low public fountain and a wide pedestrian ring between.
            if(largest(a,b)<25)ground=a+b<19?0xd4c5ab:0xb5aa94;
            if(largest(a,b)<=6 && a+b<=10) {
                feature=Well;x=a;y=b;height=7;
            } else if(magnitude(a-14)<=7 && magnitude(b-13)<=4) {
                feature=Booth;x=i<0?i+14:i-14;y=b-13;height=9;
                key=(key&0x3fffffffu)|((unsigned(i>0)+2u*unsigned(j>0))<<30);
            } else if(a>=17 && b>=17)tree(a-24,b-24,6,key);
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
                    tree(i-cx,j-cy,k==2?6:8,key^(k*23));
            }
            return;
        }
        const int fx=u-lot.x,fy=(v-lot.y)*lot.front;
        const int side=magnitude(fx);
        // Frontage paving follows the varying width and turn of the shop.
        if(fy>lot.depth && side<=lot.width+1) {
            if(street>=4 && lane>8)ground=side<=3?0xc8b999:0xb9ac93;
            int back=lot.depth+10;
            if(fx<0 && side>=4 && side<=12 && fy>=back-4 && fy<=back+4 && lane>7) {
                if(((key>>10)&3u)!=0)tree(fx+8,fy-back,4,key);
                else if(side>=6 && side<=10 && magnitude(fy-back)<=1){feature=Hedge;height=2;}
            }
        }
        if(lane>5 && lane<=9 && magnitude(along-6)<=2 && bank>24) {
            x=lane-7;y=along-6;
            if(x==0 || y==0) {feature=Lamp; height=8;}
        }
    }
    unsigned surface() const { return ground; }
    unsigned voxel(int h) const {
        const int a=magnitude(x),b=magnitude(y);
        switch(feature) {
        case Grove:{
            // Three overlapping stepped crowns, a fork and a hefty trunk.
            const int l=spread,lean=key&1?1:-1;
            const int z=h-reach;
            if(((a<=1 && b<=1 && l>=6) || (a==0 && b==0)) && h<=reach+1)
                return a==0?oak:0x533e31;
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
            const unsigned cloths[]={0x934d37,0x446b68,0xb58b4c,0x66718a};
            unsigned cloth=cloths[key&3];
            if(h==9-b/2)return (x+7)/3%2==0?cloth:0xe2cea6;
            if(h==6 && b==4)return (x+7)/3%2==0?cloth:trim;
            if(h==7 && b==3)return oak;
            if(a==6 && b==3 && h<=7)return h==1?trim:timber;
            if(a==5 && b==3 && h==6)return glow;
            if(y==-4 && a<=6 && h<=2)return h==2?timber:oak;
            if(y==-4 && a<=5 && h==3 && a%3!=0)
                {
                    const unsigned display[][3]={{0xddb76b,0xc79245,0xefd49c},{0x73913a,0x8d4d65,0xaa653e},
                        {0x686762,0x9f7454,0x9ea9ab},{0xe5ae5e,0xfbe4aa,0xa36e37}};
                    return display[key>>30][x<0?0:x<=2?1:2];
                }
            if(y==3 && a<6 && h<=2)return timber;
            return 0;
        }
        default:return 0;
        }
    }
};
} // namespace citystreets

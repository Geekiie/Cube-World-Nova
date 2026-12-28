// A shop and its attached households, expressed entirely in the lot's street
// frame. No neighbouring column, loaded zone or order-dependent random draw
// participates. The invariant door and work spaces are the ones walked by
// ShopkeeperShift. The other buildings on the parcel open onto this house.
namespace cityhouses {
constexpr unsigned Oak=0x73523f,Beam=0x523e35,Plank=0xa87d59,Ashlar=0xb59f83;
constexpr unsigned Lintel=0xe3cfaa,Sill=0xccb797,Glow=0xfbe4aa,Iron=0x4a4843;
constexpr int Storey=7;
struct Plan {
    enum Part {Empty,Shop,Side,Rear,Gallery,Cornice};
    enum Pitch {Cross,Long,Hip,Pair};
    Part part=Empty;
    int height=0;
    unsigned ground=0,wall=0,tiles=0,cloth=0,light=0,seed=0;
    int a=0,b=0,w=0,d=0,ax=0,hand=1;
    int floors=0,plate=0,top=0,edge=0,along=0,end=0,step=0;
    bool front=false,back=false,flank=false,joint=false,opening=false;
    bool balcony=false,stack=false,crest=false,braced=false;
    bool bookcase=false,alcove=false,tie=false,rail=false,galleryDoor=false;
    int projection=0,cover=0,jointTop=0,dormer=-1,bayBox=-1;
    unsigned surface() const { return ground; }

    Plan(const CrownPlan &p,const RoyalLot &lot,int u,int v) {
        // Clip to the *unshifted* grid. Street widths don't change when the
        // house sits off axis or the recessed shop front faces the other way.
        const int cx=floorLand(lot.x,64)*64+32,cy=floorLand(lot.y,64)*64+32;
        if(magnitude(u-cx)>26 || magnitude(v-cy)>26)return;
        a=u-lot.x;b=(v-lot.y)*lot.front;w=lot.width;d=lot.depth;
        ax=magnitude(a);hand=a<0?-1:1;
        const unsigned h=landHash(p.key^0x484f4d45u,lot.index,lot.job);
        const int radius=largest(magnitude(cx),magnitude(cy));
        const int borough=lot.borough;
        // Higher lodgings cluster near the centre. A workshop can interrupt
        // a street of tall town houses, especially in the foundry quarter.
        const int n=std::clamp(2+int((h>>4)%2)+(radius<310)+(radius<160)
                        +(borough==3 && h%5==0)-(borough==0 && h%4==0),2,5);
        const unsigned side=h>>(hand>0?11:18);
        const int reach=25-hand*(lot.x-cx);
        const int rear=25+(lot.y-cy)*lot.front;
        const int street=25-(lot.y-cy)*lot.front;
        const bool wing=reach-w>=7 && side%7!=0;
        const int outer=reach-(wing && reach-w>=10?int(side%3):0);
        const int toward=(std::min)(street,d+3+int((side>>2)%11));
        const int wingFloors=(std::max)(2,n-1-int((side>>6)%2));
        const int rearFloors=(std::max)(2,n-1-int((side>>7)%2));
        const int backSpan=(side&16u)?(std::max)(w,outer-3):w;
        const int backLine=rear-int((side>>4)%3);
        const bool returnWing=side%5!=0 && backLine-d>=7;
        int left=-w,right=w,nearWall=-d,farWall=d;
        // Boroughs have different rooflines. On broad fronts, paired gables
        // break the ridge into two narrow houses above one shared shop.
        Pitch pitch=borough==0 ? ((h&2)?Long:Hip) : borough==1 ? ((h&1)?Pair:Cross) :
                    borough==2 ? ((h&4)?Long:Pair) : ((h&2)?Hip:Cross);
        balcony=(h&8)!=0 || lot.job==5 || lot.job==14;
        const bool main=ax<=w && magnitude(b)<=d;
        const bool onSide=wing && ax>w && ax<=outer && b>=-d+1 && b<=toward;
        const bool behind=returnWing && ax>=4 && ax<=backSpan && b< -d && b>=-backLine;
        if(main) {
            part=Shop;floors=n;seed=h;
            // At the two party walls the leaves on both sides always align.
            joint=(ax==w && wing && b>=3 && b<=5) ||
                  (b==-d && returnWing && ax>=5 && ax<=7);
            jointTop=Storey*(ax==w?wingFloors:rearFloors);
            opening=(b==d || b==-d) && ax<=2;
            galleryDoor=balcony && b==d && ax<=1;
            if(a==-w+1 || a==-w+2)step=3-b;
            if(step<1 || step>6)step=0;
            rail=a==-w+3 && b>=-3 && b<=0;
            tie=(a==-w+3 || a==w-3) && b>=-d+2 && b<=d-2;
            bookcase=b==-d+1 && ax>=8 && ax<w-3;
            // Keep the station (-5,0), shoulder of the bed (6,-3),
            // shopkeeper (-2,1) and every cell of the door axis unobstructed.
            alcove=ax==w-1 && a>0 && b>=-1 && b<=1;
        } else if(onSide || behind) {
            const int inner=onSide?w+1:4,farthest=onSide?outer:backSpan;
            left=hand>0?inner:-farthest;right=hand>0?farthest:-inner;
            part=onSide?Side:Rear;
            seed=landHash(h,hand,onSide?1:2);
            jointTop=(onSide?wingFloors:rearFloors)*Storey;
            if(onSide) {
                nearWall=-d+1;farWall=toward;
                floors=wingFloors;pitch=(side&2)?Cross:Hip;
                joint=ax==w+1 && b>=3 && b<=5;
                opening=b==farWall && magnitude(2*a-left-right)<=2;
                bookcase=b==nearWall+1 && a>left+1 && a<right-1;
                alcove=ax==outer-1 && b>=0 && b<=2;
            } else {
                nearWall=-backLine;farWall=-d-1;
                floors=rearFloors;
                pitch=(side&4)?Long:Hip;
                joint=b==farWall && ax>=5 && ax<=7;
                opening=ax==4 && magnitude(2*b-nearWall-farWall)<=2;
                bookcase=ax==farthest-1 && b>nearWall+1 && b<farWall-1;
            }
        } else if(b>d && b<=d+4 && ax<=w) {
            part=Gallery;seed=h;floors=n;
            projection=b-d;
            ground=projection<=3 ? (projection==3?Sill:0xc1ab8e) : 0u;
            // Continuous side gallery or sloping cloth sunshade. Projection
            // four is reserved for the drip edge, never a doorway support.
            if(projection==4 && balcony) {part=Empty;return;}
            height=balcony ? (projection==3 || ax==w ? (ax%4==0?9:8) : 7) :
                             8-(projection+1)/2;
            cover=height;
            if(projection==1 && (h&32) && ax>=4 && ax<=w-1)
                bayBox=magnitude(ax-(w-3));
        } else if((b==-d-1 && ax<=w) || (ax==w+1 && magnitude(b)<=d)) {
            part=Cornice;seed=h;floors=n;
        } else {
            if(ax<=2 && b< -d)ground=0xbba98e;
            return;
        }

        static constexpr unsigned plaster[]={0xe8d6b6,0xdcc4a1,0xe4d9c1,0xd5c6a9,0xd8c4a6,0xe9daba};
        static constexpr unsigned slate[]={0x625d5b,0x646c70,0x535f67,0x646969,0x6d7070,0x5c6870,0x77645a,0x555d63};
        static constexpr unsigned canvas[]={0x956653,0x748073,0x57777f,0x89704d,0x705959};
        wall=plaster[(seed>>8)%6];tiles=slate[(2*borough+(seed>>15)%3)%8];
        cloth=canvas[(lot.job+borough)%5];
        if(part==Gallery && projection>1)return;
        plate=Storey*floors;
        const int dx=nearer(a-left,right-a),dy=nearer(b-nearWall,farWall-b);
        // Roof pitches are continuous even over a zone seam. Edge columns
        // copy the pitch at the wall below instead of making a second roof.
        const int sx=(std::max)(0,dx),sy=(std::max)(0,dy);
        int run=pitch==Long?sy:pitch==Hip?nearer(sx,sy):sx;
        if(pitch==Pair)run=nearer(sx,magnitude(a));
        const int rise=pitch==Pair ? run : (2*run+1)/3;
        top=plate+1+rise;
        height=top;
        crest=pitch==Pair?magnitude(2*ax-w)<=1:
              pitch==Long?magnitude(2*b-nearWall-farWall)<=1:
              pitch==Cross?magnitude(2*a-left-right)<=1:
              (magnitude(2*a-left-right)<=1 || magnitude(2*b-nearWall-farWall)<=1) &&
              run>=nearer((right-left)/2,(farWall-nearWall)/2);
        if(part==Cornice || part==Gallery)return;
        if(run%4==2)tiles-=0x050505;
        // Glazed dormers face out of the long slopes. Build only above
        // existing roof cells so a shallow slope cannot leak into the loft.
        if(part==Shop && pitch!=Pair) {
            const bool wide=pitch==Long || pitch==Hip;
            const int in=wide?dy:dx;
            const int off=wide?magnitude(ax-(w-5)):magnitude(b-2);
            if(in<=5 && off<=2 && (wide?b>0:(a>0 || (seed&4))) && plate+5-off>top) {
                dormer=off;
                height=plate+5-off;
            }
        }
        ground=(dx==0 || dy==0)?Ashlar:((a+46+(b+39)/4)%6==0?0x976f50:Plank);
        front=dy==0 && b==farWall;back=dy==0 && b==nearWall;flank=dx==0;
        edge=nearer(dx,dy);along=flank?b-nearWall:a-left;
        end=flank?farWall-nearWall:right-left;
        const int bay=(along+int((seed>>9)%2))%5;
        braced=bay==0 || along==0 || along==end;
        light=((seed>>6)+unsigned(along/5)+unsigned(front)*3)%5==0?Glow:0x897c65;
        // One squat chimney on the workroom, cap level across its footprint.
        stack=part==Shop && a>=3 && a<=4 && b>=-d+2 && b<=-d+3;
        if(stack)height=plate+(pitch==Cross?(2*(w-3)+1)/3:pitch==Pair?4:2)+4;
    }

    unsigned voxel(int z) const {
        if(z<=0 || z>height)return 0;
        if(part==Gallery) {
            if(z==top)return 0x444e54;
            if(z>cover) {
                // A little projecting oriel above selected trade counters.
                if(bayBox<0 || bayBox>2 || z>13)return 0;
                if(z==13 || z==9 || bayBox==2)return Beam;
                return z==12?Glow:z==8?Plank:bayBox==0?Oak:0x566261;
            }
            if(balcony) {
                if(z==7)return projection==3 || ax==w?Beam:Plank;
                if(z>=8)return z==9?Oak:Beam;
                if(projection==3 && ax==w-1)return z==1 || z==6?Lintel:Oak;
                if(z==6 && (ax>=w-2 || (projection==3 && ax==w-3)))return Beam;
            } else {
                if(z==cover)return (ax/3)%2?cloth:0xe0cea9;
                if(ax==w-1 && projection==3 && z<=6)return Oak;
                if(z==cover-1 && ax==w-1)return Beam;
            }
            return 0;
        }
        if(stack && z>=plate)return z==height?Iron:z==height-1?Ashlar:0x9a806c;
        if(dormer>=0 && z>top) {
            if(z==height)return 0x444e54;
            if(dormer==2 || z==plate+4)return Beam;
            if(z==plate+3 && !dormer)return Glow;
            return dormer==0?Oak:wall;
        }
        if(z==top)return crest || part==Cornice ? 0x444e54 : tiles;
        if(part==Cornice)return z==plate && ax%5==0?Beam:0;
        if(z>plate) {
            // Overlap adjacent treads of the sloped tile skin.
            if(edge)return z==top-1?Beam:0;
            const int h=z-plate;
            if(z==top-1 || along*2==end || h==1)return Beam;
            if(h<=3 && magnitude(2*along-end)<=4)return h==2?Glow:Oak;
            return wall;
        }
        const int level=z/Storey,k=z%Storey;
        if(!edge) {
            if(!k)return Beam;
            if((opening && !level) || (galleryDoor && level==1) || (joint && z<jointTop)) {
                if(k<=4 || (k==5 && part==Shop && ax<=1))return 0;
                return k==6?Beam:Lintel;
            }
            if(part==Shop && (front || back) && ax==3 && !level)return k==1?Ashlar:Lintel;
            if(braced)return k==1 && !level?Ashlar:Beam;
            // Framed window pairs, sills and occasional warm panes. Ground
            // courses read as local stone rather than a copy of the lofts.
            const int slot=(along+int((seed>>9)%2))%5;
            if((slot==2 || slot==3) && along>=2 && along<=end-2) {
                if(k==2)return level?Oak:Sill;
                if(k==3 || k==4)return light==Glow && level%2==0?Glow:0x566261;
                if(k==5)return light;
                if(k==6)return level?Beam:Lintel;
            }
            if(k==1)return level?Oak:Sill;
            if(level && (k==6 || (k==5 && (slot==1 || slot==4))))return Oak;
            return level?wall:k==2 || k==5?0xcbb699:0xd8c5a7;
        }
        if(step) {
            if(!k && step>=3 && level<floors)return 0;
            if(k==step && level<floors-1)return Oak;
        }
        if(!k)return level==floors?Beam:tie?Oak:Plank;
        if(rail && level && (k==1 || (k==2 && (b==-3 || b==0))))return Beam;
        if(tie && k==6 && !(rail && level))return Beam;
        if(bookcase && k<=4)return k==1 || k==4?Oak:k==2?cloth:Plank;
        if(alcove && k<=4) {
            if(k==1)return Sill;
            if(k==4)return Beam;
            return b==0?Iron:Ashlar;
        }
        // Leave a route on both sides of the stair and through each wing.
        // The sleeping chambers occupy only the upper shop floors.
        if(part==Shop && level && b==-1 && ax>=3 && ax<w-4)
            return (ax==5 || ax==6) && k<=4?0:k==6 || ax==4 || ax==7?Oak:wall;
        return 0;
    }
};
} // namespace cityhouses

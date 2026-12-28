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
    enum Pitch {Cross,Long,Hip,Pair,Clipped,Monitor,Folds,Lean};
    enum Form {Forge,Inn,Garden,Bakery,Mill,Wharf,Loom,Archive,Merchant,Forms};
    enum Annex {Lodging,Arcade,Shed,Lookout};
    Form form=Merchant;
    Annex annex=Lodging;
    int trade=0,split=0,lower=0,hip=0,saw=0;
    int tx=0,ty=0,rad=0,crown=0;
    bool shopRoof=false,stagger=false;
    Part part=Empty;
    int height=0;
    unsigned ground=0,wall=0,tiles=0,ridge=0,cloth=0,light=0,seed=0;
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
        const unsigned h=crownland::household(p,lot);
        const int radius=largest(magnitude(cx),magnitude(cy));
        const int borough=lot.borough;
        // Higher lodgings cluster near the centre. A workshop can interrupt
        // a street of tall town houses, especially in the foundry quarter.
        // In royalTrades order. Keep the house and its shop in the same
        // address as its original counter, bedroom, lamp and daily routes.
        static constexpr Form use[]={Forge,Forge,Forge,Merchant,Mill,Inn,Garden,Loom,
            Bakery,Mill,Merchant,Wharf,Loom,Merchant,Inn,Archive,Archive,Wharf,Archive,Loom};
        trade=lot.job;form=use[trade];
        const int density=std::clamp(2+int((h>>4)%2)+(radius<310)+(radius<160)
                        +(borough==3 && h%5==0)-(borough==0 && h%4==0),2,5);
        // Different trades need different volumes. The left-hand stair
        // stack serves every full storey. Lower roofs attach on its right.
        int n=density;
        switch(form) {
        case Forge:n=trade==1?3:2;split=3;lower=1;break;
        case Inn:n=largest(3,density);split=w/2;lower=n-1;break;
        case Garden:n=2+int(h%2);split=3;lower=1;break;
        case Bakery:n=2;split=w/2;lower=1;break;
        case Mill:n=2;break;
        case Wharf:n=trade==11?2:3;break;
        case Loom:n=nearer(3,density);break;
        case Archive:n=3+int(h%2);break;
        case Merchant:n=largest(3,density);split=3;lower=n-1-int((h>>7)%2);break;
        default:break;
        }
        stagger=split>0 && a>split;
        const crownland::Wings wings(lot,h,hand,cx,cy);
        const auto side=wings.side;
        const int outer=wings.outer,toward=wings.toward;
        const int backSpan=wings.backSpan,backLine=wings.backLine;
        const bool wing=wings.wing,returnWing=wings.returnWing;
        const int wingFloors=largest(2,n-1-int((side>>6)%2));
        const int rearFloors=largest(2,n-1-int((side>>7)%2));
        const auto annexFor=[&](bool lateral) {
            if(lateral && outer-w>=9 && (form==Archive || form==Inn || side%6==0))return Lookout;
            if(form==Garden || (form==Archive && !lateral) || side%7==1)return Arcade;
            if(form==Forge || form==Mill || form==Wharf || side%6==2)return Shed;
            return Lodging;
        };
        int left=-w,right=w,nearWall=-d,farWall=d;
        // Use one roof survey per household, independent of the choice of
        // attached wings. Adjacent roofs can run across one another or
        // finish with clipped gables above a shorter rear range.
        static constexpr Pitch mainPitch[]={Cross,Long,Clipped,Pair,Hip,Long,Pair,Cross,Clipped};
        const auto roof=landHash(h^0x54494c45u,lot.index,borough);
        Pitch pitch=mainPitch[roof%9];
        if(form==Forge || form==Bakery)pitch=Long;
        if(form==Mill)pitch=Monitor;
        if(form==Loom)pitch=Folds;
        if(form==Inn || form==Wharf || form==Merchant)pitch=Cross;
        if(form==Archive || form==Garden)pitch=Hip;
        balcony=form==Inn || (form==Merchant && (h&8)!=0);
        const bool main=ax<=w && magnitude(b)<=d;
        const bool onSide=wing && ax>w && ax<=outer && b>=-d+1 && b<=toward;
        const bool behind=returnWing && ax>=4 && ax<=backSpan && b< -d && b>=-backLine;
        if(main) {
            part=Shop;floors=n;seed=h;
            // At the two party walls the leaves on both sides always align.
            joint=(ax==w && wing && b>=3 && b<=5) ||
                  (b==-d && returnWing && ax>=5 && ax<=7);
            const bool lateral=ax==w;
            const auto connected=annexFor(lateral);
            jointTop=Storey*(connected==Lodging?(lateral?wingFloors:rearFloors):1);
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
            annex=annexFor(onSide);
            jointTop=nearer(onSide?wingFloors:rearFloors,stagger?lower:n)*Storey;
            if(onSide) {
                nearWall=-d+1;farWall=toward;
                floors=wingFloors;
                pitch=seed%5==0?Hip:seed%5==1?Clipped:seed%5==2?Long:Cross;
                joint=ax==w+1 && b>=3 && b<=5;
                opening=b==farWall && magnitude(2*a-left-right)<=2;
                bookcase=b==nearWall+1 && a>left+1 && a<right-1;
                alcove=ax==outer-1 && b>=0 && b<=2;
            } else {
                nearWall=-backLine;farWall=-d-1;
                floors=rearFloors;
                pitch=seed%4==0?Hip:seed%4==1?Clipped:Long;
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
            if(projection==4 && (balcony || form==Garden || form==Mill)) {part=Empty;return;}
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
        static constexpr unsigned slate[]={
            0x625d5b,0x5e6d74,0x566674,0x657677,0x746c65,0x536673,
            0x826553,0x647569,0x88604f,0x797669,0x606872,0x587472};
        static constexpr unsigned canvas[]={0x956653,0x748073,0x57777f,0x89704d,0x705959};
        // Keep families of tiles together with the occasional re-roofed
        // wing. A weathered copper ridge picks out a few taller shops.
        const unsigned color=(roof>>8)%12;
        const bool newTiles=(part==Side || part==Rear) && (seed&3)==1;
        wall=plaster[(seed>>8)%6];tiles=slate[newTiles?(seed>>15)%12:color];
        ridge=(roof>>16)%7==0 && floors>=3?0x728d80:tiles-0x111110;
        cloth=canvas[(lot.job+borough)%5];
        if(form==Forge) {wall=0xb9a28b;tiles=0x545960;ridge=0x464545;}
        if(form==Garden) {wall=0xd8d7b5;tiles=0x518377;ridge=0x47625a;}
        if(form==Bakery) {wall=0xf1d7a3;tiles=0x9d654b;ridge=0x694438;}
        if(form==Wharf) {wall=0xb99c74;tiles=0x536776;ridge=0x394954;}
        if(form==Archive){wall=0xc3bba4;ridge=0x5b756f;}
        if(form==Loom)cloth=trade==7?0x587c96:trade==12?0xd5bc90:0x975973;
        shopRoof=part==Gallery || part==Shop || part==Cornice;
        if(part==Gallery) {
            // Project each distinct street elevation inside the apron.
            if(form==Forge)cover=trade==1?26:21;
            if(form==Inn)cover=Storey*(n-1)+3;
            if(form==Wharf)cover=19;
            if(form==Bakery)cover=15;
            if(form==Mill || form==Garden || form==Archive || form==Loom)cover=11;
            if(form!=Merchant)height=cover;
            if(projection>1)return;
        }
        if(shopRoof && stagger) {floors=lower;pitch=Lean;}
        plate=Storey*floors;
        const int dx=nearer(a-left,right-a),dy=nearer(b-nearWall,farWall-b);
        // Roof pitches are continuous even over a zone seam. Edge columns
        // copy the pitch at the wall below instead of making a second roof.
        int sx=largest(0,dx),sy=largest(0,dy);
        int center=left+right;
        if(shopRoof && split && !stagger) {
            sx=nearer(sx,split-a);
            center=left+split;
        }
        int run=pitch==Long?sy:pitch==Hip?nearer(sx,sy):sx;
        if(pitch==Pair)run=nearer(sx,magnitude(a));
        const int clip=3+int((seed>>19)%3);
        if(pitch==Clipped)run=nearer(sx,sy+clip);
        if(pitch==Lean)run=sx;
        if(pitch==Monitor) {
            // Parallel sawtooth lights over the two carriage bays.
            saw=(std::clamp(b,-d,d)+d)%8;
            run=saw;
        }
        if(pitch==Folds) {
            const int bay=(w+1)/3;
            const int fold=magnitude(ax-bay*2);
            run=nearer(sx,largest(0,bay-nearer(ax,fold)));
        }
        auto slope=[&](int n) {
            if(pitch==Pair || pitch==Folds)return n;
            if(pitch==Monitor)return (n+1)/2;
            if(pitch==Lean)return (n+1)/3;
            switch((seed>>21)%4) {
            case 0:return (n+1)/2;
            case 1:return (3*n+2)/4;
            default:return (2*n+1)/3;
            }
        };
        const int rise=slope(run);
        top=plate+1+rise;
        if(shopRoof && stagger && form==Garden)top=0;
        height=part==Gallery?largest(top,height):top;
        crest=pitch==Pair?magnitude(2*ax-w)<=1:
              pitch==Long?magnitude(2*b-nearWall-farWall)<=1:
              pitch==Monitor?saw==7:pitch==Folds?run==(w+1)/3:
              pitch==Lean?a==split+1:
              (pitch==Cross || pitch==Clipped)?magnitude(2*a-center)<=1 && run==sx:
              (magnitude(2*a-left-right)<=1 || magnitude(2*b-nearWall-farWall)<=1) &&
              run>=nearer((right-left)/2,(farWall-nearWall)/2);
        if(part==Cornice || part==Gallery)return;
        if(run%4==2)tiles-=0x050505;
        // Glazed dormers face out of the long slopes. Build only above
        // existing roof cells so a shallow slope cannot leak into the loft.
        if(part==Shop && !stagger && (form==Inn || form==Merchant || form==Bakery)) {
            const bool wide=pitch==Long || pitch==Hip;
            const int in=wide?dy:dx;
            const int off=wide?magnitude(ax-(w-4-int((seed>>24)%3))):magnitude(b-int((seed>>24)%7)+3);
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
        if(part==Shop && stagger && form==Garden) {
            // Open bed, glass trellis on the far boundary and a rear wall.
            height=9;ground=edge?0x82a05c:Ashlar;
        }
        if(annex==Shed || annex==Arcade)height=12;
        if(annex==Lookout || (part==Shop && form==Archive)) {
            // A stone drum rises through the tiled roof. The lower shop
            // floor and both landing paths run unbroken below its sill.
            rad=annex==Lookout?nearer(6,(right-left)/2):5;
            tx=a-(annex==Lookout?(left+right)/2:w-5);
            ty=b-(annex==Lookout?farWall-rad:1-d+5);
            hip=largest(magnitude(tx),magnitude(ty))+nearer(magnitude(tx),magnitude(ty))/2;
            crown=annex==Lookout?22+int((seed>>11)%6):plate+8;
            if(annex==Lookout)height=9;
            if(hip<=rad)height=crown+2+(rad-hip)*2;
        }
        stack=part==Shop && (form==Inn || form==Bakery || form==Forge) &&
              a>=-6 && a<=-5 && b>=-d+2 && b<=-d+3;
        if(stack)height=plate+nearer(14,(w+split)/3+6);
    }

    // All projecting shop fronts stay inside the four surveyed apron
    // courses. Keep the doorway and the hanging town lantern unobstructed.
    unsigned porch(int z) const {
        const int p=projection;
        const bool post=ax==w-1 && p==3;
        if(z==top)return ridge;
        if(z>cover)return 0;
        if(form==Inn) {
            // Paired open galleries for the guest rooms.
            if(p>3)return 0;
            if(post && z<=cover)return z%7==0?Sill:Beam;
            if(z%7==0)return p==3?Beam:Plank;
            if(p==3 && z>7 && (z%7==2 || (z%7==1 && !(a%3))))return Oak;
            if(z%7==6 && ax>=w-2)return Beam;
            if(z==5 && ax==w-2 && p==2)return Glow;
            return z==6 && ax==w-2?Iron:0;
        }
        if(form==Forge) {
            const int x=magnitude(a-w+4),r=largest(x,magnitude(p-2));
            // Tapered brick flue, a hooded brazier and the chimney pot.
            if(r<=2 && a>=4) {
                if(z<=6) {
                    if(p==4 && x<=1 && z>=2 && z<=4)
                        return z==2?0xdf7d3d:z==3 && !x?Glow:0x433431;
                    return z==1 || z==6?Iron:z%3?0x996b53:0xa17861;
                }
                if(r<=1 || (r==2 && (z<=8 || z==cover-1))) {
                    if(z==cover)return !r?0x372e2a:Iron;
                    return z%6==1?0x6d5a50:0x976955;
                }
            }
            if(p<=3 && a<=3) {
                if(post && z<=7)return z==1?Ashlar:Oak;
                if(z==9-p)return tiles;
                if(z==8-p && ax==w-2)return Beam;
                if(z==9-p && ax==w-2 && p>1)return Beam;
            }
            return 0;
        }
        if(form==Bakery) {
            const int x=magnitude(a-w+4),r=largest(x,magnitude(p-2));
            if(a>=4 && x<=3) {
                if(z<=3)return z==3?Sill:0xa86e52;
                if(z<=7 && r+(z-4)/2<=3) {
                    if(p==4 && x<=1 && z<=5)return z==4?Glow:0x4e3327;
                    return z<=5?0xddac77:0xe7c59b;
                }
                if(!r)return z==15?Iron:0x965c45;
            }
            if(a<4 && z==8-p/2)return (ax/2)%2?0xb2644a:0xe8d2a1;
            if(a<=-4 && ax<w && p<=3) {
                if(z<=2)return z==1?Oak:Sill;
                if(z==3 && a%3!=0)return p==1?0x996337:0xe5ad56;
            }
            return 0;
        }
        if(form==Wharf) {
            // Twin struts carry a loft hoist and hanging coil above the
            // wide loading door. Nothing hangs below the first storey.
            if(p<4 && ax==4 && z<=14)return z%7?Oak:Iron;
            if(ax<=4 && z==14 && (p==3 || !a))return Beam;
            if(ax<=1 && p==4 && z>=11 && z<=15)return z==13 && !a?Sill:Iron;
            if(!a && p==4 && z>=8 && z<=10)return z==8?Iron:0xcfb681;
            if(!a && z==16)return Oak;
            if(a>=6 && ax<w && p<=3 && z<=3)return z==3 || p==2?Oak:0x98623c;
            return 0;
        }
        if(form==Loom) {
            const int rail=ax/4;
            if(z==9-p/2)return rail%2?cloth:0xe5d7b0;
            if(p==4 && ax>=4 && z>=4+rail%3 && z<7)
                return z==4+rail%3?0xd6b571:rail%2?cloth:0x738689;
            if(post && z<=7)return Oak;
            return z==6 && ax>=4 && p==1?Beam:0;
        }
        if(form==Archive) {
            if(p>3)return 0;
            if(ax==w-1 || ax==5) {
                if(p==3 && z<=8)return z==1 || z==7?Ashlar:0xe3d7bd;
                if(z==7)return Lintel;
            }
            if(z==8)return Sill;
            if(z==9 && p==3)return ridge;
            if(z==7 && p==3 && ax>5)return 0xc8bdab;
            return 0;
        }
        if(form==Garden) {
            if(a<=3 && z==9-p)return ax%4?0x829c8a:Oak;
            if(a<=3 && ax%4==0 && z==8-p && p<=2)return Oak;
            if(a<=-4 && p==2 && z<=3)
                return z==1?Oak:z==2?0x64914e:ax%2?0xbca867:0xdba095;
            return 0;
        }
        if(form==Mill) {
            if(post && z<=7)return Oak;
            if(z==9-p && (ax>=4 || p<=2))return ax%4==0?Beam:Plank;
            if(p<=2 && !(ax%4) && z==8-p)return Beam;
            if(a<-4 && ax<w && p<=3 && z<=4-p)
                return a==-5?0xd6ad72:z%2?0x855e46:0xa37650;
        }
        return 0;
    }

    unsigned pavilion(int z) const {
        // Upper arcade over a planted courtyard or a single roof above
        // an open work floor. The shared doors always have a clear bay.
        if(z<=4 && (joint || opening || (ax<=7 && b<=-d) ||
                (ax<=w+2 && b>=3 && b<=5)))return 0;
        if(annex==Arcade) {
            if(edge>2)return 0;
            if(z==8+edge)return edge?tiles:ridge;
            if(z==7+edge)return Beam;
            if(!edge && !(along%5) && z<7)return z==1?Ashlar:Oak;
            if(!edge && z==6 && along%5==1)return Glow;
            return 0;
        }
        const int pitch=nearer(4,part==Side?(ax-w)/3:(-b-d)/3);
        if(z==11-pitch)return (along%5==0)?Beam:tiles;
        if(z==10-pitch)return Oak;
        if(!edge && (along%6==0 || along==end) && z<10-pitch)
            return z<=2?Ashlar:Oak;
        if(edge==2 && z<=2 && along%8>=4)return z==2?Plank:Oak;
        return 0;
    }

    unsigned drum(int z) const {
        const int rim=nearer(magnitude(tx),magnitude(ty));
        if(z>crown) {
            if(z>=height-2)return hip==0?0xb09257:hip==rad?ridge:tiles;
            return 0;
        }
        if(z==crown || z==crown-1)return z==crown?ridge:Lintel;
        if(z==crown-7)return Beam;
        if(hip<rad)return 0;
        if(z>=crown-5 && z<=crown-3 && rim<=1)return rim?0x596664:Glow;
        return z%5?0xbfb39c:0x9f9483;
    }

    unsigned voxel(int z) const {
        if(z<=0 || z>height)return 0;
        if(annex==Arcade || annex==Shed)return pavilion(z);
        if(annex==Lookout) {
            if(z==7)return Beam;
            if(z>7)return hip<=rad?drum(z):z==8?tiles:0;
        }
        if(part==Shop && form==Archive && hip<=rad && z>plate)return drum(z);
        if(part==Gallery) {
            if(form!=Merchant)return porch(z);
            if(z==top)return ridge;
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
        if(part==Shop && stagger && form==Garden) {
            if((joint || opening) && z<=4)return 0;
            if(b==-d || a==w) {
                if(z==1 || z==7)return Oak;
                if(z<7)return along%4?0x8eb3ab:Beam;
            }
            if(z==8 && a==w)return Beam;
            if(z==9-(w-a)/3 && a>=w-3)return b%4==0?Beam:0x99b9ab;
            if(z==8 && a==w-2 && !(b%4))return Beam;
            if(b>=d-3 && b<=d-1 && a>=5 && ax<=w-2) {
                if(z==1)return Oak;
                if(z==2)return 0x67853c;
                if(z==3 && (a+b)%3==0)return b%2?0xd8b157:0x976d83;
            }
            return 0;
        }
        if(stack && z>=plate)return z==height?Iron:z==height-1?Ashlar:0x9a806c;
        if(dormer>=0 && z>top) {
            if(z==height)return ridge;
            if(dormer==2 || z==plate+4)return Beam;
            if(z==plate+3 && !dormer)return Glow;
            return dormer==0?Oak:wall;
        }
        if(part==Shop && split && a==split && z>lower*Storey && z<top) {
            const int q=z%7;
            if(!q || b%5==0 || z==top-1)return Beam;
            if(q>=3 && q<=5 && b%3)return 0x5a6a68;
            return wall;
        }
        if(z==top)return crest || part==Cornice ? ridge : tiles;
        if(part==Cornice)return z==plate && ax%5==0?Beam:0;
        if(z>plate) {
            // Overlap adjacent treads of the sloped tile skin.
            if(form==Mill && part==Shop && saw==7)
                return ax%5 && z<=top-2?0x889c9a:Beam;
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
            if(part==Shop && front && ax<w) {
                if(form==Inn && level && ax<=1)return k<6?0:Beam;
                if(form==Wharf && ax<=3 && level==1)
                    return ax==3 || k==6?Iron:ax==0 || k==2?Beam:Plank;
                if(form==Archive && ax>=4 && k>=2 && k<=5)
                    return ax%4==0?Sill:k==5 && ax%2?wall:ax%4==2?Glow:0x64767a;
                if(!level && ax>=4) {
                    if(form==Forge || form==Mill || form==Wharf)
                        return !(ax%5) || k==6?Beam:k==1?Ashlar:0;
                    if(form==Loom || form==Bakery || form==Merchant) {
                        if(k<=2)return k==1?Oak:Sill;
                        if(!(ax%4) || k==6)return Beam;
                        if(form==Loom)return k==5?cloth:ax%2?0xc5a25f:0x747a80;
                        return k==5 && ax%3==0?Glow:0x69797b;
                    }
                }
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

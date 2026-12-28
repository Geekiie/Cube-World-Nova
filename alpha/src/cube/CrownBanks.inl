// Local coordinates in the Crown's own frame. All four wall faces, including
// their shared corners, are sampled analytically on either side of a zone seam.
namespace citybanks {
struct Plan {
    enum Part { None, Curtain, Keep, Passage, Shed, WharfLamp, Mooring, Garden };
    static constexpr unsigned Chalk=0xf4e6cb, Ashlar=0xd9c9ab, Wash=0xe7d8ba, Foot=0xa29784,
        Joint=0xb8ac98, Slate=0x405065, Tile=0x52687a, Ridge=0x687f87, Dark=0x323941,
        Glass=0x355160, Oak=0x75503a, Rail=0x523828, Board=0xa77950, Brass=0xcd9851,
        Glow=0xfbe4aa, Ivy=0x53804a, Bud=0x89a74e, Flag=0x287777;
    int height=0;
    unsigned ground=0;
    Part part=None;
    // Tower radii and wall depths are resolved once per column.
    int a=0,b=0,side=0,span=0,eave=0,cap=0;
    unsigned stone=Ashlar;

    Plan(const CrownPlan &p,int u,int v,const CrownColumn &c) {
        const int x=magnitude(u),y=magnitude(v),r=largest(x,y),lane=nearer(x,y);
        if(r>CrownWallRadius+2 || c.house || c.tree || c.awning || c.rearCourt)return;
        const int water=v-canalBank(u);
        if(r<CrownWallRadius-4 && magnitude(water)<=16) {
            waterfront(u,water,c);
            return;
        }
        if(r<CrownWallRadius-16)return;
        stone=(landHash(p.key,x/5,y/5)&3u)==0?Wash:Ashlar;
        side=r-CrownWallRadius;
        if(lane<=12) {
            // Leave both lanes, the divider, sill, and every moving block to
            // crownentry. The watch bridge spans them above a full lift.
            if(side < -8)return;
            part=Passage;a=lane;b=magnitude(side+3);
            height=26+(5-b)/2;
            return;
        }

        // The keep at a corner belongs to both walls. The two towers at each
        // entrance stand behind the grilles, with room for the street warden.
        if(lane>=CrownWallRadius-16) {
            tower(x-(CrownWallRadius-7),y-(CrownWallRadius-7),8,35);
        } else if(lane<=28) {
            tower(lane-20,side+6,7,32);
        } else {
            const int station=(lane+32)/64;
            // Set the two waterside towers back from the end of the towpath.
            const int shift=(x>y && v>0 && station==3)?12:0;
            if(station>=1 && station<=6)
                tower(lane-64*station-shift,side+5,6,station%2?24:28);
        }
        if(part==Keep)return;
        if(side < -4)return;
        part=Curtain;
        a=magnitude(side+1);
        b=magnitude((lane+8)%16-8);
        height=a<3?16:(lane%8<5?19:17);
        if(a==3 && b<=1)height=20;
    }

    void tower(int x,int y,int radius,int roof) {
        a=largest(magnitude(x),magnitude(y));
        b=nearer(magnitude(x),magnitude(y));
        if(a>radius+1 || a+b>2*radius)return;
        part=Keep;span=radius;eave=roof;
        // Broad hipped slate roofs, inset box lanterns at the four corners.
        cap=roof+1+(radius+1-a)*2/3;
        height=cap+(a<=1?1:0);
    }

    void waterfront(int u,int dy,const CrownColumn &c) {
        const int quay=magnitude(dy),off=magnitude((magnitude(u)+32)%64-32);
        if(c.coveredBerth) {
            part=Shed;a=c.dockX;b=c.dockY;
            height=6+(6-b)/3;
            ground=a%4?Board:Oak;
            return;
        }
        if(c.canal) {
            if(c.bridge) {
                // Nine clear planks across. Fastenings stay flush with the
                // deck, including on the broad crossings at the wall ends.
                if(off==4 && magnitude(u)<409)ground=quay%3?Rail:Brass;
                else if(quay==7)ground=Oak;
                else ground=(dy+7)%3?Board:0x916846;
            }
            return;
        }
        if(quay<8 || quay>13)return;
        ground=quay==8?(off%4?Wash:Joint):quay==9?Foot:
               (off+quay*2)%7==0?0xaea797:0xc5beaa;
        if(quay!=8 || magnitude(u)>=407)return;
        // Porters and their boxes stay on the inland side, 10-16 from the
        // channel. Keep all the street approaches free, even at the bends.
        if(off==7 || off==25) {
            part=WharfLamp;height=off==7?7:5;
        } else if(off==12 || off==13) {
            part=Mooring;height=2;
        } else if(off>=17 && off<=21) {
            part=Garden;a=off-17;
            height=a==0 || a==4?1:a==2?3:2;
        }
    }

    unsigned course(int h) const {
        if(h==1 || h==2)return Foot;
        return h%6==0?Joint:stone;
    }

    unsigned keep(int h) const {
        if(h>cap)return Brass;
        if(h>=eave)return h==eave?Dark:a==b?Ridge:h==cap?Tile:Slate;
        // Overhanging gallery on stepped brackets and cut timber ends.
        if(h>=eave-8) {
            if(h==eave-1 || h==eave-8)return a>=span?Slate:Chalk;
            if(a>span)return h==eave-7 && b<=span-2?Brass:0;
            if(h==eave-7 || h==eave-2)return Oak;
            if(b>=span-2 || b==0 || b==4)return Chalk;
            if(a==span)return h==eave-6?Brass:0;
            if(a==span-1)return h==eave-4 && b<=2?Glow:Glass;
            return Rail;
        }
        if(a>span)return h==eave-9 && b%3==0?Oak:0;
        if(h<=3 || h==15 || h==16)return h==3 || h==16?Chalk:Foot;
        if(b>=span-2)return Chalk;
        if(a==span) {
            if(h==4 || h==14 || h==eave-9 || b==3)return Wash;
            if(b<=1 && h>=6 && h<=12)
                return h==6 || h==12?Brass:b==0?Flag:0;
            return 0;
        }
        if(a==span-1 && b<=1 && h>=7 && h<=11)
            return h==10?Glow:Glass;
        return course(h);
    }

    unsigned voxel(int h) const {
        if(h<1 || h>height)return 0;
        switch(part) {
        case Keep:return keep(h);
        case Passage:
            if(h<=crownentry::Lift)return 0;
            if(h>=25)return h==25?Dark:b==0?Ridge:h==height?Tile:Slate;
            if(h==13 || h==14)return h==13?Dark:b==5?Brass:Oak;
            if(h<=17)return a%4==0?Chalk:course(h);
            if(h==18 || h==24)return Oak;
            if(b==5)return h==19?Brass:a%4==0?Wash:0;
            if(b==4 && a%4!=0)return h==21 && a%4==2?Glow:Glass;
            return stone;
        case Curtain:
            if(h>=17)return h==height?Chalk:h==18?Wash:stone;
            if(h==16)return Chalk;
            if(h==15)return a==3?Foot:Wash;
            if(a==3) {
                if(b<=1)return h==4 || h==12?Chalk:course(h);
                if(h==14 && b%3==0)return Oak;
                return h<=3?Foot:0;
            }
            if(a==3 && b==0 && h==10)return Glow;
            if(a==2 && b>=5 && b<=6 && h>=7 && h<=11)
                return h==7 || h==11?Foot:h==9 && b==5?Glow:Glass;
            return h==4?Wash:course(h);
        case Shed:
            // Retain the clerk's counter and all four original uprights.
            if(h==height)return b==0 || b==6?Ridge:a%4?Tile:Slate;
            if(h==height-1)return b==0 || a==0 || a==8?Rail:Oak;
            if((a==1 || a==7) && (b==1 || b==5))return h==1?Foot:Oak;
            if(b==5 && h==4 && (a==2 || a==6))return Glow;
            return 0;
        case WharfLamp:
            if(h==1)return Foot;
            if(h==height)return Slate;
            if(h>=height-2)return Glow;
            return h==height-3?Brass:Rail;
        case Mooring:return h==2?Rail:Oak;
        case Garden:return h==1?Joint:h==3?Bud:Ivy;
        default:return 0;
        }
    }
    unsigned surface() const {return ground;}
};
} // namespace citybanks

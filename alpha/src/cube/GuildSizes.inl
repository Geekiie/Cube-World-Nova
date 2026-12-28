// Included inside guild's private namespace. Only the shell above the active
// rooms varies. The guild parcel, desk and seat coordinates are save anchors.
struct HallSize {
    int tier,west,split,levels;
    unsigned variety;
    Color tile,edge,wall;
    explicit HallSize(const wollay::TownPlan &t,int westWall) :
        tier(int(wollay::settlement::tierOf(t))),west(westWall) {
        if(tier==wollay::settlement::SeatTier && t.extent>=wollay::GrandExtent)++tier;
        variety=wollay::landHash(t.key,west,13);
        split=-11+int(variety%4);
        levels=tier<2?0:tier==2?1:tier==3?2:3;
        const Color tiles[]={{87,82,76},{83,92,95},{91,86,82},{82,90,84}};
        tile=tiles[(variety>>4)&3u];
        edge=Color(tile[0]-17,tile[1]-16,tile[2]-15);
        wall=(variety&4u)?Color(201,188,165):Color(208,196,173);
    }

    int eave(int i) const {
        if(levels)return 16;
        return (i<=split?14:16)+2*tier;
    }
    int chimney() const {return levels?21:18+2*tier;}
    bool porch(int i,int j) const {
        return !tier && ((i<split && j==8) || (i==west && j>1));
    }

    // From the east gallery turn west at the street windows. Two clear
    // lanes continue up the north side with a landing between flights.
    static int tread(int floor,int i,int j) {
        if(!floor && i>=7)return i<=8 && j>=3 && j<=6?(std::min)(j-2,3):0;
        const int rise=10-10*floor-i;
        return (j==5 || j==6) && rise>0 && rise<=8?rise:0;
    }

    struct Deck {
        int left,right,back;
        bool has(int i,int j) const {return i>=left && i<=right && j>=back && j<=8;}
    };
    Deck outline(int n) const {
        if(!n)return {west,10,-13};
        if(n==1)return {west+1,tier==3?1+int(variety&1u):9,-12};
        return {west+1,tier==4?-5+int(variety&1u):4,-10};
    }

    template<class Put> void build(int i,int j,Put put) const {
        const Color joist(91,65,48),oak(128,94,67),cut(158,125,89),sill(153,146,130);
        const int foot=eave(i);
        if(!levels) {
            // A low open dining wing. On larger village roofs the raised
            // band of square windows lets daylight reach the central aisle.
            const bool wing=i<=split;
            const int shoulder=(std::min)(j+13,8-j);
            const int pitch=wing?(std::min)(shoulder,(std::min)(i-west,split-i))/3:
                            shoulder/(tier || (variety&8u)?2:3);
            const int cap=foot+pitch;
            if(!wing && (i==10 || i==split+1))
                for(int h=(i==10?foot:foot-2);h<cap;++h)put(h,h==foot || j%4==0?joist:wall);
            if(wing && i==split && j%4==0)put(foot-1,joist);
            if(!wing && tier && shoulder>=8 && i>=split+3 && i<=8) {
                const bool rim=i==split+3 || i==8 || shoulder==8;
                if(rim) {
                    put(cap,joist);
                    if(i%4==0 || (shoulder==8 && (i==split+3 || i==8)))put(cap+1,oak);
                }
                put(cap+2,edge);put(cap+3,tile);
            } else {
                put(cap-1,shoulder?edge:joist);
                put(cap,shoulder<1 || i==10 || i==west?edge:tile);
            }
            return;
        }
        for(int n=0;n<levels;++n) {
            const Deck d=outline(n);
            if(!d.has(i,j))break;
            const int base=16+8*n,step=tread(n,i,j);
            if(step) {
                // Only cut the deck where the ascending route needs headroom.
                put(base-9+step,joist);put(base-8+step,oak);
            }
            if(step<3 || step==8)put(base, i==d.left || i==d.right || j==8 || j==d.back?
                joist:(i%4==0?cut:oak));

            const int left=d.left+2,right=d.right-2,back=d.back+2,front=1+int((variety>>(6+n))&1u);
            const bool inside=i>=left && i<=right && j>=back && j<=front;
            const bool side=i==left || i==right;
            const int span=side?j-back:i-left;
            const int door=left+(right-left)/2;
            if(inside && (side || j==back || j==front)) {
                const bool stud=span%4==0 || (side && (j==back || j==front));
                const bool passage=j==front && std::abs(i-door)<=1;
                for(int h=1;h<8;++h) {
                    if(passage && h<=4)continue;
                    if(!passage && !stud && h>=3 && h<=5 && (span%4==1 || span%4==2))continue;
                    put(base+h,stud || h==7 || (passage && h==5)?joist:h==2?oak:h==1?sill:wall);
                }
            } else if(inside) {
                // Pigeonholes and parcels on the back wall. Leave the
                // central aisle and every doorway clear of furnishings.
                if(j==back+1 && i>=left+2 && i<=right-2) {
                    put(base+1,joist);put(base+2,cut);
                    if(i%4==0)put(base+3,oak);
                    if((i-left)%4==1)put(base+3,wall);
                }
                if(i==right-1 && j>=back+3 && j<=front-2)put(base+1,oak);
                if(i>=left+2 && i<=door-2 && (j==back+4 || j==back+5)) {
                    // Worktable, a spread of parchment, and two bound folios.
                    if(i==left+2 || i==door-2)put(base+1,joist);
                    put(base+2,j==back+4 && i>left+2?wall:oak);
                    if(i==left+2 && j==back+4)put(base+3,n==1?sill:cut);
                }
                if(i%5==0 || i==door)put(base+7,joist);
            }
            if(i==d.left || i==d.right || j==8 || j==d.back) {
                const bool post=(i==d.left || i==d.right)?(j==8 || j==d.back || j%4==0):i%4==0;
                if(post)put(base+1,joist);
                put(base+2,post?cut:oak);
            }
            // The upper patio narrows to leave the previous roof exposed.
            if(n+1<levels && outline(n+1).has(i,j)) {
                if(j==8 && (i==d.left+1 || i==outline(n+1).right || i%6==0))
                    for(int h=1;h<=7;++h)put(base+h,h==6?cut:joist);
                continue;
            }
            // Shelter the stairwell when the next floor steps back from it.
            const int start=3-10*n,finish=9-10*n;
            if(i>=start && i<=finish && j>front && j<=7) {
                if(j==7 && (i==start || i==finish))
                    for(int h=1;h<7;++h)put(base+h,h==5?cut:joist);
                if(j==7 || i==start || i==finish)put(base+7,joist);
                put(base+8,j==7?edge:tile);
                continue;
            }
            const int inset=(std::min)((std::min)(i-left,right-i),(std::min)(j-back,front-j));
            if(inset<-1)continue;
            if(tier==5 && n+1==levels && inset>=3) {
                // High ribbon windows on the widest roof, under a flat cap.
                if(inset==3) {
                    put(base+9,edge);put(base+10,joist);
                    if(i==left+3 || i==right-3 || (i-left)%4==0)
                        for(int z=11;z<14;++z)put(base+z,oak);
                }
                put(base+14,inset==3?edge:tile);
                continue;
            }
            const int lift=n+1==levels?(inset+1)/2:0;
            for(int k=0;k<=lift;++k)put(base+8+k,k<lift || inset<0?edge:tile);
        }
    }
};

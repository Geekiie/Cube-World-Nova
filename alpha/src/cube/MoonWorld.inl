// Included in WorldGeneration.cpp inside cube, after the normal building passes.
namespace angling {void gladePool(World &,Zone &,int,int,int);}
namespace glade {
using Hue=plasma::Vector<3,unsigned char>;
inline Hue rgb(int n){return Hue((n>>16)&255,(n>>8)&255,n&255);}
inline int green(int x,int y,unsigned key) {
    int d=int(hash(key,x/3,y/3)%15)-7;
    return 0x599c94+d*0x10101;
}
void surface(Block &b,const Country &c,int x,int y,int z) {
    if(c.mix<=0 || z<=2)return;
    int pale=int(hash(c.key,x/4,y/4)%15)-7;
    // Moss comes in broad drifts rather than a tint on the prairie.
    constexpr int base[]={0x55a795,0x81bd92,0x489992,0x758db2,0x386d79,0x737eaa};
    constexpr int fringe[]={0x85cabe,0xb5c685,0x73c3b1,0xb5bdda,0x5e678e,0xa393ba};
    const float growth=noise(c.key+17,x,y,39)+.34f*noise(c.key+20,x,y,11);
    int tone=(growth>.32f?fringe:base)[c.kind]+pale*0x10101;
    bool stone=c.kind==Fold && z>92;
    if(stone)tone=0xc8c7dc+pale*0x10101;
    if(c.kind==Star) {
        float r=std::hypot(float((x+92)%184-92),float((y+92)%184-92))+noise(c.key+5,x,y,124)*14;
        if(r<23){tone=0x3d395a+pale*0x10101;stone=true;}
        else if(std::abs(r-50)<6 && growth>-.45f)tone=0xbfb1cb+pale*0x10101;
    }
    auto ink=rgb(tone);
    for(int k=0;k<3;++k)b.color[k]=static_cast<unsigned char>(b.color[k]+(ink[k]-b.color[k])*c.mix);
    if(c.mix>.55f)b.type=stone?BlockRock:BlockGrass;
}

struct Grove {
    World &w;Zone &z;
    int x,y,base,lv;
    Country country;
    unsigned key;
    int site;
    static constexpr int white=0xd9d5bb,wood=0x865633,slate=0x4c5067,roof=0x458887,
        brass=0xca8942,sill=0xb2845a,ink=0x373547,leaf=0x40785c;
    int top(int u,int v)const {
        auto *f=w.getField(x+u,y+v,&z);
        if(!f)return -1;
        int n=f->m_baseZ+f->m_size-1;
        for(int h=n;h>=n-60 && h>=1;--h){
            auto &b=w.getBlock(x+u,y+v,h,&z);
            if(b.blockType()!=BlockAir)return h;
        }
        return -1;
    }
    int type(int u,int v,int h)const{return w.getBlock(x+u,y+v,h,&z).blockType();}
    void set(int u,int v,int h,int color,int material=BlockBuilding) {
        w.setBlock(x+u,y+v,h+base,Block(rgb(color),material),&z);
    }
    void slab(int u,int v,int h,int a,int b,int d,int color,int material=BlockBuilding) {
        for(int i=u;i<=a;++i)for(int j=v;j<=b;++j)for(int t=h;t<=d;++t)set(i,j,t,color,material);
    }
    void clear(int u,int v,int h,int a,int b,int d){slab(u,v,h,a,b,d,0,BlockAir);}
    void stem(int u,int v,int h,int tall,int color=wood,int material=BlockBuilding){
        slab(u,v,h,u,v,h+tall-1,color,material);
    }
    void drop(int u,int v,int h,int n,float size=.1f) {
        Zone::ZoneItem d;
        d.item=good(n);d.rotation=float(hash(key,x+u,y+v)%360);
        d.position={Fixed(x+u)+.5f,Fixed(y+v)+.5f,Fixed(h+base)+.02f};
        d.flags=1<<ZoneItemFlagGeneratedMaterial;d.scale=size;z.m_items.push_back(d);
    }
    void animal(int u,int v,int h,int k,int start=0,int end=0){
        auto *s=new Spawn;
        s->position={Fixed(x+u)+.5f,Fixed(y+v)+.5f,Fixed(h+base)};
        s->hostilityType=k>=Pella && k<=Sailor?HostilityFriendlyNpc:HostilityEnemy;
        s->race=guide[k].race;s->setName(guide[k].name);
        s->level=std::clamp(lv+(boss(k)?2:0),1,100);
        s->questZone={x,y,Mark|k|(base>0?(site+1)<<10:0)};s->spawnRadius=boss(k)?100.f:74.f;
        s->rotation=float(hash(key,u,v)%360);
        if(end){s->activeFrom=start*3600000;s->activeUntil=end*3600000-1;}
        z.m_spawns.push_back(s);
    }
    void crown(int u,int v,int h,int r,int color) {
        for(int i=-r;i<=r;++i)for(int j=-r;j<=r;++j){
            int d=i*i+j*j;
            if(d>r*r+1)continue;
            int tint=int(hash(key,u+i,v+j)%9)*0x10101;
            int a=std::abs(i)+std::abs(j);
            for(int f=0;f<=(d<r*r/2?2:1);++f)
                set(u+i,v+j,h+f-(a>r?1:0),color+tint+0x030303*f,BlockLeaves);
        }
    }
    void tree(int u,int v,int h,int t,unsigned seed) {
        int tall=(t==3?18:t==4?22:t==2?8:12)+int(seed%5);
        const int bark=t==0?0xe6e5cf:t==1?0x746353:t==3?0x503735:0x754533;
        const int hues[]={0x60bfae,0x408e98,0x766ab1,0x265762,0x475988};
        if(t==3) {
            slab(u-1,v-1,h,u+1,v+1,h+tall-6,bark,BlockTree);
            for(int a:{-1,1})for(int i=1;i<6;++i) {
                stem(u+a*i,v,h-2,9-i,bark,BlockTree);stem(u,v+a*i,h-2,9-i,bark,BlockTree);
            }
        }
        stem(u,v,h,tall,bark,BlockTree);
        if(!t)for(int i=2;i<tall-3;i+=3)set(u,v,h+i,0x423c3d,BlockTree);
        if(t==4) {
            for(int i=0;i<5;++i)crown(u,v,h+tall-13+i*3,6-i,hues[t]+i*0x020402);
            set(u,v,h+tall+2,0xf9e7a6,BlockLeaves);
        } else {
            for(int a:{-1,1}) {
                const int f=t==3?7:t==2?3:5;
                for(int i=1;i<=f;++i){
                    int j=(i*2)/3;
                    stem(u+i*a,v,h+tall-f-2+j,2,bark,BlockTree);
                }
                crown(u+f*a,v,h+tall-3,f,hues[t]);
                if(t==1)for(int j=-4;j<=4;j+=2)
                    stem(u+a*(f+2),v+j,h+tall-10+int(hash(seed,j,a)%4),7,0x669660,BlockLeaves);
                if(t==2)for(int j=-2;j<=2;j+=2)set(u+a*f,v+j,h+tall-4,0xeee79c,BlockLeaves);
            }
            crown(u,v,h+tall,t==3?9:6,hues[t]+0x08110a);
            if(t==3)crown(u+5,v+2,h+tall/2,6,hues[t]+0x0b1908);
        }
        int foot=h+3;
        for(;foot>h-5 && type(u+2,v,foot)==BlockAir;--foot){}
        if(foot>=h-5 && foot<h+4 && type(u+2,v,foot)==BlockGrass)drop(u+2,v,foot+1,t);
    }
    void grove(){
        // Reserve a corridor around any original road and leave the centre of a
        // meadow open. Ground items are ordinary persisted harvests.
        int trees=country.kind==Meadow?4:country.kind==Hush?30:17;
        for(int n=0;n<trees+47;++n){
            unsigned q=hash(key,n,103);
            int u=int(q%218)-109,v=int((q>>10)%218)-109;
            if(site>=0 && std::max(std::abs(u),std::abs(v))<58)continue;
            int h=top(u,v);
            if(h<4 || type(u,v,h)!=BlockGrass)continue;
            if(n<trees) {
                bool room=true;
                for(int a=-12;a<=12 && room;a+=2)for(int b=-10;b<=10;b+=2) {
                    int g=top(u+a,v+b);
                    if(std::abs(g-h)>6 || type(u+a,v+b,g)!=BlockGrass){room=false;break;}
                }
                if(!room)continue;
                int t=country.kind==Hush?3:country.kind==Fold?4:country.kind==Mirror?1:q%5?0:2;
                tree(u,v,h+1,t,q);
                if(t==3 && q%3==0)drop(u+4,v+3,h+13,Honey);
            } else {
                constexpr int herbs[][6]={{Moss,Nectar,Berry,Fiber,Cap,Silk},{Nectar,Brush,Fiber,Down,Berry,Honey},
                    {Dew,Pipe,Fern,Moss,Glass,Pod},{Down,StarIron,Fern,Pipe,Brush,Tear},
                    {Cap,Ivy,Moss,Silk,Fern,Acorn},{StarIron,Brush,Down,Glass,Nectar,Ivy}};
                int plant=herbs[country.kind][(q>>20)%6];
                if(country.kind==Meadow && n%3==0)plant=Nectar;
                drop(u,v,h+1,plant,.12f);
                if(plant<=Ivy && n%2==0)for(int i=1;i<3;++i) {
                    int g=top(u+i*2,v+i%2);
                    if(std::abs(g-h)<2 && type(u+i*2,v+i%2,g)==BlockGrass)drop(u+i*2,v+i%2,g+1,plant);
                }
            }
        }
    }
    int perch(int u,int v)const {
        int h=top(u,v);
        return h>1 && type(u,v,h)==BlockGrass?h:-1;
    }
    void wildlife(){
        constexpr int homes[][5]={{Hare,Fawn,Mouse,Crow,Moth},{Sheep,Hare,Mouse,Fawn,Stag},
            {Toad,Otter,Bill,Pond,Crab},{Bat,Owl,Sheep,Hare,Giant},{Snail,Bear,Sow,Moth,Bat},{Crow,Snail,Hare,Owl,Toad}};
        constexpr int danger[][4]={{Wolf,False,Spider,Keeper},{Burr,Hornet,Thief,Wolf},{Skater,Bellman,Maw,False},
            {Knight,Late,Jack,Spider},{Lynx,Shepherd,Jack,Keeper},{Late,Thief,Burr,Knight}};
        for(int i=0;i<6;++i){
            unsigned s=hash(key,56,i);
            int k=homes[country.kind][s%5];
            if(i==4)k=key%13==0?LongHare+int((key>>5)%4):Stag+int(s%6);
            if(i==5){
                if(site>=0 && site<=Crown)break;
                k=danger[country.kind][s%4];
            }
            for(int n=0;n<10;++n){
                unsigned r=hash(s,45,n);
                int u=int(r%206)-103,v=int((r>>9)%206)-103;
                if(std::max(std::abs(u),std::abs(v))<(i==5?81:53))continue;
                int h=perch(u,v);
                if(h<3 || std::abs(perch(u+1,v)-h)>1 || std::abs(perch(u,v+1)-h)>1)continue;
                animal(u,v,h+1,k);
                if(k==Wolf || k==Sheep || k==Mouse || k==Burr || k==Sow || k==Fawn || k==Thief || k==Voyager) {
                    int g=perch(u+3,v);
                    if(std::abs(h-g)<2)animal(u+3,v,g+1,k==Voyager?Sailor:k);
                    if(k==Sow && std::abs(h-g)<2)z.m_spawns.back()->questZone[2]|=Young;
                }
                if(k==Bear)drop(u+1,v,h+1,Pear);
                if(k==Giant)drop(u-1,v,h+1,StarIron);
                if(k==Owl)drop(u+1,v,h+1,Honey);
                if(k==Stag)drop(u-1,v,h+1,CrownChip);
                if(k==Moth)drop(u,v,h+1,Silk);
                if(k==Sheep)drop(u,v+1,h+1,Wool);
                break;
            }
        }
    }
    bool clearing(int r){
        int ox=x,oy=y;
        // Prefer the centre, but never excavate through a road, shop, basement or river.
        for(int n=0;n<17;++n) {
            x=ox+(n?((n-1)%4*43-65):0);
            y=oy+(n?((n-1)/4*43-65):0);
            int level=top(0,0);
            if(level<25)continue;
            bool ok=true;
            auto can=[&](int i,int j){
                int h=top(i,j);
                if(h<=0 || std::abs(h-level)>14)return false;
                if((site==Mill || site==SkyHall) && std::abs(i)<=18 && j>=-32 && j<=25)
                    for(int a=level-17;a<h;a++){
                        auto &b=w.getBlock(x+i,y+j,a,&z);
                        if(b.isInterior() || b.blockType()==BlockBuilding || b.blockType()==BlockRoad || b.blockType()==BlockWater)return false;
                    }
                const int b=type(i,j,h);
                if(b!=BlockGrass && b!=BlockSnow && b!=BlockGround && b!=BlockSand && b!=BlockRock)return false;
                return !w.getBlock(x+i,y+j,h,&z).isInterior();
            };
            const int edge=r+10;
            for(int k:{5,1})for(int i=-edge;i<=edge && ok;i+=k)for(int j=-edge;j<=edge;j+=k){
                if(i*i+j*j>edge*edge)continue;
                if(!can(i,j)){ok=false;break;}
            }
            if(!ok)continue;
            for(auto *p:z.m_spawns)if(p && std::abs(int(p->position[0])-x)<r && std::abs(int(p->position[1])-y)<r &&
                 std::abs(int(p->position[2])-level)<22 && (p->hostilityType==HostilityFriendlyNpc || p->missionResident)){ok=false;break;}
            if(!ok)continue;
            for(auto &o:z.m_objects)if(std::abs(int(o.position[0])-x)<=edge+2 && std::abs(int(o.position[1])-y)<=edge+2 &&
               std::abs(int(o.position[2])-level)<=20){ok=false;break;}
            if(!ok)continue;
            base=level;
            for(int i=-edge;i<=edge;++i)for(int j=-edge;j<=edge;++j){
                float dist=std::sqrt(float(i*i+j*j));
                if(dist>=edge)continue;
                int was=top(i,j)-base;
                int to=int(std::round(was*ease((dist-r)/10)));
                if(to<was)clear(i,j,to+1,i,j,was);
                if(to>was)slab(i,j,was,i,j,to-1,0x85826b,BlockGround);
                set(i,j,to,green(i+x,j+y,key),BlockGrass);
            }
            return true;
        }
        x=ox;y=oy;return false;
    }
    void pool(int a,int b,int rx,int ry,int depth) {
        for(int i=-rx;i<=rx;++i)for(int j=-ry;j<=ry;++j) {
            float d=float(i*i)/(rx*rx)+float(j*j)/(ry*ry)+noise(key,x+i+a,y+j+b,8)*.07f;
            if(d>=1)continue;
            int bed=1+int((1-d)*depth);
            set(i+a,j+b,-bed,0x51646c,BlockWet);
            stem(i+a,j+b,1-bed,bed,0x27589a,BlockWater);
            if(d>.80f && hash(key,i,j)%37==0)drop(i+a,j+b,1,Pipe);

        }
        // Second pass keeps the next water column from erasing a raft.
        for(int i=-rx;i<-6;++i)for(int j=-ry;j<=ry;++j) {
            if(hash(key,i+4,j)%55)continue;
            float d=float(i*i)/(rx*rx)+float(j*j)/(ry*ry)+noise(key,x+i+a,y+j+b,8)*.07f;
            if(d<=.33f || d>=.78f)continue;
            slab(i+a,j+b,0,i+a+2,j+b+2,0,0x438861,BlockLeaves);
            set(i+a,j+b,0,0x28509c,BlockWater);drop(i+a+1,j+b+1,1,Dew);
        }
        angling::gladePool(w,z,x+a+(rx>19?10:0),y+b-(ry>16?7:0),base);
    }
    void arch(int u,int v,int h,int span,int tall,int c){
        for(int a:{-span,span}) {
            stem(u+a,v,h,tall,c);
            set(u+a-(a<0?-1:1),v,h+tall-1,c);
        }
        slab(u-span,v,h+tall,u+span,v,h+tall,c);
    }
    void hut(int u,int v,int h,int r,int tone,int color){
        slab(u-r,v-r,h,u+r,v+r,h,sill);
        for(int i=-r;i<=r;++i)for(int a:{-r,r}){
            if(std::abs(i)>1)stem(u+i,v+a,h+1,5,std::abs(i)==r?wood:tone);
            else stem(u+i,v+a,h+5,1,wood);
            stem(u+a,v+i,h+1,5,std::abs(i)==r?wood:tone);
            if(std::abs(i)<=1)clear(u+a,v+i,h+2,u+a,v+i,h+3);
        }
        for(int a=0;a<=r+1;++a){
            int t=h+6+(r+1-a)/2;
            slab(u-a,v-r-1,t,u-a,v+r+1,t,color);
            slab(u+a,v-r-1,t,u+a,v+r+1,t,color);
            if(a<r)for(int b:{-r,r})for(int side:{-a,a})slab(u+side,v+b,h+6,u+side,v+b,t,tone);
        }
        slab(u+r-2,v+2,h+5,u+r-1,v+3,h+11,slate);
        set(u-2,v-r-1,h+4,0xffc16e);
        drop(u+2,v,h+1,Tear);
    }
    void village(){
        pool(0,0,6,31,5);
        for(int i=-9;i<=9;++i)for(int j=-2;j<=2;++j)set(i,j,1,(i&1)?wood:sill);
        for(int i=-9;i<=9;i+=6)for(int a:{-3,3})stem(i,a,1,7,wood);
        for(int j=-4;j<=4;++j)slab(-10,j,9-std::abs(j)/2,10,j,9-std::abs(j)/2,roof);
        for(int a:{-1,1}){
            slab(-9,a*3,2,9,a*3,2,wood);
            slab(-4,a*2,2,4,a*2,2,sill);
            slab(7*a-1,7,1,7*a+1,16,1,wood);
            for(int i:{-19,0,19}) {
                int u=18*a;
                hut(u,i,0,5,i?white:0xddaa7d,a==1?0x357871:0x9a5143);
                for(int t=-1;t<=1;++t)for(int j=-9;j<-5;++j)set(u+t,i+j,0,0xbca680,BlockRoad);
            }
        }
        // Tiled well and a warm fish stall.
        for(int i=-2;i<=2;++i)for(int j=-2;j<=2;++j)
            if(std::max(std::abs(i),std::abs(j))==2)set(10+i,-14+j,1,white);
            else set(10+i,-14+j,0,0x28669b,BlockWater);
        arch(10,-14,2,2,4,wood);
        slab(-12,11,1,-9,12,2,wood);slab(-13,10,5,-8,13,5,0xb55035);
        stem(-12,12,3,3);stem(-9,12,3,3);
        drop(-10,11,3,Butter);drop(-11,11,3,Pipe);
        // A lamplighter's route, an empty bell yoke and two service windows.
        for(int v:{-10,5,18}){
            stem(-8,v,1,4);set(-8,v,5,wickGlass);
        }
        arch(8,12,2,2,5,wood);set(8,12,6,emptyYoke);
        set(13,-1,2,shutter);set(13,0,2,shutter);set(13,1,2,shutter);
        set(-13,19,2,mailSeal);
        animal(-10,-3,1,Pella);animal(7,9,2,Hobb);animal(18,-3,1,Miri);
        animal(10,-17,1,Orro);animal(-18,15,1,Nettle);
        animal(-16,-10,1,Mouse);animal(-14,-10,1,Mouse);animal(-11,15,1,Crow);
        for(int i=0;i<4;++i){set(9+i%2,-15+i/2,-1,brass);}
        drop(10,-14,1,Chalk);
        animal(1,16,1,Otter);drop(18,-6,1,Pocket);drop(-18,13,1,Fiber);
    }
    void bell(int u,int v,int h) {
        for(int t=0;t<5;++t) {
            int r=t==0?3:t==4?1:2;
            for(int i=-r;i<=r;++i)for(int j=-r;j<=r;++j)
                if(std::max(std::abs(i),std::abs(j))==r || t==4)set(u+i,v+j,h+t,brass);
        }
        stem(u,v,h-1,4,0x543633);
    }
    void waterway(){
        pool(0,0,30,26,7);
        // The old road is a chain of submerged shelves. The painted stepping
        // stones on alternating sides remain visible with the sun up.
        for(int i=-26;i<=26;++i) {
            int u=int(std::sin(i*.17f)*5);
            slab(u-1,i,-2,u+1,i,-1,0x718765,BlockWet);
            if(i%5==0){
                set(u+1,i,0,0xbcb598,BlockRock);
                drop(u,i,1,Moss);
            }
        }
        for(int a:{-1,1}){
            slab(-3,a*25,1,3,a*25,1,wood);
            slab(-2,a<0?-30:26,1,2,a<0?-26:30,1,sill);
            stem(3,a*25,-5,11,wood);
        }
        animal(-6,-26,1,Fawn);animal(-7,-24,1,Stag);animal(-9,-26,1,Bill);
        animal(10,-25,1,Otter);animal(13,-24,1,Toad);
        for(int a:{-13,0,13})animal(int(std::sin(a*.17f)*5),a,1,Pond);
        animal(13,4,-2,Carp);
        if(site==Tower){
            hut(-14,0,-5,5,white,roof);hut(12,10,-4,4,white,0x8a5036);
            // Wide dry choir steps on the far bank, with a permanent side exit.
            for(int i=0;i<12;++i){
                int level=std::max(-5,1-i);
                slab(-4,31-i,-7,4,31-i,level,white);
                if(level<0)stem(-4,31-i,level+1,-level,0x27589a,BlockWater);
            }
            // A second route reaches the bell over the roof line in daylight.
            for(int j=0;j<=17;++j)slab(7,27-j,j/2,10,27-j,j/2,sill);
            slab(2,10,8,8,12,8,sill);drop(3,11,9,Rope);
            for(int a:{-7,7})for(int b:{13,23})stem(a,b,-8,25,white);
            for(int i=-7;i<=7;++i)slab(i,12,21-std::abs(i),i,24,21-std::abs(i),roof);
            bell(0,18,10);stem(0,18,2,7,sill);drop(2,23,1,Rope);
            animal(-3,11,1,Mother);animal(-13,-7,1,Bellman);
        } else if(site==Gulp)animal(9,-9,1,OldGulp);
        else if(site==Regatta || site==Ferry){
            for(int x0:{-12,12}){
                slab(x0-2,-6,1,x0+2,0,1,wood);
                    // A walkable gangway back to dry land on both banks.
                    if(x0<0)slab(-30,-2,1,-15,0,1,wood);
                    else slab(15,-2,1,30,0,1,wood);
                stem(x0,-3,2,8,sill);slab(x0+1,-3,4,x0+4,-3,8,x0<0?white:0xd45a4a);
                drop(x0-1,-4,2,x0<0?Rattle:Rudder);
            }
        }
    }
    void vault(){
        // A straight maintenance stair stays open independent of the puzzle.
        // The galleries are lined so natural caverns cannot strand a visitor.
        slab(-17,-2,-17,17,24,-16,slate);
        slab(-17,-2,-15,17,24,-3,white);
        clear(-16,-1,-15,16,23,-4);
        for(int j=0;j<=33;++j){
            int f=-std::min(16,j/2);
            clear(-3,-32+j,f+1,3,-32+j,2);
            slab(-3,-32+j,f-1,3,-32+j,f,j%4?slate:sill);
            for(int i:{-4,4})stem(i,-32+j,f,1-f,j%5?white:brass);
        }
        for(int i:{-13,13})for(int j:{4,12,20})stem(i,j,-15,12,white);
        if(site==Mill) {
            hut(0,5,0,6,white,0xaa5036);
            // Handcart well beside the orchard. Keep the stair independent of the lift.
            clear(8,3,-15,10,5,3);
            for(int i:{7,11})for(int j:{2,6})stem(i,j,-15,22,wood);
            slab(7,2,7,11,6,7,sill);
            set(7,4,-14,spindle);
            for(int i=-7;i<=7;++i) {
                set(i,-3,10+i,wood);set(-i,-3,10+i,wood);
                for(int a:{-1,1})if(std::abs(i)>3)set(i+a,-3,10+i,sill);
            }
            for(int a:{-1,1})slab(8,4+2*a,1,10,4+2*a,1,sill);
            for(int i:{-8,8})for(int j:{5,17}){
                if(i>0 && j==5)continue;
                stem(i,j,-10,7,wood);crown(i,j,-11,4,leaf);drop(i,j,-15,Pear);
            }
            for(int i:{-4,4})slab(i,2,-15,i,21,-15,sill);
            animal(0,14,-15,Duke);animal(-10,10,-15,Thief);animal(12,7,-15,Sow);
            drop(0,-15,-7,Pear);
        } else {
            for(int i=-13;i<=13;++i)for(int j=-13;j<=13;++j){
                int d=i*i+j*j;
                if(d>169)continue;
                int t=int(std::sqrt(float(169-d))*.75f);
                if(i>2 && j<0 && i+j<3)continue;
                set(i,j+9,t+2,d%13?white:brass);
                if(d>=144 && (std::abs(i)>2 || j>0))stem(i,j+9,1,t+1,white);
            }
            for(int i=-10;i<=10;++i)for(int j=-10;j<=10;++j) {
                int d=i*i+j*j;
                if(d>=83 && d<=101)set(i,j+11,-9,brass);
                if(d<=10)stem(i,j+11,-11,5,0x4577a1);
            }
            for(int k=0;k<=7;++k)slab(-1,15+k,-15+k,1,15+k,-15+k,wood);
            animal(0,8,-15,Starling);animal(11,18,-15,Knight);drop(12,11,-15,Chalk);
        }
        arch(0,-30,1,4,6,site==Mill?wood:white);
    }
    void heights(){
        if(site==Ball){
            for(int u:{-17,17}) {
                hut(u,0,0,6,white,slate);
                for(int j:{-20,20})stem(u,j,1,16,white);
                slab(u-4,-20,13,u+4,20,13,slate);
                for(int j=0;j<13;++j)slab(u-2,-32+j,1+j,u+2,-32+j,1+j,white);
                for(int j:{-15,15})animal(u,j,14,Knight);
            }
            for(int j:{-15,15})slab(-17,j-2,13,17,j+2,13,sill);
            for(int i=-10;i<=10;++i)for(int j=-12;j<=12;++j)
                set(i,j,0,(i+j)%2?0x834761:0xac7180);
            arch(0,0,1,10,17,white);bell(0,0,12);
            animal(0,5,1,Guest);drop(-5,-10,1,LampPart);
        } else {
            for(int i=-17;i<=17;++i)for(int j=-17;j<=17;++j) {
                int d=i*i+j*j;
                if(d<207 || d>285 || (std::abs(i)<5 && j<0))continue;
                stem(i,j,1,32+int(hash(key,i,j)%11),d<246?wood:0x543635,BlockTree);
            }
            // Four broad rises of eight one-block steps with corner landings.
            for(int r=0;r<4;++r)for(int n=0;n<21;++n){
                int i=r==0?n-10:r==1?10:r==2?10-n:-10;
                int j=r==0?-10:r==1?n-10:r==2?10:10-n;
                int h=r*8+std::clamp((n-2)/2,0,8);
                if(r%2==0)slab(i,j-2,h,i,j+2,h,sill,BlockTree);
                else slab(i-2,j,h,i+2,j,h,sill,BlockTree);
                if(n==0)slab(i-2,j-2,h,i+2,j+2,h,sill,BlockTree);
                if(n==16)drop(i,j,h+1,Down);
            }
            slab(-12,-12,32,12,12,32,wood,BlockTree);
            // Headroom above the last flight up to its top landing.
            clear(-12,-7,32,-8,5,32);
            for(int i:{-14,14})for(int j:{-11,11})crown(i,j,43,11,leaf);
            // Open rim and a jump-off branch, kept inside the reserved plot.
            for(int i=12;i<=29;++i)slab(i,-2,32,i,2,32,wood,BlockTree);
            clear(12,-2,33,18,2,39);
            animal(0,0,33,Queen);animal(7,6,33,Thief);animal(-6,8,33,Thief);
            for(int u:{-8,0,8})animal(u,-5,33,Smoker);
            animal(5,4,1,Bat);drop(2,5,1,Honey);
        }
    }
    void wayside(){
        switch(site){
        case Inn:
            pool(0,12,16,7,4);hut(0,0,0,5,white,roof);
            slab(-3,5,1,3,13,1,wood);arch(0,12,2,3,6,wood);drop(0,12,2,Rope);
            set(0,12,7,emptyYoke);
            animal(2,0,1,Hobb);animal(4,10,1,Sailor,19,23);break;
        case Orchard:
            clear(-5,-11,-4,5,11,0);
            for(int i=-5;i<=5;++i)slab(i,-11,-5,i,11,-5,leaf,BlockGrass);
            for(int a:{-1,1}) {
                tree(a*7,0,1,2,key);
                for(int j=0;j<6;++j)slab(-2,a*(6+j),-5+j,2,a*(6+j),-5+j,wood);
                for(int j:{-3,0,3}) {stem(4*a,j,-3,4,wood);drop(4*a,j,-4,Pear);}
            }
            for(int u=-2;u<=2;++u)stem(u,6,-4,2,snag);
            drop(-1,7,-3,Curl);animal(0,0,-4,Bear);break;
        case Sleepers:
            for(int i=-3;i<=3;++i){
                int u=4*i;slab(u-1,-2,1,u+1,2,1,slate);
                if(i==1)animal(u,0,2,Sheep);
                else {slab(u-1,-1,2,u+1,1,3,white);set(u,-2,3,0xaeaba3);}
            }
            set(4,0,1,cache);drop(4,-2,2,Wool);drop(3,4,1,Biscuit);break;
        case Exchange:
            tree(0,0,1,3,key);
            for(int i=-3;i<=3;++i)for(int j:{-5,5}) {
                stem(i*3,j,1,2);slab(i*3-1,j,3,i*3,j,4,0xb53a38);set(i*3,j,4,brass);
            }
            set(0,-5,4,mailSeal);animal(4,0,1,Crow);animal(-4,1,1,Nettle);drop(0,-6,1,Curl);break;
        case Mile:
            for(int i=-10;i<=10;i+=5){
                stem(i,2,1,4);slab(i-2,2,4,i+1,2,4,sill);set(i+2,2,4,white);
                stem(i,-3,1,2,leaf,BlockLeaves);
            }
            for(int i=-3;i<=3;++i)for(int j=-12;j<=-6;++j)
                if(std::abs(i)>1)stem(i,j,1,3,leaf,BlockLeaves);
            for(int i=-1;i<=1;++i)stem(i,-7,1,3,snag);
            drop(0,-5,1,Ivy);animal(12,0,1,Suit);drop(14,0,1,Shadow);break;
        case Bath: case Choir:
            pool(0,0,9,8,3);
            for(int j:{-8,8})arch(0,j,1,8,7,white);
            if(site==Bath)slab(-10,-9,8,10,9,8,roof);
            for(int i=-2;i<=2;++i){animal(i*3,9,1,Toad);drop(i*3,-8,1,Fern);}
            for(int i=-1;i<=1;++i)stem(i,-7,1,2,snag);
            drop(0,-9,1,Pipe);break;
        case Loom:
            for(int a:{-1,1})for(int b:{-1,1}){
                tree(a*9,b*9,1,0,key);
                slab(-9,b*9,6,9,b*9,6,white);slab(a*9,-9,7,a*9,9,7,white);
                animal(a*7,b*7,3,Moth);drop(a*7,b*7,1,Silk);
            }
            set(0,-9,6,spindle);animal(4,5,1,Keeper);break;
        case Picnic:
            for(int i=-3;i<=3;++i)for(int j=-2;j<=2;++j)set(i,j,0,(i+j)%2?white:0xcb5752);
            set(-2,1,0,cache);drop(2,1,1,Pear);
            for(int i=0;i<4;++i)animal(i*3,-3,1,Mouse);
            slab(-12,-2,1,-8,2,3,wood,BlockTree);clear(-10,-2,1,-10,2,2);
            drop(-10,0,1,Honey);
            // An evening circuit from the picnic to a rooftop and the first ford.
            hut(10,7,0,4,white,roof);
            for(int a=0;a<=6;++a)slab(5,1+a,1+a,6,1+a,1+a,wood);
            animal(10,6,1,Hobb);break;
        case Split: case Garden:
            for(int a:{-1,1}) {
                for(int i=-4;i<=4;++i)for(int j=-3;j<=3;++j)
                    stem(i+a*6,j,1,std::max(1,11-i*i/2-j*j/2),i==a*-4?0x746da6:ink,BlockRock);
                drop(a,0,1,StarIron);
            }
            for(int j=-10;j<=10;++j)set(0,j,0,0x28509c,BlockWater);
            set(-2,0,1,cache);
            if(site==Garden)for(int i=-8;i<=8;i+=2)drop(i,-6,1,Nectar);
            break;
        case Organ:
            pool(0,4,12,5,4);
            for(int i=0;i<7;++i)stem(2*i-6,-3,1,3+i,brass);
            set(0,-3,6,spindle);animal(0,-5,1,Bill);drop(4,-5,1,Pipe);break;
        case Gate:
            arch(0,0,1,7,10,wood);slab(-9,-2,11,9,2,11,roof);
            animal(0,0,1,Antlers);
            for(int a:{-1,1}) {animal(7*a,-2,1,Stag);drop(7*a,1,1,Ivy);}
            break;
        case Lamps:case Bandit:
            for(int i=-2;i<=2;++i){
                int u=i*5;stem(u,3,1,6);set(u,3,7,i%2?brass:ink);
                if(i%2)animal(u,1,1,Thief);
            }
            if(site==Bandit)animal(0,0,1,Bandits);
            else {animal(-9,-7,1,Pella);drop(9,5,1,LampPart);}
            break;
        case Cheese:
            for(int j=0;j<=8;++j) {
                int h=-4+j/2;
                clear(-2,6+j,h+1,2,6+j,0);slab(-2,6+j,h,2,6+j,h,sill);
            }
            for(int j=6;j<=9;++j)slab(-2,j,0,2,j,0,snag);
            drop(0,6,-3,Honey);
            animal(-3,0,1,Giant);slab(2,-2,1,3,2,4,0xeba73c);
            drop(0,-2,1,Biscuit);drop(-5,0,1,StarIron);break;
        default:break;
        }
    }
    void make(){
        int ox=x,oy=y;
        if(site==Wild && country.kind==Mirror && key%4==0)site=Crossing;
        int r=site<=Crown||site==Gulp||site==Ferry||site==Crossing||site==Ford||site==Regatta?35:21;
        if(site>=0 && clearing(r)){
            if(site==Wick)village();
            else if(site==Mill || site==SkyHall)vault();
            else if(site==Ball || site==Crown)heights();
            else if(r==35)waterway();
            else wayside();
            if(site==Split || site==Garden || site==Organ || site==Mile || site==Sleepers)
                animal(-10,-12,1,Crow);
            if(site==Ferry) {
                for(int j=-2;j<=2;++j)for(int u=16;u<=26;++u)set(u,j,0,sluice);
                drop(24,3,1,Curl);
            }
            if(site==Regatta) {drop(-8,22,1,Fiber);drop(9,-22,1,Fiber);}
            if(site==Ford || site==Crossing){
                set(4,15,0,cache);
                animal(7,-25,1,False);animal(-10,-24,1,Fawn);animal(-13,-24,1,Fawn);
                drop(-5,26,1,CrownChip);
            }
            // Settle loose surface finds after the ground has moved. Never
            // change item identity, key, position or order outside the plot.
            for(auto &item:z.m_items) {
                if(!(item.flags&(1<<ZoneItemFlagGeneratedMaterial)) || find(item.item)>=0)continue;
                int i=int(item.position[0])-x,j=int(item.position[1])-y;
                if(i*i+j*j>r*r || std::abs(int(item.position[2])-base)>15)continue;
                int ground=top(i,j);
                if(ground>=base-10 && ground<=base+1)item.position[2]=Fixed(ground+1);
            }
        } else site=Wild;
        base=0;x=ox;y=oy;
        grove();
        wildlife();
    }
};
inline void dress(Spawn &s){
    const int k=kind(s.questZone[2]);
    if(k<0 || (k>=Pella && k<=Sailor))return;
    auto &a=s.appearance;
    float scale=guide[k].size*((s.questZone[2]&Young)?.46f:1.f);
    // Animation scales the entire skeleton from size[0], including every
    // joint. Scaling the individual pieces again separates young animals'
    // heads from their shoulders and swallows the wings of larger birds.
    a.size*=scale;
    a.appearanceFlags&=~(1<<AppearanceFlagTinted);
    if(boss(k)){
        s.multipliers.hp*=k==Mother||k==Starling?1.18f:2.7f;
        s.multipliers.damage*=1.1f;
    }
    if(k==Smoker)s.multipliers.hp*=.5f;
}
}

// Human-scale joinery uses the same palette, nearest-voxel edges,
// lighting and disposable device shelf as weapons and character parts.
// None of these meshes has a pickup identity or an interaction volume.
if(id==Relic::Chair||id==Relic::StoneSeat||id==Relic::Anvil||
   id==Relic::Votives||id==Relic::Crucible) {
    const unsigned bark=0x472d29,umber=0x2a2124,oak=0x996239,edge=0xa39078;
    const unsigned wrought=0x252536,plate=0x4c4b58,ashlar=0x787780,ring=0x8c592b;
    const unsigned crimson=0x793432,damask=0xa34937,hem=0xd59b57;
    auto bake=[&](Clay &mesh) {
        auto &part=cache[id];
        part=mesh.bake(device);
        return part.get();
    };
    if(id==Relic::Chair||id==Relic::StoneSeat) {
        const bool stone=id==Relic::StoneSeat;
        const unsigned spine=stone?plate:bark,crest=stone?ashlar:oak,stud=stone?edge:brass;
        // One solid field voxel below the seated pose. The sill overlaps
        // that voxel, leaving both boots forward of the padded edge.
        Clay seat(35,31,65);
        seat.bevel(0,0,-17,14,12,2,spine);
        seat.block(-13,-11,-15,13,10,-15,stud);
        seat.bevel(0,0,-14,12,10,1,stone?0x522f43:crimson);
        seat.block(-10,11,-16,10,11,-15,stone?wrought:damask);
        for(int a=-9;a<=9;a+=3)seat.put(a,12,-16,gilt);
        for(int s:{-1,1}) {
            for(int r:{-1,1}) {
                int a=s*11,b=r*9;
                seat.block(a-1,b-1,-32,a+1,b+1,-17,spine);
                for(int h:{-31,-27,-21})seat.bevel(a,b,h,2,2,1,h==-27?stud:crest);
                seat.block(a,b,-31,a+s,b+r,-30,stud);
            }
            seat.block(-11,9*s,-26,11,9*s,-25,crest);
            seat.block(11*s,-9,-26,11*s,9,-25,crest);
            // Turned arms, brass nail heads and a coil on each side.
            seat.block(13*s-1,7,-15,13*s+1,9,-7,spine);
            seat.block(13*s-1,-10,-8,13*s+1,10,-6,crest);
            seat.block(13*s,-8,-5,13*s,8,-5,stone?stud:hem);
            seat.bevel(13*s,10,-7,2,2,2,stud);
            seat.put(13*s,12,-7,ivory);
            seat.stroke(13*s,7,-13,13*s,1,-8,spine,1);
            int crown=stone?26:21;
            seat.block(s*13-1,-12,-17,s*13+1,-9,crown,spine);
            seat.block(s*13,-9,-5,s*13,-9,crown-2,crest);
            for(int h:{-7,4,crown-2})
                seat.bevel(s*13,-10,h,2,2,1,stud);
            seat.bevel(s*13,-10,crown+1,2,2,2,crest);
            seat.block(s*13,-10,crown+2,s*13,-10,crown+4,stud);
        }
        // The handmaid has a faded woven back under the high carved
        // crest. The little lord's chair has an open tracery lancet.
        for(int a=-12;a<=12;++a) {
            int d=std::abs(a),top=stone?28-d:25-d*2/3;
            seat.block(a,-12,-13,a,-10,top-2,spine);
            if(stone&&d<7)seat.block(a,-12,5+d/2,a,-10,top-6,0u);
            else if(!stone) {
                seat.block(a,-9,-10,a,-9,top-4,d>9?hem:(a%4==0?crimson:damask));
                for(int j=-8;j<=top-5;j+=6)
                    if((d+j+8)%5==0)seat.put(a,-8,j,hem);
            }
            seat.block(a,-13,top-2,a,-8,top,crest);
            seat.block(a,-9,top,a,-8,top,stud);
            if((d%4)==0)seat.put(a,-7,top-1,gilt);
        }
        for(int s:{-1,1}) {
            if(stone)seat.stroke(0,-9,8,s*6,-9,15,stud);
            seat.stroke(0,-8,stone?23:20,s*6,-8,stone?18:15,stud);
        }
        seat.rim(0,-7,stone?25:22,3,brass);
        seat.bevel(0,-7,stone?25:22,1,1,2,stone?silver:hem);
        return bake(seat);
    }
    if(id==Relic::Anvil) {
        Clay a(43,25,27);
        // Old split stump. Two forged hoops, peened rivets and an
        // iron chain around the waist, then cast feet and a forged heel.
        for(int u=-11;u<=11;++u)for(int v=-10;v<=10;++v) {
            int d=u*u+v*v;
            if(d<=101) {
                a.block(u,v,-13,u,v,-4,(u*7+v*5)%6?bark:wood);
                a.put(u,v,-3,d<61?oak:wood);
            }
            if(d>89&&d<119)for(int h:{-12,-6}) {
                a.block(u,v,h,u,v,h+1,plate);
                if((u+v)%5==0)a.put(u,v,h,steel);
            }
        }
        a.bevel(0,0,-2,11,8,2,plate);
        a.bevel(0,0,0,9,6,1,steel);
        for(int h=1;h<=8;++h) {
            int r=std::abs(h-4);
            a.block(-6-r,-3-r/2,h,5+r,3+r/2,h,h%2?wrought:plate);
        }
        for(int s:{-1,1})for(int v:{-1,1}) {
            a.bevel(9*s,6*v,-1,2,2,2,wrought);
            a.put(9*s,6*v,1,edge);
        }
        a.block(-14,-6,8,9,6,10,plate);
        a.block(-14,-6,11,9,6,11,steel);
        a.block(-13,-5,11,9,5,11,ashlar);
        a.block(-12,-2,10,-10,0,11,wrought);
        for(int j=0;j<11;++j) {
            int r=5-j/2;
            a.block(10+j,-r,8+j/4,10+j,r,10,plate);
            a.block(10+j,-r,11,10+j,r,11,j<3?ashlar:steel);
        }
        // A hot strip is caught by the open jaws of the tongs.
        a.stroke(-2,-2,12,6,3,12,fire,1);
        a.stroke(-1,-2,13,6,3,13,0xffc459);
        a.stroke(-1,-1,12,-18,5,12,wrought);
        a.stroke(-2,-3,12,-18,2,12,plate);
        a.put(-7,0,13,edge);
        a.stroke(-9,8,3,-1,9,-12,wood,1);
        a.bevel(-9,8,4,4,2,2,plate);
        a.block(-13,7,3,-13,9,5,steel);
        return bake(a);
    }
    if(id==Relic::Votives) {
        Clay set(37,15,23);
        set.bevel(0,0,-10,18,6,1,plate);
        for(int j=0;j<7;++j) {
            int x=j*5-15,y=j%2?2:-2,h=1+(7*j+3)%9;
            set.bevel(x,y,-8,2,2,1,brass);
            set.block(x-1,y-1,-7,x+1,y+1,h-3,j%2?linen:ivory);
            set.block(x+1,y+2,h-7,x+1,y+2,h-3,linen);
            set.put(x,y,h-2,bark);set.put(x,y,h-1,fire);
            set.put(x,y,h,0xffdf67);set.put(x+(j%2),y,h+1,fire);
        }
        return bake(set);
    }
    Clay pot(19,21,23);
    for(int h=-11;h<5;++h) {
        int r=h< -7?5:h>=3?8:7;
        for(int a=-r;a<=r;++a)for(int b=-r;b<=r;++b) {
            int d=a*a+b*b;
            if(d>r*r+r)continue;
            if(d>=(r-1)*(r-1))pot.put(a,b,h,h==4?steel:h%6?plate:wrought);
            else if(h<2)pot.put(a,b,h,h<1?umber:(d%5==0?fire:0x642a25));
        }
    }
    pot.rim(0,0,2,9,edge);
    pot.block(-4,0,11,4,0,11,wood);
    return bake(pot);
}

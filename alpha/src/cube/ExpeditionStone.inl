// Same stone panels in generation and live motion. At each step their contrasting
// ribs and handles move out one column with the stone, into the pockets in the jambs.
Block doorLeaf(int x,int h,int phase,const Gallery &g) {
    const int leaf=std::abs(x)-phase;
    if(phase>0 && leaf<=0)return air();
    if(h==1 || h==7 || (leaf==1 && h>=3 && h<=5))return stone(g.vein,BlockBuilding);
    return stone((h==2 || h==6 || leaf==4)?g.ground:g.wall,BlockBuilding);
}
void expeditionColumn(Field &field,int bed,const route_land::Vault &v,int x,int y,const Gallery &g) {
    const int u=x-v.x,fwd=(y-v.y)*v.dir;
    const int slab=bed+v.h,au=std::abs(u);
    if(fwd>=1-v.apron && fwd<0 && au<=5) {
        support(field,slab-1,slab+8);put(field,slab,stone(g.ground));
        for(int k=1;k<=8;++k)put(field,slab+k,air());
    }
    // Solid back and flanks, a roof, and one controlled opening onto the arena.
    const bool room=fwd>=0 && fwd<=15 && u>=-9 && u<=7;
    const bool cross=fwd>=8 && fwd<=14 && u>=6 && u<=16;
    if(room || cross) {
        support(field,slab-1,slab+9);
        put(field,slab,stone(g.ground,BlockBuilding));
        const bool edge=(room && (u==-9 || (u==7 && !cross) || fwd==0 || fwd==15)) ||
                        (cross && (u==16 || (fwd==8 && u>7) || fwd==14) && !room);
        for(int h=1;h<=9;++h) {
            Block material=air();
            if(edge || h>=8)material=stone(h==7?g.vein:g.wall,BlockBuilding);
            if(edge && h==5 && (u==-9 || u==7) && (fwd==4 || fwd==10))material=stone(g.glow,13);
            if(fwd==0 && au<=4 && h<=7)material=doorLeaf(u,h,0,g);
            if(fwd==0 && h==8 && au<=4 && u%2==0)material=stone(Color(84,101,100),BlockBuilding);
            put(field,slab+h,material);
        }
    }
    if(!v.onward)return;
    const int t=10-fwd;
    if(t<0 || t>v.run)return;
    const int center=route_land::stairCenter(v,t),side=std::abs(x-center);
    if(side>4)return;
    const int step=bed+route_land::stairLevel(v,t);
    support(field,step-1,step+8);
    for(int h=-1;h<=8;++h) {
        Block material=air();
        if(h<=0 || (t<v.run-3 && ((side==4 && !(t<=2 && x<center)) || h==8)))
            material=stone(side==4 && h==4 && t%9==0?g.glow:h==0?g.ground:g.wall,
                           side==4 && h==4 && t%9==0?13:BlockBuilding);
        put(field,step+h,material);
    }
}

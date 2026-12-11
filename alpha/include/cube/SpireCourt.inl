// The eight inherited addresses around the Scar keep their original occupants,
// thresholds and shop counters. A porter can take a roofed or an open route
// between the sheds and the public register.
inline CrownStone courtHouseVoxel(const CrownColumn &c,int z)
{
    using M=CrownStone;
    const int x=c.du,y=c.dv,a=magnitude(x),b=magnitude(y);
    const int house=c.house;
    const bool exchange=house==7,freight=house==8,workshop=house==2 || house==5 || house==6;
    // This western edge of the NE freight house used to put adjacent returning
    // travelers on different floors. Give the public lane the entire column.
    if(freight && x<=-4)return M::Air;
    if(exchange && x>=7)return M::Air;
    if((house==5 && x>=6) || (house==6 && x<=-6))return M::Air;
    const bool cloth=house==4,grocer=house==3,inn=house==1;
    const int timber=freight?7:exchange?8:workshop?8:cloth?11:inn?12:9;
    const int ridge=freight?timber+1+(x+3)/4:exchange?timber+1+(y+8)/4:
        cloth || house==6?timber+1+(8-a)*2/3:grocer?timber+1+nearer(8-a,8-b)/2:
        house==5?timber+1+(y+8)/3:timber+1+(8-b)/2;
    const M roofing=freight || house==5?M::Timber:exchange?M::Slate:
        house==6 || grocer?M::Tile:cloth?M::Copper:house==2?M::Brick:M::Slate;
    const bool eave=a==8 || b==8 || (exchange && x==6) || (freight && x==-3);
    if(z==ridge)return eave?(freight?M::Timber:M::Slate):roofing;
    if(freight || exchange) {
        const int left=freight?-2:-7,right=freight?7:5;
        const bool footing=(x==left || x==right) && (b==6 || (y==0 && x==right));
        if(footing && z<ridge)return z==1?M::Limestone:z==timber-1?M::Brass:M::Timber;
        if((x==left || x==right || b==6) && z==timber)return M::Timber;
        if(y==7 && x>left && x<right && z<=3)return z==3?M::Timber:M::Limestone;
        return M::Air;
    }
    const bool frame=a==7 || b==7 || (house==5 && x==5) || (house==6 && x==-5);
    if(a>7 || b>7 || !frame || z>=ridge)return M::Air;
    if(z>timber) {
        if((house==6 || cloth) && b==7 && a<=2 && z<=timber+3)return M::Air;
        return z==ridge-1 || a==0 || b==0?M::Timber:M::Plaster;
    }
    if(y==-7 && a<=2 && z<=6)return M::Air;
    if(y==-7 && workshop && x>=3 && x<=6 && z>=2 && z<=6)
        return z==2?(house==5?M::Timber:M::Slate):M::Air;
    if(y==-7 && cloth && x>=-6 && x<=-3 && z>=3 && z<=7)
        return (x==-6 || z==7)?M::Timber:z>=6?M::Cloth:M::Air;
    if((b==7 && a>=4 && a<=5 || a==7 && b<=3) && z>=3 && z<=6)
        return z==3?M::Timber:M::Air;
    if(z==1)return workshop?M::Slate:M::Limestone;
    if(z==timber || (a==7 && b==7) || (z==2 && !workshop))return M::Timber;
    return house==2?M::Brick:house==6?M::Limestone:M::Plaster;
}

inline bool courtApproach(int u,int v)
{
    const int a=magnitude(u),b=magnitude(v);
    return (magnitude(a-36)<=4 && b>=7 && b<=65) ||
           (magnitude(b-8)<=2 && a<=40) || (a<=3 && b<=10) ||
           (b<=3 && a>=12 && a<=64);
}

inline CrownStone courtWicket(int along,int depth,int z)
{
    using M=CrownStone;
    int jamb=magnitude(along-36);
    if(jamb<=4)return z==12 && depth<=1?M::Copper:M::Air;
    if(jamb<=6 && depth<=1 && z<=13)
        return z==1 || z==11?M::Slate:z>=12?M::Copper:M::Limestone;
    return M::Air;
}

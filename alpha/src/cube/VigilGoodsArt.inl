// Kept in the same device shelf as the flasks and quest items.
if(int(id)>=100&&int(id)<100+goods::Total) {
    using Shape=goods::Form;
    const int n=int(id)-100;
    const auto &spec=goods::book[n];
    const unsigned tint=spec.color,shadow=(tint>>1)&0x7f7f7f,light=shadow+0x747474;
    switch(spec.shape) {
    case Shape::Slab:
        m.bevel(0,0,0,6,2,9,tint,2);
        for(int side:{-1,1}) {
            m.stroke(0,2,8,side*5,2,1,light);m.stroke(side*5,2,1,0,2,-8,shadow);
            m.stroke(side*2,2,3,0,2,-1,brass);
        }
        art::fracture(m,-4,2,-2,steel);break;
    case Shape::Ore:case Shape::Gem:case Shape::Scale:case Shape::Coal:{
        const bool cluster=spec.shape==Shape::Ore, charred=spec.shape==Shape::Coal;
        const int spikes=cluster?2+(n%3):charred?3:1;
        for(int j=0;j<spikes;++j) {
            const int u=j==0?0:(j%2?4:-4),v=j?2:0;
            int top=j==0?10:2+((j+n)*7)%6;
            for(int z=-8;z<=top;++z) {
                const int half=spec.shape==Shape::Scale?2:6;
                const int w=(std::max)(0,(std::min)({cluster||charred?3:7,(z+9)*2/3,(top-z+2)*2/3}));
                for(int a=-w;a<=w;++a)for(int b=-w;b<=w;++b)
                    if(std::abs(a)+std::abs(b)<=w+1&&std::abs(b)<=half) {
                        unsigned c=a<-w/3?light:b>w/2?tint:shadow;
                        if(charred)c=(a+b+z+j*5)%7?coal:tint;
                        m.put(u+a+(z+8)*u/16,v+b,z,c);
                    }
            }
            if(!charred)m.stroke(u,2,top,u-2,4,top-4,ivory);
        }
        if(spec.shape==Shape::Gem) {
            for(int a:{-1,1})m.stroke(0,6,-5,a*4,4,0,brass);
            m.stroke(0,7,-3,(n%5)-2,6,2,gilt);
        }
        break;
    }
    case Shape::Ash:
        for(int z=-8;z<=0;++z)band(z,6-std::abs(z+4)/2,z==-7||z==-1?brass:tint);
        for(int j=0;j<8;++j)orb(j%3*3-3,(j/3)*3-2,1+(n+j)%3,2,j%2?steel:shadow);
        for(int a:{-1,1})m.stroke(-a*4,3,1,a*3,2,6,linen,1);
        m.rim(0,6,-3,2,brass);m.put(0,7,-3,light);break;
    case Shape::Moss:case Shape::Fruit:
        for(int j=0;j<16;++j) {
            int a=j%4*3-4,b=j/4*3-4;
            orb(a,b,2-(a*a+b*b)/8+(j+n)%3,2,(j+n)%3==0?shadow:tint);
            if(spec.shape==Shape::Moss)m.stroke(a,b,1,2*a,2*b/3,4+(n+j)%5,j%3?tint:light);
        }
        m.stroke(-3,0,-7,0,0,6,wood,1);
        m.stroke(0,0,5,5,0,8,0x8ba64b,1);
        if(n==goods::Bloom||n==goods::Bud)for(int i:{-1,1})orb(i*3,2,7,2,ivory);
        break;
    case Shape::Pellet:
        for(int z=-7;z<0;++z)band(z,7-std::abs(z+3)/2,z==-1?brass:wood);
        for(int k=0;k<7;++k) {
            int x=int(4*std::sin(k*1.0472f)),y=int(4*std::cos(k*1.0472f));
            orb(x,y,k==6?4:1,2,k%2?shadow:tint);m.put(x,y+1,k==6?6:3,light);
        }
        break;
    case Shape::Dust:case Shape::Bottle:case Shape::Brew:case Shape::Resin:
        for(int z=-8;z<=5;++z) {
            int r=spec.shape==Shape::Brew?5:6-std::abs(z+2)/2;
            band(z,r,z==-6||z==3?brass:z<1?tint:light);
            m.put(-r/2,r,z,silver);
        }
        if(spec.shape==Shape::Brew) {
            m.rim(6,0,0,4,brass);band(6,5,ivory);
        } else {
            band(6,3,brass);band(7,2,wood);
            if(spec.shape==Shape::Resin)for(int a=-1;a<=1;++a)m.stroke(a*3,1,5,a*4,2,9-a,tint,1);
        }
        break;
    case Shape::Bundle:case Shape::Bone:
        for(int a=-1;a<=1;++a) {
            int x=a*3;
            m.stroke(x-2,a,-8,x+2,a,8,tint,1);
            orb(x+2,a,8,1,light);
            if(spec.shape==Shape::Bone)orb(x-2,a,-8,2,linen);
        }
        if(spec.shape!=Shape::Bone)for(int z:{-3,2})m.bevel(0,0,z,5,3,1,brass);
        break;
    case Shape::Coin:
        for(int y=-1;y<=1;++y){m.rim(0,y,0,7,tint);m.rim(0,y,0,6,brass);}
        for(int x=-5;x<=5;++x)for(int z=-5;z<=5;++z)if(x*x+z*z<36)m.put(x,0,z,tint);
        m.stroke(0,1,-4,0,1,4,light);m.stroke(-3,1,2,3,1,2,light);break;
    case Shape::Skull:
        m.bevel(0,0,1,6,5,6,linen,3);
        for(int d:{-1,1})orb(3*d,5,1,2,tint);
        for(int x=-3;x<=3;x+=2)m.block(x,3,-7,x,4,-4,ivory);
        m.put(0,5,-2,coal);break;
    case Shape::Bomb:
        orb(0,0,-2,6,tint);
        for(int h:{-5,1})band(h,6,brass,5);
        band(4,3,steel);band(5,3,coal);m.stroke(0,0,6,4,0,9,linen,1);
        if(n==goods::Rope||n==goods::RopeBlack)m.rim(-5,2,5,4,wood);
        else orb(4,0,9,1,n==goods::Urn?gilt:fire);
        break;
    case Shape::Charm:
        for(int z=-8;z<5;++z)band(z,6-std::abs(z+3)/2,tint);
        for(int z=4;z<=5;++z)band(z,3,wood);
        for(int d:{-1,1})m.stroke(0,0,6,5*d,0,8,light,1);
        m.rim(0,6,-1,3,brass);break;
    case Shape::Spear:case Shape::Knife:
        m.stroke(0,0,-10,0,0,3,wood,1);m.block(-4,-1,-3,4,1,-2,brass);
        for(int z=-1;z<=11;++z) {
            int u=n==goods::Kukri?z*z/28:0,r=(std::min)(3,(12-z)/2);
            m.block(u-r,0,z,u+r,1,z,tint);m.put(u-r,1,z,ivory);
            if(spec.shape==Shape::Spear)m.put(u,2,z,gilt);
        }
        break;
    case Shape::Soul:
        for(int z=-7;z<=10;++z) {
            int radius=z<0?6-(z+2)*(z+2)/6:(11-z)/2;
            int x=int(std::sin(z*.45f+n)*1.7f);
            for(int a=-radius;a<=radius;++a)for(int b=-radius;b<=radius;++b) {
                int r=a*a+b*b;if(r>radius*radius)continue;
                m.put(x+a,b,z,r>(radius-1)*(radius-1)?tint:light);
            }
            m.put(x-1,radius,z,ivory);
        }
        if(n>=goods::Soul21)for(int d:{-1,1})m.stroke(0,0,-8,d*7,0,6,brass);
        break;
    default:break;
    }
    auto &piece=cache[id];piece=m.bake(device);return piece.get();
}

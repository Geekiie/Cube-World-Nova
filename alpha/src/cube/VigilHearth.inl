// The mound, linked blade and fire use different transforms. Cache them with the
// other physical relics so all three are released with the owning D3D device.
case Relic::Hearth: {
    m=Clay(47,47,11);
    constexpr unsigned soot=0x2a2226, charred=0x544448, bone=0xb4a18c;
    // A shallow saucer of clinker, powdered white ash on the lee side and
    // an irregular spill of charcoal past the edge. Keep the socket cold.
    auto grain=[](int x,int y) {
        unsigned seed=unsigned(x+31)*51349u+unsigned(y+29)*7159u;
        seed=(seed^(seed>>7))*6971u;
        return int((seed^(seed>>12))&255u);
    };
    for(int y=-22;y<=22;++y)for(int x=-22;x<=22;++x) {
        const int n=grain(x,y),patch=grain((x+24)/3,(y+24)/3);
        const int r=x*x+y*y+y*y/8;
        if(r>348+patch/3+n/6) {
            if(r<505 && n<22)m.put(x,y,-5,n<9?soot:charred);
            continue;
        }
        const int h=(std::max)(0,6-r/58+patch/120-(n<50)-(r<29?3:0));
        unsigned ash=r<21?soot:r<98?(n<75?0x594441:0x3e3033):
            patch<55?0x605459:patch<160?0x857a78:0xaca29a;
        m.block(x,y,-5,x,y,h-5,soot);
        m.put(x,y,h-5,n<16?charred:n>232?0xc6b9a7:ash);
    }
    // Broken crust rather than a circular stack of identical stones.
    struct Lump {int x,y,h,w,d;};
    constexpr Lump lumps[]={{-10,-11,3,3,1},{-5,-13,3,2,2},{6,-15,2,2,2},{8,-9,4,2,1},
        {12,-10,3,3,2},{14,-5,3,2,2},{9,3,5,3,2},{13,7,3,2,2},{-5,9,5,1,2},{4,14,3,3,1},
        {-12,9,3,2,3},{-11,5,4,3,2},{-14,0,3,2,1},{-15,-4,3,2,2},{-4,-6,5,2,2}};
    for(auto l:lumps) {
        m.bevel(l.x,l.y,l.h-5,l.w,l.d,2,soot);
        m.block(l.x-l.w+1,l.y,l.h-3,l.x+l.w-1,l.y,l.h-3,charred);
        m.put(l.x,l.y-1,l.h-4,0x9c4a2e);
    }
    // Splintered long bones and ribs emerging from the ash on different banks.
    auto fragment=[&](int x0,int y0,int h0,int x1,int y1,int h1) {
        m.stroke(x0,y0,h0,x1,y1,h1,charred,1);
        m.stroke(x0,y0,h0+1,x1,y1,h1+1,bone);
        m.bevel(x0,y0,h0,2,2,1,0x88756a);
        m.bevel(x1,y1,h1,2,1,1,0x877366);
        m.put(x1-1,y1,h1+1,bone);m.put(x1+1,y1,h1+1,bone);
        m.put(x0,y0,h0+1,soot);
    };
    fragment(-15,-9,-3,-6,-10,0);
    fragment(2,10,1,11,13,-3);
    fragment(-13,10,-3,-9,2,1);
    for(int j=0;j<3;++j) {
        const int x=-2+3*j;
        m.stroke(x,-10,1,x+2,-13,1,0x998275);
        m.stroke(x+2,-13,1,x+3,-16,-2,charred);
    }
    break;
}
case Relic::Brand: {
    m=Clay(25,11,45);
    // The red groove winds all the way around the forged blade. A colder
    // back edge separates one turn from the next at shallow viewing angles.
    constexpr unsigned iron=0x362936, edge=0x796363, bronze=0xad652d;
    int strandX=0,strandY=0;
    for(int z=-22;z<=6;++z) {
        const float turn=.56f*float(z-6);
        auto step=[](float a){return int(std::round(a));};
        const int x=step(1.9f*std::sin(turn)),y=step(1.45f*std::cos(turn));
        m.block(x-1,y-1,z,x+1,y+1,z,iron);
        m.put(x,y,z,0xffcc54);
        for(int d:{-1,1}) {
            const int a=x+d*step(1.5f*std::cos(turn)),b=y-d*step(1.5f*std::sin(turn));
            m.put(a,b,z,d<0?edge:0x9a4229);
        }
        const int a=x+step(1.42f*std::sin(turn)),b=y+step(1.42f*std::cos(turn));
        m.put(a,b,z,z<-12?0xffd464:z<0?0xff8c1d:0xd7461b);
        if(z>-22)m.stroke(strandX,strandY,z,-x,-y,z,0x9e4127);
        m.put(-x,-y,z,z>2?0x853326:fire);
        strandX=-x;strandY=-y;
    }
    for(int side:{-1,1}) {
        // Turned-down quillons, a bronze lip and dark wrapped grip.
        m.stroke(0,0,7,6*side,0,7,iron,1);
        m.stroke(6*side,0,7,10*side,0,4,iron,1);
        m.stroke(10*side,0,4,10*side,0,2,bronze,1);
        for(int face:{-1,1}) {
            m.stroke(2*side,face,8,6*side,face,8,bronze);
            m.stroke(6*side,face,8,10*side,face,5,edge);
        }
    }
    m.bevel(0,0,7,3,2,2,bronze);
    for(int side:{-1,1})m.put(0,2*side,7,gilt);
    for(int z=9;z<=18;++z)
        m.block(-1,-1,z,1,1,z,z==9||z==18?bronze:z%3?wood:iron);
    m.bevel(0,0,20,2,2,2,iron);m.block(-2,-2,20,2,2,20,bronze);
    m.put(0,0,22,gilt);
    break;
}
case Relic::Wisp: {
    m=Clay(11,9,17);
    // Stepped tongues with an incandescent core and a darker trailing fork.
    constexpr int curve[]={0,0,0,-1,-1,-1,-1,0,0,1,2,2,2,1,1,0,0};
    for(int j=0;j<17;++j) {
        const int r=j<4?4:j<7?3:j<10?2:j<14?1:0;
        for(int x=-r;x<=r;++x)for(int y=-r;y<=r;++y) {
            if(x*x+y*y>r*(r+1))continue;
            const int edge=j+((x+2*y+18)%4);
            m.put(x+curve[j],y,j-8,edge<4?0xffefa3:edge<8?0xffc02c:
                  edge<12?0xff8214:edge<15?0xf9530b:0xd83712);
        }
    }
    m.stroke(-2,1,-4,-4,1,-1,0xff9714,1);
    m.stroke(-4,1,-1,-3,1,3,0xec4c12);
    break;
}

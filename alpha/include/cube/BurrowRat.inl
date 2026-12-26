// Head, incisors, forepaws and rump each sit on their own joint. The tail
// socket lives at the back edge of the chest rather than its center.
inline const Body *rodent(IDirect3DDevice9 *device,int kind) {
    if(!device)return nullptr;
    auto &model=shelf()[device][5000+kind];
    if(model.skull)return &model;
    constexpr Ink pelts[]={0x62443f,0xb0804a,0x755044,0x554d67,0x754239,0x473542,0x897975,0x504055,
                           0x504851,0x9d7954,0x78422e,0x4e5f64,0xa07645};
    const Ink pelt=pelts[kind%13],light=shade(pelt,130),dark=shade(pelt,69);
    const Ink cheek=kind==3?0xbcabb7:0xd9ba98,ear=0xd4877c,nose=0xe5998e;
    Clay face(23,21,21),jaw(23,21,21),body(15,23,15),paw(7,9,7),foot(9,11,7),tail(13,24,13);
    // Pear-shaped hindquarters, narrow chest and a broken dorsal stripe.
    body.bevel(0,-3,0,5,6,4,pelt,2);
    body.bevel(0,3,0,4,6,3,pelt,2);
    body.bevel(0,-4,2,4,4,3,light,2);
    body.bevel(0,2,-2,3,5,2,cheek);
    body.block(-1,-6,5,1,-2,5,dark);
    body.stroke(0,-2,5,0,5,3,dark);
    face.bevel(0,0,0,5,4,4,pelt,2);
    face.bevel(0,4,-1,4,3,3,light,2);
    face.bevel(0,6,-2,3,2,2,cheek);
    face.block(-1,8,-2,1,9,-1,nose);
    face.put(0,9,-1,0xffc8af);
    for(int side:{-1,1}) {
        // Rounded shell and recessed pink cup, with a light inside rim.
        face.bevel(side*5,-2,4,3,1,3,dark);
        face.rim(side*5,-1,4,3,light);
        face.bevel(side*5,-1,4,2,1,2,ear);
        face.put(side*5,0,3,0x994855);
        face.bevel(side*4,3,1,1,1,1,0x211824,0);
        face.put(side*4,4,2,pearl);
        face.put(side*5,4,1,0x8e4d47);
        face.block(side,7,-4,side,7,-3,pearl);
        face.stroke(side*3,6,-2,side*9,8,-1,cheek);
        face.stroke(side*3,5,-2,side*8,5,-3,shade(cheek,80));
        jaw.block(side,6,-4,side,6,-3,bone);
        body.bevel(side*4,-4,-1,2,4,3,pelt,2);
        body.stroke(side*5,-5,1,side*4,-1,1,light);
    }
    jaw.bevel(0,3,-4,3,3,1,dark);
    jaw.block(-2,3,-4,2,5,-4,ear);
    if(kind==pack_hunt::King) {
        face.block(-4,-3,4,4,1,5,gold);
        for(int x:{-3,0,3}) {
            face.block(x,-1,6,x,1,x==0?9:7,gold);
            face.put(x,2,5,x?ice:ember);
        }
        for(int y=-6;y<0;++y)body.block(-3,y,5,3,y,5,y==-6?gold:0x902b41);
    }
    // The surface broods share a skeleton, not an interchangeable pelt.
    // Use the sheltered space between the ears, preserving the jaw hinge.
    if(kind==8) { // Coin snatcher. An earring and two stolen coins on a cord.
        face.rim(7,0,2,2,gold);
        face.stroke(-2,2,2,-4,0,-2,dark);
        for(int x:{-5,-3}) {
            face.rim(x,1,-2,1,gold);
            face.put(x,1,-2,pearl);
        }
    } else if(kind==9) { // Grain rat. A broken awn caught in its fur.
        face.stroke(-1,-1,3,3,-2,9,0xc19c4e);
        for(int i=0;i<3;++i) {
            face.stroke(i,-2,5+i,i+2,-2,5+i,0xf5d581);
            face.stroke(i,-2,5+i,i-1,-3,6+i,0xe5b055);
        }
    } else if(kind==10) { // Cellar rat. Torn ear and a ridge of coarse guard hairs.
        face.block(-8,-3,5,-6,0,7,0);
        for(int x=-2;x<=2;++x)face.stroke(x,0,4,x,-4,6-std::abs(x%2),dark);
    } else if(kind==11) { // Drain rat. Wet lashes and reeds tucked behind the ear.
        for(int i=-1;i<=1;++i) {
            face.stroke(4,-2,2,7+i,-5,8-std::abs(i),0x748044);
            face.stroke(-4,5,-1,-10,5+i,-4+i,light);
        }
    } else if(kind==12) { // Brass rat. A narrow pierced ear cuff and split dorsal plate.
        face.block(-7,-2,5,-4,0,6,gold);
        face.put(-5,1,5,pearl);
        for(int y=-6;y<=1;y+=3)body.bevel(0,y,4,3,2,2,shade(gold,y==-3?68:88));
    }
    // Slender front digits and longer rear pads with three pale claws.
    paw.bevel(0,0,1,2,2,2,pelt);
    paw.block(-1,0,-2,1,2,-1,ear);
    foot.bevel(0,-1,1,2,3,2,dark);
    foot.bevel(0,1,-1,2,3,1,ear);
    for(int x:{-1,0,1}) {
        paw.put(x,3,-2,cheek);foot.put(x,4,-2,cheek);
    }
    // Bare tapered tail, with skin bands and a lifting curl at the tip.
    for(int i=0;i<23;++i) {
        const int x=i<7?0:i<15?(i-7)/2:4-(i-15)/2;
        const int z=i<9?-i/3:i<17?-3:-3+(i-17)/2;
        const Ink tint=shade(i<3?dark:ear,i%4==0?74:94);
        tail.put(x,11-i,z,tint);
        if(i<13)tail.put(x+1,11-i,z,tint);
        if(i<6)tail.put(x,11-i,z+1,tint);
    }
    model.skull=face.bake(device);model.lower=jaw.bake(device);
    model.chest=body.bake(device);model.hands=paw.bake(device);
    model.feet=foot.bake(device);model.tail=tail.bake(device);
    model.hideLeft=model.hideRight=true;
    return &model;
}

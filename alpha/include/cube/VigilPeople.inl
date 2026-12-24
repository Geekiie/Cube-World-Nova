// Native friendly joints. Each returning visitor reuses the same set of
// neutral pieces in the shrine, in the field, and on the other side of a gate.
enum class Friend { Keeper, Smith, Thief, Knight, Anri, Horace, Gael, Patches, Pilgrim,
                    Emma, Painter, Corvian, Lapp, Shira, Handmaid, Ludleth, Hag };
inline Friend traveler(int t) {
    int i=area(t),k=slot(t)-FirstNPC;
    switch(i) {
    case 1:return k==1?Friend::Smith:k==2||k==6?Friend::Thief:k==4?Friend::Handmaid:k==5?Friend::Ludleth:Friend::Keeper;
    case 2:return Friend::Thief;
    case 3:case 11:case 12:return Friend::Knight;
    case 4:return k?Friend::Horace:Friend::Anri;
    case 5:return k==3?Friend::Patches:k==2?Friend::Knight:Friend::Gael;
    case 7:return Friend::Anri;
    case 9:return k==3?Friend::Pilgrim:k==2?Friend::Knight:Friend::Anri;
    case 13:return Friend::Emma;
    case 20:return Friend::Keeper;
    case 21:case 23:return k?Friend::Corvian:Friend::Painter;
    case 22:return Friend::Corvian;
    case 24:case 26:return k?Friend::Hag:Friend::Lapp;
    default:return k?Friend::Lapp:Friend::Shira;
    }
}
inline const Body *visitor(int t,IDirect3DDevice9 *device) {
    const Friend f=traveler(t);
    auto &model=shelf()[device][4096+int(f)];
    if(model.skull)return &model;
    static constexpr Pigment cloth[]={
        {0x302d38,0x49444f,0xc6bfae,0xeee5cf},{0x694432,0x9f7256,0xc6c4bb,0xff9049},
        {0x524c4a,0x7a7066,0xb2a38c,0xa29d90},{0x5a5559,0x92969c,0xe4d5b3,0xf8bf61},
        {0x354465,0x97a0a3,0xe7c987,0xefd6a8},{0x2e2b33,0x545868,0xbec5ce,0x8d9bbb},
        {0x6e202b,0x776353,0xb65442,0xd5bea9},{0x46372c,0x574c3a,0xc19760,0x8d6648},
        {0x352e31,0x71685d,0x9e9177,0xb4ac9d},{0x3b3449,0x684c67,0xd7b571,0xc5c2bd},
        {0x76778c,0x997678,0xd8d9dc,0xece8ed},{0x333243,0x666374,0xa49087,0xb8b7af},
        {0x3b3831,0x988253,0xdac596,0xf4c658},{0x353956,0x534661,0xd0b674,0xccc3a8},
        {0x771f32,0x362927,0xc28858,0xb2a28d},{0x42302e,0x66585a,0xc39b54,0xaea492},
        {0x524239,0x4a4849,0xa29171,0x99826e}
    };
    const auto [coat,lining,trim,hair]=cloth[int(f)];
    const bool knight=f==Friend::Knight;
    const bool smith=f==Friend::Smith;
    const bool plate=knight||f==Friend::Anri||f==Friend::Horace||f==Friend::Lapp;
    const bool hood=f==Friend::Hag||f==Friend::Emma||f==Friend::Thief||f==Friend::Pilgrim||
                    f==Friend::Gael||f==Friend::Handmaid||f==Friend::Corvian;
    const bool dark=f==Friend::Thief||f==Friend::Corvian||f==Friend::Pilgrim;
    Clay face(21,21,23),body(23,23,23),hand(11,11,11),boot(7,9,5);
    const Ink skin=dark?0x342b2d:smith?0xcb946f:0xd5a987;
    face.bevel(0,0,0,5,5,5,plate?lining:skin);
    body.bevel(0,0,0,knight?7:5,knight?6:3,5,plate?lining:coat);
    body.block(-5,-3,-3,5,3,-2,0x392d2e);
    body.block(-1,4,-3,1,4,-2,trim);
    hand.bevel(0,0,0,2,3,2,smith?skin:lining);
    boot.bevel(0,0,0,2,3,1,plate?lining:coat);
    boot.block(-2,-2,-1,2,2,-1,shadow);
    for(int s:{-1,1}) {
        body.stroke(s*5,3,4,s,4,0,trim);
        body.bevel(s*5,0,3,2,3,2,smith?skin:lining);
        if(!plate) {
            face.block(2*s,5,-1,3*s,5,0,dark?0xe4c798:shadow);
            face.put(s*3,5,1,lining);
            if(!hood&&f!=Friend::Patches) {
                face.block(5*s,-4,-3,5*s,3,5,hair);
                face.stroke(s*4,-3,4,s*5,-4,smith?0:-8,hair,1);
                face.put(s*3,5,3,hair);
            }
            if(!smith&&f!=Friend::Patches) {
                body.bevel(0,0,-6,6,4,2,coat);
                body.stroke(s*4,4,-4,s*5,4,-7,lining);
                body.block(-5,4,-8,5,4,-8,trim);
            }
        }
    }
    if(plate) {
        face.bevel(0,-1,2,6,5,4,lining);
        face.block(-4,5,0,4,5,1,shadow);face.block(-4,5,2,4,5,2,trim);
        for(int x=-3;x<=3;x+=2)face.block(x,5,-4,x,5,-2,coat);
        if(knight) {
            for(int z=-4;z<=5;z+=3) {
                face.bevel(0,0,z,6,6,1,z==2?trim:lining);
                body.bevel(0,0,z,8,7,1,z==-1?coat:lining);
                body.block(-5,7,z,5,7,z,trim);
            }
            face.block(-5,6,0,5,6,1,shadow);
            face.block(-2,-2,6,2,2,7,lining);face.put(0,0,8,trim);
        } else if(f==Friend::Horace) {
            for(int x=-4;x<=4;x+=2)face.block(x,6,-3,x,6,2,trim);
            face.stroke(0,0,6,0,-4,9,coat,1);
        } else {
            face.block(-1,-5,6,1,4,6,trim);
            face.block(0,5,-2,0,5,2,trim);
            if(f==Friend::Lapp)face.bevel(0,0,-4,6,5,1,trim);
            else body.block(-4,-5,-8,4,-4,4,coat);
        }
    } else if(hood) {
        for(int s:{-1,1})face.block(5*s,-4,-5,6*s,5,4,coat);
        face.bevel(0,0,5,6,6,2,coat);
        face.block(-4,-6,-5,4,-4,6,coat);
        face.block(-4,5,3,4,5,3,lining);
        if(f==Friend::Thief||f==Friend::Corvian)
            barb(face,0,4,1,0,9,-4,lining,trim);
        if(f==Friend::Gael) {
            face.stroke(-2,-2,6,-5,-6,9,coat,1);
            face.bevel(0,4,-4,4,2,2,hair);
            body.block(-5,-5,-8,5,-4,5,coat);
        }
        if(f==Friend::Pilgrim||f==Friend::Hag) {
            body.bevel(0,-6,3,7,5,7,lining,2);
            for(int y:{-8,-6})body.block(-6,y,-2,6,y,9,coat);
        }
    } else if(f!=Friend::Patches) {
        face.bevel(0,0,5,5,5,2,smith?trim:hair);
        if(f==Friend::Keeper) {
            face.block(-5,5,-1,5,6,1,lining);
            for(int x=-4;x<=4;x+=2)face.stroke(x,6,-1,x+1,6,2,trim);
            face.put(0,7,0,pearl);face.put(0,6,3,trim);
            body.rim(0,4,1,2,trim);
        }
        if(smith) {
            face.bevel(0,4,-4,4,2,3,trim);face.bevel(0,5,-7,2,1,2,trim);
            for(int x=-4;x<=4;x+=2)face.stroke(x,6,-3,x/2,6,-7,0x9a9489);
            face.stroke(0,-3,5,0,-6,9,trim,1);
            Clay hammer(13,13,25);hammer.block(0,0,-6,0,0,8,coat);
            hammer.bevel(0,0,8,3,5,2,0x4c4c55);hammer.block(-2,4,7,2,5,9,steel);
            model.right=hammer.bake(device);
        }
        if(f==Friend::Painter) {
            Clay brush(5,5,21);brush.block(0,0,-5,0,0,6,0x8c5333);
            brush.bevel(0,0,7,1,1,2,blood);model.right=brush.bake(device);
        }
        if(f==Friend::Shira||f==Friend::Ludleth)circlet(face,2,6,trim,pearl);
    }
    model.skull=face.bake(device);model.chest=body.bake(device);
    model.hands=hand.bake(device);model.feet=boot.bake(device);
    model.hideLeft=true;model.hideRight=!model.right;
    return &model;
}

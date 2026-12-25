#pragma once
// Legacy valley wildlife, now seated on the freely roaming field rigs.
// Included inside cube::vigil::art after the joint-local sculpting helpers.
inline void valleyBeast(Clay &face,Clay &jaw,Clay &body,int k,Pigment p,int phase) {
    const auto [hide,scale,bone,eye]=p;
    const bool dragon=castList[k].form==Form::Plume;
    body.bevel(0,0,0,6,dragon?10:7,5,hide,2);
    body.bevel(0,2,-2,5,dragon?7:5,3,bone,2);
    face.bevel(0,dragon?-3:0,0,dragon?6:8,dragon?7:6,4,scale,2);
    if(dragon) {
        // Both drake pieces center on the same neck joint.
        face.bevel(0,4,0,4,7,2,scale);
        face.block(-3,2,-2,3,10,-2,hide);
        jaw.bevel(0,5,-4,4,6,1,bone);
        jaw.block(-2,2,-3,2,9,-3,0xae5341);
        for(int j=-9;j<=6;j+=3) {
            body.bevel(0,j,4,2,2,2,scale);
            body.stroke(0,j,5,0,j-2,7,bone);
            for(int s:{-1,1})body.stroke(3*s,j,4,5*s,j-1,2,scale);
        }
    } else {
        jaw.bevel(0,5,-3,7,3,1,bone);
        jaw.block(-5,4,-2,5,7,-2,0xa84c36);
        face.block(-6,5,-1,6,7,0,hide);
        body.bevel(0,-1,1,7,6,4,scale,2);
        for(int x=-3;x<=3;x+=3)for(int y=-4;y<=0;y+=2)body.bevel(x,y,4,1,1,1,bone);
    }
    for(int s:{-1,1}) {
        if(dragon) {
            for(int i=0;i<3;++i)face.stroke(4*s,-3-i*2,2-i,8*s,-5-i*2,5-i*2,bone);
            face.stroke(4*s,-5,3,7*s,-9,k==19?8:6,bone,1);
            if(k==19)face.stroke(6*s,-8,7,5*s,-10,10,bone);
            face.bevel(5*s,1,2,2,3,2,hide);
            face.block(4*s,4,1,6*s,4,3,shadow);
            face.block(5*s,5,1,6*s,5,3,eye);
            face.put(5*s,6,2,shadow);
            face.put(6*s,6,3,pearl);
            face.stroke(7*s,4,4,4*s,6,3,bone);
            face.stroke(3*s,6,2,2*s,9,1,hide);
            face.block(2*s,11,0,3*s,11,1,shadow);
            face.stroke(6*s,3,-2,8*s,-1,-4,bone);
            face.stroke(6*s,3,-1,9*s,0,-2,scale);
            if(k==19) {
                face.stroke(4*s,-4,4,5*s,-7,8,eye);
                face.stroke(7*s,-6,3,10*s,-8,4,bone);
                jaw.stroke(4*s,3,-4,5*s,0,-6,bone);
            }
            for(int i=0;i<4;++i)face.put(3*s,4+2*i,-3,bone);
        } else {
            face.bevel(5*s,1,4,3,3,3,hide);
            face.bevel(5*s,3,4,2,2,2,eye);
            face.block(4*s,5,3,5*s,5,5,shadow);
            face.put(4*s,6,5,pearl);
            face.stroke(3*s,5,6,7*s,4,5,bone);
            face.bevel(7*s,3,0,2,3,2,bone);
            face.block(2*s,6,1,2*s,6,2,shadow);
            if(k==0) {
                face.stroke(4*s,-1,5,7*s,-3,9,hide);
                face.bevel(7*s,-3,9,2,2,1,eye);
                body.stroke(2*s,-4,3,5*s,-6,7,hide);
                face.stroke(2*s,7,0,6*s,7,1,bone);
                face.bevel(8*s,4,s,2,2,1,s>0?eye:scale);
                face.put(7*s,6,0,hide);face.put(6*s,6,-1,hide);
                jaw.stroke(5*s,7,-3,3*s,8,-4,hide);
                jaw.put(2*s,8,-4,scale);
                jaw.put(4*s,7,-2,pearl);
                if(phase>1) {
                    face.stroke(7*s,0,3,10*s,-2,6,eye,1);
                    face.stroke(5*s,-2,5,7*s,-5,10,bone);
                    jaw.bevel(4*s,5,-4,2,2,2,eye);
                }
            }
        }
        if(phase>1) {
            body.stroke(4*s,1,3,6*s,1,7,eye);
            face.stroke(2*s,3,2,4*s,1,4,pearl);
        }
    }
}

inline void plumeFlight(Clay &wing,Clay &tail,int k,Pigment p,int phase) {
    const auto [hide,scale,bone,fire]=p;
    // Wing root is y=0 in its own sprite. The secondary feathers taper
    // independently off a crooked leading spar.
    const int length=k==19?23:15;
    for(int j=0;j<=length;++j) {
        const int x=j<8?j/2:4-(j-8)/2;
        const int spread=j<8?j+2:(length-j)*2/3+1;
        wing.block(x-spread,-12+j,0,x,-12+j,0,hide);
        wing.block(x-1,-12+j,0,x,-12+j,1,scale);
        wing.put(x,-12+j,1,bone);
        if(spread>4)wing.put(x-spread+2,-12+j,0,phase>1?fire:scale);
        if(j>=8 && j%4==0)wing.stroke(x,-12+j,1,x+2,-11+j,1,bone);
        if(j%3==0)wing.stroke(x,-12+j,0,x-spread-2,-12+j+2,0,phase>1?fire:bone);
    }
    for(int j=0;j<18;++j) {
        const int width=j>12?1:j>6?2:3;
        const int z=j<10?0:(j-10)/3;
        tail.block(-width,9-j,z-width,width,9-j,z+width,scale);
        tail.block(-width+1,9-j,z-width,width-1,9-j,z-width,bone);
        if(j%3==0)tail.stroke(0,9-j,z+width,0,8-j,z+width+2,bone);
    }
    for(int s:{-1,1})tail.stroke(s,-5,1,s*3,-9,3,bone);
}

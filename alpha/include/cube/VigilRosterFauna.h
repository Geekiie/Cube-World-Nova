#pragma once
// Joint-local wildlife. As in the native creatures, keep a large expressive
// head and detached little feet. The snout, mandibles or beak open with the
// attack, independently of the neck. Draw the wing and tail on their own axes.
inline void bird(Clay &h,Clay &jaw,Clay &b,int k,Pigment p,int phase) {
    const auto [down,feather,tip,eye]=p;
    const Form f=castList[k].form;
    const bool owl=f==Form::Owl, crane=f==Form::Crane, cat=f==Form::Gryphon;
    const int r=owl?6:5,length=cat?8:5;
    b.bevel(0,0,0,5,length,5,down,2);
    b.bevel(0,2,-1,4,length-1,4,feather,2);
    h.bevel(0,0,0,r,5,r,down,2);
    h.bevel(0,1,1,r-1,5,r-1,feather,2);
    // Paired facial disks and an overhanging hooked bill.
    if(owl) {
        for(int s:{-1,1}) {
            h.bevel(s*3,4,1,3,2,3,tip);
            h.rim(s*3,6,1,3,down);
            h.rim(s*3,7,1,2,eye);
            h.block(s*2,7,0,s*4,7,2,shadow);
            h.put(s*3-1,8,2,pearl);
            h.stroke(s,7,3,s*6,6,k==169?2:5,down);
            int tuft=k==15?10:k==169?5:7;
            h.stroke(s*4,1,4,s*7,-1,tuft,feather,1);
            h.stroke(s*6,1,4,s*8,-1,tuft,tip);
            if(k==15 || k==169) {
                // Tiny constellation of dots on the brows of the two library owls.
                h.stroke(s*2,5,5,s*5,2,6,tip);
                h.put(s*3,5,5,eye);
                for(int i=0;i<3;++i)b.put(s*(i+1),7-i,-i,eye);
            }
        }
    } else for(int s:{-1,1}) {
        h.block(2*s,6,1,4*s,6,3,shadow);
        h.block(2*s,7,1,3*s,7,2,eye);
        h.put(2*s,8,2,pearl);
        for(int n=0;n<3;++n)h.stroke(s*(2+n),5-n,3,s*(5+n),-3,6-n,tip);
        if(cat) {
            h.stroke(3*s,-1,3,5*s,-4,8,down,1);
            h.stroke(3*s,0,4,5*s,-3,8,tip);
            for(int y=5;y>=-6;y-=3)b.stroke(s*5,y,2,s*5,y-2,-3,tip);
        }
    }
    if(crane) {
        b.stroke(0,4,0,0,5,6,feather,2);
        h.bevel(0,0,5,3,3,1,k==23?eye:blood);
        h.stroke(0,4,0,0,10,0,tip,1);
        h.stroke(0,10,0,0,12,-1,gold);
        jaw.stroke(0,4,-2,0,12,-2,feather);
        for(int s:{-1,1})for(int i=0;i<4;++i) {
            int z=k==23?10-i:i+3;
            h.stroke(3*s,-2,3,s*(4+i),-10,z,i%2?feather:tip);
            if(k==23 && phase>=2)h.stroke(s*(4+i),-10,z,s*(6+i),-10,z-4,eye);
        }
    } else {
        Ink bill=owl || cat?gold:shadow;
        h.bevel(0,6,-1,2,3,1,bill);
        h.stroke(0,8,0,0,10,-2,bill);
        h.put(0,10,-3,tip);
        jaw.bevel(0,6,-3,2,3,1,down);
        jaw.stroke(0,4,-4,0,9,-3,bill);
    }
    for(int s:{-1,1})for(int n=0;n<4;++n) {
        int x=s*(1+n), y=length+1-n/2;
        b.stroke(x,y,2,s*(2+n),y-1,-1-n%2,n%2?tip:feather);
        b.stroke(x,-length+1,0,x+s,-length-4-n,2-n,n%2?down:feather);
        if(k==62 && phase>1)h.stroke(x,1,4,x*2,-3,9-n,eye);
    }
}
inline void shell(Clay &h,Clay &jaw,Clay &b,int k,Pigment p,int phase) {
    const auto [hide,shell,tip,eye]=p;
    const Form f=castList[k].form;
    const bool spider=f==Form::Spider, beetle=f==Form::Beetle;
    const bool mantis=f==Form::Mantis || f==Form::Locust;
    const bool moth=f==Form::Moth, wasp=f==Form::Wasp;
    const int w=beetle?7:spider?6:mantis?3:5;
    const int length=mantis?9:beetle?8:7;
    b.bevel(0,0,0,w,length,4,hide,2);
    b.bevel(0,-1,2,w-1,length-1,3,shell,2);
    h.bevel(0,0,1,mantis?4:5,5,4,hide,2);
    h.bevel(0,2,1,mantis?4:5,4,3,shell,2);
    for(int s:{-1,1}) {
        const int radius=spider?1:mantis?2:3;
        const int x=spider?2:4;
        // Facets catch light along an upper diagonal.
        h.bevel(x*s,4,1,radius,radius,radius,shadow);
        h.bevel(x*s,5,1,radius,radius,radius,eye);
        h.stroke(x*s,5+radius,1,x*s,5+radius,2,shadow);
        h.put(x*s-1,5+radius,2,pearl);
        if(spider)for(int i=0;i<3;++i) {
            h.bevel((4-i)*s,5,3-i*2,1,1,1,shadow);
            h.put((4-i)*s,6,3-i*2,eye);
        }
        if(!spider) {
            const int height=beetle?6:9;
            h.stroke(2*s,1,4,5*s,-1,height,shell);
            h.stroke(5*s,-1,height,8*s,0,height-1,tip);
            if(moth)for(int j=0;j<4;++j)
                h.stroke((3+j)*s,-1,5+j,(5+j)*s,-2,5+j,eye);
        }
        // In spiders the four inner legs follow the trunk and the outer
        // pair at each end use the player's four independent limb joints.
        int count=spider?2:1;
        for(int i=0;i<count;++i) {
            int y=spider?2-i*4:-1;
            int span=spider?12:w+3, z=spider?6-i:1;
            b.stroke(s*(w-1),y,1,s*(span-2),2*y,z,shell,1);
            b.stroke(s*(span-2),2*y,z,s*span,2*y,-4,hide);
            b.put(s*(span-2),2*y,z+1,tip);
        }
        jaw.stroke(3*s,3,-1,4*s,6,-3,shell,1);
        jaw.stroke(4*s,6,-3,s,8,-2,tip);
        if(spider) {
            b.bevel(0,-5,2,6,5,5,shell,2);
            b.stroke(0,-4,7,4*s,-6,6,tip);
            b.stroke(4*s,-6,6,0,-9,5,tip);
            jaw.stroke(3*s,7,-2,2*s,8,-5,bone);
        } else if(beetle) {
            // Folded shell halves and a forked, sloping horn.
            b.bevel(3*s,0,3,4,7,3,shell,2);
            b.stroke(s,6,6,s,-7,6,hide);
            for(int y=-5;y<6;y+=4)b.stroke(s,y,6,7*s,y-2,2,tip);
            int height=k==14?11:k==190?8:5+k%4;
            h.stroke(s,3,3,s,7,height-3,shell,1);
            h.stroke(s,7,height-3,4*s,7,height,tip);
            if(k==14 || k==190)for(int y=-5;y<6;y+=5) {
                int z=phase>1?9:7;
                b.stroke(s*2,y,5,6*s,y-1,z,tip,1);
                b.stroke(s*6,y-1,z,9*s,y-3,z-2,phase>1?eye:hide);
            }
        } else {
            for(int j=-6;j<5;j+=3)b.stroke((w-1)*s,j,-1,s,j-1,5,wasp?tip:shell);
            if(mantis) {
                // Fanned blades at the shoulder root. The end segments
                // belong to the independent scything forelegs.
                b.stroke(2*s,3,0,5*s,5,3,shell,1);
                b.stroke(5*s,5,3,6*s,5,-1,tip);
                if(k==13)for(int i=0;i<3;++i) {
                    const int x=s*(5+i*2);
                    b.stroke(3*s,0,2,x,-5,6-i,tip);
                    b.stroke(x,-5,6-i,x+s,-12,phase>1?2+i:-2-i,i==1?eye:shell);
                }
            }
        }
    }
    if(k==27) {
        h.stroke(0,3,2,0,10,7,tip,1);
        h.stroke(0,8,6,0,12,10,phase>1?eye:gold);
        for(int y=-5;y<4;y+=2)b.stroke(-3,y,4,3,y,4,phase>1?eye:tip);
    }
}
inline void hoof(Clay &h,Clay &jaw,Clay &b,int k,Pigment p,int phase) {
    const auto [wool,hide,tip,eye]=p;
    const auto f=castList[k].form;
    const bool mammoth=f==Form::Mammoth, ram=f==Form::Ram, boar=f==Form::Boar;
    const int breadth=mammoth?7:ram?6:5;
    b.bevel(0,0,0,breadth,8,5,wool,2);
    b.bevel(0,2,2,breadth,6,4,hide,2);
    h.bevel(0,0,0,5,6,mammoth?6:5,hide,2);
    h.bevel(0,4,-1,boar?4:3,4,3,wool);
    jaw.bevel(0,5,-4,boar?4:3,4,1,tip);
    for(int s:{-1,1}) {
        h.block(2*s,6,1,4*s,6,3,shadow);
        h.block(3*s,7,1,4*s,7,2,eye);
        h.put(3*s,8,2,pearl);
        h.stroke(2*s,6,3,5*s,4,4,tip);
        h.stroke(4*s,1,3,8*s,-2,4,hide,1);
        h.stroke(5*s,1,3,8*s,-1,4,tip);
        h.put(s,8,-1,shadow);
        for(int n=-5;n<=6;n+=3) {
            int z=n%2?-4:-2;
            b.stroke(s*(breadth-1),n,3,s*breadth,n-2,z,hide,1);
            b.stroke(s*breadth,n,2,s*(breadth+1),n-2,z,tip);
        }
        if(mammoth) {
            h.bevel(6*s,-2,0,3,2,5,wool);
            h.stroke(7*s,-1,4,8*s,0,-3,hide);
            h.stroke(3*s,4,-2,5*s,8,-5,bone,1);
            h.stroke(5*s,8,-5,8*s,10,-4,bone,1);
            h.stroke(8*s,10,-4,9*s,11,1,pearl);
            if(k==12) {
                // Cracks between the fired plates brighten as Brann heats.
                for(int y=-6;y<=6;y+=4) {
                    b.bevel(s*4,y,5,3,3,2,coal);
                    b.stroke(s*2,y,7,s*4,y+2,7,phase>1?eye:tip);
                    b.stroke(s*4,y+2,7,s*7,y,5,phase>1?gold:hide);
                    if(phase>1)b.stroke(s*6,y,6,s*7,y-1,9,ember);
                }
                h.stroke(s*5,2,4,s*6,-2,8,coal,1);
                h.stroke(s*6,-2,8,s*7,-4,9,phase>1?eye:tip);
            }
        } else if(ram) {
            int lastX=3*s,lastY=-2,lastZ=4;
            for(int j=1;j<=16;++j) {
                int x=s*(4+(std::min)(j,7)/2),y=int(4*std::sin(j*.37f))-1;
                int z=int((5-j/6)*std::cos(j*.37f))+2;
                h.stroke(lastX,lastY,lastZ,x,y,z,j%4?tip:wool,j<14?1:0);
                lastX=x;lastY=y;lastZ=z;
            }
            if(k==17) {
                h.stroke(7*s,2,2,8*s,5,-1,gold);
                h.bevel(8*s,5,-2,2,2,2,hide);
                h.block(6*s,3,-4,10*s,7,-4,gold);
                h.bevel(8*s,5,-5,1,1,1,phase>1?eye:pearl);
                b.stroke(s,2,5,5*s,-5,7,phase>1?eye:tip,1);
            }
        } else if(boar) {
            h.bevel(0,7,-1,4,2,2,hide);
            h.block(s,9,-2,2*s,9,-1,shadow);
            jaw.stroke(3*s,5,-4,6*s,7,-3,bone,1);
            jaw.stroke(6*s,7,-3,7*s,7,k==174?4:0,tip);
            if(k==174)h.stroke(4*s,0,3,9*s,1,8,bone,1);
            for(int n=0;n<4;++n)b.stroke(s,4-2*n,5,2*s,2-2*n,9-n,wool);
        } else {
            h.stroke(3*s,0,4,8*s,-3,7,hide,1);
            h.stroke(8*s,-3,7,10*s,-6,11,tip);
            for(int n=0;n<3;++n)h.stroke((4+n*2)*s,-n,4+n,(4+n*2)*s,-n-1,8+n,tip);
            if(k==69) {
                // Skye remembers the broken tine and Wynn's red binding.
                if(s<0) {
                    h.block(-12,-8,8,-3,0,12,0);
                    h.stroke(-7,-1,7,-6,-3,6,0xbd2e41,1);
                    h.stroke(-7,-1,7,-8,-1,5,0xff5445);
                    h.stroke(-8,-1,5,-10,-2,2,0xbd2e41);
                }
                b.stroke(5*s,5,4,s,8,-2,0xc52237,1);
                b.stroke(5*s,6,4,s,9,-2,0xfa5246);
                b.bevel(0,9,-3,1,1,1,gold);
            }
            if(k==157 || k==111)for(int i=0;i<3;++i)
                h.bevel((4+i*2)*s,-i-1,8+i,1,1,1,eye);
        }
    }
    if(mammoth) {
        h.stroke(0,6,2,0,8,-5,hide,2);
        h.stroke(0,8,-5,1,10,-8,hide,1);
        h.stroke(1,10,-8,1,11,-6,wool,1);
        for(int j=-4;j<=2;j+=2)h.stroke(-1,10,j,1,10,j,tip);
    }
}
inline void burrower(Clay &h,Clay &jaw,Clay &b,int k,Pigment p,int phase) {
    const auto [dark,coat,tip,eye]=p;
    const auto f=castList[k].form;
    const bool cat=f==Form::Lynx, mole=f==Form::Mole, bat=f==Form::Bat;
    const bool spine=f==Form::Porcupine, scales=f==Form::Pangolin;
    int w=cat || bat?6:5, length=bat?5:cat?9:7;
    b.bevel(0,0,0,w,length,5,dark,2);
    b.bevel(0,2,-1,w-1,length-1,4,coat,2);
    h.bevel(0,0,0,w,5,5,coat,2);
    h.bevel(0,5,-1,cat?4:3,3,2,tip,1);
    h.block(-1,8,-1,1,8,0,mole?0xb55358:shadow);
    jaw.bevel(0,4,-3,3,4,1,dark);
    for(int s:{-1,1}) {
        h.block(2*s,5,1,4*s,5,2,shadow);
        h.block(2*s,6,1,mole?2*s:3*s,6,2,eye);
        h.put(3*s,7,2,pearl);
        if(cat || bat) {
            int height=bat?10:7;
            h.stroke(4*s,0,3,6*s,-2,height,dark,1);
            h.stroke(4*s,1,3,6*s,-1,height-1,tip);
            if(cat)h.stroke(6*s,-2,7,7*s,-3,10,shadow);
            h.stroke(2*s,6,3,5*s,5,4,dark);
            h.stroke(4*s,4,0,s*7,3,-3,tip,1);
            h.stroke(s*2,6,-2,s*2,7,-4,bone);
            if(bat)jaw.stroke(2*s,5,-3,s,6,0,bone);
            if(k==22 || k==60)for(int y=-6;y<5;y+=3)
                b.stroke(2*s,y,4,6*s,y-2,-1,ice);
        }
        if(cat || mole)for(int i=0;i<3;++i)h.stroke(2*s,7,-1,8*s,5,i-2,tip);
        if(mole) {
            h.bevel(s*4,-1,4,1,1,1,dark);
            h.stroke(2*s,4,3,5*s,0,3,dark);
        }
        if(spine || scales)for(int i=-6;i<=5;i+=3)for(int j=0;j<=2;++j) {
            int x=s*(1+2*j),z=5-j;
            if(spine) {
                b.stroke(x,i,z,x+s,i-2,z+2,coat,1);
                b.stroke(x+s,i-2,z+2,x+2*s,i-5,z+5+j%2,tip);
                b.put(x+2*s,i-5,z+5+j%2,eye);
            } else {
                b.bevel(x,i,z,2,2,1,coat);
                b.stroke(x-s,i,z+1,x,i-2,z+1,tip);
                b.stroke(x,i-2,z+1,x+s,i,z+1,tip);
                if(k==29 && phase>1)b.put(x,i-1,z+2,phase>2?gold:eye);
            }
        }
        if(scales) {
            for(int i=0;i<3;++i)h.stroke(0,i*2,5,4*s,i*2-2,4,tip);
            if(k==29) {
                h.stroke(s,4,4,s*5,1,7,coat,1);
                h.stroke(5*s,1,7,s*7,-3,phase>1?11:8,tip);
                b.stroke(3*s,5,5,7*s,4,0,dark,1);
                b.rim(6*s,5,3,2,gold);
                b.put(6*s,5,3,phase>2?pearl:eye);
            }
        }
    }
}
inline void swimmer(Clay &h,Clay &jaw,Clay &b,int k,Pigment p,int phase) {
    const auto [hide,scale,fin,eye]=p;
    const auto f=castList[k].form;
    const bool upright=f==Form::Orra, newt=f==Form::Salamander;
    if(upright) {
        for(int i=-7;i<=5;++i) {
            const int x=(i+10)%9/3-1,r=4-std::abs(i)/5;
            b.bevel(x,1,i,r,4,1,hide);
            b.stroke(x-r+1,4,i,x+r-1,4,i,i%3?scale:fin);
            b.stroke(x,-2,i,x,-6,i+2,fin);
        }
        return; // Orra's face, cheek sails and whiskers are her district mark.
    }
    b.bevel(0,0,0,4,9,4,hide,2);
    h.bevel(0,0,0,5,6,4,hide,2);
    h.bevel(0,5,0,4,4,2,scale);
    jaw.bevel(0,5,-3,4,4,1,fin);
    for(int s:{-1,1}) {
        h.bevel(4*s,2,2,2,3,2,hide);
        h.block(3*s,5,1,5*s,5,3,eye);
        h.block(4*s,6,1,4*s,6,3,shadow);
        h.put(3*s,6,3,pearl);
        h.put(2*s,9,1,shadow);
        for(int j=0;j<4;++j) {
            h.stroke(4*s,1,2-j,(8+j)*s,-3,6-j*3,scale);
            h.stroke(5*s,1,2-j,(7+j)*s,-2,5-j*3,fin);
            jaw.put(3*s,5+j,-2,bone);
        }
        for(int y=-7;y<=7;y+=3) {
            b.stroke(1*s,y,4,4*s,y-2,0,scale);
            b.put(4*s,y,2,(y%2 || phase>1)?eye:fin);
        }
        if(k==20) {
            fracture(b,s,7,3,phase>1?gold:ember);
            h.stroke(2*s,2,3,4*s,-3,7,coal,1);
            h.stroke(4*s,-3,7,7*s,-7,phase>1?10:6,phase>1?eye:ember);
        }
    }
    for(int j=-7;j<4;++j)b.stroke(0,j,3,0,j-2,newt?5:6+std::abs(j%3),j%3?scale:fin);
}
inline void elder(Clay &h,Clay &jaw,Clay &b,int k,Pigment p,int phase) {
    const auto [dark,tone,rim,glow]=p;
    const bool root=k==146;
    if(root) {
        h.bevel(0,0,0,4,4,5,rim,2);
        for(int j=-4;j<5;j+=2) {
            b.stroke(j,2,-6,j/2,0,6,rim,1);
            b.stroke(j,4,-6,j/2,2,6,tone);
            b.block(j,4,j/2,j+1,4,j/2,dark);
            h.stroke(j/2,0,3,j*2,0,8,rim,1);
            h.bevel(j*2,0,8,2,3,2,tone);
            h.put(j*2,2,7,glow);
        }
        for(int s:{-1,1}) {
            h.block(s,4,0,3*s,4,1,shadow);
            h.put(2*s,5,1,glow);
            b.stroke(s,2,-3,s*6,6,-8,dark,1);
        }
        return;
    }
    // Marrowbinder. A giant fossil with a free mandibular arch and two
    // independently animated bracelet-bearing wrists.
    h.bevel(0,0,2,6,5,5,tone,2);
    h.bevel(0,2,1,5,5,5,bone,2);
    h.block(-1,7,0,1,7,-2,shadow);
    b.bevel(0,-2,0,3,4,8,dark,2);
    for(int s:{-1,1}) {
        h.bevel(s*3,6,2,2,2,2,shadow);
        h.block(s*3,8,1,s*3,8,2,phase>1?glow:ice);
        h.put(s*3,9,2,pearl);
        h.stroke(s,7,4,5*s,6,6,tone);
        h.stroke(s*5,4,-1,s*7,1,-4,bone,1);
        jaw.stroke(s*5,1,-3,s*4,6,-6,tone,1);
        jaw.stroke(s*4,6,-6,0,7,-6,bone,1);
        for(int j=0;j<=3;++j) {
            h.stroke(s*j,6,-2,s*j,7,-3,bone);
            jaw.put(s*j,7,-5,pearl);
        }
        for(int j=0;j<5;++j) {
            int x=9-j/2,z=6-3*j;
            b.stroke(0,-4,z,s*x,1,z,bone,1);
            b.stroke(s*x,1,z,s*(x-1),6,z-2,tone,1);
            b.stroke(s*(x-1),6,z-2,s*(j+1),7,z-1,bone);
            b.put(s*(x-1),7,z-1,phase>2?glow:pearl);
        }
    }
}
// Profiles that share a species retain individual field markings. Follow
// the contour of the hide instead of projecting a flat mask through it.
inline void markings(Clay &body,int k,Pigment p) {
    if(k<FirstRegular || (k>=160 && k<=162) || k==129 || k==72)return;
    const Ink light=shade(p.metal,128);
    const int spread=2+(k%5),stride=3+(k/5)%4,cut=(k/20)%3;
    for(int j=-6;j<=5;++j)for(int x=1;x<=spread;++x) {
        int y=j+cut*x/2;
        if((y+18)%stride)continue;
        for(int s:{-1,1})for(int z=9;z>=2;--z) {
            const int n=((z+body.h/2)*body.d+j+body.d/2)*body.w+s*x+body.w/2;
            if(!body.cells[n][0])continue;
            body.put(s*x,j,z,x==spread?p.edge:light);
            break;
        }
    }
}
inline void carve(Clay &face,Clay &jaw,Clay &body,int k,Pigment p,int phase) {
    using F=Form;
    const auto form=castList[k].form;
    switch(form) {
    case F::Toad:case F::Plume:valleyBeast(face,jaw,body,k,p,phase);break;
    case F::Owl:case F::Crane:case F::Raven:case F::Gryphon:
        bird(face,jaw,body,k,p,phase);break;
    case F::Beetle:case F::Mantis:case F::Wasp:case F::Moth:
    case F::Fly:case F::Locust:case F::Spider:shell(face,jaw,body,k,p,phase);break;
    case F::Boar:case F::Ram:case F::Stag:case F::Mammoth:
        hoof(face,jaw,body,k,p,phase);break;
    case F::Lynx:case F::Mole:case F::Porcupine:case F::Pangolin:case F::Bat:
        burrower(face,jaw,body,k,p,phase);break;
    case F::Orra:case F::Eel:case F::Salamander:
        swimmer(face,jaw,body,k,p,phase);break;
    case F::Marrowbinder:case F::Birch:elder(face,jaw,body,k,p,phase);break;
    case F::Serpent:
        if(phase==1) {
            for(int z=-3;z<4;z+=2)body.bevel(0,0,z,6,6,2,p.cloth);
            face.bevel(0,0,-3,5,4,3,p.metal,2);
            for(int s:{-1,1})face.stroke(s,4,-3,s*3,4,-2,p.fire);
        } else apparition(face,jaw,body,k,p,phase);
        break;
    default:
        if(crawler(form))quadruped(face,jaw,body,k,p,phase);
        else apparition(face,jaw,body,k,p,phase);
    }
    markings(body,k,p);
}

#pragma once
#include <algorithm>
#include <cmath>

// Silhouettes measured in landscape voxels. Artists work in local space.
// The field pass rotates each specimen and accepts the entire stamp or none.
namespace cube::garden {
enum Form {Silver, Lantern, Strand, Spire, Ancient, Crescent, Baobab, Chimney, Mangrove, Shelf};
struct Paint {int wood,shade,leaf,tip,bud;};
inline constexpr Paint inks[]={
    {0xded8cd,0x22586a,0x369b94,0x83d9b9,0xffc269},
    {0xe1bc91,0x416d70,0x52ad8c,0xc0de8a,0xffb34b},
    {0x9998bc,0x254e66,0x338b9b,0x74ddda,0x84fff5},
    {0xb2b4d2,0x383b76,0x626cb0,0xa3bbed,0xffda79},
    {0x635870,0x15344e,0x246064,0x4e9894,0x98efc9},
    {0xc4b6cd,0x47376b,0x7162a4,0xbb9adf,0xffbb64},
    {0xa76340,0x777024,0xada635,0xd6ca58,0xff7c43},
    {0x483743,0x593943,0x9b4c3b,0xcf7751,0xf39446},
    {0x63513e,0x294736,0x487054,0x84af5c,0xd4da72},
    {0xe5c7ac,0x52314c,0xa44969,0xdd778a,0xffdd8f}
};
enum Piece { Timber, Frond, Pollen, Stone };
template<class F> void specimen(Form form,unsigned q,bool small,F &&put) {
    const auto &ink=inks[int(form)];
    auto column=[&](int x,int y,int bottom,int top,int color,Piece part=Timber) {
        for(int h=top;h>=bottom;--h)put(x,y,h,color,part);
    };
    auto pad=[&](int x,int y,int z,int r,int height,int shade,int top) {
        for(int i=-r;i<=r;++i)for(int j=-r;j<=r;++j) {
            int n=r*r-i*i-j*j;
            if(n<0)continue;
            int h=height*n/(r*r);
            column(x+i,y+j,z,z+h,shade,Frond);
            put(x+i,y+j,z+h+1,top,Frond);
        }
    };
    if(small) {
        const int size=2+int(q%3);
        if(form==Chimney) {
            for(int i=-1;i<=1;++i)column(i,0,1,size-i*i,i?ink.leaf:ink.wood,Stone);
            put(0,0,size+1,ink.bud,Pollen);
        } else if(form==Shelf) {
            for(int i=-1;i<=1;++i) {
                int h=i?2:size+2;
                column(i*2,0,1,h,ink.wood);pad(i*2,0,h,i?1:2,1,ink.leaf,i?ink.bud:ink.tip);
            }
        } else if(form==Lantern || form==Crescent) {
            // Low nodding bells on arched stems.
            int bend=(q&4)?-1:1;
            column(0,0,1,size,ink.shade,Frond);
            column(bend,0,size,size+1,ink.leaf,Frond);
            column(2*bend,0,size-1,size,ink.tip,Frond);
            put(2*bend,0,size-1,ink.bud,Pollen);
            column(-bend,0,1,size/2,ink.leaf,Frond);
        } else {
            // Asymmetric fans, bank rushes and small open rosettes.
            // Leave most tussocks unlit and break up the common texture.
            int count=2+int((q>>7)%3);
            column(0,0,1,2,ink.leaf,Frond);
            for(int i=0;i<count;++i) {
                const int x=i==0?1:i==2?-1:0,y=i==1?1:i==3?-1:0;
                const int stem=1+int((q>>(i*3+5))%3);
                const int h=form==Strand || form==Mangrove?stem+1:stem;
                column(x,y,1,h,i&1?ink.leaf:ink.shade,Frond);
                if((q>>(i+12))&1) {
                    put(2*x,2*y,h,ink.leaf,Frond);
                    put(2*x,2*y,h+1,ink.tip,Frond);
                } else put(x,y,h,ink.tip,Frond);
            }
            if(form==Silver && (q>>14)%5==0) {
                column(0,0,3,4,ink.wood,Frond);
                put(0,0,5,ink.bud,Pollen);
                for(int i:{-1,1})put(i,0,4,ink.tip,Frond);
            }
        }
        return;
    }
    const int peak[]={26,14,24,31,34,23,18,22,17,16};
    const int h=peak[int(form)]+int(q%7);
    if(form==Chimney) {
        // A pair of leaning basalt chimneys with broken ferric seams.
        for(int i=-6;i<=6;++i)for(int j=-4;j<=4;++j) {
            const int r=std::abs(i)+std::abs(j);
            if(r>6)continue;
            int top=h-r*3+int((q+11*i+9*j)%4);
            for(int z=1;z<=top;++z) {
                const int offset=z/7;
                put(i+offset,j,z,z%7==0?ink.leaf:(i+j)%2?ink.wood:ink.shade,Stone);
                if(z%7==0)put(i+offset-1,j,z,ink.leaf,Stone);
            }
            if(!j && i==-2)put(i+top/7,j,top+1,ink.bud,Pollen);
        }
        return;
    }
    const int width=form==Baobab?5:form==Ancient?3:form==Lantern?1:2;
    for(int x=-width;x<=width;++x)for(int y=-width;y<=width;++y) {
        const int n=x*x+y*y;
        if(n>width*width)continue;
        int top=h-2;
        if(n>width*width/3)top=form==Baobab?h-8:h/3+int((q+x*7+y*19)%5);
        for(int z=top;z>0;--z)
            put(x,y,z,((z+3*x+y)%9==0 && form!=Shelf)?ink.shade:ink.wood,Timber);
    }
    if(form==Shelf) {
        for(int i=0;i<5;++i) {
            const int k=3+3*i;
            pad(i%2?-3:3,0,k,2+i/2,1,ink.shade,i%2?ink.tip:ink.leaf);
        }
        pad(0,0,h-2,8,4,ink.shade,ink.leaf);
        pad(-1,1,h+2,3,1,ink.tip,ink.bud);
        for(int i:{-5,5})put(i,0,h-3,ink.bud,Pollen);
        return;
    }
    if(form==Spire) {
        for(int i=0;i<6;++i)pad(0,0,h-21+4*i,7-i,4,ink.shade,i%2?ink.leaf:ink.tip);
        column(0,0,h+3,h+6,ink.tip,Frond);put(0,0,h+7,ink.bud,Pollen);
        return;
    }
    // Silver forks, leaning shore trees and crescent trees with bowed
    // branches. Each tongue of foliage hangs from a branch or leaf pad.
    constexpr int axis[5][2]={{1,0},{-1,0},{0,1},{0,-1},{0,0}};
    for(int n=0;n<5;++n) {
        const int dx=axis[n][0],dy=axis[n][1];
        if(form==Crescent && (n==2 || n==4))continue;
        const int length=n==4?0:form==Lantern?4:form==Crescent?9:6+int((q>>(4+n*3))%3);
        int yoke=h-8+int((q>>(8+n*3))%4);
        int z=yoke;
        for(int j=1;j<=length;++j) {
            const int next=yoke+(form==Crescent?j*j/9:form==Baobab?j/3:j*2/3);
            column(dx*j,dy*j,z-1,next,ink.wood);
            z=next;
            if(form==Mangrove && j<=5)column(dx*j,dy*j,1,9-j,ink.wood);
        }
        if(!length)z=h-2;
        const int x=length*dx,y=length*dy;
        int radius=form==Lantern?3:form==Crescent?4:form==Ancient?8:form==Baobab?7:5;
        pad(x,y,z,radius,form==Baobab?1:3,ink.shade,ink.leaf);
        pad(x+dy,y-dx,z+2,radius-1,2,ink.leaf,ink.tip);
        if(n==4 || form==Baobab)continue;
        const int strands=form==Strand || form==Mangrove?7:3;
        for(int i=0;i<strands;++i) {
            const int side=i-strands/2;
            const int bend=std::max(1,radius-1-std::abs(side)/2);
            const int u=x+dx*bend+dy*side,v=y+dy*bend-dx*side;
            const int fall=form==Lantern?3:form==Strand || form==Mangrove?6+int((q+i)%7):3+int((q+3*i+n)%4);
            int base=std::max(5,z-fall);
            column(u,v,base,z,ink.leaf,Frond);
            if(!side && form!=Mangrove) {
                for(int j:{-1,1})put(u+j*dy,v-j*dx,base,ink.tip,Frond);
                put(u,v,base-1,ink.bud,Pollen);
                if(form==Lantern || form==Crescent)put(u,v,base-2,ink.bud,Pollen);
            }
        }
    }
}
}

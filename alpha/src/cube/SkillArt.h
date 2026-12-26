#pragma once
#include <algorithm>
#include <cmath>
#include <initializer_list>
namespace cube::skill_art {
// Author the opaque pixels only. The book applies its normal face shading
// and two outside contours after rasterisation.
struct Ink {
    struct Point { int x,y; };
    char pixels[16][16];
    Ink(){for(auto &row:pixels)for(char &c:row)c='.';}
    Ink &dot(int x,int y,char c){if(unsigned(x)<16 && unsigned(y)<16)pixels[y][x]=c;return *this;}
    Ink &line(int x,int y,int endX,int endY,char c) {
        const int dx=std::abs(endX-x),dy=-std::abs(endY-y);
        const int sx=x<endX?1:-1,sy=y<endY?1:-1;
        int e=dx+dy;
        for(;;) {
            dot(x,y,c);
            if(x==endX && y==endY)break;
            const int twice=e*2;
            if(twice>=dy){e+=dy;x+=sx;}
            if(twice<=dx){e+=dx;y+=sy;}
        }
        return *this;
    }
    Ink &box(int x,int y,int ex,int ey,char c) {
        if(ex<x)std::swap(ex,x);
        if(ey<y)std::swap(ey,y);
        for(int j=y;j<=ey;++j)for(int i=x;i<=ex;++i)dot(i,j,c);
        return *this;
    }
    Ink &circle(int x,int y,int r,char c,bool outline) {
        for(int j=-r;j<=r;++j)for(int i=-r;i<=r;++i) {
            const int d=i*i+j*j;
            if(d<=r*r+r && (!outline || d>r*r-r))dot(i+x,j+y,c);
        }
        return *this;
    }
    Ink &ring(int x,int y,int r,char c){return circle(x,y,r,c,true);}
    Ink &disk(int x,int y,int r,char c){return circle(x,y,r,c,false);}
    Ink &diamond(int x,int y,int r,char c) {
        for(int j=-r;j<=r;++j)line(x-r+std::abs(j),y+j,x+r-std::abs(j),y+j,c);
        return *this;
    }
    Ink &path(std::initializer_list<Point> points,char c) {
        if(!points.size())return *this;
        Point a=*points.begin();
        for(auto q:points){line(a.x,a.y,q.x,q.y,c);a=q;}
        return *this;
    }
    Ink &poly(std::initializer_list<Point> points,char c) {
        if(!points.size())return *this;
        auto last=*(points.end()-1);
        for(int y=0;y<16;++y)for(int x=0;x<16;++x) {
            bool fill=false;
            auto a=last;
            for(auto b:points) {
                if((a.y>y)!=(b.y>y) && x<a.x+float(b.x-a.x)*float(y-a.y)/float(b.y-a.y))fill=!fill;
                a=b;
            }
            if(fill)dot(x,y,c);
        }
        return path(points,c).line(last.x,last.y,points.begin()->x,points.begin()->y,c);
    }
};
inline bool paint(int id,Ink &p) {
    switch(id) {
#include "TrailGlyphs.inl"
#include "ArmsGlyphs.inl"
#include "MageGlyphs.inl"
#include "VeilGlyphs.inl"
    default: return false;
    }
    return true;
}
}

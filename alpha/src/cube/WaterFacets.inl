// Keep moving highlights on the same triangles as the liquid underneath.
// shore::patch clips the shape against each wet column. Only a sloping
// column can also need a split at the mesh diagonal.
namespace cube::water_seam {
template<class Wet,class Read,class Emit>
inline void drape(const shore::Point (&quad)[4],int top,bool outside,Wet wet,Read at,Emit emit) {
    using shore::Point;
    int x=0,y=0;
    Surface surface;
    shore::patch(quad,[&](int xx,int yy) {
        if(!wet(xx,yy))return false;
        x=xx;y=yy;
        if(outside)surface=sample(x,y,top,at);
        return true;
    },[&](Point a,Point b,Point c) {
        if(surface.level()) {
            emit(a,0.);emit(b,0.);emit(c,0.);
            return;
        }
        auto draw=[&](Point p){emit(p,surface.offset(p.x-x,p.y-y));};
        auto side=[&](Point p){return (p.x-x)-(p.y-y);};
        const double u=side(a),v=side(b),w=side(c);
        if((u>=0 && v>=0 && w>=0) || (u<=0 && v<=0 && w<=0)) {
            draw(a);draw(b);draw(c);return;
        }
        for(int sign:{-1,1}) {
            Point polygon[4];
            int count=0;
            Point prev=c;
            double from=sign*w;
            for(Point next:{a,b,c}) {
                const double to=sign*side(next);
                if(from*to<0.)polygon[count++]=prev+(next-prev)*(from/(from-to));
                if(to>=0.)polygon[count++]=next;
                prev=next;from=to;
            }
            for(int i=1;i+1<count;++i){draw(polygon[0]);draw(polygon[i]);draw(polygon[i+1]);}
        }
    });
}
}

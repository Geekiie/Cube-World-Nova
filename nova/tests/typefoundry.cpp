#include "cube/Typefoundry.h"
#include <cassert>
#include <cstdio>

int main() {
    namespace q=cube::foundry;
    int warnings=0,contacts=0;
    for(int post=0;post<4;++post) {
        const float gx=float(q::x(post)),gy=float(q::y(post));
        for(float bx:{63.f,71.f,79.f})for(float by:{-3.f,0.f,3.f}) {
            const float len=std::hypot(gx-bx,gy-by),dx=(gx-bx)/len,dy=(gy-by)/len;
            if(len<5.f)continue;
            const float px=gx-3.5f*dx,py=gy-3.5f*dy;
            assert(q::offer(bx,by,px,py)==post);
            assert(q::offer(bx,by,71.f,0.f)==-1);
            assert(!q::strike(post,gx-6.f*dx,gy-6.f*dy,3.4f));
            assert(q::strike(post,gx-2.7f*dx,gy-2.7f*dy,3.4f));
            assert(std::hypot(px-5.f*dy-gx,py+5.f*dx-gy)>3.61f);
            ++warnings;
        }
        for(float h=2.f;h<=8.f;h+=.25f) {
            assert(q::strike(post,gx,gy,std::max(2.f,h/2)));
            assert(!q::strike(post,gx,gy+5.1f,std::max(2.f,h/2)));
            ++contacts;
        }
    }
    assert(q::offer(71,0,60,31)==-1);
    assert(q::offer(58,-11,58,-12)==-1);
    for(int i=0;i<q::fallMs;++i)assert(q::drop(q::Falling,i)<=q::drop(q::Falling,i+1));
    for(int i=0;i<q::liftMs;++i)assert(q::drop(q::Lifting,i)>=q::drop(q::Lifting,i+1));
    assert(q::drop(q::Warning,900)==0.f && q::drop(q::Pinned,2500)==1.f);
    assert(q::drop(q::Falling,q::fallMs)==1.f && q::drop(q::Lifting,q::liftMs)==0.f);
    std::printf("%d bait lines across all four posts and %d native-footprint contacts. Windup, falling shoe and rewind endpoints passed.\n",warnings,contacts);
}

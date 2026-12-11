#pragma once
// Revision 7 cart-road bridge spans by civilization tier (2.2.9).
//
// The player (2.2.8): "Make sure bridges near villages fit the level of that village. Like there's this
// super high quality concrete bridge right outside the village, when this village looks more like
// somewhere you'd just see a rope bridge or something."
//
// OrdinaryRoads.h lay() picks a span's style once for the whole span (spanStyle, from the road's
// surface rank at its abutments and the nearer town's tier) and gives every road cell its place
// along the span (spanAt) and the span's length; the zone carve (WorldGeneration.cpp) asks
// column() below for the blocks of each deck column. Pure integer/float arithmetic of its
// inputs, no world access, so client, host and the probe (tools/bridge-probe) build the same.
#include <algorithm>
#include <cmath>
#include <vector>

namespace cube::bridge {
enum Deck : unsigned char { NoDeck=0, RopeDeck=1, TrestleDeck=2, ArchDeck=3 };
// The survey's span kinds (RoadEngineer.inl, Point::span bits 0-1).
enum SpanKind { ShortSpan=1, BigSpan=2, ChasmSpan=3 };
// tier: 0 hamlet/dirt, 1 village/gravel, 2 market town/cobbles, 3 city or seat/dressed stone.
// 2.2.17 (the player: "I didnt want them to be supported from underneath if its like a big chasm"): only a
// short, low crossing keeps a market town's trestle (kind 1); a big crossing (kind 2: 14+ deep or 96+
// long) hangs a rope bridge unless a city builds stone arches; a chasm (kind 3: 24+ deep or 150+ long)
// is always crossed by a rope bridge, anchored at its two ends and nothing else.
inline Deck spanStyle(int tier,int kind=ShortSpan) {
    if(kind>=ChasmSpan) return RopeDeck;
    if(kind==BigSpan) return tier>=3?ArchDeck:RopeDeck;
    return tier>=3?ArchDeck:tier==2?TrestleDeck:RopeDeck;
}

// Point::span carries the surveyed span (RoadEngineer.inl): bits 0-1 its kind (SpanKind), bits 2-7
// how far a hung deck may sag there without meeting the ground (or coming within three blocks of
// the water) the survey saw under it. 2.2.17: six bits, so a long span may hang in proportion.
enum { MaxSag=63 };
inline unsigned char packSpan(int kind,int sag) { return static_cast<unsigned char>((kind&3)|(std::clamp(sag,0,int(MaxSag))<<2)); }
inline int sagOf(unsigned char span) { return (span>>2)&63; }
inline int kindOf(unsigned char span) { return span&3; }

// 2.2.17b (the player, after 2.2.16: "the wooden rope bridges ... They be 2 attachement polars when I just
// wanted it to be the attachment points and it sags in the middle obviously like a regular bridge,
// and it can sway gently"): a rope span hangs in one catenary from abutment to abutment - no towers,
// no bents, nothing under it - sagging about one block in sixteen of its length. ropeShape is shared
// with the survey (RoadEngineer.inl), which measures how far the deck may hang at each sample.
// 0 at both abutments, 1 at midspan: a catenary (cosh) normalised to the span, eased over the tenth
// of the span next to each abutment, where the planks run up onto the saddle of the footing (so a
// bank rising close under the deck never makes it step).
inline double ropeShape(int length,double at) {
    const double L=double((std::max)(1,length));
    const double f=std::clamp(at/L,0.,1.);
    const double k=1.,ck=std::cosh(k);
    const double e=std::clamp((std::min)(f,1.-f)/.1,0.,1.);
    return (ck-std::cosh(k*(2.*f-1.)))/(ck-1.)*e*e*(3.-2.*e);
}
// The deepest the span may hang, before the survey's own allowance: in proportion to the span (one
// block in 16), at least one, at most 24. The steepest step this makes is under one block in three.
inline int ropeDip(int length) {
    const int L=(std::max)(1,length);
    return std::clamp(int(std::lround(L/16.)),1,24);
}
// 2.2.222f (the player: "some rope bridges don't sag at all even if they're going over a large gap"): the
// survey lays a span between two nodes of its 32-block lattice, so a span usually began and ended
// some way back from the edge of its gap, over ground lying right under the deck, and the first of
// its samples (16 blocks on) allowed the deck no sag: the whole bridge was built ruled flat, however
// deep the gap in its middle. hang() walks the span's line every two blocks and returns the part
// that really hangs: from four blocks before the ground first falls more than three blocks below
// the line to four after it last does. The road keeps to the ground up to there and the bridge is
// anchored at the edge. The sag is then what the ground and the water under that part leave: at
// every sample the deck stays three blocks clear, or dips one block at most where a bank stands
// closer (so the deck, held two blocks over the ground by deckHeight, never steps by more than
// one). Where a gentle shoulder (15% at most, six blocks down at most) still holds the deck up, the
// abutment moves down the shoulder to it. sag -1: nothing falls away; the span stays as surveyed.
//   under(s): the ground under the line s blocks from the span's first end (below water where wet).
struct Hang { double from=0,to=0; int sag=-1; };
template<class Under> Hang hang(double length,double water,Under under) {
    constexpr double Step=2.,Clear=3.,Least=20.,Descent=.15,Lower=6.,Tilt=.12;
    Hang out; out.to=length;
    if(length<Least) return out;
    const int n=int(std::lround(length/Step));
    const double ds=length/n;
    std::vector<double> g(size_t(n)+1);
    for(int i=0;i<=n;++i) g[size_t(i)]=(std::max)(water,double(under(ds*i)));
    int first=-1,last=-1;
    for(int i=1;i<n;++i) {
        const double line=g[0]+(g[size_t(n)]-g[0])*i/double(n);
        if(g[size_t(i)]<line-Clear) { if(first<0) first=i; last=i; }
    }
    if(first<0) return out;
    int a=(std::max)(0,first-2),b=(std::min)(n,last+2);
    while((b-a)*ds<Least && (a>0 || b<n)) { if(a>0) --a; if(b<n && (b-a)*ds<Least) ++b; }
    const int a0=a,b0=b;
    auto measure=[&](int from,int to,int &bind) {
        const int L=(std::max)(1,int(std::lround((to-from)*ds)));
        double least=1e9;
        for(int i=from+1;i<to;++i) {
            const double line=g[size_t(from)]+(g[size_t(to)]-g[size_t(from)])*(i-from)/double(to-from);
            const double room=(std::max)(1.,line-g[size_t(i)]-Clear)/(std::max)(.05,ropeShape(L,(i-from)*ds));
            if(room<least) { least=room;bind=i; }
        }
        return (std::min)(ropeDip(L),int(std::clamp(std::floor(least*.8),0.,double(MaxSag))));
    };
    double best=-1;
    for(int pass=0;pass<12;++pass) {
        int bind=-1;
        const int want=ropeDip((std::max)(1,int(std::lround((b-a)*ds))));
        const int sag=measure(a,b,bind);
        const double score=double(sag)/want;
        if(score>best+1e-9) { best=score;out.from=a*ds;out.to=b*ds;out.sag=sag; }
        if(sag>=want || bind<0) break;
        int na=a,nb=b;
        if(bind-a<=(b-a)/3) na=bind; else if(b-bind<=(b-a)/3) nb=bind; else break;
        if((nb-na)*ds<Least) break;
        if(std::abs(g[size_t(na)]-g[size_t(a0)])>Descent*(na-a0)*ds+.5 || g[size_t(a0)]-g[size_t(na)]>Lower) break;
        if(std::abs(g[size_t(nb)]-g[size_t(b0)])>Descent*(b0-nb)*ds+.5 || g[size_t(b0)]-g[size_t(nb)]>Lower) break;
        if(std::abs(g[size_t(nb)]-g[size_t(na)])>Tilt*(nb-na)*ds) break;
        a=na;b=nb;
    }
    return out;
}
// The client's view of a rope span (Zone::m_ropeSpans, RopeSway.inl): both ends of its walked centre
// line in world blocks (z the deck's walked block at that end), the deepest its deck hangs at
// midspan and the road's half-width. The client sways what it draws there; the blocks stay put.
struct RopeSpan { double ax=0,ay=0,az=0,bx=0,by=0,bz=0,sag=0,half=0; };   // double: world x/y reach 2^24
// A timber trestle rises a little to midspan (a camber of up to two blocks), so a long span reads as
// built rather than ruled across.
inline int trestleCamber(int length,int at) {
    const int L=(std::max)(1,length);
    const int camber=(std::min)(2,L/48);
    const double t=std::clamp(double(at)/L,0.,1.);
    return int(std::lround(camber*4.*t*(1.-t)));
}

struct Rgb { unsigned char r,g,b; };
enum Kind { Air, Deckway, Fabric }; // Deckway: the walked road block; Fabric: a built block

// One deck column.
//   style: the span's Deck; length: the span's length; at: blocks from its first abutment;
//   rail: the column is the edge of the road (a railing stands here);
//   inner: a column a little off the centre line that carries a trestle bent's middle post;
//   grade: the road's grade here; bed: the highest solid block below the grade (or below 0);
//   surface: the highest water block below the grade, else bed; top: the column's top block;
//   shade: -4..4 colour jitter; plankTone: 0..3 board tone.
struct Column {
    Deck style=RopeDeck; int length=1,at=0,sag=0; bool rail=false,inner=false;
    int grade=0,bed=0,surface=0,top=0,shade=0,plankTone=0;
};
inline Rgb rgb(int r,int g,int b) {
    auto c=[](int v){ return static_cast<unsigned char>(std::clamp(v,0,255)); };
    return {c(r),c(g),c(b)};
}
// Distance (blocks) from position at to the nearest of n+1 evenly spaced support lines over
// length, n = round(length/every) (at least 1); bay receives the spacing.
inline double support(int length,int at,double every,double &bay) {
    const int n=(std::max)(1,int(std::lround(length/every)));
    bay=double(length)/n;
    const double f=std::fmod(double(at),bay);
    return (std::min)(f,bay-f);
}
// The walked height of the deck: a rope deck hangs in its catenary (ropeShape, ropeDip), as far as
// the survey allows over the ground or the water it saw, never closer than two blocks over the
// water or bed below; a trestle keeps its camber.
inline int deckHeight(const Column &c) {
    const int L=(std::max)(1,c.length),s=std::clamp(c.at,0,L);
    if(c.style==TrestleDeck) return c.grade+trestleCamber(L,s);
    if(c.style!=RopeDeck) return c.grade;
    const int sag=(std::min)(ropeDip(L),(std::max)(0,c.sag));
    const int deck=c.grade-int(std::lround(sag*ropeShape(L,s)));
    return (std::min)(c.grade,(std::max)(deck,c.surface+2));
}
// Writes the column through put(z,Kind,Rgb); clears air above the deck first. Returns the deck.
template<class Put> int column(const Column &c,Put put) {
    const int L=(std::max)(1,c.length),s=std::clamp(c.at,0,L);
    const int toEnd=(std::min)(s,L-s);
    const int sh=c.shade;
    const int deck=deckHeight(c);
    for(int z=c.top;z>deck;--z) put(z,Air,Rgb{0,0,0});
    if(c.style==RopeDeck) {
        // Plank slats hung between the two abutments, a rope net and hand line at each side, and
        // a pair of stout anchor posts (one at each rail) on dry-stone footings at both ends.
        // 2.2.17b: nothing stands under the span between its footings (no towers, no carrying rope
        // under the planks) and nothing crosses over the way (no anchor frame or tower beams, which
        // caught the camera and, on a slanting road, stopped part way across).
        const Rgb slat=rgb(150+sh,116+sh,78+sh),worn=rgb(118+sh,90+sh,60+sh);
        const Rgb rope=rgb(176+sh,150+sh,104+sh),net=rgb(150+sh,124+sh,86+sh);
        const Rgb post=rgb(88,64,42),footing=rgb(126+sh,118+sh,104+sh);
        if(toEnd<=2)
            for(int z=c.bed+1;z<deck;++z) put(z,Fabric,footing);
        put(deck,Deckway,s%3==2?worn:slat);
        if(c.rail) {
            if(toEnd<=1) {
                for(int z=deck+1;z<=deck+3;++z) put(z,Fabric,post);
            } else {
                // A knotted net (two tones) holds the hand line up all the way along.
                put(deck+1,Fabric,s%2==0?net:rgb(128+sh,104+sh,72+sh));
                put(deck+2,Fabric,rope);
            }
        }
        return deck;
    }
    if(c.style==TrestleDeck) {
        // A plank deck on stringers, bents of posts down to the bed every ~12 blocks, timber
        // cribs on stone at the abutments, and a railing on both sides.
        const Rgb beam=rgb(100,76,54),post=rgb(86,64,44),crib=rgb(112+sh,104+sh,92+sh);
        double bay=12;
        const double fromBent=support(L,s,12.,bay);
        const bool bent=fromBent<1.;
        if(toEnd<=2) {
            for(int z=c.bed+1;z<deck;++z) put(z,Fabric,z<deck-1?crib:beam);
        } else {
            if(deck-1>c.surface) put(deck-1,Fabric,beam);
            if(bent && deck-2>c.surface) put(deck-2,Fabric,beam);
            if(bent && (c.rail || c.inner))
                for(int z=c.bed+1;z<deck-1;++z) put(z,Fabric,post);
            // 2.2.17: knee braces from each bent's rail posts up to the stringer, a block and two
            // out (the first rests against the post, the second under the stringer).
            const int knee=int(std::lround(fromBent));
            if(c.rail && !bent && (knee==1 || knee==2) && deck-4>c.surface && deck-4>c.bed)
                put(deck-1-(3-knee),Fabric,beam);
        }
        put(deck,Deckway,rgb(142+c.plankTone*4,111+c.plankTone*2,76));
        if(c.rail) {
            put(deck+1,Fabric,beam);
            if(s%4==0 || bent || toEnd<=1) put(deck+2,Fabric,post);
            // Newel posts mark where the span meets the bank.
            if(toEnd==0) put(deck+3,Fabric,post);
        }
        return deck;
    }
    // Dressed stone: arches between piers every ~28 blocks; every pier and both abutments
    // reach the ground; a capped parapet on both sides.
    const Rgb ashlar=rgb(146+sh,141+sh,131+sh),cap=rgb(171+sh,167+sh,155+sh);
    double bay=28;
    const double e=toEnd<=2?0.:support(L,s,28.,bay);
    const double half=(std::max)(3.,bay*.5);
    int under=deck-c.bed;                                            // a pier stands on the ground
    if(e>1.5) {
        // The arch rises to midspan; it springs no lower than the water, so a river runs on
        // through every bay, and at most 19 blocks below the deck over a dry valley.
        const int rise=(std::max)(1,(std::min)(19,deck-c.surface-1));
        const double k=half-e; under=1+int(k*k*(rise-1)/(half*half));
    }
    for(int z=(std::max)(c.bed+1,deck-under);z<deck;++z) put(z,Fabric,ashlar);
    put(deck,Deckway,c.rail?cap:rgb(152+sh,146+sh,134+sh));
    if(c.rail) put(deck+1,Fabric,cap);
    return deck;
}
}

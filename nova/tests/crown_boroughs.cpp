// Standalone terrain check. Occupants, furniture, player movement and timing are checked in game.
#include "cube/WollayCrown.h"
#if __has_include("cube/ScarMouth.h")
#include "cube/ScarMouth.h"
#endif
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <queue>
#include <vector>

using namespace cube::wollay;

#if __has_include("cube/SpireCourt.inl")
static void walkFreightLane(const CrownPlan &crown)
{
    using M=CrownStone;
    auto voxel=[&](int u,int v,int height) {
        auto q=crownWorld(crown,u,v);
        return crownVoxel(crownColumn(crown,q.u,q.v),height);
    };
    // Real R53 closed-save pair at (+37.50,+21.50) and (+37.85,+21.50).
    // Include the neighboring column touched by a body and the whole old roof.
    for(int u=36;u<=38;++u)for(int v=20;v<=22;++v)
        for(int h=1;h<=18;++h)assert(voxel(u,v,h)==M::Air);
    // Walk the same street through the north and south arches on both sides.
    for(int side:{-1,1})for(int end:{-1,1})for(int s=8;s<=67;++s) {
        for(int d=-2;d<=2;++d) {
            const int u=side*36+d,v=end*s;
            for(int h=1;h<=5;++h)assert(voxel(u,v,h)==M::Air);
            assert(scar_mouth::column(u,v,{u,v}).depth==0);
        }
    }
    for(int v:{-8,8})for(int u=-38;u<=38;++u) {
        assert(scar_mouth::column(u,v,{u,v}).depth==0);
        for(int h=1;h<=4;++h)assert(voxel(u,v,h)==M::Air);
    }
    // No road through a workstation. Every inherited shop has a front door,
    // and every exchange station still has working headroom.
    for(int i=0;i<8;++i) {
        auto home=houseAt(i);
        int inward=home.v<0?1:-1;
        for(int j=0;j<=11;++j)for(int h=1;h<=4;++h)
            assert(voxel(home.u,home.v+j*inward,h)==M::Air);
    }
    for(int u:{-50,-40})for(int v:{23,29})
        for(int h=1;h<=4;++h)assert(voxel(u,v,h)==M::Air);
}
#endif

#if __has_include("cube/ScarMouth.h")
static void walkSinkingStreet(const CrownPlan &crown)
{
    namespace fracture=cube::wollay::scar_mouth;
    using Surface=fracture::Surface;
    constexpr int radius=fracture::Radius,width=2*radius+1;
    std::array<int,7> material{};
    std::vector<int> height(width*width,-1000);
    const auto cell=[=](int u,int v){return (v+radius)*width+u+radius;};
    for(int v=-radius;v<=radius;++v)for(int u=-radius;u<=radius;++u){
        auto q=crownWorld(crown,u,v);
        const auto cut=fracture::column(q.u-crown.cx,q.v-crown.cy,{u,v});
        ++material[int(cut.surface)];
        assert(cut.depth>=0 && cut.depth<=3);
        if(magnitude(u)<=14 && magnitude(v)<=7)assert(cut.surface==Surface::Street);
        if(magnitude(u)<=5 || magnitude(v)<=5 || magnitude(magnitude(v)-8)<=1 ||
           magnitude(magnitude(v)-14)<=1 || (magnitude(magnitude(u)-22)<=1 && magnitude(v)<=28))
            assert(cut.depth==0);
        for(int i=0;i<8;++i){
            auto home=houseAt(i);
            if(magnitude(u-home.u)<=8 && magnitude(v-home.v)<=8)
                assert(cut.surface==Surface::Street);
        }
        auto ground=crownColumn(crown,q.u,q.v);
        if(crownVoxel(ground,1)!=CrownStone::Air || crownVoxel(ground,2)!=CrownStone::Air)continue;
        const int oldSteps=magnitude(u)<=14 && magnitude(v)<=7?
            nearer(7-magnitude(v),14-magnitude(u)):0;
        height[cell(u,v)]=crownGrade(crown,q.u,q.v)-oldSteps-cut.depth;
    }
    for(int i=1;i<7;++i)assert(material[i]>0);
    std::queue<int> toWalk;
    std::vector<unsigned char> seen(width*width);
    const int begin=cell(0,0);
    seen[begin]=1;toWalk.push(begin);
    while(!toWalk.empty()){
        const int from=toWalk.front();toWalk.pop();
        for(int step:{-1,1,-width,width}){
            if((step==-1 && from%width==0) || (step==1 && from%width==width-1))continue;
            int next=from+step;
            if(next<0 || next>=int(height.size()) || seen[next] || height[next]==-1000 ||
               magnitude(height[next]-height[from])>1)continue;
            seen[next]=1;toWalk.push(next);
        }
    }
    assert(seen[cell(11,0)] && seen[cell(0,radius)] && seen[cell(0,-radius)] &&
           seen[cell(radius,0)] && seen[cell(-radius,0)]);
    int open=0;
    for(int v=-radius;v<=radius;++v)for(int u=-radius;u<=radius;++u){
        auto q=crownWorld(crown,u,v);
        auto cut=fracture::column(q.u-crown.cx,q.v-crown.cy,{u,v});
        if(cut.depth>0) {assert(seen[cell(u,v)]);++open;}
    }
    std::printf("Street fracture: %d walkable cut columns, %d low shelves, %d old slate edges, %d boards, %d bronze, %d pins.\n",
        open,material[int(Surface::Bed)],material[int(Surface::Schist)],material[int(Surface::Timber)],
        material[int(Surface::Bronze)],material[int(Surface::Bolt)]);
}
#endif
#if __has_include("cube/CrownGatehouse.h")
namespace gates=cube::crownentry;
static gates::Lane occupiedLane(int rank)
{
    gates::Traffic body;
    gates::observe(body,0.f,0.f,1.8f,rank);
    gates::Lane lane;
    for(int t=0;t<2*gates::Lift;++t) {
        gates::advance(lane,body);
        assert(!lane.raise[gates::Street] || !lane.raise[gates::City]);
    }
    return lane;
}

static CrownStone slat(int lateral,int z,int lift)
{
    switch(gates::sheet(lateral,z,lift)) {
    case gates::Iron:return CrownStone::Slate;
    case gates::Brass:return CrownStone::Brass;
    case gates::Rail:return CrownStone::Timber;
    default:return CrownStone::Air;
    }
}

// The central cell of a qualified traveler's inner wicket can be crossed after
// entering on the open street grille. Every other voxel stays in its native state.
static bool travelVoxel(const CrownColumn &column,int z,const gates::Lane &afterEntry)
{
    if(column.borough==4 && column.outerWall==gates::Rear &&
       gates::lateral(column.du,column.dv,gates::edge(column.du,column.dv))==0)
        return slat(0,z,afterEntry.raise[gates::City])==CrownStone::Air;
    return crownVoxel(column,z)==CrownStone::Air;
}
#endif
int main()
{
#ifdef NOVA_SIGNED_SURVEY_COORDINATES
    static_assert(cube::worldBlockCoordinate(0)==8388608, "World map and Crown use the interior midpoint");
    for (int block : {0,1,StarterX,StarterY,WorldMidpoint-1,WorldMidpoint,WorldMidpoint+1,cube::BlocksPerWorld-1})
        assert(cube::worldBlockCoordinate(cube::surveyCoordinate(block))==block);
    assert(cube::surveyCoordinate(StarterX)<0 && cube::surveyCoordinate(StarterY)>0);
#endif
    constexpr int pad=CrownWallRadius+6,width=2*pad+1;
    auto cell=[=](int u,int v){return (v+pad)*width+u+pad;};
    for (int worldSeed:{2015,2017,48136,763429}) {
        const int generationSeed=((214013u*unsigned(worldSeed)+2531011u)>>16)&32767;
        const auto p=crownPlan(generationSeed,true);
        #if __has_include("cube/ScarMouth.h")
        walkSinkingStreet(p);
#if __has_include("cube/SpireCourt.inl")
        walkFreightLane(p);
#endif
        #endif
        assert(p.cx==WorldMidpoint && p.cy==WorldMidpoint);
        // A pathfinder could previously bypass the tower planted in the
        // middle of the avenue. Walk the same central cart lanes on every side.
#if __has_include("cube/CrownGatehouse.h")
        const auto afterEntry=occupiedLane(gates::Rank),novice=occupiedLane(gates::Rank-1);
        const gates::Lane beforeEntry;
        assert(beforeEntry.raise[gates::Street]==gates::Lift && beforeEntry.raise[gates::City]==0);
        assert(afterEntry.raise[gates::Street]==0 && afterEntry.raise[gates::City]==gates::Lift);
        assert(novice.raise[gates::Street]==gates::Lift && novice.raise[gates::City]==0);
#endif
        for (int direction : {-1,1}) for (bool eastWest : {false,true}) {
#if __has_include("cube/CrownGatehouse.h")
            constexpr int testedWidth=8; // Test both sides of the permanent divider.
#else
            constexpr int testedWidth=5;
#endif
            for (int lane=-testedWidth;lane<=testedWidth;++lane) for (int depth=-4;depth<=4;++depth) {
                const int wall=direction*(CrownWallRadius+depth);
                auto at=crownWorld(p,eastWest?wall:lane,eastWest?lane:wall);
                auto column=crownColumn(p,at.u,at.v);
                for (int z=1;z<=8;++z) {
                    CrownStone expected=CrownStone::Air;
#if __has_include("cube/CrownGatehouse.h")
                    if(lane==gates::Divider && depth>=gates::Rear && depth<=gates::Front) {
                        expected=z==1?CrownStone::Slate:z==8?CrownStone::Brass:CrownStone::Limestone;
                    } else if(depth==gates::Rear || depth==gates::Front) {
                        const int curtain=depth==gates::Front?gates::Street:gates::City;
                        expected=slat(lane,z,beforeEntry.raise[curtain]);
                    }
#endif
                    assert(crownVoxel(column,z)==expected);
                }
            }
        }
        std::vector<unsigned char> ground(width*width),visited(width*width);
        unsigned bridges=0,water=0;
        for(int y=-pad;y<=pad;++y) for(int x=-pad;x<=pad;++x) {
            auto at=crownWorld(p,x,y);
            auto c=crownColumn(p,at.u,at.v);
            bool dry=!c.canal || c.bridge;
            bridges+=c.bridge; water+=!dry;
#if __has_include("cube/CrownGatehouse.h")
            ground[cell(x,y)]=dry && travelVoxel(c,1,afterEntry) && travelVoxel(c,2,afterEntry) &&
                travelVoxel(c,3,afterEntry);
#else
            ground[cell(x,y)]=dry && crownVoxel(c,1)==CrownStone::Air &&
                crownVoxel(c,2)==CrownStone::Air && crownVoxel(c,3)==CrownStone::Air;
#endif
        }
        std::queue<int> frontier;
        auto enqueue=[&](int k){if (ground[k] && !visited[k]) {visited[k]=1;frontier.push(k);}};
        enqueue(cell(-CrownWallRadius-3,0));
        while(!frontier.empty()){
            int k=frontier.front();frontier.pop();
            if(k%width>0)enqueue(k-1);
            if(k%width+1<width)enqueue(k+1);
            if(k>=width)enqueue(k-width);
            if(k<int(ground.size())-width)enqueue(k+width);
        }
        auto reached=[&](int x,int y){return visited[cell(x,y)]!=0;};
        assert(reached(0,0) && reached(CrownWallRadius+3,0) &&
               reached(0,CrownWallRadius+3) && reached(0,-CrownWallRadius-3));
        std::array<int,4> counts{};
        for(int j=-6;j<=5;++j) for(int i=-6;i<=5;++i){
            auto lot=royalLot(p,i,j);
            if (largest(magnitude(lot.x),magnitude(lot.y))<90 ||
                lot.garden || magnitude(lot.y-canalBank(lot.x))<31) continue;
            assert(reached(lot.x,lot.y) && reached(lot.x,lot.y+(lot.depth+3)*lot.front));
            ++counts[lot.borough];
        }
        assert(bridges>0 && water>8000 && *std::min_element(counts.begin(),counts.end())>=16);
        std::printf("seed %d | connected workshop fronts %d/%d/%d/%d | canal %u | bridge deck %u\n",
            worldSeed,counts[0],counts[1],counts[2],counts[3],water,bridges);
    }
}

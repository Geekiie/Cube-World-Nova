#include "TravelWays.cpp"
#include <memory>
#include <cstdlib>
#include <cstdio>
using namespace cube;
namespace ways=cube::travelways;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main(){
    auto a=std::make_unique<World>(nullptr,false),b=std::make_unique<World>(nullptr,false);
    auto &w=*a;auto *z=new Zone;z->m_position={0,0};w.m_regions[0][0]=new Region;w.m_regions[0][0]->m_zones[0][0]=z;
    ways::book(w).sites[1].kind=ways::Moon;ways::book(*b).sites[1].kind=ways::Mist;
    check(ways::book(w).sites[1].kind==ways::Moon && ways::book(*b).sites[1].kind==ways::Mist,"two independent worlds");
    const Block rock({119,106,92},BlockRock),air({0,0,0},BlockAir);
    ways::Site s;s.kind=ways::Moon;s.cx=69;s.cy=62;s.cz=17;ServerUpdates out;
    for(int x=63;x<73;++x)for(int h=17;h<=21;++h){
        w.setBlock(x,62,h,rock,z);
        check(ways::piece(w,s.way,x,62,h,{0,0,0},BlockAir),"actual solid cut");
    }
    for(const auto &p:s.way)check(ways::lay(w,p,false,out),"opened passage");
    s.laid=s.way.size();
    Creature walker(23);walker.m_entityData.hp=30;walker.m_entityData.appearance.size={1,1,2};
    walker.m_entityData.position={68,62,19};check(ways::standingOn(w,s,{&walker}),"inside chamber");
    walker.m_entityData.position={63,62,18};check(ways::standingOn(w,s,{&walker}),"in doorway");
    walker.m_entityData.position={69,62,45};check(!ways::standingOn(w,s,{&walker}),"same cliff but above the roof");
    walker.m_entityData.position={69,62,8};check(!ways::standingOn(w,s,{&walker}),"below chamber");
    walker.m_entityData.position={69,66,19};check(!ways::standingOn(w,s,{&walker}),"adjoining tunnel");
    const auto &p=s.way.front();Zone::CubeChange cut{};cut.position={p.x,p.y,p.z};cut.day=-1;cut.block=air;z->recordBlock(cut);
    const auto packets=out.blocks.size();ways::unlay(w,p,out);check(out.blocks.size()==packets && w.getBlock(p.x,p.y,p.z,z).blockType()==BlockAir,"player's permanent matching cut");
    const auto &second=s.way[1];Block flagged=air;flagged.type|=1<<BlockFlagInterior;w.setBlock(second.x,second.y,second.z,flagged,z);
    ways::unlay(w,second,out);check(w.getBlock(second.x,second.y,second.z,z).type==flagged.type,"identical color, different player flags");
    const auto &third=s.way[2];ways::unlay(w,third,out);check(ways::same(w.getBlock(third.x,third.y,third.z,z),rock),"untouched chamber closes to original rock");
    ways::Piece away=p;away.x=670;check(!ways::lay(w,away,false,out),"unstreamed cell has no packet");
    w.m_hiddenWays.reset();check(ways::book(w).sites.empty() && ways::book(*b).sites.size()==1,"new world leaves other live world alone");
    std::puts("PASS: independent worlds, chamber and threshold, mountaintop, adjoining tunnel, untouched rock, identical saved excavation, flagged edits and unloaded cells.");
}

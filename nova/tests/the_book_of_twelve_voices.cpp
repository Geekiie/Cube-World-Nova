#include "cube/SpiritFolio.h"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool v,const char *why){if(!v){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);check(w->m_database.open("voices.db"),"open");
    Creature fern(50),alix(51);fern.m_legacySeal[0]=8;alix.m_legacySeal[0]=9;
    ServerUpdates out;for(int who=0;who<spirits::Count;++who){
        fern.m_entityData.position={100+who*2048,62,45};w->m_day=5+who;
        spirit_folio::hear(*w,fern,who,false,out);const auto &page=out.scarPassages.back();
        check(page.layer==who && !page.deepest && page.depth==5+who && spirit_folio::addressed(*w,fern,page) &&
          !spirit_folio::addressed(*w,alix,page) && bool(page.move)==(who==11),"first words go to their bearer");
        spirit_folio::hear(*w,fern,who,false,out);check(out.scarPassages.size()==size_t(who+1),"repeat words quiet");
    }
    w->m_day=50;fern.m_entityData.position={43500,63,130};
    for(int who=0;who<spirits::Count;++who)spirit_folio::hear(*w,fern,who,true,out);
    check(out.scarPassages.size()==24 && out.scarPassages.back().move==1 && out.scarPassages.back().deepest==1,"full choir");
    w->m_database.close();check(w->m_database.open("voices.db"),"cold");out.scarPassages.clear();spirit_folio::restore(*w,fern,out);
    check(out.scarPassages.size()==24 && int(out.scarPassages.front().position[0])==100 && out.scarPassages.front().depth==5 &&
        out.scarPassages.back().depth==50,"original sites and days restored");
    spirit_folio::restore(*w,fern,out);check(out.scarPassages.size()==24,"same restored realm stays quiet");
    w->m_day=60;alix.m_entityData.position={55,68,19};spirit_folio::hear(*w,alix,2,true,out);
    check(out.scarPassages.size()==26 && out.scarPassages.back().archiveDone==(1<<2),"inherited unfolded weapon on actual first hearing");
    std::puts("PASS: twelve voices, both choirs, first dates and actual coordinates, independent bearer, cold restore, repeated whispers, inherited weapon.");
}

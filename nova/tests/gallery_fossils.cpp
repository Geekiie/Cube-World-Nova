#include "cube/GalleryFossils.h"
#include <set>
#include <string>
#include <cstdio>
#include <cstdlib>
using namespace cube;
namespace f=cube::gallery_fossils;
using Vec=plasma::Vector<3,float>;
static void check(bool v,const char *s){if(!v){puts(s);_Exit(27);}}
int main(){
 const unsigned char rock=BlockRock|(1<<BlockFlagInterior);
 std::set<std::string> outlines;
 for(int k=0;k<f::Count;++k){
  std::string plate;for(int v=-6;v<=6;++v)for(int u=-6;u<=6;++u)plate+=f::impression(k,u,v);
  outlines.insert(plate);
  bool shut=false,single=false,tinted=false;int wall=8;
  auto sample=[&](int x,int y,int z){
   if(shut&&y==3)return Block({100,100,100},rock);
   if(y!=wall)return Block({0,0,0},BlockAir);
   char symbol=f::impression(k,x,z);if(single)symbol=(x==0&&z==0)?'X':' ';
   if(symbol!='X'&&symbol!='o')return Block({100,100,100},rock);
   const auto &p=f::mineral[k][symbol=='X'?0:1];
   plasma::Vector<3,unsigned char> c(p[0],p[1],p[2]);
   if(tinted){int v=(3*p[0]+6*p[1]+p[2])/10;int tone[]={255,244,224};for(int i=0;i<3;i++)c[i]=(13*p[i]+3*(std::min)(255,v*tone[i]/200))/16;}
   return Block(c,rock);
  };
  auto see=[&](Vec aim){return f::rubbing(.5f,.5f,.5f,aim,sample);};
  check(see({0,1,0})==k,"visible engraving");check(see({0,-1,0})==-1,"turned away");
  shut=true;check(see({0,1,0})==-1,"behind rock");shut=false;wall=14;check(see({0,1,0})==-1,"beyond reach");
  wall=8;single=true;check(see({0,1,0})==-1,"single colored fleck");single=false;
  if(k==f::Shell){tinted=true;check(see({0,1,0})==k,"old toned amber spiral");}
 }
 check(outlines.size()==3,"distinct reliefs");puts("PASS three mineral specimens, first exposed face, distance, view direction, single flecks, and older toned shells.");
}
#pragma once
namespace cube::workshop {
enum Sound {Cooper=0x5b70,Iron,Linen};
inline bool voice(int id){return id>=Cooper && id<=Linen;}
}

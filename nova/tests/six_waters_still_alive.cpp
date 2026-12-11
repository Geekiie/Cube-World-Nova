#include "cube/WollayAngling.h"
#include <cstdio>
#include <cstdlib>
using namespace cube::angling;
int main(){
    unsigned marks=0;int waters=0;
    for(int kind=0;kind<SchoolCount;++kind) {
        const auto bit=releaseMark(caughtSpecies(catchId(kind)));
        if(kind==Sky){if(bit)return 1;continue;}
        if(!bit || (bit&(bit-1)) || (marks&bit))return 2;
        marks|=bit;++waters;
    }
    if(waters!=6 || marks!=63 || releaseMark(-1) || releaseMark(SchoolCount))return 3;
    std::puts("PASS: one distinct release stamp for each of the six rod species, and none for the glider net or invalid fish.");
}

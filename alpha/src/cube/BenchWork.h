#pragma once
#include "cube/ForgeReview.h"

namespace cube::smithy {
struct Plan {
    forge_review::Quote order;
    int needed=0;
    Item example;
    bool ready=false;
};
std::vector<Plan> plans(GameController &,const Item &);
bool applyPlan(GameController &,Item &,const forge_review::Quote &,const Item &);
}

#pragma once

namespace cube { namespace archivecourt {
// Archive rooms occupy different zones. The organ and the bell foundry each
// use their own mechanism in this slot; the zone layout stays stable.
struct Apparatus {
    int first=-1,phase=0,station=-1,age=0,quiet=800;
};
} }

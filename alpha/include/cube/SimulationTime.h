#pragma once

namespace cube {
constexpr int NormalWorldClockRate=24; // One world day per real hour of ordinary travel.
// During a storage or graphics stall there are no fresh input samples. A single
// resumed frame may advance ten normal physics steps. Elapsed wall time remains
// available to diagnostics and sockets.
constexpr unsigned simulationInterval(unsigned elapsed) {
    return elapsed<200u ? elapsed : 200u;
}
}

#include "view_handoff.hpp"
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main() {
    using namespace epic::view;
    Key key{77, 1, 0, 3, 21};
    Prediction prediction{key, 12};
    Handoff predicted;
    for (int tick=12; tick<=17; ++tick) {
        auto attack = prediction.active(key, tick, true);
        assert(attack == (tick<16));
        assert(predicted.owns(key,tick,true,{.attack=attack}) == (tick<17));
    }
    prediction={key, 12};
    assert(!prediction.active(key,11,true));
    assert(!prediction.active(key,12,true));
    prediction={key, 12};
    assert(!prediction.active(key,13,false));
    assert(!prediction.active(key,14,true));
    for (auto action : {Activity{.attack=true}, Activity{.skill=true}, Activity{.guard=true},
                        Activity{.reaction=true}, Activity{.stance=true}}) {
        Handoff h;
        assert(!h.owns(key, 100, true, {}));
        assert(h.owns(key, 101, true, action));
        assert(h.owns(key, 101, true, {}));
        assert(h.owns(key, 102, true, {}));
        assert(!h.owns(key, 103, true, {}));
        assert(h.owns(key, 104, true, action));
        assert(h.owns(key, 105, true, action));
        assert(h.owns(key, 106, true, {}));
        assert(!h.owns(key, 107, true, {}));
        assert(h.owns(key, 109, true, action));
        assert(!h.owns(key, 110, false, action));
        assert(!h.owns(key, 110, true, {}));
        assert(h.owns(key, 111, true, action, 0));
        assert(!h.owns(key, 111, true, {}, 0));
        assert(h.owns(key, 112, true, action));
        assert(!h.owns(key, 111, true, {}));
    }
    for (auto other : {Key{78,1,0,3,21}, Key{77,2,0,3,21}, Key{77,1,1,3,21},
                       Key{77,1,0,2,21}, Key{77,1,0,3,20}}) {
        Handoff h;
        assert(h.owns(key, 30, true, {.attack=true}));
        assert(!h.owns(other, 31, true, {}));
        prediction={key,30};
        assert(!prediction.active(other,31,true));
        assert(!prediction.active(key,32,true));
    }
    std::puts("PASS handoff including four prediction ticks, five activity types and five identity changes");
}

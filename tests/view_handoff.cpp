#include "view_handoff.hpp"
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main() {
    using namespace epic::view;
    for (auto tier : {"wooden","stone","iron","golden","diamond","netherite"}) {
        for (auto type : {"greatsword","longsword","tachi","dagger","spear"}) {
            auto item = std::string("epicfight:") + tier + "_" + type;
            assert(supportedItem(item));
            assert(supportedItem(item,true) == item.ends_with("_dagger"));
        }
    }
    assert(supportedItem("epicfight:bokken") && supportedItem("epicfight:uchigatana"));
    for (auto unknown : {"epicfight:glove","epicfight:unknown","epicfight:copper_dagger","epicfight:iron_sword"})
        assert(!supportedItem(unknown) && !supportedItem(unknown,true));
    epic::innate::Battojutsu katana;
    epic::innate::Liechtenauer stance;
    auto pose = [&](std::string_view id, bool preserve=true, bool mounted=false, std::string_view off="") {
        return nativePose(id,off,mounted,preserve,katana,stance);
    };
    constexpr auto blade = "epicfight:uchigatana", sword = "epicfight:diamond_longsword";
    for (int i=1; i<100; ++i) {
        assert(!katana.tick(false,false));
        assert(!pose(blade).holding);
    }
    assert(katana.tick(false,false));
    for (int i=0; i<10; ++i) {
        auto entering=pose(blade,false);
        assert(entering.entering && !entering.holding);
        assert(pose(blade).holding && !pose(blade,true,true).holding);
        assert(!pose(sword).holding && !pose(sword).entering);
        katana.tick(false,false);
    }
    assert(!pose(blade).entering && pose(blade).holding && !pose(blade,false).holding);
    katana.tick(true,false);
    assert(!pose(blade).holding && !pose(blade).entering);
    assert(stance.trigger(true));
    assert(pose(sword).holding && pose(sword).entering && pose(sword,false).entering);
    assert(!pose(sword,true,true).holding && !pose(sword,true,false,"minecraft:shield").holding);
    for (int i=0; i<6; ++i) stance.tick();
    assert(!pose(sword).entering && pose(sword).holding && !pose(sword,false).holding);
    assert(!pose("epicfight:diamond_greatsword").holding && !pose("minecraft:iron_sword").holding);
    stance.cancel();
    assert(!pose(sword).holding);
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
                       Key{77,1,0,2,21}, Key{77,1,0,3,20}, Key{77,1,0,3,21,35}}) {
        Handoff h;
        assert(h.owns(key, 30, true, {.attack=true}));
        assert(!h.owns(other, 31, true, {}));
        prediction={key,30};
        assert(!prediction.active(other,31,true));
        assert(!prediction.active(key,32,true));
    }
    std::puts("PASS handoff including 32 Epic weapons, native stance transitions and both hand identities");
}

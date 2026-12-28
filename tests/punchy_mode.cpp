#include "punchy_mode.hpp"
#include <cassert>
#include <cstdio>

using namespace epic::mode;
int main() {
    {
        Perspective camera;
        assert(camera.update(0, false) == 0 && !camera.changed);
        assert(camera.update(0, true) == 1 && camera.changed);
        for (int i=0; i<140; ++i) assert(camera.update(1, true) == 1);
        assert(camera.update(1, false) == 0 && !camera.changed);
        for (int existing : {1,2}) {
            assert(camera.update(existing, true) == existing && !camera.changed);
            assert(camera.update(existing, false) == existing);
        }
        assert(camera.update(0, true) == 1);
        camera.observe(2); // manual cycle between player ticks
        assert(camera.update(1, true) == 1 && !camera.changed);
        assert(camera.update(1, false) == 1);
        assert(camera.update(0, true) == 1);
        assert(camera.update(0, true) == 0); // first-person override
        assert(camera.update(0, true) == 0 && camera.update(0, false) == 0);
        assert(camera.update(0, true) == 1 && camera.changed);
        assert(camera.update(1, false) == 0 && !camera.active);
        assert(camera.update(1, false) == 1); // release at most once
        for (unsigned flags=0;flags<32;++flags)
            assert(Perspective::claimed(flags)==bool((flags&2u)||flags>=16));
        assert(camera.update(0, true, true) == 0);
        assert(camera.update(0, true, false) == 0);
        assert(camera.update(0, false) == 0);
        assert(camera.update(0, true) == 1);
        assert(camera.update(1, true, true) == 1 && !camera.changed);
        assert(camera.update(1, false) == 1);
    }
    Options cfg;
    assert(cfg.seconds == 7 && cfg.releaseTicks == 2 && !cfg.enterAtBlock);
    assert(!cfg.pinManualMode && cfg.combatMiningAxesPickaxesOnly && cfg.firstPersonBridge && cfg.preserveNativeStances);
    for (auto id : {"", "minecraft:air", "minecraft:shield", "minecraft:bow", "minecraft:crossbow",
                    "minecraft:iron_hoe", "minecraft:iron_shovel", "custom:iron_axe", "minecraft:stone"}) {
        assert(!weapon(id) && !miningTool(id));
    }
    for (auto id : {"minecraft:mace", "minecraft:trident", "minecraft:iron_sword", "epicfight:iron_spear",
                    "epicfight:glove", "epicfight:uchigatana", "epicfight:bokken"}) {
        assert(weapon(id) && !miningTool(id));
    }
    for (auto tier : {"wooden", "stone", "copper", "iron", "golden", "diamond", "netherite"}) {
        auto base = std::string("minecraft:") + tier;
        assert(weapon(base+"_axe") && miningTool(base+"_axe"));
        assert(!weapon(base+"_pickaxe") && miningTool(base+"_pickaxe"));
        assert(!weapon(base+"_hoe") && !miningTool(base+"_hoe"));
        assert(!weapon(base+"_shovel") && !miningTool(base+"_shovel"));
    }
    assert(miningTool("custom:hatchet", {.axe=true}));
    assert(miningTool("custom:drill", {.pickaxe=true}));
    assert(weapon("minecraft:iron_pickaxe", {.sword=true}));
    assert(!weapon("minecraft:iron_sword", {.hoe=true}));
    assert(!weapon("custom:fake", {.sword=true}));
    Session session;
    auto run = [&](int tick, Input input) {
        session.bind(1, 0, tick, input.battle);
        return session.update(cfg, input);
    };
    assert(run(1, {.battle=true}) == Decision::Build);
    assert(run(2, {.attack=true}) == Decision::Keep);
    assert(run(3, {.weapon=true, .attack=true, .blockTarget=true}) == Decision::Keep);
    assert(run(4, {.weapon=true, .attack=true}) == Decision::Combat);
    assert(run(5, {.battle=true, .weapon=true, .busy=true}) == Decision::Keep);
    assert(run(144, {.battle=true, .weapon=true}) == Decision::Keep);
    for (int i=0; i<400; ++i) assert(run(144, {.battle=true, .weapon=true}) == Decision::Keep);
    assert(run(145, {.battle=true, .weapon=true}) == Decision::Build);
    assert(run(146, {.incoming=true}) == Decision::Combat);
    assert(run(147, {.battle=true, .incoming=true}) == Decision::Keep);
    assert(run(286, {.battle=true}) == Decision::Keep);
    assert(run(287, {.battle=true}) == Decision::Build);
    assert(run(288, {.action=true}) == Decision::Combat);
    assert(run(300, {.battle=true, .weapon=true}) == Decision::Keep);
    assert(run(427, {.battle=true}) == Decision::Keep);
    assert(run(566, {.battle=true}) == Decision::Keep);
    assert(run(567, {.battle=true}) == Decision::Build);
    cfg.exitOnTimeout=false;
    assert(run(600, {.weapon=true, .attack=true}) == Decision::Combat);
    assert(run(1200, {.battle=true, .weapon=true}) == Decision::Keep);
    assert(run(1201, {.battle=true}) == Decision::Keep);
    assert(run(1341, {.battle=true}) == Decision::Build);
    cfg.exitOnTimeout=true;
    cfg.seconds=0;
    assert(run(1600, {.battle=true}) == Decision::Keep);
    cfg.seconds=7;
    cfg.enterAtBlock=true;
    assert(run(1601, {.weapon=true, .attack=true, .blockTarget=true}) == Decision::Combat);
    cfg.enterOnAttack=cfg.enterOnHit=cfg.enterOnAction=false;
    assert(run(1602, {.weapon=true, .attack=true, .incoming=true, .action=true}) == Decision::Keep);
    cfg={};
    session.chooseManual(true,false);
    assert(run(1603, {.weapon=true, .attack=true, .incoming=true, .action=true}) == Decision::Keep);
    assert(run(1900, {.battle=true}) == Decision::Keep);
    session.bind(1, 1, 1901, true);
    assert(!session.manual);
    assert(run(2000, {.incoming=true}) == Decision::Combat);
    assert(run(20, {.battle=true}) == Decision::Build);
    session.chooseManual(cfg.pinManualMode,false);
    assert(run(20, {.weapon=true, .attack=true}) == Decision::Keep);
    assert(run(21, {.weapon=true, .attack=true}) == Decision::Combat);
    session.chooseManual(false,true);
    assert(run(160, {.battle=true}) == Decision::Keep);
    assert(run(161, {.battle=true}) == Decision::Build);
    // Rejoining the same dimension can reuse both runtime ID and tick count.
    assert(session.bind(1,0,161,true,12));
    session.chooseManual(true,true);
    session.blocking=true;
    assert(!session.bind(1,0,161,true,12));
    assert(session.bind(1,0,161,true,13));
    assert(!session.manual && !session.blocking && !session.initialized);
    assert(session.update(cfg, {.battle=true}) == Decision::Build);
    cfg.enabled=false;
    assert(run(21, {.incoming=true}) == Decision::Keep);
    std::puts("PASS mode defaults, melee eligibility, mining tools, manual overrides, pause, seek, world and timeout policies");
}

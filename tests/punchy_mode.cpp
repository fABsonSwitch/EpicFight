#include "punchy_mode.hpp"
#include <cassert>
#include <cstdio>

using namespace epic::mode;
int main() {
    Options cfg;
    assert(cfg.seconds == 7 && cfg.releaseTicks == 2 && !cfg.enterAtBlock);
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
    session.manual=true;
    assert(run(1603, {.weapon=true, .attack=true, .incoming=true, .action=true}) == Decision::Keep);
    assert(run(1900, {.battle=true}) == Decision::Keep);
    session.bind(1, 1, 1901, true);
    assert(!session.manual);
    assert(run(2000, {.incoming=true}) == Decision::Combat);
    assert(run(20, {.battle=true}) == Decision::Build);
    cfg.enabled=false;
    assert(run(21, {.incoming=true}) == Decision::Keep);
    std::puts("PASS mode defaults, action triggers, manual priority, pause, seek, world and timeout policies");
}

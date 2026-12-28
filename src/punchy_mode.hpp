#pragma once

#include <cstdint>

namespace epic::mode {
struct Options {
    bool enabled{true}, startInBuild{true}, enterOnAttack{true}, enterOnHit{true}, enterOnAction{true};
    bool enterAtBlock{}, exitOnTimeout{true}, switchGrace{true};
    int seconds{7}, releaseTicks{2};
};
struct Input {
    bool battle{}, weapon{}, attack{}, blockTarget{}, incoming{}, action{}, busy{};
};
enum class Decision { Keep, Build, Combat };

// One session per local world. A manual mode toggle stays in effect for
// this session. Time is measured only in simulation ticks.
struct Session {
    std::uint64_t actor{};
    int dimension{}, lastTick{-1}, lastActivity{};
    bool manual{}, initialized{}, previousWeapon{}, switchPending{}, initialBattle{};
    void bind(std::uint64_t next, int dim, int tick, bool battle) {
        if (next != actor || dim != dimension || tick < lastTick) {
            *this = {};
            actor = next;
            dimension = dim;
            initialBattle = battle;
            lastActivity = tick;
        }
        lastTick = tick;
    }
    Decision update(Options const& options, Input f) {
        if (!options.enabled || !actor || manual) return Decision::Keep;
        auto first = !initialized;
        initialized = true;
        if (!f.battle || f.weapon || !options.switchGrace) switchPending = false;
        bool switched = f.battle && previousWeapon && !f.weapon && options.switchGrace;
        previousWeapon = f.weapon;
        if (switched) switchPending = true;
        bool enter = (options.enterOnAttack && f.weapon && f.attack && (!f.blockTarget || options.enterAtBlock)) ||
                     (options.enterOnHit && f.incoming) || (options.enterOnAction && f.action);
        if (first || switched || enter || f.busy || f.incoming || f.action || (f.attack && f.weapon))
            lastActivity = lastTick;
        if (enter) return f.battle ? Decision::Keep : Decision::Combat;
        if (!f.battle) return Decision::Keep;
        if (first && options.startInBuild) return Decision::Build;
        if (options.seconds > 0 && (options.exitOnTimeout || switchPending) &&
            std::int64_t(lastTick) - lastActivity >= 20LL * options.seconds)
            return Decision::Build;
        return Decision::Keep;
    }
};
} // namespace epic::mode

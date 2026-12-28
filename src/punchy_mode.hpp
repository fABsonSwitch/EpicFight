#pragma once

#include <cstdint>
#include "weapons.hpp"

namespace epic::mode {
struct Options {
    bool enabled{true}, startInBuild{true}, enterOnAttack{true}, enterOnHit{true}, enterOnAction{true};
    bool enterAtBlock{}, exitOnTimeout{true}, switchGrace{true};
    bool combatMiningAxesPickaxesOnly{true}, firstPersonBridge{true}, preserveNativeStances{true}, pinManualMode{};
    int seconds{7}, releaseTicks{2};
};
struct Tags { bool axe{}, pickaxe{}, sword{}, hoe{}, shovel{}; };
inline bool weapon(std::string_view id, Tags tags = {}) {
    using enum weapons::Family;
    auto kind = weapons::classify(id);
    if (kind == unknown || kind == BOW || kind == CROSSBOW || kind == SHIELD ||
        kind == HOE || kind == SHOVEL || tags.hoe || tags.shovel) return false;
    if (kind == FIST) return id == "epicfight:glove";
    return !(kind == PICKAXE || tags.pickaxe) || tags.sword || kind == SWORD;
}
inline bool miningTool(std::string_view main, Tags tags = {}) {
    using enum weapons::Family;
    auto kind = weapons::classify(main);
    // Maces share Epic's axe attack clips, but aren't axes for block breaking.
    return tags.axe || tags.pickaxe || kind == PICKAXE || (kind == AXE && main != "minecraft:mace");
}
struct Input {
    bool battle{}, weapon{}, attack{}, blockTarget{}, incoming{}, action{}, busy{};
};
enum class Decision { Keep, Build, Combat };

// Only a first-person view that this session actually moved to rear view
// is ours to restore. Changing perspective by hand ends that ownership.
struct Perspective {
    bool active{}, changed{};
    static constexpr bool claimed(std::uint32_t flags) {
        // PunchyMoves_ViewV1 bit 1 owns the camera. Unknown protocol bits
        // are treated conservatively, as is a provider without a view API.
        return (flags & 2u) || (flags & ~15u);
    }
    void observe(int current) {
        if (current != 1) changed = false;
    }
    int update(int current, bool desired, bool otherCamera = false) {
        observe(current);
        bool entering = desired && !active;
        active = desired;
        if (otherCamera) {
            changed = false;
            return current;
        }
        if (entering && current == 0) {
            changed = true;
            return 1;
        }
        if (!desired && changed) {
            changed = false;
            return 0;
        }
        return current;
    }
};

// The manual key wins its own tick. Pinning for the session is optional.
struct Session {
    std::uint64_t actor{};
    int dimension{}, lastTick{-1}, lastActivity{};
    bool manual{}, initialized{}, previousWeapon{}, switchPending{}, initialBattle{};
    int manualTick{-1};
    bool blocking{};
    std::uintptr_t level{};
    bool bind(std::uint64_t next, int dim, int tick, bool battle, std::uintptr_t world = 0) {
        bool fresh = next != actor || dim != dimension || tick < lastTick || level != world;
        if (fresh) {
            *this = {};
            level = world;
            actor = next;
            dimension = dim;
            initialBattle = battle;
            lastActivity = tick;
        }
        lastTick = tick;
        return fresh;
    }
    void chooseManual(bool pin, bool next) {
        initialized = true;
        manual = pin;
        initialBattle = next;
        manualTick = lastActivity = lastTick;
        switchPending = previousWeapon = false;
    }
    Decision update(Options const& options, Input f) {
        if (!options.enabled || !actor || manual || manualTick == lastTick) return Decision::Keep;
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

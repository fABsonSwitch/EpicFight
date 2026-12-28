#pragma once
#include <cstdint>
#include "innate.hpp"
#include "weapons.hpp"

namespace epic::view {
// Only these custom attachables have an independent first-person item
// path in weapon_pack.py. Glove cuffs are part of the paired player rig.
inline constexpr bool supportedItem(std::string_view id, bool offhand = false) {
    if (!id.starts_with("epicfight:")) return true; // Punchy decides vanilla compatibility.
    using enum weapons::Family;
    auto family = weapons::classify(id);
    if (offhand) return family == DAGGER;
    return family == SWORD || family == TACHI || family == LONGSWORD || family == GREATSWORD ||
           family == SPEAR || family == DAGGER || family == UCHIGATANA;
}

struct NativePose { bool entering{}, holding{}; };
inline NativePose nativePose(std::string_view main, std::string_view off, bool mounted, bool preserve,
                             innate::Battojutsu const& katana, innate::Liechtenauer const& stance) {
    // The local held items can change before the host resets the previous
    // skill state. Match the style of the displayed weapon, not a stale flag.
    auto style = weapons::style(weapons::classify(main), weapons::classify(off),
                                {.mounted=mounted, .sheathed=katana.sheathed(), .ochs=stance.active()});
    if (style == weapons::Style::SHEATH) return {katana.remaining != 0, preserve};
    if (style == weapons::Style::OCHS) return {stance.ready != 0, preserve};
    return {};
}
struct Key {
    std::uint64_t actor{};
    unsigned generation{};
    int dimension{}, slot{}, item{};
    int offItem{-1};
    bool operator==(Key const&) const = default;
};
struct Prediction {
    Key key{};
    int start{};
    bool active(Key now, int tick, bool valid) {
        auto age = std::int64_t(tick) - start;
        if (!valid || now != key || age < 0 || age >= 4) key = {};
        return key.actor != 0;
    }
};
struct Activity {
    bool attack{}, skill{}, guard{}, reaction{}, stance{};
    bool active() const { return attack || skill || guard || reaction || stance; }
};
struct Handoff {
    Key key{};
    int lastTick{-1};
    std::int64_t until{};
    // Tick N is the last action sample. Keep N+1, return on N+2.
    bool owns(Key now, int tick, bool eligible, Activity activity, unsigned grace = 2) {
        if (!eligible || key != now || tick < lastTick) until = 0;
        key = now;
        lastTick = tick;
        if (!eligible) return false;
        if (activity.active()) {
            until = std::int64_t(tick) + grace;
            return true;
        }
        return tick < until;
    }
};
}

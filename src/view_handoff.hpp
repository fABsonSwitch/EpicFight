#pragma once
#include <cstdint>

namespace epic::view {
struct Key {
    std::uint64_t actor{};
    unsigned generation{};
    int dimension{}, slot{}, item{};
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

#pragma once
#include "EpicFightApi.h"
#include "skills.hpp"
#include <cstddef>
#include <type_traits>

// Skill Trees 1.0.3 reads this prefix from EpicFight_GetApi(1). Append new
// callbacks after treeRequested, or keep a v1 adapter for existing clients.
namespace epic::skill_tree_contract {
static_assert(std::is_standard_layout_v<EpicFightApi>);
static_assert(std::is_same_v<EpicFightHostTick, void (*)(ServerPlayer*)>);
static_assert(std::is_same_v<EpicFightPlayerKill, void (*)(ServerPlayer*, Actor*)>);
static_assert(std::is_same_v<EpicFightGetApiFn, EpicFightApi const* (*)(uint32_t)>);

#define EPIC_V1_FIELD(offset, field, signature) \
    static_assert(offsetof(EpicFightApi, field) == (offset) && \
                  std::is_same_v<decltype(EpicFightApi::field), signature>, \
                  "Progression API v1 changed: " #field)
EPIC_V1_FIELD(0, version, uint32_t);
EPIC_V1_FIELD(4, structSize, uint32_t);
EPIC_V1_FIELD(8, hasSkill, int (*)(ServerPlayer*, char const*));
EPIC_V1_FIELD(16, grantSkill, int (*)(ServerPlayer*, char const*, int));
EPIC_V1_FIELD(24, revokeSkill, int (*)(ServerPlayer*, char const*));
EPIC_V1_FIELD(32, openEditor, int (*)());
EPIC_V1_FIELD(40, setHostTick, void (*)(EpicFightHostTick));
EPIC_V1_FIELD(48, setPlayerKill, void (*)(EpicFightPlayerKill));
EPIC_V1_FIELD(56, acceptsInput, int (*)());
EPIC_V1_FIELD(64, setTreeOpen, void (*)(int));
EPIC_V1_FIELD(72, equipped, int (*)(ServerPlayer*, char const*));
EPIC_V1_FIELD(80, changeSlot, int (*)(ServerPlayer*, char const*, int));
EPIC_V1_FIELD(88, treeScreen, void const* (*)());
EPIC_V1_FIELD(96, passiveSlot, int (*)(ServerPlayer*, int, char const**));
EPIC_V1_FIELD(104, providerActive, int (*)());
EPIC_V1_FIELD(112, treeRequested, int (*)());
#undef EPIC_V1_FIELD

// Skill Trees checks this prefix before it replaces book progression.
// Appended fields are optional for a v1 consumer.
constexpr bool available(EpicFightApi const& api) {
    constexpr auto prefixSize = offsetof(EpicFightApi, treeRequested) + sizeof(api.treeRequested);
    return api.version >= 1 && api.structSize >= prefixSize && api.structSize <= sizeof(api)
        && api.hasSkill && api.grantSkill && api.revokeSkill && api.openEditor
        && api.setHostTick && api.setPlayerKill && api.acceptsInput && api.setTreeOpen
        && api.equipped && api.changeSlot && api.treeScreen && api.passiveSlot
        && api.providerActive && api.treeRequested;
}

// Check the names the provider actually resolves and the slots used by saved
// trees. Extra skills and extra slots are allowed.
using skills::Id;
using skills::Slot;
constexpr bool resolves(Id id, Slot slot, std::string_view key) {
    unsigned matches = 0;
    for (auto const& entry : skills::entries) {
        if (entry.name != key && entry.id != id) continue;
        if (entry.name != key || entry.id != id || entry.slot != slot) return false;
        ++matches;
    }
    return matches == 1;
}
static_assert(skills::passives.size() >= 3 && skills::passives[0] == Slot::passive1 &&
              skills::passives[1] == Slot::passive2 && skills::passives[2] == Slot::passive3);
#define EPIC_TREE_SKILL(id, slot) static_assert(resolves(Id::id, Slot::slot, #id), "Skill Trees binding changed: " #id)
EPIC_TREE_SKILL(roll, dodge);
EPIC_TREE_SKILL(step, dodge);
EPIC_TREE_SKILL(guard, guard);
EPIC_TREE_SKILL(parrying, guard);
EPIC_TREE_SKILL(impact_guard, guard);
EPIC_TREE_SKILL(phantom_ascent, mover);
EPIC_TREE_SKILL(demolition_leap, mover);
EPIC_TREE_SKILL(revelation, identity);
EPIC_TREE_SKILL(meteor_slam, identity);
EPIC_TREE_SKILL(swordmaster, passive1);
EPIC_TREE_SKILL(berserker, passive1);
EPIC_TREE_SKILL(stamina_pillager, passive1);
EPIC_TREE_SKILL(technician, passive1);
EPIC_TREE_SKILL(hypervitality, passive1);
EPIC_TREE_SKILL(forbidden_strength, passive1);
EPIC_TREE_SKILL(adrenaline_fiend, passive1);
EPIC_TREE_SKILL(bonebreaker, passive1);
EPIC_TREE_SKILL(vengeance, passive1);
EPIC_TREE_SKILL(adaptive_skin, passive1);
EPIC_TREE_SKILL(catharsis, passive1);
EPIC_TREE_SKILL(emergency_escape, passive1);
EPIC_TREE_SKILL(death_harvest, passive1);
EPIC_TREE_SKILL(endurance, passive1);
#undef EPIC_TREE_SKILL
}

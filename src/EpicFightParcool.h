#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/* Standalone Windows x64 snapshot export. Keep the DLL referenced while
 * calling. Set structSize first. No pointers or reserve/spend authority. */
enum EpicFightParcoolDodge {
 EPIC_PARCOOL_NONE=0, EPIC_PARCOOL_ROLL=1, EPIC_PARCOOL_STEP=2, EPIC_PARCOOL_OTHER=3
};
typedef struct EpicFightParcoolStateV1 {
 uint32_t structSize;
 uint32_t apiVersion;
 uint64_t actor;
 int32_t dimension;
 uint32_t generation;
 uint32_t combat;
 uint32_t movementLocked; /* Last local simulation took over X/Z or zeroed input. */
 uint32_t inaction;       /* Last host stamina clock input, including interruption. */
 int32_t dodgeKey;        /* Windows virtual key. Zero means unbound. */
 uint32_t equippedDodge;  /* Persistent slot, before the creative fallback. */
 uint32_t effectiveDodge;
 uint32_t creative;
 uint32_t weightedCostKnown;
 double stamina;
 double maximum;
 double baseRollCost;     /* Unweighted. The integrated host must revalidate. */
 double weightedRollCost; /* Ordinary native Roll estimate using local armor. */
} EpicFightParcoolStateV1;
typedef uint32_t (*EpicFightParcoolFnV1)(uint64_t actor,int32_t dimension,EpicFightParcoolStateV1* out);
/* Optional EpicFight_ParcoolFlipV1. Use the observed generation and direction
 * 1 (forward) or 2 (backward). A return of 1 means queued for host validation. */
typedef uint32_t (*EpicFightParcoolFlipFnV1)(uint64_t actor,int32_t dimension,uint32_t generation,uint32_t direction);
/* Resolve EpicFight_ParcoolV1 from fABsEpicFight.dll. Return 1 on a matched
 * host and client observation. Zero is unavailable, never permission. */
#ifdef __cplusplus
}
#endif

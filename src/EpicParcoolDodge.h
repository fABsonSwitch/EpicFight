#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Local integrated player only. Resolve EpicFight_ParcoolDodgeV1 dynamically.
 * An offer uses a strictly increasing sequence and the observed world generation.
 * Poll once per local tick. The host alone accepts the action and pays Roll.
 * Cancelling a pending offer never reverses a completed host action. */
enum EpicParcoolOperation { EPC_OFFER = 1, EPC_POLL = 2, EPC_CANCEL = 3 };
enum EpicParcoolReply { EPC_DENIED = 0, EPC_PENDING = 1, EPC_ACCEPTED = 2 };
typedef struct EpicParcoolDodgeV1 {
    uint32_t structSize, apiVersion;
    uint64_t actor, sequence;
    int32_t dimension;
    uint32_t generation;
    int32_t key, nativeKey;
    float forward, left;
} EpicParcoolDodgeV1;
typedef uint32_t (*EpicParcoolDodgeFnV1)(uint32_t operation, EpicParcoolDodgeV1 const* request);
#ifdef __cplusplus
}
#endif

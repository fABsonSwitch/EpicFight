#pragma once
#include "hand_replay.hpp"
#include "body_replay.hpp"
#include <atomic>
#include "ll/api/event/world/ClientLevelTickEvent.h"
#include "ll/api/event/client/ClientExitLevelEvent.h"
#include "ll/api/mod/NativeMod.h"
#include "ll/api/event/EventBus.h"
#include <Windows.h>

namespace epic_native::replayHands {static epic::bodyreplay::Frame readBody();}
namespace epic::handreplay {
// The optional DLL may be loaded after Epic Fight. Borrow one reference for
// each SDK call and never cache its function pointers.
struct Source {
    HMODULE module{};
    PlaybackApiV1 const* api{};
    Source(){
        if(!GetModuleHandleExW(0,L"playback.dll",&module))return;
        auto acquire=std::bit_cast<decltype(&playback_acquire_api)>(GetProcAddress(module,"playback_acquire_api"));
        auto table=acquire?acquire(PLAYBACK_API_VERSION):nullptr;
        if(table && table->apiVersion==PLAYBACK_API_VERSION &&
           table->structSize>=offsetof(PlaybackApiV1,writeRecord)+sizeof(table->writeRecord) &&
           table->getState && table->registerChannel && table->unregisterChannel && table->writeRecord)api=table;
    }
    ~Source(){if(module)FreeLibrary(module);}
    Source(Source const&)=delete;
    PlaybackState read() const {
        PlaybackState s{};s.structSize=sizeof(s);
        if(!api || !api->getState(&s) || s.apiVersion!=PLAYBACK_API_VERSION ||
           s.structSize<sizeof(s))return {};
        return s;
    }
};
inline Channel channel{};
inline ll::event::ListenerPtr tick,exitLevel;
inline HMODULE owner{};
inline DWORD threadId{};
inline bool attempted{};
inline std::atomic_bool running{};
#ifdef EPIC_REPLAY_DIAGNOSTICS
inline auto& diagnostic() {return ll::mod::NativeMod::current()->getLogger();}
#endif
inline void pump() {
    if(!running)return;
    Source host;
    if(owner && owner!=host.module) {
        bodyreplay::channel.detach(nullptr);
        channel.detach(nullptr);
        owner=nullptr;attempted=false;threadId=0;
    }
    if(!host.api)return;
    if(!attempted) {
        attempted=true;owner=host.module;threadId=GetCurrentThreadId();
        bool ok=channel.attach(*host.api);
        if(ok)bodyreplay::channel.attach(*host.api);
#ifdef EPIC_REPLAY_DIAGNOSTICS
        diagnostic().info("EPIC_REPLAY registration={} thread={}",ok,threadId);
#endif
        if(!ok)return;
    }
    if(!channel.attached() || threadId!=GetCurrentThreadId())return;
    auto state=host.read();
    bool wrote=channel.publish(*host.api,state);
    bool world=bodyreplay::channel.pump(*host.api,state,epic_native::replayHands::readBody);
#ifdef EPIC_REPLAY_DIAGNOSTICS
    if(world)diagnostic().info("EPIC_REPLAY_WORLD tick={} wrote=true",state.currentTick);
#else
    (void)world;
#endif
#ifdef EPIC_REPLAY_DIAGNOSTICS
    static std::uint64_t gen=~std::uint64_t{};
    static unsigned last=~0u;
    if(wrote || gen!=state.seekGeneration || last!=state.flags) {
        diagnostic().info("EPIC_REPLAY tick={} flags={} camera={} generation={} recorded={} followed={} wrote={}",
            state.currentTick,state.flags,state.cameraMode,state.seekGeneration,
            state.recordedPlayerRuntimeId,state.followedActorRuntimeId,wrote);
        last=state.flags;gen=state.seekGeneration;
    }
#else
    (void)wrote;
#endif
}
inline bool disconnect(){
    if(!attempted)return true;
    Source host;
    if(owner==host.module && threadId!=GetCurrentThreadId() && channel.attached())return false;
    bodyreplay::channel.detach(owner==host.module?host.api:nullptr);
    channel.detach(owner==host.module?host.api:nullptr);
    owner=nullptr;attempted=false;threadId=0;
    return true;
}
inline void start(){
    auto& bus=ll::event::EventBus::getInstance();
    if(!tick)tick=bus.emplaceListener<ll::event::ClientLevelTickEvent>([](auto&){pump();});
    if(!exitLevel)exitLevel=bus.emplaceListener<ll::event::ClientExitLevelEvent>([](auto&){disconnect();});
    running=tick && exitLevel;
}
inline bool stop(){
    running=false;
    if(!disconnect())return false;
    auto& bus=ll::event::EventBus::getInstance();
    if(tick && bus.removeListener(tick))tick.reset();
    if(exitLevel && bus.removeListener(exitLevel))exitLevel.reset();
    return !tick && !exitLevel;
}
inline PlaybackState state(){return running ? Source{}.read() : PlaybackState{};}
}

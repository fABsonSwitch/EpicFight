#include "punchy_mode.hpp"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <mutex>
#include <string_view>

// Exercise the same client adapter without Minecraft, a desktop or real DLLs.
namespace fixture {
using HMODULE = int;
bool hasPunchy = true, hasSetting = true, hasMoves{}, knowsMoves = true;
int setting = 1, references{};
unsigned claim{};
int querySetting() { return setting; }
std::uint32_t queryMoves(std::uint32_t slot, std::uint64_t actor, std::int32_t tick) {
    assert(slot == 0 && actor == 42 && tick == 16);
    return claim;
}
bool GetModuleHandleExW(int, std::wstring_view dll, HMODULE* handle) {
    bool punchy = dll == L"fABsPunchy.dll";
    assert(punchy || dll == L"fABsPunchyMoves.dll");
    if (!(punchy ? hasPunchy : hasMoves)) return false;
    *handle = punchy ? 1 : 2;
    ++references;
    return true;
}
using Function = void(*)();
Function GetProcAddress(HMODULE handle, std::string_view symbol) {
    if (handle == 1) {
        assert(symbol == "Punchy_AutoPerspectiveV1");
        return hasSetting ? reinterpret_cast<Function>(querySetting) : nullptr;
    }
    assert(handle == 2 && symbol == "PunchyMoves_ViewV1");
    return knowsMoves ? reinterpret_cast<Function>(queryMoves) : nullptr;
}
void FreeLibrary(HMODULE) { assert(--references >= 0); }

struct LocalPlayer;
struct IClientInstance {
    int current{}, writes{}, slot{};
    LocalPlayer* player{};
    IClientInstance& getOptions() { return *this; }
    LocalPlayer* getLocalPlayer() { return player; }
    int getClientSubId() { return slot; }
    int getPlayerViewPerspective() { return current; }
    void setPlayerViewPerspective(int next) { ++writes; current = next; }
} client;
struct LocalPlayer {
    IClientInstance& mClient;
    int mTickCount{16};
    int getClientSubId() { return mClient.slot; }
    bool hasRuntimeID() { return true; }
    struct Id { std::uint64_t rawID{42}; };
    Id getRuntimeID() { return {}; }
} player{client};
std::atomic<bool> autoPerspective{}, enabled{true}, hostCombat{true}, battle{true}, linkedWorldEnded{};
namespace tps { bool editing{}; }
namespace ll::service { IClientInstance* getClientInstance() { return &client; } }
struct Log { void info(char const*, int, int) {} };
Log logger() { return {}; }

#include "punchy_camera.inl"

void check() {
    namespace camera = combatCamera;
    client.player = &player;
    auto enter = [] {
        camera::sync(player, true);
        assert(client.current == 1 && references == 0);
    };
    auto restored = [] { assert(client.current == 0 && !camera::watching && references == 0); };
    enter();
    for (int i=0; i<140; ++i) {
        camera::observe(client);
        camera::sync(player,true);
    }
    assert(client.writes == 1);
    camera::sync(player,false);
    restored();
    enter();
    linkedWorldEnded = true;
    camera::observe(client);
    restored();
    linkedWorldEnded = false;
    enter();
    client.player = nullptr;
    camera::observe(client);
    restored();
    client.player = &player;
    enter();
    camera::release(client); // world or dimension switch
    restored();
    enter();
    camera::shutdown();
    restored();
    enter();
    hostCombat = false;
    camera::observe(client);
    restored();
    hostCombat = true;
    enter();
    autoPerspective = true;
    setting = 0; // the paired preference overrides the older switch
    camera::sync(player,true);
    restored();
    hasSetting = false;
    enter(); // old paired client without a settings query
    hasPunchy = false;
    camera::sync(player,true);
    restored();
    hasSetting = hasPunchy = true;
    setting = 1;
    enter();
    client.current = 2;
    camera::observe(client);
    camera::sync(player,false);
    assert(client.current == 2);
    client.current = 0;
    hasMoves = true;
    claim = 2;
    camera::sync(player,true);
    assert(client.current == 0);
    camera::sync(player,false);
    knowsMoves = false;
    camera::sync(player,true);
    assert(client.current == 0);
    camera::sync(player,false);
    knowsMoves = true;
    claim = 1 | 4;
    enter();
    client.current = 0;
    camera::observe(client);
    camera::sync(player,true);
    assert(client.current == 0);
    camera::sync(player,false);
    tps::editing = true;
    camera::sync(player,true);
    restored();
    tps::editing = false;
    client.slot = 1;
    camera::sync(player,true);
    restored();
}
}
int main() {
    fixture::check();
    std::puts("PASS paired preference, camera ownership, session transitions and module lifetimes");
}

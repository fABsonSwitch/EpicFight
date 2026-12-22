#pragma once
#include <array>
#include <string_view>
namespace epic::reference {
struct SwordPhase { std::string_view clip; double blend, antic, preDelay, contact, recovery, duration, basisAttackSpeed; };
// Epic Fight 20.15.2 Animations.lambda$build$132-134; BasicAttackAnimation
// four-float constructor duplicates antic into preDelay. Clip time is seconds,
// not wall-clock ticks; runtime speed and transition rules still need porting.
inline constexpr std::array sword{
 SwordPhase{"biped/combat/sword_auto1",.1,0,0,.1,.4,.6,1.6},
 SwordPhase{"biped/combat/sword_auto2",.1,.05,.05,.15,.4,.6,1.6},
 SwordPhase{"biped/combat/sword_auto3",.1,.05,.05,.15,.6,.6,1.6}
};
// Animations.java:897; DashAttackAnimation supplies a separate pre-delay.
inline constexpr unsigned dash=3;
inline constexpr std::array swordActions{sword[0],sword[1],sword[2],
 SwordPhase{"biped/combat/sword_dash",.1,.1,.15,.25,.65,.6,1.6}};
inline constexpr double rollCost=4.0;
inline constexpr unsigned parryTicks=8;
}

#pragma once
#include "CoreMinimal.h"

namespace Combat
{
enum class EArea { Cone, Sphere };

struct FSkillDefinition
{
    const TCHAR* Id;
    int32 Complexity, PowerTier, Damage;
    EArea Area;
    double RangeCm, TotalAngle, Cooldown;
    float ArcSeconds;
    FColor Color;
};

inline const FSkillDefinition Basic{TEXT("basic_slash"), 1, 1, 10, EArea::Cone, 200, 100, .25, .16f, FColor(100,230,255)};
inline const FSkillDefinition Spin{TEXT("spin_slash"), 3, 3, 30, EArea::Sphere, 250, 360, 1, .32f, FColor(255,174,52)};
inline constexpr double BasicArcFraction = .72, SpinArcFraction = 1.;
inline constexpr double ToastFadeSeconds = 1. / 3.;
inline constexpr int32 MaxHP = 100;
inline constexpr double TargetHeight = 96;
inline constexpr float FlashSeconds = .14f;
inline constexpr float RespawnSeconds = 1.5f;
inline constexpr double StationRadius = 200;
inline constexpr int32 RequiredSpins = 2;
inline constexpr double ToastSeconds = 2.6;
inline constexpr float FeedbackSeconds = .85f;
}

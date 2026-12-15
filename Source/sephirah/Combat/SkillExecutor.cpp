#include "Combat/SkillExecutor.h"
#include "Combat/CombatTarget.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "sephirah.h"

namespace Combat
{
const FSkillDefinition* Resolve(Gesture::Action Action)
{
    switch (Action)
    {
    case Gesture::Action::BasicSlash: return &Basic;
    case Gesture::Action::SpinSlash: return &Spin;
    default: return nullptr;
    }
}

static void DrawCast(UWorld* World, const FCastRecord& Cast, bool bDebug)
{
    const auto& S = *Cast.Skill;
    const bool bCone = S.Area == EArea::Cone;
    const FVector Axis = bCone ? Cast.Direction : FVector::ForwardVector;
    const FVector Side = FVector::CrossProduct(FVector::UpVector, Axis).GetSafeNormal();
    const FVector Center = Cast.Origin + FVector::UpVector * 36;
    const double Half = FMath::DegreesToRadians(S.TotalAngle / 2);
    FVector Previous;
    for (int32 I = 0; I <= 64; ++I)
    {
        const double A = Half * (I / 32.0 - 1);
        const FVector Point = Center + (Axis * FMath::Cos(A) + Side * FMath::Sin(A)) * (S.RangeCm * (bCone ? BasicArcFraction : SpinArcFraction))
            + FVector::UpVector * (bCone ? 24 * FMath::Sin(A) : 0);
        if (I) DrawDebugLine(World, Previous, Point, S.Color, false, S.ArcSeconds, 0, bCone ? 4.f : 8.f);
        Previous = Point;
    }
    if (!bDebug) return;
    DrawDebugSphere(World, Cast.Origin, S.RangeCm, 24, FColor::Green, false, FeedbackSeconds);
    if (bCone)
    {
        DrawDebugCone(World, Cast.Origin, Axis, S.RangeCm, Half, Half, 24, S.Color, false, FeedbackSeconds);
        DrawDebugDirectionalArrow(World, Cast.Origin, Cast.Origin + Axis*S.RangeCm, 12, S.Color, false, FeedbackSeconds);
    }
}

double FSkillExecutor::Remaining(const FSkillDefinition& Skill, double Now) const
{
    return FMath::Max(0., ReadyAt.FindRef(FName(Skill.Id)) - Now);
}

bool FSkillExecutor::Execute(APawn& Pawn, const FSkillDefinition* Skill, FVector StartView, bool bDebug)
{
    UWorld* World = Pawn.GetWorld();
    if (!World || !Skill) return false;
    const double Now = World->GetTimeSeconds();
    MessageUntil = Now + FeedbackSeconds;
    const double Wait = Remaining(*Skill, Now);
    if (Wait > 0)
    {
        Message = FString::Printf(TEXT("%s  cooldown (%.2fs left at input)"), Skill->Id, Wait);
        UE_LOG(Logsephirah, Log, TEXT("%s"), *Message);
        return false;
    }

    const bool bCone = Skill->Area == EArea::Cone;
    if (bCone && (StartView.ContainsNaN() || !StartView.Normalize())) return false;
    ReadyAt.Add(FName(Skill->Id), Now + Skill->Cooldown);
    Last = {};
    Last.Id = FGuid::NewGuid();
    Last.Skill = Skill;
    Last.Origin = Pawn.GetActorLocation();
    if (bCone) Last.Direction = StartView;

    // Single-room prototype. Query actor anchors independently of mesh collision.
    TArray<AActor*> Actors;
    UGameplayStatics::GetAllActorsWithInterface(World, UCombatTarget::StaticClass(), Actors);
    TSet<AActor*> Seen;
    const double MinDot = FMath::Cos(FMath::DegreesToRadians(Skill->TotalAngle * .5));
    for (AActor* Actor : Actors)
    {
        if (!IsValid(Actor) || Actor == &Pawn || Seen.Contains(Actor)) continue;
        Seen.Add(Actor);
        auto* Target = Cast<ICombatTarget>(Actor);
        if (!Target || Target->CurrentHP() <= 0) continue;
        const FVector Offset = Target->CombatPoint() - Last.Origin;
        if (Offset.SizeSquared() > FMath::Square(Skill->RangeCm)) continue;
        ++Last.Candidates;
        if (bCone && FVector::DotProduct(Offset.GetSafeNormal(), StartView) + 1.e-8 < MinDot) continue;
        const int32 Applied = Target->ApplyDamage(Skill->Damage, Last.Id);
        if (Applied <= 0) continue;
        Last.TotalDamage += Applied;
        Last.Hits.Add(FString::Printf(TEXT("%s  -%d  HP %d"), *Actor->GetName(), Applied, Target->CurrentHP()));
    }
    Message = FString::Printf(TEXT("%s   %d hit   %d damage"), Skill->Id, Last.Hits.Num(), Last.TotalDamage);
    UE_LOG(Logsephirah, Log, TEXT("%s %s direction=%s candidates=%d %s"), *Last.Id.ToString(), *Message,
        *Last.Direction.ToString(), Last.Candidates, *FString::Join(Last.Hits, TEXT(", ")));
    DrawCast(World, Last, bDebug);
    if (Skill == &Spin) OnSpinActivated.ExecuteIfBound(Last.Id);
    return true;
}
}

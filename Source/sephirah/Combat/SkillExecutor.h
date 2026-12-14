#pragma once
#include "Combat/SkillConfig.h"
#include "Gestures/Gesture.h"

namespace Combat
{
const FSkillDefinition* Resolve(Gesture::Action Action);

struct FCastRecord
{
    FGuid Id;
    const FSkillDefinition* Skill = nullptr;
    FVector Origin = FVector::ZeroVector;
    FVector Direction = FVector::ZeroVector;
    int32 Candidates = 0;
    int32 TotalDamage = 0;
    TArray<FString> Hits;
};

class FSkillExecutor
{
public:
    TDelegate<void(FGuid)> OnSpinActivated;
    bool Execute(APawn& Pawn, const FSkillDefinition* Skill, FVector StartView, bool bDebug);
    double Remaining(const FSkillDefinition& Skill, double Now) const;
    const FCastRecord& LastCast() const { return Last; }
    const FString& Feedback() const { return Message; }
    double FeedbackUntil() const { return MessageUntil; }

private:
    TMap<FName,double> ReadyAt;
    FCastRecord Last;
    FString Message;
    double MessageUntil = 0;
};
}

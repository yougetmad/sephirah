#pragma once

#include "Combat/SkillConfig.h"
#include "Gestures/Gesture.h"

namespace Combat
{
enum class ESkillProgressState { Undiscovered, Discovered, Mastered };

class FSpinProgress
{
public:
    ESkillProgressState State() const { return Current; }
    int32 Count() const { return Successes; }
    bool Training() const { return bTraining; }
    const TCHAR* Reason() const { return LastChange; }
    const TCHAR* Name() const
    {
        if (Current == ESkillProgressState::Mastered) return TEXT("Mastered");
        return Current == ESkillProgressState::Discovered ? TEXT("Discovered") : TEXT("Undiscovered");
    }
    Gesture::Profile Profile() const
    {
        return Current == ESkillProgressState::Mastered && !bTraining
            ? Gesture::Profile::Relaxed : Gesture::Profile::Strict;
    }

    FString Interact()
    {
        if (Current == ESkillProgressState::Undiscovered)
            return TEXT("尝试不同的攻击动作，也许你能发现新的技巧。");
        if (Current == ESkillProgressState::Mastered)
            return TEXT("你已经掌握回旋斩。");
        if (bTraining) return ProgressText();
        bTraining = true;
        LastChange = TEXT("Station: training started");
        return Successes ? ProgressText() : FString::Printf(TEXT("开始回旋斩训练：成功完成 %d 次回旋斩即可掌握。"), RequiredSpins);
    }

    FString ProgressText() const
    {
        return FString::Printf(TEXT("回旋斩训练  %d/%d"), Successes, RequiredSpins);
    }

    void StopTraining()
    {
        if (bTraining) LastChange = TEXT("Training interrupted");
        bTraining = false;
    }

    FString Activated(FGuid Id)
    {
        if (!Id.IsValid() || Current == ESkillProgressState::Mastered || Seen.Contains(Id)) return {};
        // Remember even pre-training casts so delayed duplicate notifications never count.
        Seen.Add(Id);
        if (Current == ESkillProgressState::Undiscovered)
        {
            Current = ESkillProgressState::Discovered;
            LastChange = TEXT("First successful spin");
            return TEXT("发现技巧：回旋斩！前往训练设施练习。");
        }
        if (bTraining && ++Successes >= RequiredSpins)
        {
            bTraining = false;
            Current = ESkillProgressState::Mastered;
            LastChange = TEXT("Training complete");
            Seen.Reset();
            return TEXT("已掌握：回旋斩！动作容差已提高。");
        }
        return {};
    }

private:
    ESkillProgressState Current = ESkillProgressState::Undiscovered;
    int32 Successes = 0;
    bool bTraining = false;
    const TCHAR* LastChange = TEXT("New game");
    TSet<FGuid> Seen;
};
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "TrainingDummy.h"
#include "sephirahPlayerController.h"

namespace
{
class FCombatSequence : public IAutomationLatentCommand
{
public:
    explicit FCombatSequence(FAutomationTestBase& InTest) : Test(InTest) {}

    bool Update() override
    {
        using Gesture::Action;
        UWorld* World = nullptr;
        for (const auto& C : GEngine->GetWorldContexts())
            if (C.WorldType == EWorldType::Game) World = C.World();
        auto* PC = World ? Cast<AsephirahPlayerController>(World->GetFirstPlayerController()) : nullptr;
        if (!PC || !PC->GetPawn()) { Test.AddError(TEXT("Training game required")); return true; }
        APawn& Pawn = *PC->GetPawn();
        TActorIterator<ATrainingDummy> It(World);
        if (!It) { Test.AddError(TEXT("Missing training dummy")); return true; }
        auto& Dummy = **It;
        const auto& Skills = PC->GetSkills();
        const auto& Last = Skills.LastCast();
        const double Now = World->GetTimeSeconds();
        auto Key = [&](FKey K, EInputEvent E, float Value)
        {
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,E,Value));
        };
        auto Tap = [&]()
        {
            Key(EKeys::LeftMouseButton,IE_Pressed,1);
            Key(EKeys::LeftMouseButton,IE_Released,0);
        };
        auto Shot = [](const TCHAR* File)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Logs") / File,false,false);
        };
        if (Frame == 0)
        {
            Spawn = Dummy.GetActorLocation();
            Test.TestEqual(TEXT("Initial health"), Dummy.Health, 100);
            // Exercise both range limits from the same world without advancing time.
            Combat::FSkillExecutor Probe;
            auto CastAt = [&](double Distance, double Yaw, Action A)
            {
                Pawn.SetActorLocation(Dummy.CombatPoint() - FVector(Distance,0,0));
                return Probe.Execute(Pawn, Combat::Resolve(A), FRotator(0,Yaw,0).Vector(), false);
            };
            Test.TestTrue(TEXT("Empty cast beyond 200"), CastAt(201,0,Action::BasicSlash) &&
                Probe.LastCast().Candidates == 0 && Dummy.Health == 100);
            Test.TestFalse(TEXT("Miss consumes cooldown"), CastAt(150,0,Action::BasicSlash));
            Test.TestTrue(TEXT("Beyond 250"), CastAt(251,0,Action::SpinSlash) && Dummy.Health == 100);
            for (double Yaw : {180.,51.,-51.})
            {
                Probe = {};
                Test.TestTrue(*FString::Printf(TEXT("Outside cone %.0f"),Yaw),
                    CastAt(150,Yaw,Action::BasicSlash) && Probe.LastCast().Candidates == 1 && Dummy.Health == 100);
            }
            Probe = {};
            Test.TestTrue(TEXT("No feint damage"), !CastAt(150,0,Action::WeakFeint) && Dummy.Health == 100);
            Test.TestTrue(TEXT("No None damage"), !CastAt(150,0,Action::None) && Dummy.Health == 100);
            PC->SetControlRotation(FRotator::ZeroRotator);
            Key(EKeys::F3,IE_Pressed,1);
            Key(EKeys::F3,IE_Released,0);
            WaitUntil = Now + 1.1;
        }
        if (Frame == 1)
        {
            if (Now < WaitUntil) return false;
            Test.TestTrue(TEXT("F3 enabled"),PC->IsGesturePanelVisible());
            Tap();
        }
        if (Frame == 3)
        {
            Test.TestTrue(TEXT("Tap hits once"),Last.Skill == &Combat::Basic && Dummy.Health == 90 && Last.Hits.Num()==1);
            Test.TestTrue(TEXT("Start view used"),Last.Direction.Equals(PC->GetStartViewDirection(),.0001));
            BasicId = Last.Id;
            Test.TestTrue(TEXT("Duplicate ignored"), BasicId.IsValid() && Dummy.ApplyDamage(10,BasicId)==0 && Dummy.Health==90);
            Shot(TEXT("P21-Basic.png"));
            Tap();
        }
        if (Frame == 5)
        {
            Test.TestTrue(TEXT("Basic cooldown blocks second tap"),Dummy.Health == 90 && Last.Id == BasicId &&
                Skills.Feedback().Contains(TEXT("cooldown")));
            Shot(TEXT("P21-Cooldown.png"));
            Key(EKeys::MouseX,IE_Axis,20);
        }
        if (Frame == 8)
        {
            YawStep = FMath::UnwindDegrees(PC->GetControlRotation().Yaw);
            if (!Test.TestTrue(TEXT("Mouse calibrated"),FMath::Abs(YawStep)>.01)) return true;
            PC->SetControlRotation(FRotator::ZeroRotator);
        }
        if (Frame == 11)
        {
            Key(EKeys::LeftMouseButton,IE_Pressed,1);
            Start = FPlatformTime::Seconds();
        }
        if (Frame>=11 && Frame<35) Key(EKeys::MouseX,IE_Axis,float(300/YawStep));
        if (Frame==36)
        {
            if (FPlatformTime::Seconds()-Start<.4) return false;
            Key(EKeys::LeftMouseButton,IE_Released,0);
        }
        if (Frame==38)
        {
            Test.TestTrue(TEXT("Mouse spin damage"),Last.Skill == &Combat::Spin && Last.Id!=BasicId && Dummy.Health==60);
            Shot(TEXT("P21-Spin.png"));
            WaitUntil = Now + 1.05;
        }
        if (Frame==39)
        {
            if (Now < WaitUntil) return false;
            Pawn.SetActorLocation(Dummy.CombatPoint() - FVector(200,0,0));
            Combat::FSkillExecutor Probe;
            auto Fire = [&](Action A, double Yaw)
            {
                return Probe.Execute(Pawn,Combat::Resolve(A),FRotator(0,Yaw,0).Vector(),false);
            };
            Test.TestTrue(TEXT("Side rear spin"),Fire(Action::SpinSlash,135) && Dummy.Health==30);
            Test.TestTrue(TEXT("Spin cooldown"),!Fire(Action::SpinSlash,0) && Dummy.Health==30);
            Test.TestTrue(TEXT("Independent basic at angle limit"),Fire(Action::BasicSlash,50) && Dummy.Health==20);
            Test.TestTrue(TEXT("Separate cooldown values"), Probe.Remaining(Combat::Spin,Now)==1 &&
                Probe.Remaining(Combat::Basic,Now)==.25);
            Probe = {};
            Test.TestTrue(TEXT("Negative angle limit"),Fire(Action::BasicSlash,-50) && Dummy.Health==10);
            Test.TestTrue(TEXT("Independent spin and lethal clamp"),Fire(Action::SpinSlash,180) &&
                Dummy.Health==0 && Probe.LastCast().TotalDamage==10 && !Dummy.GetActorEnableCollision());
            Test.TestEqual(TEXT("Dead rejects hit"),Dummy.ApplyDamage(1,FGuid::NewGuid()),0);
            Death = Now;
        }
        if (Frame==40)
        {
            if (Now-Death<.5) return false;
            Test.TestTrue(TEXT("Death hides dummy"), Dummy.IsHidden() && !Dummy.Health);
            Shot(TEXT("P21-Death.png"));
            Dummy.SetActorLocation(Spawn+FVector(0,50,0));
        }
        if (Frame==41)
        {
            if (!Dummy.Health && Now-Death<2) return false;
            Test.TestTrue(TEXT("Timed respawn at spawn"),Now-Death>=1.45 && Now-Death<1.8 &&
                Dummy.Health==100 && !Dummy.IsHidden() && Dummy.GetActorEnableCollision() &&
                Dummy.GetActorLocation().Equals(Spawn));
            Shot(TEXT("P21-Respawn.png"));
        }
        if (Frame==43)
        {
            Pawn.SetActorLocation(Dummy.CombatPoint() - FVector(250,0,0));
            Combat::FSkillExecutor Edge;
            Test.TestTrue(TEXT("Spin at 250 once"),Edge.Execute(Pawn,&Combat::Spin,FVector::ForwardVector,false)
                && Edge.LastCast().Hits.Num()==1 && Dummy.Health==70);
            WaitUntil = Now + 1.65;
        }
        if (Frame==44)
        {
            if (Now < WaitUntil) return false;
            int32 Count = 0;
            for (TActorIterator<ATrainingDummy> Target(World); Target; ++Target) ++Count;
            Test.TestTrue(TEXT("No secondary reset or duplicate dummy"),Count==1 && Dummy.Health==70);
            Key(EKeys::F3,IE_Pressed,1);
            Key(EKeys::F3,IE_Released,0);
            return true;
        }
        ++Frame;
        return false;
    }
private:
    FAutomationTestBase& Test;
    int32 Frame = 0;
    double WaitUntil = 0, Start = 0, Death = 0, YawStep = 0;
    FVector Spawn{};
    FGuid BasicId;
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatRuntimeTest, "Sephirah.P21.Combat",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FCombatRuntimeTest::RunTest(const FString& Parameters)
{
    ADD_LATENT_AUTOMATION_COMMAND(FCombatSequence(*this));
    return true;
}
#endif

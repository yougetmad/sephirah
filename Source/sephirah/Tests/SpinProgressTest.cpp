#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "sephirahPlayerController.h"

class FSpinProgressSequence : public IAutomationLatentCommand
{
public:
    explicit FSpinProgressSequence(FAutomationTestBase& In) : Test(In) {}
    bool Update() override
    {
        using Gesture::Action;
        using Gesture::Profile;
        using State = Combat::ESkillProgressState;
        UWorld* World = nullptr;
        for (const auto& C : GEngine->GetWorldContexts())
            if (C.WorldType == EWorldType::Game) World = C.World();
        auto* PC = World ? Cast<AsephirahPlayerController>(World->GetFirstPlayerController()) : nullptr;
        if (!PC || !PC->GetPawn() || !PC->Station.IsValid())
        {
            Test.AddError(TEXT("Training room station required"));
            return true;
        }
        const auto& P = PC->Progress;
        const auto& Last = PC->Skills.LastCast();
        const double Now = World->GetTimeSeconds();
        if (Now < Wait) return false;
        auto Key = [&](FKey K)
        {
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1));
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Released,0));
        };
        auto Move = [&](double Distance)
        {
            APawn* Pawn = PC->GetPawn();
            Pawn->SetActorLocation(PC->Station->GetActorLocation() + FVector(-Distance,0,96));
            PC->SetControlRotation(FRotator::ZeroRotator);
        };
        // Supply deterministic post-camera samples, keeping the entire release pipeline.
        auto Arc = [&](double Degrees, double Duration = .6)
        {
            PC->SpatialPoints.clear();
            for (int I=0; I<=48; ++I)
            {
                const double A = FMath::DegreesToRadians(Degrees*I/48);
                PC->SpatialPoints.push_back({100*FMath::Cos(A),100*FMath::Sin(A),0});
            }
            PC->LastDuration = Duration;
            PC->RawLength = Degrees;
            PC->FinishCapture();
            return PC->LastResult.action;
        };
        auto Shot = [](const TCHAR* File)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Logs")/File,false,false);
        };
        switch (Step++)
        {
        case 0:
            Test.TestTrue(TEXT("01 initial"), P.State()==State::Undiscovered && !P.Training() && !P.Count());
            Test.TestTrue(TEXT("Invalid actions cannot discover"),Arc(180)==Action::WeakFeint &&
                Arc(0)==Action::None && !Last.Skill && P.State()==State::Undiscovered && !P.Count());
            Move(150);
            Key(EKeys::E);
            Test.TestTrue(TEXT("09 hint only"),PC->Toast.Contains(TEXT("尝试")) && P.State()==State::Undiscovered && !P.Training());
            Move(400);
            Test.TestTrue(TEXT("02 strict activation"),P.Profile()==Profile::Strict && Arc(360)==Action::SpinSlash &&
                Last.Skill==&Combat::Spin && Last.Hits.IsEmpty());
            Test.TestTrue(TEXT("03 discovery"),P.State()==State::Discovered && PC->Toast.Contains(TEXT("发现技巧")));
            DiscoveryTime = PC->ToastUntil;
            Shot(TEXT("P3-Discovery.png"));
            Wait = Now + 1.1;
            break;
        case 1:
            Arc(360);
            Test.TestTrue(TEXT("04 discovery once"),DiscoveryTime==PC->ToastUntil);
            Test.TestTrue(TEXT("05 discovered strict"),P.Profile()==Profile::Strict);
            Test.TestTrue(TEXT("06 no auto training"),!P.Training() && !P.Count());
            Move(201);
            Key(EKeys::E);
            Test.TestTrue(TEXT("08 out of reach"),!P.Training());
            Move(200);
            Test.TestTrue(TEXT("Station boundary inclusive"),PC->NearStation());
            Move(180);
            Key(EKeys::E);
            Test.TestTrue(TEXT("07 station"),P.Training() && PC->Toast.Contains(TEXT("开始")));
            Test.TestTrue(TEXT("10 strict training"),P.Profile()==Profile::Strict);
            Shot(TEXT("P3-Start.png"));
            Wait = Now + 1.1;
            break;
        case 2:
            Key(EKeys::LeftMouseButton);
            break;
        case 3:
            Test.TestTrue(TEXT("12 basic"),Last.Skill==&Combat::Basic && !P.Count());
            Test.TestTrue(TEXT("13 feint and none"),Arc(180)==Action::WeakFeint && Arc(0)==Action::None && !P.Count());
            Test.TestTrue(TEXT("14 strict rejects slow circle"),Arc(360,1.5)!=Action::SpinSlash && !P.Count());
            Arc(360);
            Test.TestTrue(TEXT("11 first"),P.Count()==1 && P.ProgressText().Contains(TEXT("1/2")));
            Test.TestTrue(TEXT("16 miss"),Last.Skill==&Combat::Spin && Last.Hits.IsEmpty());
            PC->Skills.OnSpinActivated.ExecuteIfBound(Last.Id);
            Test.TestTrue(TEXT("23 duplicate"),P.Count()==1);
            Arc(360);
            Test.TestTrue(TEXT("15 cooldown"),PC->Skills.Feedback().Contains(TEXT("cooldown")) && P.Count()==1);
            Shot(TEXT("P3-Cooldown.png"));
            Wait = Now + 1.2;
            break;
        case 4:
            Move(400);
            Test.TestTrue(TEXT("22 away"),!PC->NearStation() && P.Training() && P.Count()==1);
            Shot(TEXT("P3-Away.png"));
            Wait = Now + .3;
            break;
        case 5:
            Move(150);
            Key(EKeys::E);
            Test.TestTrue(TEXT("24 revisit"),PC->Toast.Contains(TEXT("1/2")) && P.Count()==1);
            PC->Progress.StopTraining();
            Key(EKeys::E);
            Test.TestTrue(TEXT("Resume"),P.Count()==1 && P.Training());
            Move(400);
            Arc(360);
            Test.TestTrue(TEXT("17 mastery"),P.State()==State::Mastered && !P.Training() && P.Count()==2 &&
                PC->Toast.Contains(TEXT("已掌握")));
            Test.TestTrue(TEXT("18 lenient"),P.Profile()==Profile::Relaxed);
            Shot(TEXT("P3-Mastered.png"));
            Wait = Now + 1.1;
            break;
        case 6:
            Key(EKeys::F3);
            Test.TestTrue(TEXT("F3"),PC->IsGesturePanelVisible());
            Test.TestTrue(TEXT("21 lenient still requires gesture"),Arc(180)!=Action::SpinSlash &&
                Arc(360,1.5)==Action::SpinSlash && Last.Skill==&Combat::Spin);
            Shot(TEXT("P3-Lenient.png"));
            Wait = Now + 1.1;
            break;
        case 7:
            Key(EKeys::LeftMouseButton);
            break;
        case 8:
            Test.TestTrue(TEXT("19 mastered tap"),PC->LastResult.action==Action::BasicSlash && Last.Skill==&Combat::Basic);
            Move(150);
            Key(EKeys::E);
            Test.TestTrue(TEXT("20 no retraining"),!P.Training() && PC->Toast.Contains(TEXT("你已经掌握")));
            Shot(TEXT("P3-Tap.png"));
            break;
        default: return true;
        }
        return false;
    }
private:
    FAutomationTestBase& Test;
    int32 Step = 0;
    double Wait = 0, DiscoveryTime = 0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpinProgressTest,"Sephirah.P3.Progress",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)
bool FSpinProgressTest::RunTest(const FString& Parameters)
{
    ADD_LATENT_AUTOMATION_COMMAND(FSpinProgressSequence(*this));
    return true;
}
#endif

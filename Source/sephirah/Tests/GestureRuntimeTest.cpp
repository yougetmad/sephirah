#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GestureHUD.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "InputKeyEventArgs.h"
#include "sephirahPlayerController.h"

namespace
{
// Execute in the standalone training map. Wait for game ticks between input phases.
class FGestureInputSequence : public IAutomationLatentCommand
{
public:
    explicit FGestureInputSequence(FAutomationTestBase& InTest) : Test(InTest) {}

    bool Update() override
    {
        AsephirahPlayerController* PC = nullptr;
        for (const auto& Context : GEngine->GetWorldContexts())
        {
            UWorld* World = Context.World();
            if (World && World->WorldType == EWorldType::Game)
                PC = Cast<AsephirahPlayerController>(World->GetFirstPlayerController());
            if (PC) break;
        }
        if (!PC || !PC->GetPawn() || !PC->GetHUD<AGestureHUD>())
        {
            Test.AddError(TEXT("Expected the P1 controller, pawn and gesture HUD in a game world"));
            return true;
        }

        auto Key = [&](FKey K, EInputEvent E, float Value)
        {
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,E,Value));
        };
        if (Frame == 0)
            StartRotation = PC->GetControlRotation();
        if (Frame < 6)
            Key(EKeys::MouseX,IE_Axis,8);
        if (Frame == 8)
        {
            Baseline = FMath::FindDeltaAngleDegrees(StartRotation.Yaw, PC->GetControlRotation().Yaw);
            if (!Test.TestTrue(TEXT("Baseline look turns"),FMath::Abs(Baseline)>0.1)) return true;
            StartRotation = PC->GetControlRotation();
            StartLocation = PC->GetPawn()->GetActorLocation();
            Key(EKeys::F3,IE_Pressed,1);
            Key(EKeys::F3,IE_Released,0);
            Test.TestTrue(TEXT("F3 opens panel"),PC->IsGesturePanelVisible());
            Key(EKeys::LeftMouseButton,IE_Pressed,1);
            Key(EKeys::W,IE_Pressed,1);
        }
        if (Frame >= 8 && Frame < 14) Key(EKeys::MouseX,IE_Axis,8);
        if (Frame == 16)
        {
            Test.TestTrue(TEXT("Capturing"),PC->IsCapturingGesture());
            Test.TestTrue(TEXT("Captured relative mouse movement"),FMath::IsNearlyEqual(PC->GetGestureFeatures().rawCounts,48.,0.001));
            Test.TestTrue(TEXT("Same yaw as six uncaptured packets"),FMath::IsNearlyEqual(
                FMath::FindDeltaAngleDegrees(StartRotation.Yaw,PC->GetControlRotation().Yaw),Baseline,0.1));
            Test.TestTrue(TEXT("Walking during capture"),FVector::Dist2D(StartLocation,PC->GetPawn()->GetActorLocation())>1);
            FVector Location;
            FRotator View;
            PC->GetPlayerViewPoint(Location,View);
            Test.TestTrue(TEXT("Endpoint matches effective view"),PC->GetEndViewDirection().Equals(View.Vector(),0.0001));
            Key(EKeys::W,IE_Released,0);
            Key(EKeys::LeftMouseButton,IE_Released,0);
        }
        if (Frame == 18)
        {
            Test.TestFalse(TEXT("Release finished"),PC->IsCapturingGesture());
            Key(EKeys::LeftMouseButton,IE_Pressed,1);
            PC->FlushPressedKeys();
            Test.TestFalse(TEXT("Focus-loss flush cancels capture"),PC->IsCapturingGesture());
            Test.TestFalse(TEXT("No look lock after cancellation"),PC->IsLookInputIgnored());
            Key(EKeys::LeftMouseButton,IE_Pressed,1);
            Key(EKeys::LeftMouseButton,IE_Released,0);
        }
        if (Frame == 20)
        {
            Test.TestTrue(TEXT("Tap after cancellation"),PC->GetGestureResult().action==Gesture::Action::BasicSlash);
            Key(EKeys::LeftMouseButton,IE_Pressed,1);
            SpinStart=FPlatformTime::Seconds();
        }
        // Calibrate counts per degree against the same real Enhanced Input mapping.
        if (Frame>=20 && Frame<44) Key(EKeys::MouseX,IE_Axis,static_cast<float>(720.0/Baseline));
        if (Frame==45)
        {
            if (FPlatformTime::Seconds()-SpinStart<0.4) return false;
            Key(EKeys::LeftMouseButton,IE_Released,0);
        }
        if (Frame==48)
        {
            Test.TestTrue(TEXT("Complete horizontal turn in training room"),PC->GetGestureResult().action==Gesture::Action::SpinSlash);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Logs/P11-GesturePanel.png"),false,false);
            StartRotation=PC->GetControlRotation();
            Key(EKeys::MouseX,IE_Axis,8);
        }
        if (Frame==52)
        {
            Test.TestFalse(TEXT("Look continues after release"),PC->GetControlRotation().Equals(StartRotation,0.01));
            Key(EKeys::F3,IE_Pressed,1);
            Key(EKeys::F3,IE_Released,0);
            Test.TestFalse(TEXT("F3 closes panel"),PC->IsGesturePanelVisible());
            Key(EKeys::LeftMouseButton,IE_Pressed,1);
            Key(EKeys::MouseX,IE_Axis,25);
            Key(EKeys::MouseX,IE_Axis,-25);
        }
        if (Frame==54)
        {
            Key(EKeys::LeftMouseButton,IE_Released,0);
            Key(EKeys::LeftMouseButton,IE_Released,0);
        }
        if (Frame==56)
        {
            const auto& F = PC->GetGestureFeatures();
            Test.TestTrue(TEXT("Opposite packets retain counts without synthetic turn"),
                F.rawCounts==50 && F.pathLength<1 && PC->GetGestureResult().action==Gesture::Action::None);
            const FGuid Previous = PC->GetSkills().LastCast().Id;
            Key(EKeys::LeftMouseButton,IE_Pressed,1);
            Key(EKeys::LeftMouseButton,IE_Released,0);
            Key(EKeys::Escape,IE_Pressed,1);
            Key(EKeys::Escape,IE_Released,0);
            Test.TestTrue(TEXT("Escape clears pending release"),!PC->IsCapturingGesture() &&
                PC->GetSkills().LastCast().Id==Previous && !PC->IsLookInputIgnored());
            Key(EKeys::LeftMouseButton,IE_Pressed,1);
            PC->UnPossess();
            Test.TestTrue(TEXT("Unpossess cancels without input locks"),!PC->IsCapturingGesture() &&
                !PC->IsMoveInputIgnored() && !PC->IsLookInputIgnored());
            return true;
        }
        ++Frame;
        return false;
    }
private:
    FAutomationTestBase& Test;
    double Baseline = 0, SpinStart = 0;
    int32 Frame = 0;
    FRotator StartRotation{};
    FVector StartLocation{};
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGestureRuntimeTest, "Sephirah.P1.TrainingRoomInput",
    EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FGestureRuntimeTest::RunTest(const FString& Parameters)
{
    ADD_LATENT_AUTOMATION_COMMAND(FGestureInputSequence(*this));
    return true;
}
#endif

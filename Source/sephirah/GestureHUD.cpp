#include "GestureHUD.h"
#include "sephirahPlayerController.h"
#include "Engine/Canvas.h"

void AGestureHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* PC = Cast<AsephirahPlayerController>(GetOwningPlayerController());
    if (!Canvas || !PC || !PC->IsGesturePanelVisible()) return;

    const auto& F = PC->GetGestureFeatures();
    DrawRect(FLinearColor(0.012f,0.018f,0.025f,0.92f),12,12,445,336);
    float Y = 17;
    auto Row = [&](const FString& Text)
    {
        DrawText(Text,FLinearColor::White,22,Y);
        Y += 17;
    };
    Row(FString::Printf(TEXT("Capture: %s    Profile: %s"),PC->IsCapturingGesture()?TEXT("active"):TEXT("idle"),
        PC->GetGestureProfile()==Gesture::Profile::Strict?TEXT("Strict"):TEXT("Relaxed")));
    Row(FString::Printf(TEXT("Time %.3f s    Raw 2D %d    Valid 3D %d"),F.duration,
        static_cast<int>(PC->GetGesturePath().size()),F.sampleCount));
    Row(FString::Printf(TEXT("3D length %.2f cm    End distance %.2f cm"),F.pathLength,F.endpointDistance));
    Row(FString::Printf(TEXT("Straightness %.3f    Closure %.3f"),F.straightness,F.closureRatio));
    Row(FString::Printf(TEXT("Plane %s    Normal (%.2f, %.2f, %.2f)"),F.planeValid?TEXT("fit"):TEXT("n/a"),
        F.fittedPlaneNormal.x,F.fittedPlaneNormal.y,F.fittedPlaneNormal.z));
    Row(FString::Printf(TEXT("Plane error %.3f    Plane aspect %.2f"),F.planarityError,F.fittedPlaneAspectRatio));
    Row(FString::Printf(TEXT("Turn %.1f deg    Consistency %.3f    Radius CV %.3f"),
        F.signedAngularTravel,F.directionConsistency,F.radiusVariation));
    const auto Result = PC->IsCapturingGesture() ? PC->GetGesturePreview() : PC->GetGestureResult();
    Row(FString::Printf(TEXT("%s: %s"),PC->IsCapturingGesture()?TEXT("Preview"):TEXT("Result"),
        UTF8_TO_TCHAR(Gesture::Name(Result.action))));
    Row(TEXT("Last failure: ") + PC->GetGestureFailure());
    const auto Plot = [&](const Gesture::Path& Points,float X,const TCHAR* Label,FLinearColor Color)
    {
        DrawText(Label,Color,X,Y);
        if (Points.empty()) return;
        auto Lo=Points.front(), Hi=Lo;
        for (auto P : Points)
        {
            Lo={FMath::Min(Lo.x,P.x),FMath::Min(Lo.y,P.y)};
            Hi={FMath::Max(Hi.x,P.x),FMath::Max(Hi.y,P.y)};
        }
        double Scale=132.0/FMath::Max3(Hi.x-Lo.x,Hi.y-Lo.y,0.001);
        auto Screen=[&](Gesture::Point P){return FVector2D(X+72+(P.x-(Hi.x+Lo.x)/2)*Scale,
            Y+92-(P.y-(Hi.y+Lo.y)/2)*Scale);};
        auto Previous=Screen(Points.front());
        for (auto P : Points)
        {
            auto Next=Screen(P);
            DrawLine(Previous.X,Previous.Y,Next.X,Next.Y,Color,2);
            Previous=Next;
        }
    };
    Plot(PC->GetGesturePath(),22,TEXT("Raw mouse (counts)"),FLinearColor(0.2f,0.86f,1));
    Plot(F.projection,231,TEXT("Fitted plane (cm)"),FLinearColor(1,0.74f,0.32f));
}

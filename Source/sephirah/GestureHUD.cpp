#include "GestureHUD.h"
#include "sephirahPlayerController.h"
#include "Engine/Canvas.h"
#include "EngineUtils.h"
#include "TrainingDummy.h"

void AGestureHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* PC = Cast<AsephirahPlayerController>(GetOwningPlayerController());
    if (!Canvas || !PC) return;

    const auto& Skills = PC->GetSkills();
    const double Now = GetWorld()->GetTimeSeconds();
    const float CX = Canvas->SizeX * .5f;
    const float CY = Canvas->SizeY * .5f;
    const FLinearColor Back(.012f,.018f,.025f,.88f), Mint(.25f,1,.75f);
    DrawRect(FLinearColor::White,CX-2,CY-2,4,4);
    for (TActorIterator<ATrainingDummy> It(GetWorld()); It; ++It)
    {
        const int32 HP = It->CurrentHP();
        DrawRect(Back,CX-116,12,232,33);
        DrawText(FString::Printf(TEXT("Training Dummy    %d / %d   %s"),HP,Combat::MaxHP,
            HP ? TEXT("") : TEXT("Respawning")), FLinearColor::White,CX-108,15);
        DrawRect(Mint,CX-108,36,216.f*HP/Combat::MaxHP,4);
        break;
    }
    if (Now < Skills.FeedbackUntil())
    {
        DrawRect(Back,CX-148,Canvas->SizeY-46,296,28);
        DrawText(Skills.Feedback(),FLinearColor::White,CX-136,Canvas->SizeY-40);
    }
    const auto& Progress = PC->GetSpinProgress();
    auto Banner = [&](const FString& Text, float Top, float Opacity = 1.f)
    {
        float W = 0, H = 0;
        GetTextSize(Text,W,H,nullptr,1.25f);
        DrawRect(FLinearColor(.01f,.04f,.06f,.9f*Opacity),CX-W/2-14,Top,W+28,28);
        DrawText(Text,FLinearColor(.4f,1,.82f,Opacity),CX-W/2,Top+4,nullptr,1.25f);
    };
    if (PC->NearStation()) Banner(TEXT("[E]  训练设施"),Canvas->SizeY-80);
    if (Progress.Training()) Banner(Progress.ProgressText(),Canvas->SizeY-112);
    if (Now < PC->GetToastUntil())
        Banner(PC->GetToast(),Canvas->SizeY-144,FMath::Min(1.,(PC->GetToastUntil()-Now)*3));
    if (!PC->IsGesturePanelVisible()) return;

    const auto& Last = Skills.LastCast();
    const float Right = Canvas->SizeX - 294.f;
    float Line = 68;
    auto Stat = [&](const FString& Text)
    {
        DrawText(Text,Mint,Right,Line);
        Line += 18;
    };
    DrawRect(Back,Right-10,62,292,18*(13+Last.Hits.Num()));
    Stat(FString::Printf(TEXT("SpinSlash   %s"),Progress.Name()));
    Stat(FString::Printf(TEXT("Training   %s   %d/%d"),Progress.Training()?TEXT("active"):TEXT("off"),
        Progress.Count(),Combat::RequiredSpins));
    Stat(FString(TEXT("Change   ")) + Progress.Reason());
    Stat(FString::Printf(TEXT("Recognized   %s"),UTF8_TO_TCHAR(Gesture::Name(PC->GetGestureResult().action))));
    for (auto* S : {&Combat::Basic, &Combat::Spin})
    {
        const double CD = Skills.Remaining(*S,Now);
        Stat(FString::Printf(TEXT("%s   %s   %.2f / %.2f s"),S->Id, CD>0 ? TEXT("CD") : TEXT("ready"), CD, S->Cooldown));
    }
    Stat(TEXT("Last cast   ") + FString(Last.Skill ? Last.Skill->Id : TEXT("-")));
    if (Last.Skill)
    {
        Stat(Last.Id.ToString());
        Stat(FString::Printf(TEXT("%s   %.0f cm   %.0f deg"), Last.Skill->Area == Combat::EArea::Cone ?
            TEXT("Cone") : TEXT("Sphere"), Last.Skill->RangeCm,Last.Skill->TotalAngle));
        Stat(Last.Skill->Area == Combat::EArea::Cone ?
            FString::Printf(TEXT("Start view   %.3f   %.3f   %.3f"),Last.Direction.X,Last.Direction.Y,Last.Direction.Z) :
            FString(TEXT("Direction   all")));
        Stat(FString::Printf(TEXT("In range %d    Hit %d    Damage %d"),Last.Candidates,Last.Hits.Num(),Last.TotalDamage));
        for (const FString& Hit : Last.Hits) Stat(Hit);
        Stat(Skills.Feedback());
    }

    const auto& F = PC->GetGestureFeatures();
    DrawRect(Back,12,62,340,336);
    float Y = 67;
    auto Row = [&](const FString& Text)
    {
        DrawText(Text,FLinearColor::White,22,Y);
        Y += 17;
    };
    Row(FString::Printf(TEXT("Capture: %s    Profile: %s"),PC->IsCapturingGesture()?TEXT("active"):TEXT("idle"),
        PC->GetGestureProfile()==Gesture::Profile::Strict?TEXT("Strict"):TEXT("Lenient")));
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
    Plot(F.projection,190,TEXT("Fitted plane (cm)"),FLinearColor(1,0.74f,0.32f));
}

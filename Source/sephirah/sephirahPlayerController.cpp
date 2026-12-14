// Copyright Epic Games, Inc. All Rights Reserved.


#include "sephirahPlayerController.h"
#include "InputKeyEventArgs.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "sephirahCameraManager.h"
#include "Blueprint/UserWidget.h"
#include "sephirah.h"
#include "Widgets/Input/SVirtualJoystick.h"

AsephirahPlayerController::AsephirahPlayerController()
{
	// set the player camera manager class
	PlayerCameraManagerClass = AsephirahCameraManager::StaticClass();
}

void AsephirahPlayerController::BeginPlay()
{
	Super::BeginPlay();

	
	// only spawn touch controls on local player controllers
	if (IsLocalPlayerController() && ShouldUseTouchControls())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

		} else {

			UE_LOG(Logsephirah, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}
}

void AsephirahPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// Add Input Mapping Context
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

			// only add these IMCs if we're not using mobile touch input
			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}
		}
	}
	
}

bool AsephirahPlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}

Gesture::Profile AsephirahPlayerController::GetGestureProfile() const
{
    return bRelaxedProfile ? Gesture::Profile::Relaxed : Gesture::Profile::Strict;
}

bool AsephirahPlayerController::InputKey(const FInputKeyEventArgs& Params)
{
    if (IsLocalPlayerController() && GetPawn() && !IsPaused())
    {
        if (Params.Key == EKeys::F3 && Params.Event == IE_Pressed)
        {
            bGesturePanel = !bGesturePanel;
            return true;
        }
        if (Params.Key == EKeys::LeftMouseButton)
        {
            if ((!bCapturing || bReleasePending) && (Params.Event == IE_Pressed || Params.Event == IE_DoubleClick))
            {
                if (bReleasePending) FinishCapture();
                StartTime = FPlatformTime::Seconds();
                Points.assign(1, {});
                SpatialPoints.clear();
                ViewSamples.Reset();
                RawLength = 0;
                Features = {};
                PendingDelta = FVector2D::ZeroVector;
                bInvalidCapture = false;
                bCapturing = true;
                SampleCamera(StartTime);
            }
            else if (bCapturing && Params.Event == IE_Released)
            {
                LastDuration = FPlatformTime::Seconds() - StartTime;
                bReleasePending = true;
            }
            return true;
        }
        if (bCapturing && !bReleasePending && (Params.Key == EKeys::MouseX || Params.Key == EKeys::MouseY))
        {
            // Combine paired axis packets before committing a 2D sample.
            double& Axis = Params.Key == EKeys::MouseX ? PendingDelta.X : PendingDelta.Y;
            Axis += Params.AmountDepressed;
            RawLength += FMath::Abs(Params.AmountDepressed);
        }
    }
    return Super::InputKey(Params);
}

void AsephirahPlayerController::SampleCamera(double Timestamp)
{
    FVector Location;
    FRotator Rotation;
    GetPlayerViewPoint(Location, Rotation);
    const FQuat Q = Rotation.Quaternion();
    const FVector Forward = Q.GetForwardVector();
    const FVector Origin = ViewSamples.IsEmpty() ? Location : ViewSamples[0].Location;
    const FVector P = Origin + GestureConfig.radiusCm * Forward;
    if (P.ContainsNaN() || Q.ContainsNaN() || Location.ContainsNaN() ||
        PendingDelta.ContainsNaN() || !FMath::IsFinite(RawLength) ||
        ViewSamples.Num() >= GestureConfig.maxPoints)
    {
        bInvalidCapture = true;
        Features = {};
        return;
    }
    if (ViewSamples.IsEmpty() || !PendingDelta.IsZero() ||
        !ViewSamples.Last().Rotation.Equals(Q, 1.e-9) || bReleasePending)
    {
        ViewSamples.Add(FViewSample{Timestamp, PendingDelta, Location, Q, Forward, Q.GetRightVector(), Q.GetUpVector()});
        SpatialPoints.push_back({P.X,P.Y,P.Z});
        if (!PendingDelta.IsZero())
        {
            const auto Previous = Points.back();
            Points.push_back({Previous.x + PendingDelta.X, Previous.y + PendingDelta.Y});
        }
    }
    PendingDelta = FVector2D::ZeroVector;
}

void AsephirahPlayerController::UpdateCameraManager(float DeltaSeconds)
{
    Super::UpdateCameraManager(DeltaSeconds);
    if (!bCapturing) return;
    const double Now = FPlatformTime::Seconds();
    if (!bInvalidCapture) SampleCamera(Now);
    if (bReleasePending) FinishCapture();
    else if (bGesturePanel && !bInvalidCapture)
        Features = Gesture::Analyze(SpatialPoints, Now - StartTime, RawLength, GestureConfig);
}

void AsephirahPlayerController::FinishCapture()
{
    Features = bInvalidCapture ? Gesture::Features{} :
        Gesture::Analyze(SpatialPoints, LastDuration, RawLength, GestureConfig);
    LastResult = Gesture::Recognize(Features, GetGestureProfile(), GestureConfig);
    if (*LastResult.reason) LastFailure = UTF8_TO_TCHAR(LastResult.reason);
    bCapturing = bReleasePending = false;
    if (APawn* Caster = GetPawn())
        Skills.Execute(*Caster, Combat::Resolve(LastResult.action), GetStartViewDirection(), bGesturePanel);
}

void AsephirahPlayerController::PreProcessInput(float DeltaTime, bool bGamePaused)
{
    Super::PreProcessInput(DeltaTime, bGamePaused);
    if (bGamePaused) CancelGesture();
}

void AsephirahPlayerController::CancelGesture()
{
    if (!bCapturing) return;
    bCapturing = false;
    bReleasePending = false;
    SpatialPoints.clear();
    ViewSamples.Reset();
    Features = {};
    PendingDelta = FVector2D::ZeroVector;
    Points.clear();
    LastDuration = 0;
    LastResult = {};
    LastFailure = TEXT("Capture canceled");
}

void AsephirahPlayerController::FlushPressedKeys()
{
    CancelGesture();
    Super::FlushPressedKeys();
}

void AsephirahPlayerController::OnUnPossess()
{
    CancelGesture();
    Super::OnUnPossess();
}

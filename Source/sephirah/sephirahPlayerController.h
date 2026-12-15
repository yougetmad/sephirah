// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Combat/SkillExecutor.h"
#include "Combat/SkillProgress.h"
#include "sephirahPlayerController.generated.h"

class UInputMappingContext;
class UUserWidget;

/**
 *  Simple first person Player Controller
 *  Manages the input mapping context.
 *  Overrides the Player Camera Manager class.
 */
UCLASS(abstract, config="Game")
class SEPHIRAH_API AsephirahPlayerController : public APlayerController
{
	GENERATED_BODY()
	
public:

	/** Constructor */
	AsephirahPlayerController();

    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    virtual void FlushPressedKeys() override;
    virtual void PreProcessInput(float DeltaTime, bool bGamePaused) override;
    virtual void UpdateCameraManager(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void OnUnPossess() override;

    const Combat::FSkillExecutor& GetSkills() const { return Skills; }
    bool IsGesturePanelVisible() const { return bGesturePanel; }
    bool IsCapturingGesture() const { return bCapturing; }
    const Gesture::Path& GetGesturePath() const { return Points; }
    const Gesture::Features& GetGestureFeatures() const { return Features; }
    struct FViewSample
    {
        double Timestamp;
        FVector2D RawMouseDelta;
        FVector Location;
        FQuat Rotation;
        FVector Forward, Right, Up;
    };
    const TArray<FViewSample>& GetViewDirectionSamples() const { return ViewSamples; }
    FVector GetStartViewDirection() const { return ViewSamples.IsEmpty() ? FVector::ZeroVector : ViewSamples[0].Forward; }
    FVector GetEndViewDirection() const { return ViewSamples.IsEmpty() ? FVector::ZeroVector : ViewSamples.Last().Forward; }
    const Gesture::SpatialPath& GetReconstructedGesturePath() const { return SpatialPoints; }
    Gesture::Result GetGesturePreview() const { return Gesture::Recognize(Features, GetGestureProfile(), GestureConfig); }
    const Gesture::Result& GetGestureResult() const { return LastResult; }
    const FString& GetGestureFailure() const { return LastFailure; }
    Gesture::Profile GetGestureProfile() const;

private:
    friend class FSpinProgressSequence;
    void SampleCamera(double Timestamp);
    void FinishCapture();
    void CancelGesture();
    Combat::FSkillExecutor Skills;
    Gesture::Settings GestureConfig;
    Gesture::Path Points;
    FVector2D PendingDelta = FVector2D::ZeroVector;
    TArray<FViewSample> ViewSamples;
    Gesture::SpatialPath SpatialPoints;
    Gesture::Features Features;
    double RawLength = 0;
    bool bReleasePending = false;
    double StartTime = 0, LastDuration = 0;
    bool bCapturing = false, bGesturePanel = false, bInvalidCapture = false;
    Gesture::Result LastResult;
    FString LastFailure;

public:
    const Combat::FSpinProgress& GetSpinProgress() const { return Progress; }
    bool NearStation() const;
    const FString& GetToast() const { return Toast; }
    double GetToastUntil() const { return ToastUntil; }

private:
    void NotifyProgress(FString Text);
    Combat::FSpinProgress Progress;
    TWeakObjectPtr<AActor> Station;
    FString Toast;
    double ToastUntil = 0;
protected:

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	/** Mobile controls widget to spawn */
	UPROPERTY(EditAnywhere, Category="Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** Pointer to the mobile controls widget */
	UPROPERTY()
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** If true, the player will use UMG touch controls even if not playing on mobile platforms */
	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Input mapping context setup */
	virtual void SetupInputComponent() override;

	/** Returns true if the player should use UMG touch controls */
	bool ShouldUseTouchControls() const;
};

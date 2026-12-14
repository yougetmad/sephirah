#pragma once

#include "Combat/CombatTarget.h"
#include "Combat/SkillConfig.h"
#include "GameFramework/Actor.h"
#include "TrainingDummy.generated.h"

UCLASS()
class SEPHIRAH_API ATrainingDummy : public AActor, public ICombatTarget
{
    GENERATED_BODY()

public:
    ATrainingDummy();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Training")
    int32 Health = Combat::MaxHP;

    FVector CombatPoint() const override { return GetActorLocation() + FVector::UpVector * Combat::TargetHeight; }
    int32 CurrentHP() const override { return Health; }
    int32 ApplyDamage(int32 Amount, const FGuid& CastId) override;

private:
    void BeginPlay() override;
    void EndFlash();
    void Respawn();
    FTransform SpawnPose;
    FGuid LastHit;
    FTimerHandle FlashTimer, RespawnTimer;
    UPROPERTY()
    TArray<TObjectPtr<UMaterialInstanceDynamic>> Materials;
    TArray<FLinearColor> OriginalColors;
};

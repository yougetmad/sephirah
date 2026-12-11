#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrainingDummy.generated.h"

UCLASS()
class SEPHIRAH_API ATrainingDummy : public AActor
{
    GENERATED_BODY()

public:
    ATrainingDummy();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Training")
    int32 Health = 100;
};

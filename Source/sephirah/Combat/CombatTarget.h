#pragma once
#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CombatTarget.generated.h"

UINTERFACE(meta=(CannotImplementInterfaceInBlueprint))
class UCombatTarget : public UInterface
{
    GENERATED_BODY()
};

class ICombatTarget
{
    GENERATED_BODY()
public:
    virtual FVector CombatPoint() const = 0;
    virtual int32 CurrentHP() const = 0;
    // Return actual damage after clamping, or zero for an ignored hit.
    virtual int32 ApplyDamage(int32 Amount, const FGuid& CastId) = 0;
};

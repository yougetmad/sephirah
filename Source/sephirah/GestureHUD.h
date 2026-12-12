#pragma once

#include "GameFramework/HUD.h"
#include "GestureHUD.generated.h"

UCLASS()
class AGestureHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

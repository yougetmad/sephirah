#include "TrainingDummy.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ATrainingDummy::ATrainingDummy()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Base")));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

    static ConstructorHelpers::FObjectFinder<UMaterialInterface> DummyMaterial(TEXT("/Game/FirstPerson/Materials/MI_TrainingDummy.MI_TrainingDummy"));

    auto AddPart = [this](FName Name, UStaticMesh* Mesh, float Height, FVector Scale)
    {
        UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Part->SetupAttachment(GetRootComponent());
        Part->SetStaticMesh(Mesh);
        Part->SetMaterial(0, DummyMaterial.Object);
        Part->SetRelativeLocation(FVector(0, 0, Height));
        Part->SetRelativeScale3D(Scale);
    };

    AddPart(TEXT("Post"), Cylinder.Object, 45, FVector(0.18, 0.18, 0.9));
    AddPart(TEXT("Torso"), Cylinder.Object, 110, FVector(0.48, 0.60, 0.86));
    AddPart(TEXT("Head"), Sphere.Object, 166, FVector(0.32));
}

void ATrainingDummy::BeginPlay()
{
    Super::BeginPlay();
    SpawnPose = GetActorTransform();
    Health = Combat::MaxHP;
    for (auto* Part : TInlineComponentArray<UStaticMeshComponent*>(this))
    {
        if (auto* Material = Part->CreateDynamicMaterialInstance(0))
        {
            Materials.Add(Material);
            OriginalColors.Add(Material->K2_GetVectorParameterValue(TEXT("Base Color")));
        }
    }
}

int32 ATrainingDummy::ApplyDamage(int32 Amount, const FGuid& CastId)
{
    if (Health <= 0 || Amount <= 0 || !CastId.IsValid() || CastId == LastHit) return 0;
    LastHit = CastId;
    const int32 Applied = FMath::Min(Health, Amount);
    Health -= Applied;
    for (const auto& Material : Materials)
        Material->SetVectorParameterValue(TEXT("Base Color"), Health ? FLinearColor(5,2,1) : FLinearColor(6,.05f,0));
    GetWorldTimerManager().SetTimer(FlashTimer, this, &ATrainingDummy::EndFlash, Combat::FlashSeconds);
    if (!Health)
    {
        SetActorEnableCollision(false);
        GetWorldTimerManager().SetTimer(RespawnTimer, this, &ATrainingDummy::Respawn, Combat::RespawnSeconds);
    }
    return Applied;
}

void ATrainingDummy::EndFlash()
{
    for (int32 I = 0; I < Materials.Num(); ++I)
        Materials[I]->SetVectorParameterValue(TEXT("Base Color"), OriginalColors[I]);
    if (!Health) SetActorHiddenInGame(true);
}

void ATrainingDummy::Respawn()
{
    SetActorTransform(SpawnPose);
    Health = Combat::MaxHP;
    SetActorHiddenInGame(false);
    SetActorEnableCollision(true);
}

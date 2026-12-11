#include "TrainingDummy.h"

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

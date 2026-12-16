#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "SnookerPhysicsLab.generated.h"

class UBoxComponent;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;
class USnookerLabTrajectoryComponent;
class USnookerPhysicsSubsystem;
namespace Snooker { struct PhysicsSnapshot; struct TableGeometry; }

/** A shared experiment table. The map embeds the standalone lab's serialized inputs. */
UCLASS()
class SNOOKERPHYSICSUE_API ASnookerPhysicsLab : public AActor
{
    GENERATED_BODY()

public:
    ASnookerPhysicsLab();
    const UBoxComponent* GetWalkBlocker() const { return WalkBlocker; }
    bool StartPreset(const FString& Name, FString& OutError);
    bool SetLabView(const FString& Name);
    bool SelectLabFrame(const FString& Argument);
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(EditInstanceOnly, Category = "Snooker|Lab")
    FString BundleText;

    UPROPERTY(EditInstanceOnly, Category = "Snooker|Lab")
    TMap<FString, FString> InitialSnapshots;

    UPROPERTY(EditInstanceOnly, Category = "Snooker|Lab")
    TMap<FString, FString> ShotInputs;

protected:
    virtual void BeginPlay() override;
#if WITH_EDITOR
    virtual void PostRegisterAllComponents() override;
    virtual void OnConstruction(const FTransform& Transform) override;
#endif

private:
    UStaticMeshComponent* AddShape(UStaticMesh* Mesh, FName Tag, const FLinearColor& Color,
        const FVector& Position, const FVector& Dimensions, const FRotator& Rotation = FRotator::ZeroRotator);
    void BuildTable(const Snooker::TableGeometry& Geometry);
    void ShowSnapshot(const Snooker::PhysicsSnapshot& Snapshot);
#if WITH_EDITOR
    void RefreshEditorTable();
    FString EditorPreviewBundle;
#endif

    UPROPERTY(Transient) TObjectPtr<UBoxComponent> WalkBlocker;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Cylinder;
    UPROPERTY() TObjectPtr<UStaticMesh> Sphere;
    UPROPERTY() TObjectPtr<UMaterialInterface> DisplayMaterial;
    UPROPERTY(Transient) TObjectPtr<USnookerPhysicsSubsystem> Physics;
    UPROPERTY(Transient) TObjectPtr<USnookerLabTrajectoryComponent> Trajectory;
    UPROPERTY(Transient) TMap<uint32, TObjectPtr<UStaticMeshComponent>> BallMeshes;
};

UCLASS()
class SNOOKERPHYSICSUE_API ASnookerPhysicsLabGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ASnookerPhysicsLabGameMode();
    virtual void InitializeHUDForPlayer_Implementation(APlayerController* NewPlayer) override;
};

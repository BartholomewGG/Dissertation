#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "GameFramework/Actor.h"
#include "TV.h"
#include "Monster.h"
#include "LevelManager.generated.h"

class AExit;
class UBoxComponent;
class USceneComponent;
class UTextRenderComponent;
class UPrimitiveComponent;

UCLASS()
class DISSERTATION_API ALevelManager : public AActor
{
	GENERATED_BODY()

public:
	ALevelManager();
	virtual void OnConstruction(const FTransform& Transform) override;

	// Root for interaction helpers / child components
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LevelManager|Components")
	USceneComponent* SceneRoot = nullptr;

	// Optional manager interaction area
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LevelManager|Interaction")
	UBoxComponent* InteractionZone = nullptr;

	// World-space prompt that appears while the player is in range
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LevelManager|Interaction")
	UTextRenderComponent* InteractionPromptTextRender = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Interaction")
	FKey InteractionKey = EKeys::E;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Interaction")
	FText InteractionPromptText = FText::FromString(TEXT("Press E"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Interaction")
	FVector InteractionPromptLocationOffset = FVector(0.0f, 0.0f, 120.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Interaction")
	FRotator InteractionPromptRotationOffset = FRotator(0.0f, 180.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Interaction", meta = (ClampMin = "1.0"))
	float InteractionPromptWorldSize = 32.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Interaction")
	FColor InteractionPromptColor = FColor::White;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LevelManager|Interaction")
	bool bPlayerInInteractionRange = false;

	// TVs currently controlled by this manager. Auto-filled at BeginPlay if empty.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|TVs")
	TArray<ATV*> TVs;

	// Number of TVs required for the exit to count as a success.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Exit", meta = (ClampMin = "1"))
	int32 RequiredTVsForExit = 2;

	// Runtime count of currently active TVs.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|TVs")
	int32 TVsOnCount = 0;

	// True when TVsOnCount >= RequiredTVsForExit.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Exit")
	bool bIsExitActive = false;

	// Exit reference. Auto-found if left null.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Exit")
	AExit* Exit = nullptr;

	// Legacy/single next level name. Kept in case older Exit logic still calls LoadNextLevel.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Exit")
	FName NextLevelName;

	// Level loaded when the exit succeeds.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Exit")
	FName WinLevelName = FName(TEXT("win"));

	// Level loaded when the exit fails.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Exit")
	FName LoseLevelName = FName(TEXT("lose"));

	// Reference to Monster. Optional if you place one in the level.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Monster")
	AMonster* Monster = nullptr;

	// Monster class to spawn if Monster is not already assigned/placed.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Monster")
	TSubclassOf<AMonster> MonsterClass;

	// True once the monster has been spawned/enabled.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Monster")
	bool bIsMonsterSpawned = false;

	// Fallback spawn location if no spawn point actor is assigned.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Monster")
	FVector MonsterSpawnLocation = FVector::ZeroVector;

	// Preferred spawn point actor placed in level.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Monster")
	AActor* MonsterSpawnPointActor = nullptr;

	// Existing placed sound actor in the level.
	// Drag an Ambient Sound actor / actor containing an AudioComponent into this field.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Monster|Audio")
	AActor* MonsterSpawnPlacedSoundActor = nullptr;

	// If true, the placed sound restarts from the beginning when the monster spawns.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Monster|Audio")
	bool bRestartMonsterSpawnPlacedSound = true;

	// If true, the placed sound can only be triggered once.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Monster|Audio")
	bool bPlayMonsterSpawnPlacedSoundOnlyOnce = true;

	// Full game duration, currently reserved for later use.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Game")
	float GameDuration = 600.0f;

	// Timer-based monster spawn fallback.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LevelManager|Game")
	float MonsterSpawnTime = 300.0f;

	UFUNCTION(BlueprintCallable, Category = "LevelManager|TVs")
	void RefreshTVList();

	UFUNCTION(BlueprintCallable, Category = "LevelManager|TVs")
	void RefreshTVCountAndExitState();

	// Optional hook for updated TVs to call when first turned on.
	UFUNCTION(BlueprintCallable, Category = "LevelManager|TVs")
	void NotifyTVTurnedOn(ATV* TV);

	UFUNCTION(BlueprintPure, Category = "LevelManager|Exit")
	bool IsExitRequirementMet() const;

	UFUNCTION(BlueprintPure, Category = "LevelManager|Exit")
	bool IsExitInteractable() const;

	UFUNCTION(BlueprintPure, Category = "LevelManager|Monster")
	bool IsMonsterCurrentlyChasing() const;

	UFUNCTION(BlueprintCallable, Category = "LevelManager|Monster")
	void SpawnMonster();

	UFUNCTION(BlueprintCallable, Category = "LevelManager|Monster|Audio")
	void PlayMonsterSpawnPlacedSound();

	UFUNCTION(BlueprintCallable, Category = "LevelManager|Exit")
	void LoadNextLevel();

	UFUNCTION(BlueprintCallable, Category = "LevelManager|Exit")
	void LoadWinLevel();

	UFUNCTION(BlueprintCallable, Category = "LevelManager|Exit")
	void LoadLoseLevel();

	// Interaction performed while the player is inside the manager's zone.
	UFUNCTION(BlueprintCallable, Category = "LevelManager|Interaction")
	void Interact();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnInteractionZoneBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnInteractionZoneEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

public:
	virtual void Tick(float DeltaTime) override;

private:
	float GameTimer = 0.0f;

	// First-TV trigger guard. Separate from bIsMonsterSpawned so this trigger fires once.
	bool bHasTriggeredFirstTVOnSpawn = false;
	bool bHasPlayedMonsterSpawnPlacedSound = false;

	void AssignRuntimeReferencesToTVs();
	void LoadNamedLevel(FName LevelName);
	void RefreshInteractionPromptTextRender();
	void UpdateInteractionPromptVisibility();
	void UpdateInteractionPromptFacing();
};

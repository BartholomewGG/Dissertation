#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "GameFramework/Actor.h"
#include "TV.generated.h"

class AMonster;
class ALevelManager;
class ADissertationCharacter;
class UAudioComponent;
class UBoxComponent;
class USphereComponent;
class UChildActorComponent;
class UPrimitiveComponent;
class USceneComponent;
class USoundBase;
class ULightComponent;
class UTextRenderComponent;

UCLASS()
class DISSERTATION_API ATV : public AActor
{
	GENERATED_BODY()

public:
	ATV();
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TV")
	AMonster* Monster = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TV")
	ALevelManager* LevelManager = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TV")
	TSubclassOf<AActor> TVBlueprintClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TV")
	AActor* TVObject = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "TV|Lighting")
	TSubclassOf<AActor> TVLightBlueprintClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TV|Lighting")
	AActor* TVLightObject = nullptr;

	UPROPERTY(Transient, VisibleInstanceOnly, BlueprintReadOnly, Category = "TV|Lighting")
	ULightComponent* TVLightComponent = nullptr;

	UFUNCTION(BlueprintCallable, Category = "TV")
	void FindMonsterInLevel();

	UFUNCTION(BlueprintCallable, Category = "TV")
	void FindLevelManagerInLevel();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TV")
	bool bIsTVOn = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TV|Interaction")
	bool bPlayerInRange = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TV|Interaction")
	FKey InteractionKey = EKeys::E;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TV|Interaction")
	int32 OutlineStencilValue = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TV|Interaction")
	FText InteractionPromptText = FText::FromString(TEXT("Press E"));

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TV|Interaction")
	UTextRenderComponent* InteractionPromptTextRender = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TV|Interaction")
	FVector InteractionPromptLocationOffset = FVector(0.0f, 0.0f, 120.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TV|Interaction")
	FRotator InteractionPromptRotationOffset = FRotator(0.0f, 180.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TV|Interaction", meta = (ClampMin = "1.0"))
	float InteractionPromptWorldSize = 32.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TV|Interaction")
	FColor InteractionPromptColor = FColor::White;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TV")
	USceneComponent* SceneRoot = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TV")
	UBoxComponent* InteractionBox = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TV")
	ADissertationCharacter* PlayerCharacter = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TV|Audio")
	USoundBase* ActivationSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TV|Audio")
	USoundBase* MonsterDeactivateSound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TV|Audio")
	USoundBase* ActiveLoopSound = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TV|Audio")
	UAudioComponent* ActiveLoopAudioComponent = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TV|Lighting")
	FLinearColor ActiveLightColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TV|Lighting", meta = (ClampMin = "1.0"))
	float ActiveLightIntensityMultiplier = 1.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "TV|Lighting")
	bool bHideLightWhenTVIsOff = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TV|Lighting")
	FLinearColor CachedDefaultLightColor = FLinearColor::Black;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TV|Lighting")
	float CachedDefaultLightIntensity = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TV|Lighting")
	bool bHasCachedDefaultLightState = false;

	UFUNCTION(BlueprintCallable, Category = "TV")
	void ToggleTV();

	UFUNCTION(BlueprintCallable, Category = "TV")
	void UntoggleTV();

	UFUNCTION(BlueprintCallable, Category = "TV")
	void TimeoutUntoggleTV();

	UFUNCTION(BlueprintCallable, Category = "TV")
	void MonsterTurnOffTV();

	UFUNCTION(BlueprintCallable, Category = "TV|Interaction")
	void Interact();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TV")
	USphereComponent* DetectionSphere = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TV")
	UChildActorComponent* TVChildActor = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TV|Lighting")
	UChildActorComponent* TVLightChildActor = nullptr;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UFUNCTION()
	void OnDetectionOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnDetectionOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	void SetTVOutlineEnabled(bool bEnabled);
	void RefreshTVObjectReference();
	void RefreshTVLightReference();
	void CacheDefaultLightState();
	void ApplyCurrentLightState();
	void RefreshInteractionPromptTextRender();
	void UpdateInteractionPromptVisibility();
	void UpdateInteractionPromptFacing();
	void PlayTVStateSound(USoundBase* SoundToPlay) const;
	void StartActiveLoop();
	void StopActiveLoop();

public:
	virtual void Tick(float DeltaTime) override;
};

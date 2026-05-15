#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "GameFramework/Actor.h"
#include "Exit.generated.h"

class UBoxComponent;
class UTextRenderComponent;
class ALevelManager;
class ADissertationCharacter;
class UPrimitiveComponent;

UCLASS()
class DISSERTATION_API AExit : public AActor
{
	GENERATED_BODY()

public:
	AExit();
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exit")
	UBoxComponent* ExitBox = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exit")
	ALevelManager* LevelManager = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exit|Interaction")
	FKey InteractionKey = EKeys::E;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Exit|Interaction")
	bool bPlayerInRange = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exit|Interaction")
	FText InteractionPromptText = FText::FromString(TEXT("Press E"));

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Exit|Interaction")
	UTextRenderComponent* InteractionPromptTextRender = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exit|Interaction")
	FVector InteractionPromptLocationOffset = FVector(0.0f, 0.0f, 140.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exit|Interaction")
	FRotator InteractionPromptRotationOffset = FRotator(0.0f, 180.0f, 0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exit|Interaction", meta = (ClampMin = "1.0"))
	float InteractionPromptWorldSize = 32.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exit|Interaction")
	FColor InteractionPromptColor = FColor::White;

	UFUNCTION(BlueprintCallable, Category = "Exit|Interaction")
	void Interact();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

public:
	virtual void Tick(float DeltaTime) override;

private:
	void FindLevelManagerInLevel();
	void RefreshInteractionPromptTextRender();
	void UpdateInteractionPromptVisibility();
	void UpdateInteractionPromptFacing();
};

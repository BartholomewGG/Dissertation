#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EndingSound.generated.h"

class USoundBase;
class UAudioComponent;

UCLASS()
class DISSERTATION_API AEndingSound : public AActor
{
	GENERATED_BODY()

public:
	AEndingSound();

protected:
	virtual void BeginPlay() override;

	// Plays instantly when this actor begins play / the level loads.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending Sound|Immediate")
	USoundBase* ImmediateSoundToPlay = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending Sound|Immediate")
	float ImmediateVolumeMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending Sound|Immediate")
	float ImmediatePitchMultiplier = 1.0f;

	// Plays after the random delay. When this sound finishes, the game exits.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending Sound|Delayed Exit")
	USoundBase* DelayedExitSoundToPlay = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending Sound|Delayed Exit", meta = (ClampMin = "0.0"))
	float MinDelayBeforeExitSound = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending Sound|Delayed Exit", meta = (ClampMin = "0.0"))
	float MaxDelayBeforeExitSound = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending Sound|Delayed Exit")
	float DelayedExitVolumeMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending Sound|Delayed Exit")
	float DelayedExitPitchMultiplier = 1.0f;

	// If no delayed exit sound is assigned, quit after the delay rather than doing nothing.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ending Sound|Delayed Exit")
	bool bQuitIfDelayedExitSoundMissing = false;

private:
	FTimerHandle DelayedExitSoundTimerHandle;

	UPROPERTY()
	UAudioComponent* DelayedExitAudioComponent = nullptr;

	void PlayImmediateSound();
	void PlayDelayedExitSound();

	UFUNCTION()
	void HandleDelayedExitSoundFinished();

	void QuitGame();
};

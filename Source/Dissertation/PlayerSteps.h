#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "PlayerSteps.generated.h"

class UAudioComponent;
class USceneComponent;
class ADissertationCharacter;

UCLASS()
class DISSERTATION_API APlayerSteps : public AActor
{
	GENERATED_BODY()

public:
	APlayerSteps();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	// Plays one footstep instance
	void PlayFootstep();

	// Accumulator for timing steps
	float FootstepAccumulator = 0.f;

public:
	// Root
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Audio")
	USceneComponent* Root = nullptr;

	// Optional: kept for convenience if you later want parameter control.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Audio")
	UAudioComponent* FootstepsAudioComponent = nullptr;

	// Footstep sound to play (SoundCue or MetaSound Source are both USoundBase)
	UPROPERTY(EditAnywhere, Category = "Audio|Footsteps")
	USoundBase* FootstepSound = nullptr;

	// Attenuation for spatialization + occlusion (optional)
	UPROPERTY(EditAnywhere, Category = "Audio|Footsteps")
	USoundAttenuation* FootstepAttenuation = nullptr;

	UPROPERTY(EditAnywhere, Category = "Audio|Footsteps")
	float FootstepVolume = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Audio|Footsteps")
	float FootstepPitch = 1.0f;

	// Step timing uses distance-per-step: Interval = StepDistanceCm / SpeedCmPerSec (clamped).
	UPROPERTY(EditAnywhere, Category = "Audio|Footsteps")
	float StepDistanceCm = 175.f;

	// Don’t play steps below this speed (cm/s)
	UPROPERTY(EditAnywhere, Category = "Audio|Footsteps")
	float MinSpeedForFootsteps = 10.f;

	// Clamp computed interval
	UPROPERTY(EditAnywhere, Category = "Audio|Footsteps")
	float MinFootstepInterval = 0.18f;

	UPROPERTY(EditAnywhere, Category = "Audio|Footsteps")
	float MaxFootstepInterval = 0.90f;

	// Reference to player character parent (auto-filled)
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Audio")
	ADissertationCharacter* PlayerCharacter = nullptr;

	float FootstepNoiseMaxRange = 1400.f;     // how far AI can hear a "full" step
	float FootstepNoiseBaseLoudness = 1.0f;   // 1.0 = normal, <1 quieter
	float CrouchLoudnessMultiplier = 0.35f;   // crouch quieter
	float WalkSpeedForLoudness = 200.f;       // cm/s
	float RunSpeedForLoudness = 600.f;        // cm/s
};
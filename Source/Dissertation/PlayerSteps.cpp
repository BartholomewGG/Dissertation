#include "PlayerSteps.h"

#include "DissertationCharacter.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Perception/AISense_Hearing.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"

APlayerSteps::APlayerSteps()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	FootstepsAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("FootstepsAudio"));
	FootstepsAudioComponent->SetupAttachment(RootComponent);
	FootstepsAudioComponent->bAutoActivate = false;
	FootstepsAudioComponent->bAutoDestroy = false;
}

void APlayerSteps::BeginPlay()
{
	Super::BeginPlay();

	// Robustly resolve the player character we are attached/owned by
	AActor* Candidate = GetOwner();
	if (!Candidate)
	{
		Candidate = GetAttachParentActor();
	}
	if (!Candidate)
	{
		Candidate = UGameplayStatics::GetPlayerCharacter(this, 0);
	}

	PlayerCharacter = Cast<ADissertationCharacter>(Candidate);

	if (!PlayerCharacter)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayerSteps: PlayerCharacter not found. Owner=%s AttachParent=%s"),
			*GetNameSafe(GetOwner()), *GetNameSafe(GetAttachParentActor()));
	}

	if (!FootstepSound)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayerSteps: FootstepSound is not assigned (nothing will play)."));
	}

	FootstepAccumulator = 0.f;
}

void APlayerSteps::PlayFootstep()
{
	if (!FootstepSound || !GetWorld())
	{
		return;
	}

	// Play at the player location (listener is also player, but this is useful if others need to hear it later)
	const FVector Loc = PlayerCharacter ? PlayerCharacter->GetActorLocation() : GetActorLocation();

	UGameplayStatics::PlaySoundAtLocation(
		this,
		FootstepSound,
		Loc,
		FRotator::ZeroRotator,
		FootstepVolume,
		FootstepPitch,
		0.0f,
		FootstepAttenuation
	);

	if (PlayerCharacter)
	{
		float Loudness = FootstepNoiseBaseLoudness;

		const FVector V = PlayerCharacter->GetVelocity();
		const float Speed2D = FVector(V.X, V.Y, 0.f).Size();

		// Map speed -> loudness (walk quieter, run louder)
		const float SpeedAlpha = FMath::GetMappedRangeValueClamped(
			FVector2D(WalkSpeedForLoudness, RunSpeedForLoudness),
			FVector2D(0.4f, 1.0f),
			Speed2D
		);
		Loudness *= SpeedAlpha;

		if (UCharacterMovementComponent* Move = PlayerCharacter->GetCharacterMovement())
		{
			if (Move->IsCrouching())
			{
				Loudness *= CrouchLoudnessMultiplier;
			}
		}

		const float MaxRange = FootstepNoiseMaxRange * Loudness;

		UAISense_Hearing::ReportNoiseEvent(
			GetWorld(),
			PlayerCharacter->GetActorLocation(),
			Loudness,
			PlayerCharacter,     // Instigator (important)
			MaxRange,
			FName("Footstep")    // Tag so the monster can filter
		);
	}
}

void APlayerSteps::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!PlayerCharacter || !FootstepSound)
	{
		FootstepAccumulator = 0.f;
		return;
	}

	// Ignore vertical velocity (jump/fall). 2D speed gives better step cadence.
	const FVector Vel = PlayerCharacter->GetVelocity();
	const float SpeedCmPerSec = FVector(Vel.X, Vel.Y, 0.f).Size();

	// Optional: only step while grounded
	if (UCharacterMovementComponent* MoveComp = PlayerCharacter->GetCharacterMovement())
	{
		if (!MoveComp->IsMovingOnGround())
		{
			FootstepAccumulator = 0.f;
			return;
		}
	}

	if (SpeedCmPerSec < MinSpeedForFootsteps)
	{
		FootstepAccumulator = 0.f;
		return;
	}

	const float RawInterval = (StepDistanceCm > 1.f) ? (StepDistanceCm / SpeedCmPerSec) : 0.3f;
	const float StepInterval = FMath::Clamp(RawInterval, MinFootstepInterval, MaxFootstepInterval);

	FootstepAccumulator += DeltaTime;

	if (FootstepAccumulator >= StepInterval)
	{
		PlayFootstep();
		FootstepAccumulator = FMath::Fmod(FootstepAccumulator, StepInterval);
	}
}
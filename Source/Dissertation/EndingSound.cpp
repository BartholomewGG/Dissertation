#include "EndingSound.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

AEndingSound::AEndingSound()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AEndingSound::BeginPlay()
{
	Super::BeginPlay();

	PlayImmediateSound();

	const float SafeMinDelay = FMath::Max(0.0f, MinDelayBeforeExitSound);
	const float SafeMaxDelay = FMath::Max(SafeMinDelay, MaxDelayBeforeExitSound);
	const float RandomDelay = FMath::FRandRange(SafeMinDelay, SafeMaxDelay);

	GetWorldTimerManager().SetTimer(
		DelayedExitSoundTimerHandle,
		this,
		&AEndingSound::PlayDelayedExitSound,
		RandomDelay,
		false
	);
}

void AEndingSound::PlayImmediateSound()
{
	if (!ImmediateSoundToPlay)
	{
		return;
	}

	UGameplayStatics::PlaySound2D(
		this,
		ImmediateSoundToPlay,
		ImmediateVolumeMultiplier,
		ImmediatePitchMultiplier
	);
}

void AEndingSound::PlayDelayedExitSound()
{
	if (!DelayedExitSoundToPlay)
	{
		if (bQuitIfDelayedExitSoundMissing)
		{
			QuitGame();
		}
		return;
	}

	DelayedExitAudioComponent = UGameplayStatics::SpawnSound2D(
		this,
		DelayedExitSoundToPlay,
		DelayedExitVolumeMultiplier,
		DelayedExitPitchMultiplier
	);

	if (!DelayedExitAudioComponent)
	{
		QuitGame();
		return;
	}

	DelayedExitAudioComponent->OnAudioFinished.AddDynamic(this, &AEndingSound::HandleDelayedExitSoundFinished);
}

void AEndingSound::HandleDelayedExitSoundFinished()
{
	QuitGame();
}

void AEndingSound::QuitGame()
{
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	UKismetSystemLibrary::QuitGame(this, PlayerController, EQuitPreference::Quit, true);
}

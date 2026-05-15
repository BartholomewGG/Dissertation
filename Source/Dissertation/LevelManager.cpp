#include "LevelManager.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "DissertationCharacter.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Exit.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

ALevelManager::ALevelManager()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
	SceneRoot->bEditableWhenInherited = true;

	InteractionZone = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionZone"));
	InteractionZone->SetupAttachment(SceneRoot);
	InteractionZone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionZone->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionZone->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	InteractionZone->SetGenerateOverlapEvents(true);
	InteractionZone->bEditableWhenInherited = true;

	InteractionPromptTextRender = CreateDefaultSubobject<UTextRenderComponent>(TEXT("InteractionPromptTextRender"));
	InteractionPromptTextRender->SetupAttachment(SceneRoot);
	InteractionPromptTextRender->SetHorizontalAlignment(EHTA_Center);
	InteractionPromptTextRender->SetVerticalAlignment(EVRTA_TextCenter);
	InteractionPromptTextRender->SetVisibility(false);
	InteractionPromptTextRender->SetHiddenInGame(true);
	InteractionPromptTextRender->bEditableWhenInherited = true;
}

void ALevelManager::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	RefreshInteractionPromptTextRender();
	UpdateInteractionPromptVisibility();
}

void ALevelManager::BeginPlay()
{
	Super::BeginPlay();

	if (InteractionZone)
	{
		InteractionZone->OnComponentBeginOverlap.AddDynamic(this, &ALevelManager::OnInteractionZoneBeginOverlap);
		InteractionZone->OnComponentEndOverlap.AddDynamic(this, &ALevelManager::OnInteractionZoneEndOverlap);
	}

	RefreshTVList();

	if (!Exit)
	{
		TArray<AActor*> FoundExits;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), AExit::StaticClass(), FoundExits);
		for (AActor* Actor : FoundExits)
		{
			if (AExit* ExitActor = Cast<AExit>(Actor))
			{
				Exit = ExitActor;
				break;
			}
		}
	}

	if (!Monster)
	{
		TArray<AActor*> FoundMonsters;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), AMonster::StaticClass(), FoundMonsters);
		for (AActor* Actor : FoundMonsters)
		{
			if (AMonster* FoundMonster = Cast<AMonster>(Actor))
			{
				Monster = FoundMonster;
				break;
			}
		}
	}

	AssignRuntimeReferencesToTVs();

	GameTimer = 0.0f;
	bHasTriggeredFirstTVOnSpawn = false;
	bHasPlayedMonsterSpawnPlacedSound = false;

	RefreshTVCountAndExitState();
	RefreshInteractionPromptTextRender();
	UpdateInteractionPromptVisibility();
}

void ALevelManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	GameTimer += DeltaTime;

	RefreshTVCountAndExitState();
	UpdateInteractionPromptFacing();
	UpdateInteractionPromptVisibility();

	// Fallback in case an older TV class turns on without calling NotifyTVTurnedOn().
	if (TVsOnCount > 0 && !bHasTriggeredFirstTVOnSpawn)
	{
		bHasTriggeredFirstTVOnSpawn = true;

		if (!bIsMonsterSpawned)
		{
			SpawnMonster();
		}
	}

	// Timer-based fallback spawn remains intact.
	if (!bIsMonsterSpawned && GameTimer >= MonsterSpawnTime)
	{
		SpawnMonster();
	}

	if (!bPlayerInInteractionRange)
	{
		return;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PlayerController)
	{
		return;
	}

	if (PlayerController->WasInputKeyJustPressed(InteractionKey))
	{
		Interact();
	}
}

void ALevelManager::RefreshTVList()
{
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATV::StaticClass(), FoundActors);

	TVs.Reset();
	for (AActor* Actor : FoundActors)
	{
		if (ATV* TV = Cast<ATV>(Actor))
		{
			TVs.Add(TV);
		}
	}

	AssignRuntimeReferencesToTVs();
}

void ALevelManager::AssignRuntimeReferencesToTVs()
{
	for (ATV* TV : TVs)
	{
		if (!IsValid(TV))
		{
			continue;
		}

		// Current TV class supports a Monster reference. This lets the TV detect/handle monster interaction.
		if (Monster)
		{
			TV->Monster = Monster;
		}
	}
}

void ALevelManager::RefreshTVCountAndExitState()
{
	if (TVs.Num() == 0)
	{
		RefreshTVList();
	}
	else
	{
		for (int32 Index = TVs.Num() - 1; Index >= 0; --Index)
		{
			if (!IsValid(TVs[Index]))
			{
				TVs.RemoveAt(Index);
			}
		}
	}

	TVsOnCount = 0;

	for (ATV* TV : TVs)
	{
		if (IsValid(TV) && TV->bIsTVOn)
		{
			++TVsOnCount;
		}
	}

	bIsExitActive = IsExitRequirementMet();
}

void ALevelManager::NotifyTVTurnedOn(ATV* TV)
{
	if (TV && !TVs.Contains(TV))
	{
		TVs.Add(TV);
	}

	AssignRuntimeReferencesToTVs();
	RefreshTVCountAndExitState();

	if (!bHasTriggeredFirstTVOnSpawn)
	{
		bHasTriggeredFirstTVOnSpawn = true;

		if (!bIsMonsterSpawned)
		{
			SpawnMonster();
		}
	}
}

bool ALevelManager::IsExitRequirementMet() const
{
	return TVsOnCount >= RequiredTVsForExit;
}

bool ALevelManager::IsExitInteractable() const
{
	return bIsMonsterSpawned && IsValid(Monster);
}

bool ALevelManager::IsMonsterCurrentlyChasing() const
{
	return IsExitInteractable() && Monster->IsChasingPlayer();
}

void ALevelManager::SpawnMonster()
{
	if (bIsMonsterSpawned)
	{
		return;
	}

	const FTransform DesiredSpawnTransform =
		MonsterSpawnPointActor
		? MonsterSpawnPointActor->GetActorTransform()
		: FTransform(FRotator::ZeroRotator,
			MonsterSpawnLocation.IsNearlyZero() ? GetActorLocation() : MonsterSpawnLocation);

	if (Monster)
	{
		Monster->SetActorTransform(DesiredSpawnTransform);
		Monster->SetActorHiddenInGame(false);
		Monster->SetActorEnableCollision(true);
		Monster->SetActorTickEnabled(true);

		bIsMonsterSpawned = true;
		AssignRuntimeReferencesToTVs();
		PlayMonsterSpawnPlacedSound();

		if (GEngine)
		{
			//GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Magenta, TEXT("Monster spawned from placed actor reference."));
		}
		return;
	}

	if (MonsterClass)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		Monster = GetWorld()->SpawnActor<AMonster>(MonsterClass, DesiredSpawnTransform, Params);

		if (Monster)
		{
			bIsMonsterSpawned = true;
			AssignRuntimeReferencesToTVs();
			PlayMonsterSpawnPlacedSound();

			if (GEngine)
			{
				//GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Magenta, TEXT("Monster spawned from MonsterClass."));
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("SpawnMonster failed: SpawnActor returned null."));
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("SpawnMonster failed: MonsterClass not set and Monster not assigned."));
	}
}

void ALevelManager::PlayMonsterSpawnPlacedSound()
{
	if (!MonsterSpawnPlacedSoundActor)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayMonsterSpawnPlacedSound failed: MonsterSpawnPlacedSoundActor is not assigned."));
		return;
	}

	if (bPlayMonsterSpawnPlacedSoundOnlyOnce && bHasPlayedMonsterSpawnPlacedSound)
	{
		return;
	}

	UAudioComponent* AudioComponent = MonsterSpawnPlacedSoundActor->FindComponentByClass<UAudioComponent>();
	if (!AudioComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayMonsterSpawnPlacedSound failed: assigned actor has no AudioComponent."));
		return;
	}

	bHasPlayedMonsterSpawnPlacedSound = true;

	if (bRestartMonsterSpawnPlacedSound && AudioComponent->IsPlaying())
	{
		AudioComponent->Stop();
	}

	AudioComponent->Play();
}

void ALevelManager::LoadNextLevel()
{
	LoadNamedLevel(NextLevelName);
}

void ALevelManager::LoadWinLevel()
{
	LoadNamedLevel(WinLevelName);
}

void ALevelManager::LoadLoseLevel()
{
	LoadNamedLevel(LoseLevelName);
}

void ALevelManager::LoadNamedLevel(FName LevelName)
{
	if (LevelName.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("LoadNamedLevel failed: level name is not set."));
		return;
	}

	UGameplayStatics::OpenLevel(GetWorld(), LevelName);
}

void ALevelManager::Interact()
{
	if (!bPlayerInInteractionRange)
	{
		return;
	}

	if (!IsExitInteractable())
	{
		if (GEngine)
		{
			//GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Yellow, TEXT("Cannot interact: the monster has not spawned yet."));
		}
		return;
	}

	if (IsMonsterCurrentlyChasing())
	{
		if (GEngine)
		{
			//GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Red, TEXT("Cannot interact right now: the monster is chasing the player."));
		}
		return;
	}

	if (TVsOnCount <= 0)
	{
		if (GEngine)
		{
			//GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Red, TEXT("Cannot interact: no TVs are currently on."));
		}
		return;
	}

	if (GEngine)
	{
		//GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Green, TEXT("Interaction succeeded: at least one TV is on."));
	}
}

void ALevelManager::OnInteractionZoneBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor)
	{
		return;
	}

	if (Cast<ADissertationCharacter>(OtherActor))
	{
		bPlayerInInteractionRange = true;
		UpdateInteractionPromptVisibility();

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Yellow, TEXT("Press E to interact"));
		}
	}
}

void ALevelManager::OnInteractionZoneEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!OtherActor)
	{
		return;
	}

	if (Cast<ADissertationCharacter>(OtherActor))
	{
		bPlayerInInteractionRange = false;
		UpdateInteractionPromptVisibility();
	}
}

void ALevelManager::RefreshInteractionPromptTextRender()
{
	if (!InteractionPromptTextRender)
	{
		return;
	}

	InteractionPromptTextRender->SetRelativeLocation(InteractionPromptLocationOffset);
	InteractionPromptTextRender->SetRelativeRotation(InteractionPromptRotationOffset);
	InteractionPromptTextRender->SetText(InteractionPromptText);
	InteractionPromptTextRender->SetWorldSize(InteractionPromptWorldSize);
	InteractionPromptTextRender->SetTextRenderColor(InteractionPromptColor);
}

void ALevelManager::UpdateInteractionPromptVisibility()
{
	RefreshInteractionPromptTextRender();

	if (!InteractionPromptTextRender)
	{
		return;
	}

	const bool bShouldShowPrompt = bPlayerInInteractionRange;
	InteractionPromptTextRender->SetVisibility(bShouldShowPrompt);
	InteractionPromptTextRender->SetHiddenInGame(!bShouldShowPrompt);
}

void ALevelManager::UpdateInteractionPromptFacing()
{
	if (!InteractionPromptTextRender || !InteractionPromptTextRender->IsVisible())
	{
		return;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PlayerController || !PlayerController->PlayerCameraManager)
	{
		return;
	}

	const FVector WorldOffset = GetActorTransform().TransformVectorNoScale(InteractionPromptLocationOffset);
	const FVector PromptWorldLocation = GetActorLocation() + WorldOffset;
	InteractionPromptTextRender->SetWorldLocation(PromptWorldLocation);

	const FVector CameraLocation = PlayerController->PlayerCameraManager->GetCameraLocation();
	FRotator LookAtRotation = (CameraLocation - PromptWorldLocation).Rotation();
	LookAtRotation += InteractionPromptRotationOffset;
	InteractionPromptTextRender->SetWorldRotation(LookAtRotation);
}

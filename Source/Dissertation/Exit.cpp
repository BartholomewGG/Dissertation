#include "Exit.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/TextRenderComponent.h"
#include "DissertationCharacter.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "LevelManager.h"

AExit::AExit()
{
	PrimaryActorTick.bCanEverTick = true;

	ExitBox = CreateDefaultSubobject<UBoxComponent>(TEXT("ExitBox"));
	RootComponent = ExitBox;

	ExitBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ExitBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	ExitBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	ExitBox->SetGenerateOverlapEvents(true);

	InteractionPromptTextRender = CreateDefaultSubobject<UTextRenderComponent>(TEXT("InteractionPromptTextRender"));
	InteractionPromptTextRender->SetupAttachment(ExitBox);
	InteractionPromptTextRender->SetHorizontalAlignment(EHTA_Center);
	InteractionPromptTextRender->SetVerticalAlignment(EVRTA_TextCenter);
	InteractionPromptTextRender->SetVisibility(false);
	InteractionPromptTextRender->SetHiddenInGame(true);
	InteractionPromptTextRender->bEditableWhenInherited = true;
}

void AExit::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	RefreshInteractionPromptTextRender();
	UpdateInteractionPromptVisibility();
}

void AExit::BeginPlay()
{
	Super::BeginPlay();

	if (ExitBox)
	{
		ExitBox->OnComponentBeginOverlap.AddDynamic(this, &AExit::OnOverlapBegin);
		ExitBox->OnComponentEndOverlap.AddDynamic(this, &AExit::OnOverlapEnd);
	}

	FindLevelManagerInLevel();
	RefreshInteractionPromptTextRender();
	UpdateInteractionPromptVisibility();
}

void AExit::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateInteractionPromptVisibility();
	UpdateInteractionPromptFacing();

	if (!bPlayerInRange)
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

void AExit::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (Cast<ADissertationCharacter>(OtherActor))
	{
		bPlayerInRange = true;
		UpdateInteractionPromptVisibility();

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Yellow, TEXT("Press E to interact"));
		}
	}
}

void AExit::OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (Cast<ADissertationCharacter>(OtherActor))
	{
		bPlayerInRange = false;
		UpdateInteractionPromptVisibility();
	}
}

void AExit::Interact()
{
	if (!bPlayerInRange)
	{
		return;
	}

	if (!LevelManager)
	{
		FindLevelManagerInLevel();
	}

	if (!LevelManager)
	{
		UE_LOG(LogTemp, Warning, TEXT("Exit interaction failed: LevelManager is not assigned or found."));
		return;
	}

	LevelManager->RefreshTVCountAndExitState();

	// The exit cannot be used before the monster has spawned/enabled.
	if (!LevelManager->IsExitInteractable())
	{
		if (GEngine)
		{
			//GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Yellow, TEXT("Exit is inactive until the monster has spawned."));
		}
		return;
	}

	// Lose immediately if the monster is chasing at the moment the door is used.
	if (LevelManager->IsMonsterCurrentlyChasing())
	{
		if (GEngine)
		{
			//GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Red, TEXT("Exit failed: the monster is currently chasing you."));
		}

		LevelManager->LoadLoseLevel();
		return;
	}

	// Win only if 2+ TVs are currently on. Otherwise the exit sends the player to lose.
	if (LevelManager->IsExitRequirementMet())
	{
		if (GEngine)
		{
			//GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Green, TEXT("Exit succeeded: enough TVs are on."));
		}

		LevelManager->LoadWinLevel();
	}
	else
	{
		if (GEngine)
		{
			const FString FailureMessage = FString::Printf(
				TEXT("Exit failed: only %d/%d TVs are on."),
				LevelManager->TVsOnCount,
				LevelManager->RequiredTVsForExit
			);

			//GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Red, FailureMessage);
		}

		LevelManager->LoadLoseLevel();
	}
}

void AExit::FindLevelManagerInLevel()
{
	if (LevelManager)
	{
		return;
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ALevelManager::StaticClass(), FoundActors);
	for (AActor* Actor : FoundActors)
	{
		if (ALevelManager* LM = Cast<ALevelManager>(Actor))
		{
			LevelManager = LM;
			break;
		}
	}
}

void AExit::RefreshInteractionPromptTextRender()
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

void AExit::UpdateInteractionPromptVisibility()
{
	RefreshInteractionPromptTextRender();

	if (!InteractionPromptTextRender)
	{
		return;
	}

	bool bShouldShowPrompt = bPlayerInRange;

	if (bShouldShowPrompt)
	{
		if (!LevelManager)
		{
			FindLevelManagerInLevel();
		}

		bShouldShowPrompt = LevelManager && LevelManager->IsExitInteractable();
	}

	InteractionPromptTextRender->SetVisibility(bShouldShowPrompt);
	InteractionPromptTextRender->SetHiddenInGame(!bShouldShowPrompt);
}

void AExit::UpdateInteractionPromptFacing()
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

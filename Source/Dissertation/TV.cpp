#include "TV.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/ChildActorComponent.h"
#include "Components/LightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/TextRenderComponent.h"
#include "DissertationCharacter.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "LevelManager.h"
#include "Monster.h"
#include "Sound/SoundBase.h"

ATV::ATV()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
	SceneRoot->bEditableWhenInherited = true;

	TVChildActor = CreateDefaultSubobject<UChildActorComponent>(TEXT("TVChildActor"));
	TVChildActor->SetupAttachment(SceneRoot);
	TVChildActor->bEditableWhenInherited = true;

	TVLightChildActor = CreateDefaultSubobject<UChildActorComponent>(TEXT("TVLightChildActor"));
	TVLightChildActor->SetupAttachment(SceneRoot);
	TVLightChildActor->bEditableWhenInherited = true;

	InteractionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionBox"));
	InteractionBox->SetupAttachment(SceneRoot);
	InteractionBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractionBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	InteractionBox->SetGenerateOverlapEvents(true);
	InteractionBox->bEditableWhenInherited = true;

	DetectionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("DetectionSphere"));
	DetectionSphere->SetupAttachment(SceneRoot);
	DetectionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	DetectionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	DetectionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	DetectionSphere->SetGenerateOverlapEvents(true);
	DetectionSphere->bEditableWhenInherited = true;

	InteractionPromptTextRender = CreateDefaultSubobject<UTextRenderComponent>(TEXT("InteractionPromptTextRender"));
	InteractionPromptTextRender->SetupAttachment(SceneRoot);
	InteractionPromptTextRender->SetHorizontalAlignment(EHTA_Center);
	InteractionPromptTextRender->SetVerticalAlignment(EVRTA_TextCenter);
	InteractionPromptTextRender->SetText(InteractionPromptText);
	InteractionPromptTextRender->SetWorldSize(InteractionPromptWorldSize);
	InteractionPromptTextRender->SetTextRenderColor(InteractionPromptColor);
	InteractionPromptTextRender->SetVisibility(false);
	InteractionPromptTextRender->SetHiddenInGame(true);
	InteractionPromptTextRender->bEditableWhenInherited = true;

	ActiveLoopAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("ActiveLoopAudioComponent"));
	ActiveLoopAudioComponent->SetupAttachment(SceneRoot);
	ActiveLoopAudioComponent->bAutoActivate = false;
	ActiveLoopAudioComponent->SetAutoActivate(false);
	ActiveLoopAudioComponent->bIsUISound = false;
	ActiveLoopAudioComponent->bEditableWhenInherited = true;

	bIsTVOn = false;
	bPlayerInRange = false;
}

void ATV::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (TVChildActor && TVChildActor->GetChildActorClass() != TVBlueprintClass)
	{
		TVChildActor->SetChildActorClass(TVBlueprintClass);
	}

	if (TVLightChildActor && TVLightChildActor->GetChildActorClass() != TVLightBlueprintClass)
	{
		TVLightChildActor->SetChildActorClass(TVLightBlueprintClass);
	}

	RefreshTVObjectReference();
	RefreshTVLightReference();
	RefreshInteractionPromptTextRender();
	CacheDefaultLightState();
	ApplyCurrentLightState();
	UpdateInteractionPromptVisibility();
}

void ATV::BeginPlay()
{
	Super::BeginPlay();

	if (TVChildActor && TVChildActor->GetChildActorClass() != TVBlueprintClass)
	{
		TVChildActor->SetChildActorClass(TVBlueprintClass);
	}

	if (TVLightChildActor && TVLightChildActor->GetChildActorClass() != TVLightBlueprintClass)
	{
		TVLightChildActor->SetChildActorClass(TVLightBlueprintClass);
	}

	if (InteractionBox)
	{
		InteractionBox->OnComponentBeginOverlap.AddDynamic(this, &ATV::OnOverlapBegin);
		InteractionBox->OnComponentEndOverlap.AddDynamic(this, &ATV::OnOverlapEnd);
	}

	if (DetectionSphere)
	{
		DetectionSphere->OnComponentBeginOverlap.AddDynamic(this, &ATV::OnDetectionOverlapBegin);
		DetectionSphere->OnComponentEndOverlap.AddDynamic(this, &ATV::OnDetectionOverlapEnd);
	}

	PlayerCharacter = Cast<ADissertationCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0));
	if (!PlayerCharacter)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayerCharacter not found in TV BeginPlay"));
	}

	FindMonsterInLevel();
	FindLevelManagerInLevel();
	RefreshTVObjectReference();
	RefreshTVLightReference();
	RefreshInteractionPromptTextRender();
	CacheDefaultLightState();
	SetTVOutlineEnabled(false);
	ApplyCurrentLightState();
	UpdateInteractionPromptVisibility();

	if (ActiveLoopAudioComponent)
	{
		ActiveLoopAudioComponent->Stop();
	}
}

void ATV::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateInteractionPromptFacing();

	if (!bPlayerInRange || bIsTVOn)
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

void ATV::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor)
	{
		return;
	}

	if (Cast<ADissertationCharacter>(OtherActor))
	{
		bPlayerInRange = true;
		SetTVOutlineEnabled(true);
		UpdateInteractionPromptVisibility();

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Yellow, TEXT("Press E to interact"));
		}
		return;
	}

	if (AMonster* OverlappingMonster = Cast<AMonster>(OtherActor))
	{
		Monster = OverlappingMonster;
		MonsterTurnOffTV();
		return;
	}
}

void ATV::OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!OtherActor)
	{
		return;
	}

	if (Cast<ADissertationCharacter>(OtherActor))
	{
		bPlayerInRange = false;
		SetTVOutlineEnabled(false);
		UpdateInteractionPromptVisibility();
		return;
	}
}

void ATV::FindMonsterInLevel()
{
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AMonster::StaticClass(), FoundActors);

	for (AActor* Actor : FoundActors)
	{
		if (AMonster* FoundMonster = Cast<AMonster>(Actor))
		{
			Monster = FoundMonster;
			break;
		}
	}
}

void ATV::FindLevelManagerInLevel()
{
	if (LevelManager)
	{
		return;
	}

	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ALevelManager::StaticClass(), FoundActors);

	for (AActor* Actor : FoundActors)
	{
		if (ALevelManager* FoundLevelManager = Cast<ALevelManager>(Actor))
		{
			LevelManager = FoundLevelManager;
			break;
		}
	}
}

void ATV::Interact()
{
	if (!bPlayerInRange || bIsTVOn)
	{
		return;
	}

	if (GEngine)
	{
		//GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Cyan, TEXT("TV interaction button pressed"));
	}

	ToggleTV();
}

void ATV::ToggleTV()
{
	if (bIsTVOn)
	{
		return;
	}

	bIsTVOn = true;

	if (!LevelManager)
	{
		FindLevelManagerInLevel();
	}

	if (LevelManager)
	{
		LevelManager->NotifyTVTurnedOn(this);
	}
	ApplyCurrentLightState();
	UpdateInteractionPromptVisibility();
	PlayTVStateSound(ActivationSound);
	StartActiveLoop();

	if (GEngine)
	{
		//GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Green, TEXT("TV Turned On"));
	}
}

void ATV::UntoggleTV()
{
	if (!bIsTVOn)
	{
		return;
	}

	bIsTVOn = false;
	ApplyCurrentLightState();
	StopActiveLoop();
	UpdateInteractionPromptVisibility();

	if (GEngine)
	{
		//GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Red, TEXT("TV Turned Off"));
	}
}

void ATV::TimeoutUntoggleTV()
{
	if (!bIsTVOn)
	{
		return;
	}

	bIsTVOn = false;
	ApplyCurrentLightState();
	StopActiveLoop();
	UpdateInteractionPromptVisibility();

	if (GEngine)
	{
		//GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Orange, TEXT("TV Timed Out"));
	}
}

void ATV::MonsterTurnOffTV()
{
	if (!bIsTVOn)
	{
		return;
	}

	PlayTVStateSound(MonsterDeactivateSound);
	UntoggleTV();
}

void ATV::OnDetectionOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (Cast<ADissertationCharacter>(OtherActor) && bPlayerInRange)
	{
		SetTVOutlineEnabled(true);
	}
}

void ATV::OnDetectionOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (Cast<ADissertationCharacter>(OtherActor) && !bPlayerInRange)
	{
		SetTVOutlineEnabled(false);
	}
}

void ATV::SetTVOutlineEnabled(bool bEnabled)
{
	RefreshTVObjectReference();

	if (!TVObject)
	{
		return;
	}

	TArray<UPrimitiveComponent*> Primitives;
	TVObject->GetComponents<UPrimitiveComponent>(Primitives);
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		if (!Primitive)
		{
			continue;
		}

		Primitive->SetRenderCustomDepth(bEnabled);
		Primitive->SetCustomDepthStencilValue(OutlineStencilValue);
		Primitive->MarkRenderStateDirty();
	}
}

void ATV::RefreshTVObjectReference()
{
	TVObject = TVChildActor ? TVChildActor->GetChildActor() : nullptr;
	if (!TVObject && TVBlueprintClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("TVObject is null even though TVBlueprintClass is assigned."));
	}
}

void ATV::RefreshTVLightReference()
{
	TVLightObject = TVLightChildActor ? TVLightChildActor->GetChildActor() : nullptr;
	TVLightComponent = nullptr;

	if (!TVLightObject)
	{
		if (TVLightBlueprintClass)
		{
			UE_LOG(LogTemp, Warning, TEXT("TVLightObject is null even though TVLightBlueprintClass is assigned."));
		}
		return;
	}

	TVLightComponent = TVLightObject->FindComponentByClass<ULightComponent>();
	if (!TVLightComponent)
	{
		UE_LOG(LogTemp, Warning, TEXT("TVLightBlueprintClass is assigned, but the spawned actor does not contain a Light Component."));
	}
}

void ATV::CacheDefaultLightState()
{
	RefreshTVLightReference();

	if (!TVLightComponent || bHasCachedDefaultLightState)
	{
		return;
	}

	CachedDefaultLightColor = TVLightComponent->GetLightColor();
	CachedDefaultLightIntensity = TVLightComponent->Intensity;
	bHasCachedDefaultLightState = true;
}

void ATV::ApplyCurrentLightState()
{
	RefreshTVLightReference();
	CacheDefaultLightState();

	if (!TVLightComponent)
	{
		return;
	}

	if (bIsTVOn)
	{
		TVLightComponent->SetLightColor(ActiveLightColor, true);
		TVLightComponent->SetIntensity(CachedDefaultLightIntensity * ActiveLightIntensityMultiplier);
		TVLightComponent->SetVisibility(true);
		TVLightComponent->SetHiddenInGame(false);
	}
	else
	{
		if (bHasCachedDefaultLightState)
		{
			TVLightComponent->SetLightColor(CachedDefaultLightColor, true);
			TVLightComponent->SetIntensity(CachedDefaultLightIntensity);
		}

		TVLightComponent->SetVisibility(!bHideLightWhenTVIsOff);
		TVLightComponent->SetHiddenInGame(bHideLightWhenTVIsOff);
	}
}

void ATV::RefreshInteractionPromptTextRender()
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

void ATV::UpdateInteractionPromptVisibility()
{
	RefreshInteractionPromptTextRender();

	if (!InteractionPromptTextRender)
	{
		return;
	}

	const bool bShouldShowPrompt = bPlayerInRange && !bIsTVOn;
	InteractionPromptTextRender->SetVisibility(bShouldShowPrompt);
	InteractionPromptTextRender->SetHiddenInGame(!bShouldShowPrompt);
}

void ATV::UpdateInteractionPromptFacing()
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

void ATV::PlayTVStateSound(USoundBase* SoundToPlay) const
{
	if (!SoundToPlay)
	{
		return;
	}

	UGameplayStatics::PlaySoundAtLocation(this, SoundToPlay, GetActorLocation());
}

void ATV::StartActiveLoop()
{
	if (!ActiveLoopAudioComponent || !ActiveLoopSound)
	{
		return;
	}

	if (ActiveLoopAudioComponent->IsPlaying())
	{
		return;
	}

	ActiveLoopAudioComponent->SetSound(ActiveLoopSound);
	ActiveLoopAudioComponent->Play();
}

void ATV::StopActiveLoop()
{
	if (!ActiveLoopAudioComponent)
	{
		return;
	}

	if (ActiveLoopAudioComponent->IsPlaying())
	{
		ActiveLoopAudioComponent->Stop();
	}
}

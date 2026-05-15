#include "Monster.h"

#include "AIController.h"
#include "Components/AudioComponent.h"
#include "DrawDebugHelpers.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "LevelManager.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "Perception/AISense_Hearing.h"

AMonster::AMonster()
{
	PrimaryActorTick.bCanEverTick = true;

	DetectionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("DetectionSphere"));
	DetectionSphere->SetupAttachment(RootComponent);
	DetectionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	DetectionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	DetectionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	DetectionSphere->SetGenerateOverlapEvents(true);
	DetectionSphere->SetSphereRadius(DetectionRadius);
	DetectionSphere->OnComponentBeginOverlap.AddDynamic(this, &AMonster::OnPlayerDetected);
	DetectionSphere->OnComponentEndOverlap.AddDynamic(this, &AMonster::OnPlayerLost);

	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetGenerateOverlapEvents(true);
		Capsule->SetNotifyRigidBodyCollision(true);
		Capsule->OnComponentBeginOverlap.AddDynamic(this, &AMonster::OnMonsterContactOverlap);
		Capsule->OnComponentHit.AddDynamic(this, &AMonster::OnMonsterContactHit);
	}

	PursuitAudioComponent = CreateDefaultSubobject<UAudioComponent>(TEXT("PursuitAudio"));
	PursuitAudioComponent->SetupAttachment(RootComponent);
	PursuitAudioComponent->bAutoActivate = false;
	PursuitAudioComponent->bStopWhenOwnerDestroyed = true;
	PursuitAudioComponent->bAutoDestroy = false;

	PerceptionComp = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("PerceptionComp"));
	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));

	HearingConfig->HearingRange = 2000.f;
	HearingConfig->LoSHearingRange = 2500.f;
	HearingConfig->bUseLoSHearing = true;
	HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
	HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;
	HearingConfig->DetectionByAffiliation.bDetectFriendlies = true;

	PerceptionComp->ConfigureSense(*HearingConfig);
}

void AMonster::BeginPlay()
{
	Super::BeginPlay();

	if (!GetController())
	{
		SpawnDefaultController();
	}

	if (DetectionSphere)
	{
		DetectionSphere->SetSphereRadius(DetectionRadius);
	}

	if (PerceptionComp)
	{
		PerceptionComp->OnTargetPerceptionUpdated.AddDynamic(this, &AMonster::OnTargetPerceptionUpdated);
	}

	if (!PlayerCharacter)
	{
		PlayerCharacter = UGameplayStatics::GetPlayerCharacter(this, 0);
	}

	FindLevelManagerInLevel();
	bHasTriggeredPlayerContactLose = false;

	if (PursuitAudioComponent)
	{
		PursuitAudioComponent->SetSound(PursuitLoopSound);
		if (PursuitAttenuation)
		{
			PursuitAudioComponent->AttenuationSettings = PursuitAttenuation;
		}
	}

	bIsChasingPlayer = false;
	bPlayerInDetectionRange = false;
	bHasLastKnownPlayerLocation = false;
	LostSightGraceRemaining = 0.f;

	bIsWaiting = false;
	WaitRemaining = 0.f;

	ClearTVObjective();
	ClearNoiseObjective();
	ClearWanderObjective();

	SetPursuitAudioActive(false);
}

void AMonster::NotifyMonsterSpawned()
{
	if (!GetController())
	{
		SpawnDefaultController();
	}

	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	SetActorTickEnabled(true);

	bIsChasingPlayer = false;
	bHasLastKnownPlayerLocation = false;
	LostSightGraceRemaining = 0.f;
	bIsWaiting = false;
	WaitRemaining = 0.f;
	ClearTVObjective();
	ClearNoiseObjective();
	ClearWanderObjective();
	SetPursuitAudioActive(false);

	FindLevelManagerInLevel();
	bHasTriggeredPlayerContactLose = false;
}

void AMonster::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!PlayerCharacter)
	{
		PlayerCharacter = UGameplayStatics::GetPlayerCharacter(this, 0);
	}

	CheckPlayerContactDistance();
	if (bHasTriggeredPlayerContactLose)
	{
		return;
	}

	AAIController* AICon = Cast<AAIController>(GetController());
	if (!AICon)
	{
		SpawnDefaultController();
		AICon = Cast<AAIController>(GetController());
		if (!AICon)
		{
			return;
		}
	}

	UpdateFootsteps(DeltaTime);

	FVector SeenPlayerLocation = FVector::ZeroVector;
	const bool bCanSeePlayer = CanSeePlayer(SeenPlayerLocation);

	// Priority 1: Chase only while the player is actually visible.
	if (bCanSeePlayer)
	{
		EnterChase(SeenPlayerLocation);
		if (bDrawStateDebug && GEngine)
		{
			//GEngine->AddOnScreenDebugMessage(reinterpret_cast<uint64>(this) + 1, 0.f, FColor::Red, TEXT("Monster State: CHASE"));
		}
		return;
	}

	// If LOS was just lost, leave chase cleanly. This is the key fix: chase/search can no longer trap the monster.
	if (bIsChasingPlayer)
	{
		ExitChase();
	}

	// Optional short grace after losing sight. This is timed and cannot block forever.
	if (UpdateLostSightGrace(DeltaTime))
	{
		if (bDrawStateDebug && GEngine)
		{
			//GEngine->AddOnScreenDebugMessage(reinterpret_cast<uint64>(this) + 1, 0.f, FColor::Orange, TEXT("Monster State: LOST SIGHT GRACE"));
		}
		return;
	}

	// Priority 2: If not chasing, active TVs override wandering and waiting.
	if (UpdateTVObjective(DeltaTime))
	{
		if (bDrawStateDebug && GEngine)
		{
			//GEngine->AddOnScreenDebugMessage(reinterpret_cast<uint64>(this) + 1, 0.f, FColor::Cyan, TEXT("Monster State: TV"));
		}
		return;
	}

	// Optional noise investigation. Disabled by default because your requested loop is chase > TV > wander.
	if (UpdateNoiseObjective(DeltaTime))
	{
		if (bDrawStateDebug && GEngine)
		{
			//GEngine->AddOnScreenDebugMessage(reinterpret_cast<uint64>(this) + 1, 0.f, FColor::Blue, TEXT("Monster State: NOISE"));
		}
		return;
	}

	// Priority 3: Default behaviour.
	UpdateWait(DeltaTime);
	if (bIsWaiting)
	{
		if (bDrawStateDebug && GEngine)
		{
			//GEngine->AddOnScreenDebugMessage(reinterpret_cast<uint64>(this) + 1, 0.f, FColor::Yellow, TEXT("Monster State: WAIT"));
		}
		return;
	}

	UpdateWanderObjective(DeltaTime);
	if (bDrawStateDebug && GEngine)
	{
		//GEngine->AddOnScreenDebugMessage(reinterpret_cast<uint64>(this) + 1, 0.f, FColor::Green, TEXT("Monster State: WANDER"));
	}
}

void AMonster::FindLevelManagerInLevel()
{
	if (LevelManager)
	{
		return;
	}

	TArray<AActor*> FoundManagers;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ALevelManager::StaticClass(), FoundManagers);
	for (AActor* Actor : FoundManagers)
	{
		if (ALevelManager* FoundManager = Cast<ALevelManager>(Actor))
		{
			LevelManager = FoundManager;
			return;
		}
	}
}

bool AMonster::IsPlayerActor(AActor* OtherActor) const
{
	if (!OtherActor)
	{
		return false;
	}

	AActor* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	ACharacter* PlayerChar = PlayerCharacter ? PlayerCharacter : UGameplayStatics::GetPlayerCharacter(this, 0);

	return OtherActor == PlayerPawn || OtherActor == PlayerChar;
}

void AMonster::HandlePlayerContact(AActor* OtherActor)
{
	if (!bLoseOnPlayerContact || bHasTriggeredPlayerContactLose || !IsPlayerActor(OtherActor))
	{
		return;
	}

	bHasTriggeredPlayerContactLose = true;
	SetPursuitAudioActive(false);

	if (AAIController* AICon = Cast<AAIController>(GetController()))
	{
		AICon->StopMovement();
	}

	FindLevelManagerInLevel();
	if (LevelManager)
	{
		LevelManager->LoadLoseLevel();
	}
	else if (!FallbackLoseLevelName.IsNone())
	{
		UGameplayStatics::OpenLevel(GetWorld(), FallbackLoseLevelName);
	}
}

void AMonster::CheckPlayerContactDistance()
{
	if (!bLoseOnPlayerContact || bHasTriggeredPlayerContactLose || PlayerContactDistance <= 0.f || !PlayerCharacter)
	{
		return;
	}

	const float DistSq = FVector::DistSquared(GetActorLocation(), PlayerCharacter->GetActorLocation());
	if (DistSq <= FMath::Square(PlayerContactDistance))
	{
		HandlePlayerContact(PlayerCharacter);
	}
}

void AMonster::OnMonsterContactOverlap(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult
)
{
	HandlePlayerContact(OtherActor);
}

void AMonster::OnMonsterContactHit(
	UPrimitiveComponent* HitComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	FVector NormalImpulse,
	const FHitResult& Hit
)
{
	HandlePlayerContact(OtherActor);
}

bool AMonster::CanSeePlayer(FVector& OutPlayerLocation) const
{
	if (!PlayerCharacter)
	{
		return false;
	}

	OutPlayerLocation = PlayerCharacter->GetActorLocation();

	const float SphereRadius = DetectionSphere ? DetectionSphere->GetScaledSphereRadius() : DetectionRadius;
	const float DistToPlayer = FVector::Dist(GetActorLocation(), OutPlayerLocation);

	if (!bPlayerInDetectionRange && DistToPlayer > SphereRadius)
	{
		return false;
	}

	FVector EyeLoc;
	FRotator EyeRot;
	GetActorEyesViewPoint(EyeLoc, EyeRot);

	const FVector TargetLoc = OutPlayerLocation + FVector(0.f, 0.f, SightTargetZOffset);
	const float TargetDist = FVector::Dist(EyeLoc, TargetLoc);

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(MonsterLOS), true);
	Params.AddIgnoredActor(this);

	TArray<UActorComponent*> Components;
	const_cast<AMonster*>(this)->GetComponents(Components);
	for (UActorComponent* Component : Components)
	{
		if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(Component))
		{
			Params.AddIgnoredComponent(Prim);
		}
	}

	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, EyeLoc, TargetLoc, ECC_Visibility, Params);

	bool bHasLOS = true;
	if (bHit)
	{
		if (Hit.GetActor() == PlayerCharacter)
		{
			bHasLOS = true;
		}
		else
		{
			const float Epsilon = 5.f;
			bHasLOS = !((Hit.Distance + Epsilon) < TargetDist);
		}
	}

	if (bDrawLOSDebug)
	{
		DrawDebugLine(GetWorld(), EyeLoc, TargetLoc, bHasLOS ? FColor::Green : FColor::Red, false, 0.1f, 0, 1.0f);
		if (bHit)
		{
			DrawDebugPoint(GetWorld(), Hit.ImpactPoint, 8.f, FColor::Yellow, false, 0.1f);
		}
	}

	return bHasLOS;
}

void AMonster::EnterChase(const FVector& PlayerLocation)
{
	bIsWaiting = false;
	WaitRemaining = 0.f;

	ClearTVObjective();
	ClearNoiseObjective();
	ClearWanderObjective();

	LastKnownPlayerLocation = PlayerLocation;
	bHasLastKnownPlayerLocation = true;
	LostSightGraceRemaining = bUseLostSightGrace ? FMath::Max(0.f, LostSightGraceSeconds) : 0.f;

	bIsChasingPlayer = true;

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = ChaseSpeed;
	}

	SetPursuitAudioActive(true);
	ForceMoveToActor(PlayerCharacter, 5.0f);
}

void AMonster::ExitChase()
{
	bIsChasingPlayer = false;
	SetPursuitAudioActive(false);

	if (AAIController* AICon = Cast<AAIController>(GetController()))
	{
		AICon->StopMovement();
	}

	ClearTVObjective();
	ClearNoiseObjective();
	ClearWanderObjective();

	// If grace is disabled, immediately fall through to TV/wander on this same tick.
	if (!bUseLostSightGrace)
	{
		LostSightGraceRemaining = 0.f;
	}
}

bool AMonster::UpdateLostSightGrace(float DeltaTime)
{
	if (!bUseLostSightGrace || LostSightGraceRemaining <= 0.f || !bHasLastKnownPlayerLocation)
	{
		LostSightGraceRemaining = 0.f;
		return false;
	}

	LostSightGraceRemaining -= DeltaTime;
	if (LostSightGraceRemaining <= 0.f)
	{
		LostSightGraceRemaining = 0.f;
		bHasLastKnownPlayerLocation = false;
		LastKnownPlayerLocation = FVector::ZeroVector;
		return false;
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = ChaseSpeed;
	}

	SetPursuitAudioActive(true);
	ForceMoveToLocation(LastKnownPlayerLocation, WaypointReachedRadius);
	return true;
}

bool AMonster::UpdateTVObjective(float DeltaTime)
{
	if (!bTargetActiveTVsWhenNotChasing)
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const float Now = World->GetTimeSeconds();
	const bool bNeedNewTarget = !IsValid(TargetTV) || !TargetTV->bIsTVOn || Now >= NextTVRetargetTime;

	if (bNeedNewTarget)
	{
		TargetTV = FindClosestActiveTV();
		NextTVRetargetTime = Now + FMath::Max(0.05f, TVRetargetInterval);
		bIsMovingToTV = false;
	}

	if (!IsValid(TargetTV) || !TargetTV->bIsTVOn)
	{
		ClearTVObjective();
		return false;
	}

	bIsWaiting = false;
	WaitRemaining = 0.f;
	ClearNoiseObjective();
	ClearWanderObjective();
	SetPursuitAudioActive(false);

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = TVApproachSpeed;
	}

	// Use 2D distance so a TV actor whose origin is higher/lower than the monster does not make the
	// monster look as if it is stopping too early or failing to interact.
	const float DistToTV = FVector::Dist2D(GetActorLocation(), TargetTV->GetActorLocation());
	if (DistToTV <= TVInteractionDistance)
	{
		TargetTV->MonsterTurnOffTV();
		ClearTVObjective();
		return true;
	}

	AAIController* AICon = Cast<AAIController>(GetController());
	const bool bNeedsMoveRequest = !bIsMovingToTV || !AICon || AICon->GetMoveStatus() != EPathFollowingStatus::Moving;

	if (bNeedsMoveRequest)
	{
		ForceMoveToActor(TargetTV, TVMoveAcceptanceRadius);
		bIsMovingToTV = true;
	}

	return true;
}

ATV* AMonster::FindClosestActiveTV() const
{
	TArray<AActor*> FoundActors;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATV::StaticClass(), FoundActors);

	ATV* ClosestTV = nullptr;
	float ClosestDistSq = TNumericLimits<float>::Max();
	const FVector MyLocation = GetActorLocation();

	for (AActor* Actor : FoundActors)
	{
		ATV* TV = Cast<ATV>(Actor);
		if (!IsValid(TV) || !TV->bIsTVOn)
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(MyLocation, TV->GetActorLocation());
		if (DistSq < ClosestDistSq)
		{
			ClosestDistSq = DistSq;
			ClosestTV = TV;
		}
	}

	return ClosestTV;
}

void AMonster::ClearTVObjective()
{
	TargetTV = nullptr;
	bIsMovingToTV = false;
	NextTVRetargetTime = 0.f;
}

bool AMonster::UpdateNoiseObjective(float DeltaTime)
{
	if (!bInvestigateFootstepNoise || !bHasNoiseInvestigation)
	{
		return false;
	}

	NoiseInvestigationRemaining -= DeltaTime;
	if (NoiseInvestigationRemaining <= 0.f)
	{
		ClearNoiseObjective();
		return false;
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = WanderSpeed;
	}

	const float DistToNoise = FVector::Dist(GetActorLocation(), NoiseInvestigationLocation);
	if (DistToNoise <= WaypointReachedRadius)
	{
		ClearNoiseObjective();
		StartWait(WaitAtWanderPointSeconds);
		return true;
	}

	AAIController* AICon = Cast<AAIController>(GetController());
	if (!AICon || AICon->GetMoveStatus() != EPathFollowingStatus::Moving)
	{
		ForceMoveToLocation(NoiseInvestigationLocation, WaypointReachedRadius);
	}

	return true;
}

void AMonster::ClearNoiseObjective()
{
	bHasNoiseInvestigation = false;
	NoiseInvestigationLocation = FVector::ZeroVector;
	NoiseInvestigationRemaining = 0.f;
}

void AMonster::UpdateWanderObjective(float DeltaTime)
{
	SetPursuitAudioActive(false);

	if (!bHasCurrentWaypoint)
	{
		Wander();
		return;
	}

	const float DistToWaypoint = FVector::Dist(GetActorLocation(), CurrentWaypoint);
	if (DistToWaypoint <= WaypointReachedRadius)
	{
		ClearWanderObjective();
		StartWait(WaitAtWanderPointSeconds);
		return;
	}

	AAIController* AICon = Cast<AAIController>(GetController());
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

	if (!AICon || AICon->GetMoveStatus() != EPathFollowingStatus::Moving)
	{
		// Do not let the monster sit forever after an aborted/failed path.
		if (Now - CurrentMoveStartTime >= StuckRetrySeconds)
		{
			ClearWanderObjective();
			Wander();
		}
	}
}

void AMonster::Wander()
{
	if (bIsWaiting)
	{
		return;
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = WanderSpeed;
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!NavSys)
	{
		ClearWanderObjective();
		return;
	}

	const float MinX = FMath::Min(Corner1.X, Corner2.X);
	const float MaxX = FMath::Max(Corner1.X, Corner2.X);
	const float MinY = FMath::Min(Corner1.Y, Corner2.Y);
	const float MaxY = FMath::Max(Corner1.Y, Corner2.Y);

	const int32 Attempts = FMath::Max(1, WanderPointAttempts);
	for (int32 Attempt = 0; Attempt < Attempts; ++Attempt)
	{
		const FVector Candidate(
			FMath::RandRange(MinX, MaxX),
			FMath::RandRange(MinY, MaxY),
			GetActorLocation().Z
		);

		FNavLocation NavLoc;
		if (!NavSys->ProjectPointToNavigation(Candidate, NavLoc, NavProjectionExtent))
		{
			continue;
		}

		CurrentWaypoint = NavLoc.Location;
		bHasCurrentWaypoint = true;
		ForceMoveToLocation(CurrentWaypoint, 5.f);
		return;
	}

	FNavLocation FallbackLoc;
	if (NavSys->GetRandomReachablePointInRadius(GetActorLocation(), WanderFallbackRadius, FallbackLoc))
	{
		CurrentWaypoint = FallbackLoc.Location;
		bHasCurrentWaypoint = true;
		ForceMoveToLocation(CurrentWaypoint, 5.f);
		return;
	}

	ClearWanderObjective();
}

void AMonster::ClearWanderObjective()
{
	bHasCurrentWaypoint = false;
	CurrentWaypoint = FVector::ZeroVector;
	CurrentMoveStartTime = 0.f;
}

void AMonster::StartWait(float DurationSeconds)
{
	if (AAIController* AICon = Cast<AAIController>(GetController()))
	{
		AICon->StopMovement();
	}

	SetPursuitAudioActive(false);
	bIsWaiting = true;
	WaitRemaining = FMath::Max(0.f, DurationSeconds);
	FootstepAccumulator = 0.f;
}

void AMonster::UpdateWait(float DeltaTime)
{
	if (!bIsWaiting)
	{
		return;
	}

	WaitRemaining -= DeltaTime;
	if (WaitRemaining <= 0.f)
	{
		bIsWaiting = false;
		WaitRemaining = 0.f;
	}
}

void AMonster::ForceMoveToLocation(const FVector& Location, float AcceptanceRadius)
{
	AAIController* AICon = Cast<AAIController>(GetController());
	if (!AICon)
	{
		return;
	}

	FVector FinalLocation = Location;
	if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		FNavLocation NavLoc;
		if (NavSys->ProjectPointToNavigation(Location, NavLoc, NavProjectionExtent))
		{
			FinalLocation = NavLoc.Location;
		}
	}

	const EPathFollowingRequestResult::Type Result = AICon->MoveToLocation(FinalLocation, AcceptanceRadius);
	CurrentMoveStartTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

	if (Result == EPathFollowingRequestResult::Failed)
	{
		ClearWanderObjective();
	}
}

void AMonster::ForceMoveToActor(AActor* Actor, float AcceptanceRadius)
{
	if (!Actor)
	{
		return;
	}

	AAIController* AICon = Cast<AAIController>(GetController());
	if (!AICon)
	{
		return;
	}

	const EPathFollowingRequestResult::Type Result = AICon->MoveToActor(Actor, AcceptanceRadius);
	CurrentMoveStartTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

	if (Result == EPathFollowingRequestResult::Failed)
	{
		ForceMoveToLocation(Actor->GetActorLocation(), AcceptanceRadius);
	}
}

void AMonster::SetPursuitAudioActive(bool bActive)
{
	if (!PursuitAudioComponent)
	{
		return;
	}

	if (!PursuitLoopSound)
	{
		if (PursuitAudioComponent->IsPlaying())
		{
			PursuitAudioComponent->Stop();
		}
		return;
	}

	if (PursuitAudioComponent->Sound != PursuitLoopSound)
	{
		PursuitAudioComponent->SetSound(PursuitLoopSound);
	}

	if (PursuitAttenuation && PursuitAudioComponent->AttenuationSettings != PursuitAttenuation)
	{
		PursuitAudioComponent->AttenuationSettings = PursuitAttenuation;
	}

	if (bActive)
	{
		if (!PursuitAudioComponent->IsPlaying())
		{
			PursuitAudioComponent->FadeIn(PursuitFadeInSeconds, 1.0f);
		}
	}
	else
	{
		if (PursuitAudioComponent->IsPlaying())
		{
			PursuitAudioComponent->FadeOut(PursuitFadeOutSeconds, 0.0f);
		}
	}
}

void AMonster::UpdateFootsteps(float DeltaTime)
{
	if (!FootstepSound || bIsWaiting)
	{
		FootstepAccumulator = 0.f;
		return;
	}

	const float Speed = GetVelocity().Size();
	if (Speed < MinSpeedForFootsteps)
	{
		FootstepAccumulator = 0.f;
		return;
	}

	const float RawInterval = (StepDistanceCm > 1.f) ? (StepDistanceCm / Speed) : 0.3f;
	const float Interval = FMath::Clamp(RawInterval, MinFootstepInterval, MaxFootstepInterval);

	FootstepAccumulator += DeltaTime;
	if (FootstepAccumulator >= Interval)
	{
		PlayFootstep();
		FootstepAccumulator = FMath::Fmod(FootstepAccumulator, Interval);
	}
}

void AMonster::PlayFootstep()
{
	if (!FootstepSound)
	{
		return;
	}

	FVector Loc = GetActorLocation();
	if (!FootstepSocketName.IsNone())
	{
		if (USkeletalMeshComponent* Skel = GetMesh())
		{
			if (Skel->DoesSocketExist(FootstepSocketName))
			{
				Loc = Skel->GetSocketLocation(FootstepSocketName);
			}
		}
	}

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
}

void AMonster::OnPlayerDetected(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult
)
{
	ACharacter* PC = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!PlayerCharacter)
	{
		PlayerCharacter = PC;
	}

	if (PC && OtherActor == PC)
	{
		bPlayerInDetectionRange = true;
	}
}

void AMonster::OnPlayerLost(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex
)
{
	ACharacter* PC = PlayerCharacter ? PlayerCharacter : UGameplayStatics::GetPlayerCharacter(this, 0);
	if (PC && OtherActor == PC)
	{
		bPlayerInDetectionRange = false;
	}
}

void AMonster::OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (!bInvestigateFootstepNoise)
	{
		return;
	}

	if (!Stimulus.WasSuccessfullySensed())
	{
		return;
	}

	if (Stimulus.Tag != FName("Footstep"))
	{
		return;
	}

	if (PlayerCharacter && Actor != PlayerCharacter)
	{
		return;
	}

	if (bIsChasingPlayer)
	{
		return;
	}

	if (Stimulus.Strength < MinFootstepLoudnessToReact)
	{
		return;
	}

	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (Now < NextAllowedFootstepRetargetTime)
	{
		return;
	}
	NextAllowedFootstepRetargetTime = Now + FootstepRetargetCooldown;

	NoiseInvestigationLocation = Stimulus.StimulusLocation;
	if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		FNavLocation NavLoc;
		if (NavSys->ProjectPointToNavigation(NoiseInvestigationLocation, NavLoc, NavProjectionExtent))
		{
			NoiseInvestigationLocation = NavLoc.Location;
		}
	}

	bHasNoiseInvestigation = true;
	NoiseInvestigationRemaining = FMath::Max(0.1f, NoiseInvestigationSeconds);
	bIsWaiting = false;
	WaitRemaining = 0.f;
	ClearWanderObjective();
}

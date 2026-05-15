#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Components/SphereComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AIPerceptionTypes.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "TV.h"
#include "Monster.generated.h"

class UAudioComponent;
class ALevelManager;

UCLASS()
class DISSERTATION_API AMonster : public ACharacter
{
	GENERATED_BODY()

public:
	AMonster();

	// Player reference. Optional in editor; auto-filled at runtime if left empty.
	UPROPERTY(EditAnywhere, Category = "AI")
	ACharacter* PlayerCharacter = nullptr;

	UFUNCTION(BlueprintPure, Category = "AI")
	bool IsChasingPlayer() const { return bIsChasingPlayer; }

	// Assigned by the LevelManager at runtime. Used for loading the lose level on player contact.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Level")
	ALevelManager* LevelManager = nullptr;

	// Backup map name used if contact happens before a LevelManager reference is found.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI|Level")
	FName FallbackLoseLevelName = FName(TEXT("lose"));

	// Called by the LevelManager when the monster becomes active/spawned.
	// This supports both spawned monsters and hidden placed monsters that get enabled later.
	UFUNCTION(BlueprintCallable, Category = "AI|Spawn")
	void NotifyMonsterSpawned();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	// =============================
	// Core behaviour speeds
	// =============================

	UPROPERTY(EditAnywhere, Category = "AI|Movement")
	float WanderSpeed = 30.f;

	UPROPERTY(EditAnywhere, Category = "AI|Movement")
	float TVApproachSpeed = 60.f;

	UPROPERTY(EditAnywhere, Category = "AI|Movement")
	float ChaseSpeed = 80.f;

	// =============================
	// TV objective behaviour
	// =============================

	UPROPERTY(EditAnywhere, Category = "AI|TVs")
	bool bTargetActiveTVsWhenNotChasing = true;

	// Distance at which the monster is allowed to switch the TV off.
	// Lower this if the monster still looks too far away when interacting.
	UPROPERTY(EditAnywhere, Category = "AI|TVs")
	float TVInteractionDistance = 70.f;

	// Navigation acceptance radius used while moving to a TV.
	// Keep this smaller than TVInteractionDistance so Unreal path following does not stop visually short.
	UPROPERTY(EditAnywhere, Category = "AI|TVs")
	float TVMoveAcceptanceRadius = 20.f;

	UPROPERTY(EditAnywhere, Category = "AI|TVs")
	float TVRetargetInterval = 0.5f;

	// =============================
	// Detection settings
	// =============================

	UPROPERTY(EditAnywhere, Category = "AI|Senses")
	float DetectionRadius = 500.f;

	UPROPERTY(EditAnywhere, Category = "AI|Senses")
	float SightTargetZOffset = 50.f;

	// If true, the monster briefly continues towards the player's last visible position after LOS breaks.
	// It cannot lock the monster forever; when the timer expires the monster immediately returns to TV/wander logic.
	UPROPERTY(EditAnywhere, Category = "AI|Senses")
	bool bUseLostSightGrace = true;

	UPROPERTY(EditAnywhere, Category = "AI|Senses")
	float LostSightGraceSeconds = 0.75f;

	UPROPERTY(EditAnywhere, Category = "AI|Senses")
	bool bDrawLOSDebug = true;

	UPROPERTY(EditAnywhere, Category = "AI|Debug")
	bool bDrawStateDebug = false;

	// =============================
	// Waiting behaviour
	// =============================

	UPROPERTY(EditAnywhere, Category = "AI|Wait")
	float WaitAtWanderPointSeconds = 1.0f;

	// =============================
	// Audio: pursuit loop
	// =============================

	UPROPERTY(EditAnywhere, Category = "AI|Audio|Pursuit")
	USoundBase* PursuitLoopSound = nullptr;

	UPROPERTY(EditAnywhere, Category = "AI|Audio|Pursuit")
	USoundAttenuation* PursuitAttenuation = nullptr;

	UPROPERTY(EditAnywhere, Category = "AI|Audio|Pursuit")
	float PursuitFadeInSeconds = 0.10f;

	UPROPERTY(EditAnywhere, Category = "AI|Audio|Pursuit")
	float PursuitFadeOutSeconds = 0.20f;

	UPROPERTY(VisibleAnywhere, Category = "AI|Audio|Pursuit")
	UAudioComponent* PursuitAudioComponent = nullptr;

	// =============================
	// Audio: footsteps
	// =============================

	UPROPERTY(EditAnywhere, Category = "AI|Audio|Footsteps")
	USoundBase* FootstepSound = nullptr;

	UPROPERTY(EditAnywhere, Category = "AI|Audio|Footsteps")
	USoundAttenuation* FootstepAttenuation = nullptr;

	UPROPERTY(EditAnywhere, Category = "AI|Audio|Footsteps")
	FName FootstepSocketName = NAME_None;

	UPROPERTY(EditAnywhere, Category = "AI|Audio|Footsteps")
	float FootstepVolume = 1.0f;

	UPROPERTY(EditAnywhere, Category = "AI|Audio|Footsteps")
	float FootstepPitch = 1.0f;

	UPROPERTY(EditAnywhere, Category = "AI|Audio|Footsteps")
	float StepDistanceCm = 175.f;

	UPROPERTY(EditAnywhere, Category = "AI|Audio|Footsteps")
	float MinSpeedForFootsteps = 10.f;

	UPROPERTY(EditAnywhere, Category = "AI|Audio|Footsteps")
	float MinFootstepInterval = 0.18f;

	UPROPERTY(EditAnywhere, Category = "AI|Audio|Footsteps")
	float MaxFootstepInterval = 0.90f;

	// =============================
	// Player contact lose condition
	// =============================

	UPROPERTY(EditAnywhere, Category = "AI|Contact")
	bool bLoseOnPlayerContact = true;

	// Distance fallback for character capsules, useful when movement/collision stops just before an overlap/hit event.
	UPROPERTY(EditAnywhere, Category = "AI|Contact", meta = (ClampMin = "0.0"))
	float PlayerContactDistance = 95.f;

	UFUNCTION()
	void OnMonsterContactOverlap(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	UFUNCTION()
	void OnMonsterContactHit(
		UPrimitiveComponent* HitComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		FVector NormalImpulse,
		const FHitResult& Hit
	);

	// =============================
	// Overlap / hearing callbacks
	// =============================

	UFUNCTION()
	void OnPlayerDetected(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	UFUNCTION()
	void OnPlayerLost(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex
	);

	UPROPERTY(VisibleAnywhere, Category = "AI|Perception")
	UAIPerceptionComponent* PerceptionComp = nullptr;

	UPROPERTY()
	UAISenseConfig_Hearing* HearingConfig = nullptr;

	UPROPERTY(EditAnywhere, Category = "AI|Senses|Hearing")
	bool bInvestigateFootstepNoise = false;

	UPROPERTY(EditAnywhere, Category = "AI|Senses|Hearing")
	float MinFootstepLoudnessToReact = 0.20f;

	UPROPERTY(EditAnywhere, Category = "AI|Senses|Hearing")
	float FootstepRetargetCooldown = 0.25f;

	UPROPERTY(EditAnywhere, Category = "AI|Senses|Hearing")
	float NoiseInvestigationSeconds = 2.0f;

	float NextAllowedFootstepRetargetTime = 0.f;

	UFUNCTION()
	void OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

private:
	void FindLevelManagerInLevel();
	void HandlePlayerContact(AActor* OtherActor);
	bool IsPlayerActor(AActor* OtherActor) const;
	void CheckPlayerContactDistance();

	// Main objective loop. Priority is Chase > TV > optional noise investigation > Wander.
	bool CanSeePlayer(FVector& OutPlayerLocation) const;
	void EnterChase(const FVector& PlayerLocation);
	void ExitChase();
	bool UpdateLostSightGrace(float DeltaTime);

	bool UpdateTVObjective(float DeltaTime);
	ATV* FindClosestActiveTV() const;
	void ClearTVObjective();

	bool UpdateNoiseObjective(float DeltaTime);
	void ClearNoiseObjective();

	void UpdateWanderObjective(float DeltaTime);
	void Wander();
	void ClearWanderObjective();

	void StartWait(float DurationSeconds);
	void UpdateWait(float DeltaTime);
	void ForceMoveToLocation(const FVector& Location, float AcceptanceRadius);
	void ForceMoveToActor(AActor* Actor, float AcceptanceRadius);

	void SetPursuitAudioActive(bool bActive);
	void UpdateFootsteps(float DeltaTime);
	void PlayFootstep();

	// Patrol area corners
	UPROPERTY(EditAnywhere, Category = "Waypoints", meta = (AllowPrivateAccess = "true"))
	FVector Corner1 = FVector(210.f, 1320.f, 0.f);

	UPROPERTY(EditAnywhere, Category = "Waypoints", meta = (AllowPrivateAccess = "true"))
	FVector Corner2 = FVector(4750.f, -3240.f, 0.f);

	UPROPERTY(EditAnywhere, Category = "Waypoints", meta = (AllowPrivateAccess = "true"))
	FVector NavProjectionExtent = FVector(500.f, 500.f, 500.f);

	UPROPERTY(EditAnywhere, Category = "Waypoints", meta = (AllowPrivateAccess = "true"))
	int32 WanderPointAttempts = 12;

	UPROPERTY(EditAnywhere, Category = "Waypoints", meta = (AllowPrivateAccess = "true"))
	float WanderFallbackRadius = 1200.f;

	UPROPERTY(EditAnywhere, Category = "Waypoints", meta = (AllowPrivateAccess = "true"))
	float WaypointReachedRadius = 100.f;

	UPROPERTY(EditAnywhere, Category = "AI|Movement", meta = (AllowPrivateAccess = "true"))
	float StuckRetrySeconds = 1.0f;

	UPROPERTY(VisibleInstanceOnly, Category = "Waypoints", meta = (AllowPrivateAccess = "true"))
	FVector CurrentWaypoint = FVector::ZeroVector;

	bool bHasCurrentWaypoint = false;
	float CurrentMoveStartTime = 0.f;

	// Chase / lost sight
	FVector LastKnownPlayerLocation = FVector::ZeroVector;
	bool bHasLastKnownPlayerLocation = false;
	float LostSightGraceRemaining = 0.f;

	// Waiting state
	bool bIsWaiting = false;
	float WaitRemaining = 0.f;

	// Optional noise investigation state
	FVector NoiseInvestigationLocation = FVector::ZeroVector;
	bool bHasNoiseInvestigation = false;
	float NoiseInvestigationRemaining = 0.f;

	// TV state
	UPROPERTY()
	ATV* TargetTV = nullptr;

	bool bIsMovingToTV = false;
	float NextTVRetargetTime = 0.f;

	// Audio runtime
	float FootstepAccumulator = 0.f;
	bool bHasTriggeredPlayerContactLose = false;

	// Components / flags
	UPROPERTY(VisibleAnywhere, Category = "AI")
	USphereComponent* DetectionSphere = nullptr;

	UPROPERTY(VisibleInstanceOnly, Category = "AI")
	bool bIsChasingPlayer = false;

	bool bPlayerInDetectionRange = false;
};

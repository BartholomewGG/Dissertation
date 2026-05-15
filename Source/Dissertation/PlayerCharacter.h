#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "PlayerCharacter.generated.h"

UCLASS()
class DISSERTATION_API APlayerCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    // Sets default values for this character's properties
    APlayerCharacter();

    // Movement speed
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement")
    float MovementSpeed = 350.0f;

    // Current speed multiplier
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Movement")
    float CurrentSpeedMultiplier = 1.0f;

    // Sprint speed multiplier
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement")
    float SprintMultiplier = 1.5f;

    // Crouch speed multiplier
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement")
    float CrouchMultiplier = 0.5f;

    // Sprinting state
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Movement")
    bool bIsSprinting;

    // Crouching state
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Movement")
    bool bIsCrouching;

    // Maximum stamina
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina")
    float MaxStamina;

    // Current stamina
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Stamina")
    float CurrentStamina;

    // Stamina depletion rate (per second)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina")
    float StaminaDepletionRate;

    // Stamina recovery rate (per second)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina")
    float StaminaRecoveryRate;

    // Standing height
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Collision")
    float StandingHeight = 88.0f;

    // Crouching height
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Collision")
    float CrouchingHeight = 44.0f;

    // Rotation speed
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Camera")
    float CameraSpeed = 3.0f;

    // Current height
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Collision")
    float CurrentHeight;

    // Movement input functions
    void MoveForward(float Value);
    void MoveRight(float Value);

    // Sprint input functions
    void StartSprinting();
    void StopSprinting();

    // Crouch input functions
    void StartCrouching();
    void StopCrouching();

    // Camera rotation functions
    void XRotation(float Value);
    void YRotation(float Value);

    // Camera component
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera")
    class UCameraComponent* PlayerCameraComponent;

protected:
    // Called when the game starts or when spawned
    virtual void BeginPlay() override;

public:
    // Called every frame
    virtual void Tick(float DeltaTime) override;

    // Called to bind functionality to input
    virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
};
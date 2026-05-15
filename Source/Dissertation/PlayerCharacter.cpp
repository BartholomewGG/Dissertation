#include "PlayerCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/InputComponent.h"
#include "Camera/CameraComponent.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
APlayerCharacter::APlayerCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    // Configure movement component
    GetCharacterMovement()->MaxWalkSpeed = MovementSpeed;

    // Create camera component and attach it to the capsule component
    PlayerCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("PlayerCamera"));
    PlayerCameraComponent->SetupAttachment(RootComponent);
}

// Called when the game starts or when spawned
void APlayerCharacter::BeginPlay()
{
    Super::BeginPlay();
    APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
    if (PlayerController)
    {
        PlayerController->Possess(this);
    }
}

// Called every frame
void APlayerCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (CurrentStamina < MaxStamina && !bIsSprinting)
    {
        CurrentStamina += StaminaRecoveryRate * DeltaTime;
        CurrentStamina = FMath::Min(CurrentStamina, MaxStamina);
    }

    if (bIsSprinting)
    {
        CurrentSpeedMultiplier = SprintMultiplier;
    }
    else if (bIsCrouching)
    {
        CurrentSpeedMultiplier = CrouchMultiplier;
    }
    else
    {
        CurrentSpeedMultiplier = 1.0f;
    }
}

// Called to bind functionality to input
void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    // Bind WASD movement
    PlayerInputComponent->BindAxis("Forward", this, &APlayerCharacter::MoveForward);
    PlayerInputComponent->BindAxis("Right", this, &APlayerCharacter::MoveRight);

    // Bind movement actions
    PlayerInputComponent->BindAction("Sprint", IE_Pressed, this, &APlayerCharacter::StartSprinting);
    PlayerInputComponent->BindAction("Sprint", IE_Released, this, &APlayerCharacter::StopSprinting);
    PlayerInputComponent->BindAction("Crouch", IE_Pressed, this, &APlayerCharacter::StartCrouching);
    PlayerInputComponent->BindAction("Crouch", IE_Released, this, &APlayerCharacter::StopCrouching);

    // Bind camera actions
    PlayerInputComponent->BindAxis("XMouse", this, &APlayerCharacter::XRotation);
    PlayerInputComponent->BindAxis("YMouse", this, &APlayerCharacter::YRotation);
}

void APlayerCharacter::MoveForward(float Value)
{
    if (Controller && Value != 0.0f)
    {
        AddMovementInput(GetActorForwardVector(), Value * CurrentSpeedMultiplier);
    }
}

void APlayerCharacter::MoveRight(float Value)
{
    if (Controller && Value != 0.0f)
    {
        AddMovementInput(GetActorRightVector(), Value * CurrentSpeedMultiplier);
    }
}

void APlayerCharacter::StartSprinting()
{
    if (!bIsCrouching)
    {
        bIsSprinting = true;
    }
}

void APlayerCharacter::StopSprinting()
{
    bIsSprinting = false;
}

void APlayerCharacter::StartCrouching()
{
    if (!bIsSprinting)
    {
        bIsCrouching = true;
    }
}

void APlayerCharacter::StopCrouching()
{
    bIsCrouching = false;
}

void APlayerCharacter::XRotation(float Value)
{
    if (Controller)
    {
        AddControllerYawInput(Value);
    }
}

void APlayerCharacter::YRotation(float Value)
{
    if (Controller)
    {
        float Pitch = FMath::Clamp(FMath::UnwindDegrees(Controller->GetControlRotation().Pitch + Value * CameraSpeed), -45.0f, 45.0f);
        Controller->SetControlRotation(FRotator(Pitch, Controller->GetControlRotation().Yaw, Controller->GetControlRotation().Roll));
    }
}
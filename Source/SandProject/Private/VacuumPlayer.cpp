#include "VacuumPlayer.h"

//#include "SandProjectCharacter.h"
//#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/CapsuleComponent.h"
//#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"
//#include "SandProject.h"

AVacuumPlayer::AVacuumPlayer()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);
	
	// Create the first person mesh that will be viewed only by this character's owner
	VacuumMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Vacuum Mesh"));
	VacuumMesh->SetupAttachment(GetMesh());
//	VacuumMesh->SetOnlyOwnerSee(true);
//	VacuumMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
//	VacuumMesh->SetCollisionProfileName(FName("NoCollision"));
	
	// Create the Camera Component	
	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("Third Person Camera"));
	CameraComponent->SetupAttachment(RootComponent);
	CameraComponent->bUsePawnControlRotation = false;
	CameraComponent->bEnableFirstPersonFieldOfView = false;
//	CameraComponent->bEnableFirstPersonScale = false;
	//CameraComponent->FirstPersonFieldOfView = 70.0f;
	//CameraComponent->FirstPersonScale = 0.6f;
	
	SpringArmComponent = CreateDefaultSubobject<USpringArmComponent>(TEXT("Spring Arm Component"));
	SpringArmComponent->SetupAttachment(RootComponent);

	// configure the character comps
//	GetMesh()->SetOwnerNoSee(true);
//	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	GetCapsuleComponent()->SetCapsuleSize(34.0f, 96.0f);

	// Configure character movement
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->AirControl = 0.5f;
	
	is3DLocked = true;
	TargetLocation = FVector(0.0f, 0.0f, 0.0f);
}

void AVacuumPlayer::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{	
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AVacuumPlayer::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AVacuumPlayer::DoJumpEnd);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AVacuumPlayer::MoveInput);

		// Looking/Aiming
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AVacuumPlayer::LookInput);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AVacuumPlayer::LookInput);
	}
	else
	{
		//UE_LOG(LogTemp, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}


void AVacuumPlayer::MoveInput(const FInputActionValue& Value)
{
	// get the Vector2D move axis
	FVector2D MovementVector = Value.Get<FVector2D>();

	// pass the axis values to the move input
	DoMove(MovementVector.X, MovementVector.Y);
	
}

void AVacuumPlayer::LookInput(const FInputActionValue& Value)
{
	// get the Vector2D look axis
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// pass the axis values to the aim input
	if (is3DLocked)
	{
		DoAim(LookAxisVector.X, LookAxisVector.Y);
	}
}

void AVacuumPlayer::DoAim(float Yaw, float Pitch)
{
	if (GetController())
	{
		// pass the rotation inputs
		AddControllerYawInput(Yaw);
		SpringArmComponent->AddLocalRotation(FRotator(0.0f, Yaw, 0.0f));
	}
}

void AVacuumPlayer::DoMove(float Right, float Forward)
{
	if (GetController())
	{
		if (is3DLocked)
		{
			FVector ForwardVector = GetMesh()->GetForwardVector();
			FVector RightVector = GetMesh()->GetRightVector();
		
			ForwardVector = UKismetMathLibrary::RotateAngleAxis(ForwardVector, 90.0f, FVector(0.0f, 0.0f, 1.0f));
			RightVector = UKismetMathLibrary::RotateAngleAxis(RightVector, 90.0f, FVector(0.0f, 0.0f, 1.0f));
			
			// pass the move inputs
			AddMovementInput(RightVector, Right); // GetActorRightVector()
			AddMovementInput(ForwardVector, Forward); // GetActorForwardVector()
		} else
		{
			AddMovementInput(GetActorRightVector(), Right); 
			AddMovementInput(GetActorForwardVector(), Forward); 
			TargetLocation = (GetActorRightVector() * Right) + (GetActorForwardVector() * Forward);
		}
	}
}

void AVacuumPlayer::DoJumpStart()
{
	// pass Jump to the character
	Jump();
}

void AVacuumPlayer::DoJumpEnd()
{
	// pass StopJumping to the character
	StopJumping();
}

void AVacuumPlayer::Toggle3DLock()
{
	is3DLocked = !is3DLocked;
	if (!is3DLocked)
	{
		SpringArmComponent->SetRelativeRotation(FRotator(0.0f, 0.0f, 0.0f));
	}
}

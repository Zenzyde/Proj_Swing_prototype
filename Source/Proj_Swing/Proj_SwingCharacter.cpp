// Copyright Epic Games, Inc. All Rights Reserved.

#include "Proj_SwingCharacter.h"
#include "Proj_SwingProjectile.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Engine/LocalPlayer.h"
#include "TP_WeaponComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "CableComponent.h"
#include "DrawDebugHelpers.h"
#include "ProceduralMeshComponent.h"
#include "InteractableStructureActor.h"

DEFINE_LOG_CATEGORY(LogTemplateCharacter);

//////////////////////////////////////////////////////////////////////////
// AProj_SwingCharacter

AProj_SwingCharacter::AProj_SwingCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);

	// Create a CameraComponent
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCameraComponent->SetupAttachment(GetCapsuleComponent());
	FirstPersonCameraComponent->SetRelativeLocation(FVector(-10.f, 0.f, 60.f)); // Position the camera
	FirstPersonCameraComponent->bUsePawnControlRotation = true;

	//-30, 0, -150
	RifleParentComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RifleParent"));
	RifleParentComponent->SetupAttachment(FirstPersonCameraComponent);
	RifleParentComponent->SetRelativeLocation(FVector(120.f, 50.f, -5.f));

	// Create weapon component
	Rifle = CreateDefaultSubobject<UTP_WeaponComponent>(TEXT("Rifle"));
	Rifle->SetupAttachment(RifleParentComponent);
	Rifle->SetRelativeRotation(FVector(0.f, -90.f, 0.f).ToOrientationQuat());

	// Grappling cable
	Grapple = CreateDefaultSubobject<UCableComponent>(TEXT("Grapple"));
	Grapple->SetupAttachment(Rifle);
	Grapple->NumSegments = 1;
	GrappleConstraintStrength = 50000;
	GrappleSwingStrength = 25000;
	GrappleMaxAttachRadius = 1500;

	GrappleSwingPullForce = 750000;

	BoostForce = 75000;
	BoostCooldown = 15;
	BoostRefreshRate = 1.5f;

	ClimbSpeed = 15000;
}

void AProj_SwingCharacter::BeginPlay()
{
	// Call the base class
	Super::BeginPlay();

	// Add Input Mapping Context
	if (APlayerController *PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem *Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
			Subsystem->AddMappingContext(GrappleMappingContext, 1);
		}
	}

	Grapple->SetVisibility(false);
	Grapple->SetWorldLocation(Rifle->GetMuzzleLocation());

	CurrentBoostCooldown = BoostCooldown;
	TArray<AActor *> fogActors;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName("Fog"), fogActors);
	if (fogActors.Num() > 0)
		fogActor = fogActors[0];

	spawnLocation = GetActorLocation();
}

//////////////////////////////////////////////////////////////////////////// Input

void AProj_SwingCharacter::SetupPlayerInputComponent(UInputComponent *PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent *EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AProj_SwingCharacter::Move);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AProj_SwingCharacter::Look);

		EnhancedInputComponent->BindAction(GrappleAction, ETriggerEvent::Started, this, &AProj_SwingCharacter::ActivateGrappling);
		EnhancedInputComponent->BindAction(GrappleAction, ETriggerEvent::Completed, this, &AProj_SwingCharacter::DeactivateGrappling);
		EnhancedInputComponent->BindAction(GrappleAction, ETriggerEvent::Canceled, this, &AProj_SwingCharacter::DeactivateGrappling);

		EnhancedInputComponent->BindAction(PullAction, ETriggerEvent::Started, this, &AProj_SwingCharacter::ActivatePulling);
		EnhancedInputComponent->BindAction(PullAction, ETriggerEvent::Completed, this, &AProj_SwingCharacter::DeactivatePulling);
		EnhancedInputComponent->BindAction(PullAction, ETriggerEvent::Canceled, this, &AProj_SwingCharacter::DeactivatePulling);

		EnhancedInputComponent->BindAction(BoostAction, ETriggerEvent::Started, this, &AProj_SwingCharacter::ActivateBoost);
		EnhancedInputComponent->BindAction(DescendAction, ETriggerEvent::Started, this, &AProj_SwingCharacter::ActivateDescent);
		EnhancedInputComponent->BindAction(DescendAction, ETriggerEvent::Completed, this, &AProj_SwingCharacter::DeactivateDescent);
		EnhancedInputComponent->BindAction(DescendAction, ETriggerEvent::Canceled, this, &AProj_SwingCharacter::DeactivateDescent);
	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AProj_SwingCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	FHitResult hit = FindGrapplePoint();
	bPlayerCanGrapple = hit.GetActor() != nullptr && Cast<AInteractableStructureActor>(hit.GetActor()) != nullptr;

	HandleGrappling();
	HandlePulling();
	UpdateBoostCooldown(DeltaSeconds);
	Ascend(DeltaSeconds);
	Descend(DeltaSeconds);

	if (fogActor != nullptr)
	{
		FVector playerLocation = FVector(GetActorLocation().X, fogActor->GetActorLocation().Y, GetActorLocation().Z);
		fogActor->SetActorLocation(playerLocation);
	}

	if (FVector::Dist2D(spawnLocation, GetActorLocation()) > MaxLengthFromSpawn)
	{
		GetWorld()->RequestNewWorldOrigin(static_cast<FIntVector>(GetActorLocation()));
		spawnLocation = GetActorLocation();
	}
}

void AProj_SwingCharacter::ActivateBoost()
{
	if (CurrentBoostCooldown < BoostCooldown)
		return;
	CurrentBoostCooldown = 0;
	GetCharacterMovement()->AddImpulse(FirstPersonCameraComponent->GetForwardVector() * BoostForce);
}

void AProj_SwingCharacter::UpdateBoostCooldown(float DeltaSeconds)
{
	if (CurrentBoostCooldown < BoostCooldown)
		CurrentBoostCooldown += BoostRefreshRate * DeltaSeconds;
}

void AProj_SwingCharacter::ActivateAscent()
{
	bIsAscending = true;
}

void AProj_SwingCharacter::DeactivateAscent()
{
	bIsAscending = false;
}

void AProj_SwingCharacter::Ascend(float DeltaSeconds)
{
	if (!bIsAscending || CurrentGrappleRadius <= 10.0f)
		return;
	GetCharacterMovement()->SetMovementMode(EMovementMode::MOVE_Flying);
	FVector Direction = (GrappleLocation - GetActorLocation()).GetSafeNormal();
	AddActorWorldOffset(Direction * ClimbSpeed * DeltaSeconds, true, nullptr, ETeleportType::TeleportPhysics);
	CurrentGrappleRadius = FVector::Distance(GrappleLocation, GetActorLocation());
	GetCharacterMovement()->SetMovementMode(EMovementMode::MOVE_Falling);
}

void AProj_SwingCharacter::ActivateDescent()
{
	if (bIsPulling)
		return;
	bIsDescending = true;
}

void AProj_SwingCharacter::DeactivateDescent()
{
	bIsDescending = false;
}

void AProj_SwingCharacter::Descend(float DeltaSeconds)
{
	if (!bIsDescending)
		return;
	GetCharacterMovement()->SetMovementMode(EMovementMode::MOVE_Flying);
	FVector Direction = (GrappleLocation - GetActorLocation()).GetSafeNormal();
	AddActorWorldOffset(-Direction * ClimbSpeed * DeltaSeconds, true, nullptr, ETeleportType::TeleportPhysics);
	CurrentGrappleRadius = FVector::Distance(GrappleLocation, GetActorLocation());
	GetCharacterMovement()->SetMovementMode(EMovementMode::MOVE_Falling);
}

void AProj_SwingCharacter::ActivatePulling()
{
	if (bIsGrappling)
	{
		// Handles activating ascent instead of pulling if grappling is active
		bIsPulling = false;
		ActivateAscent();
	}
	else
	{
		bIsPulling = true;
		UpdatePullingAttachment();
	}
}

void AProj_SwingCharacter::DeactivatePulling()
{
	if (bIsGrappling)
	{
		// Handles deactivating ascent instead of pulling if grappling is active
		DeactivateAscent();
		return;
	}
	bIsPulling = false;
	ResetGrappleRope();
}

void AProj_SwingCharacter::UpdatePullingAttachment()
{
	if (bIsGrappling)
		return;
	if (bIsPulling)
	{
		// Try to find grapple point
		FHitResult hit = FindGrapplePoint(true);

		AActor *GrappledActor = Cast<AActor>(hit.GetActor());

		AInteractableStructureActor *interactable = Cast<AInteractableStructureActor>(GrappledActor);
		if (GrappledActor != nullptr && interactable == nullptr)
		{
			bIsPulling = false;
			CurrentGrappledActor->SetPlayerAttached(false);
			CurrentGrappledActor = nullptr;
			return;
		}

		if (GrappledActor != nullptr && interactable != nullptr)
		{
			CurrentGrappledActor = interactable;
			CurrentGrappledActor->SetPlayerAttached(true);
		}

		// Assign grapple location if an actor was hit
		GrappleLocation = GrappledActor != nullptr ? hit.ImpactPoint : FVector::ZeroVector;

		// Assign current grapple distance
		CurrentGrappleRadius = FVector::Distance(GrappleLocation, GetActorLocation());

		// Need to transform the location into the hit actors local space since if the AttachEnd-actor of the cable is set, the end location is relative to that actors location
		FVector GrappleReferenceLocation = GrappledActor != nullptr ? UKismetMathLibrary::InverseTransformLocation(GrappledActor->GetActorTransform(), hit.ImpactPoint) : FVector::ZeroVector;

		// Set grapple location at hit location (or zero if no location)
		if (GrappledActor)
		{
			Grapple->SetAttachEndTo(GrappledActor, FName(""));
			// GEngine->AddOnScreenDebugMessage(-1, 15.f, FColor::Green, FString::Printf(TEXT("Grapple attached to actor: %s, Grapple location in world: %s, Grapple location local: %s"), *Grapple->AttachEndTo.OtherActor->GetName(), *GrappleLocation.ToString(), *GrappleReferenceLocation.ToString()));
			Grapple->EndLocation = GrappleReferenceLocation;
		}

		// Set character movement mode as flying, or falling
		GetCharacterMovement()->MovementMode = GetCharacterMovement()->IsMovingOnGround() ? EMovementMode::MOVE_Walking : EMovementMode::MOVE_Falling; // GrappleLocation != FVector::ZeroVector ? EMovementMode::MOVE_Flying : EMovementMode::MOVE_Falling;

		// Update grapple visibility
		Grapple->SetVisibility(GrappleLocation != FVector::ZeroVector);
	}
}

void AProj_SwingCharacter::HandlePulling()
{
	if (bIsGrappling)
		return;
	if (GrappleLocation != FVector::ZeroVector)
	{
		if (!bIsPulling || CurrentGrappleRadius <= 5.0f)
			return;
		FVector Direction = (GrappleLocation - GetActorLocation()).GetSafeNormal();
		GetCharacterMovement()->AddForce(Direction * GrappleSwingPullForce);
		CurrentGrappleRadius = FVector::Distance(GrappleLocation, GetActorLocation());
	}
}

void AProj_SwingCharacter::ResetGrappleRope()
{
	Grapple->SetAttachEndTo(nullptr, FName(""));
	Grapple->EndLocation = FVector::ZeroVector;
	GrappleLocation = FVector::ZeroVector;

	// Set character movement mode as flying, or falling
	GetCharacterMovement()->MovementMode = GetCharacterMovement()->IsMovingOnGround() ? EMovementMode::MOVE_Walking : EMovementMode::MOVE_Falling;
	// Update grapple visibility
	Grapple->SetVisibility(false);

	CurrentGrappleRadius = 0;

	RifleParentComponent->SetRelativeRotation(FRotator::ZeroRotator);
}

void AProj_SwingCharacter::Move(const FInputActionValue &Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr && GetCharacterMovement() != nullptr)
	{
		if (bIsGrappling && !GetCharacterMovement()->IsMovingOnGround())
		{
			AddSwingForce(GetActorForwardVector() * MovementVector.Y);
			AddSwingForce(GetActorRightVector() * MovementVector.X);
		}
		else
		{
			// add movement
			AddMovementInput(GetActorForwardVector(), MovementVector.Y);
			AddMovementInput(GetActorRightVector(), MovementVector.X);

			if (CurrentGrappledActor != nullptr && GetCharacterMovement()->IsMovingOnGround())
			{
				AInteractableStructureActor *interactable = Cast<AInteractableStructureActor>(GetCharacterMovement()->CurrentFloor.HitResult.GetActor());
				if (interactable && !bIsPulling && !bIsGrappling)
				{
					CurrentGrappledActor = interactable;
					CurrentGrappledActor->SetPlayerAttached(true);
				}
				else
				{
					CurrentGrappledActor->SetPlayerAttached(false);
					CurrentGrappledActor = nullptr;
				}
			}
		}
	}
}

void AProj_SwingCharacter::Look(const FInputActionValue &Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

UTP_WeaponComponent *AProj_SwingCharacter::GetRifle()
{
	return Rifle;
}

void AProj_SwingCharacter::ActivateGrappling()
{
	if (bIsPulling)
		return;
	bIsGrappling = true;
	UpdateGrappleAttachment();
}

void AProj_SwingCharacter::DeactivateGrappling()
{
	if (bIsPulling)
		return;
	bIsGrappling = false;
	ResetGrappleRope();
}

FHitResult AProj_SwingCharacter::FindGrapplePoint(bool debug)
{
	ETraceTypeQuery query = UEngineTypes::ConvertToTraceType(ECollisionChannel::ECC_Visibility);
	TArray<AActor *> IgnoreActors;
	IgnoreActors.Add(this);
	FHitResult hit;
	if (UKismetSystemLibrary::SphereTraceSingle(GetWorld(), FirstPersonCameraComponent->GetComponentLocation(), FirstPersonCameraComponent->GetComponentLocation() + FirstPersonCameraComponent->GetComponentRotation().Vector() * GrappleMaxAttachRadius, SphereTraceRadius, query, true, IgnoreActors, debug ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None, hit, true))
		return hit;
	return FHitResult();
}

void AProj_SwingCharacter::UpdateGrappleAttachment()
{
	if (bIsGrappling)
	{
		// Try to find grapple point
		FHitResult hit = FindGrapplePoint(true);

		AActor *GrappledActor = Cast<AActor>(hit.GetActor());

		AInteractableStructureActor *interactable = Cast<AInteractableStructureActor>(GrappledActor);
		if (GrappledActor != nullptr && interactable == nullptr)
		{
			bIsGrappling = false;
			CurrentGrappledActor->SetPlayerAttached(false);
			CurrentGrappledActor = nullptr;
			return;
		}

		if (GrappledActor != nullptr && interactable != nullptr)
		{
			CurrentGrappledActor = interactable;
			CurrentGrappledActor->SetPlayerAttached(true);
		}

		// Assign grapple location if an actor was hit
		GrappleLocation = GrappledActor != nullptr ? hit.ImpactPoint : FVector::ZeroVector;

		// Assign current grapple distance
		CurrentGrappleRadius = FVector::Distance(GrappleLocation, GetActorLocation());

		// Need to transform the location into the hit actors local space since if the AttachEnd-actor of the cable is set, the end location is relative to that actors location
		FVector GrappleReferenceLocation = GrappledActor != nullptr ? UKismetMathLibrary::InverseTransformLocation(GrappledActor->GetActorTransform(), hit.ImpactPoint) : FVector::ZeroVector;

		// Set grapple location at hit location (or zero if no location)
		if (GrappledActor)
		{
			Grapple->SetAttachEndTo(GrappledActor, FName(""));
			Grapple->EndLocation = GrappleReferenceLocation;
		}

		// Set character movement mode as flying, or falling
		GetCharacterMovement()->MovementMode = GetCharacterMovement()->IsMovingOnGround() ? EMovementMode::MOVE_Walking : EMovementMode::MOVE_Falling; // GrappleLocation != FVector::ZeroVector ? EMovementMode::MOVE_Flying : EMovementMode::MOVE_Falling;

		// Update grapple visibility
		Grapple->SetVisibility(GrappleLocation != FVector::ZeroVector);
	}
}

void AProj_SwingCharacter::HandleGrappling()
{
	if (GrappleLocation != FVector::ZeroVector)
	{
		ApplyGrappleConstrain();
	}
}

// Velocity constrain reference: https://www.reddit.com/r/unrealengine/comments/wwqzez/new_way_to_do_swinging_grapple_hook/?utm_source=share&utm_medium=web2x&context=3
void AProj_SwingCharacter::ApplyGrappleConstrain()
{
	// Calculate movement direction to grapple location from player
	FVector GrappleDirection = (GetActorLocation() - GrappleLocation).GetSafeNormal(); //(GrappleLocation - GetActorLocation()).GetSafeNormal();

	// Get normalized vector
	FVector NormalizedGrappleDirection = GrappleDirection.GetSafeNormal();

	// Calculate distance between player and grapple point
	float GrappleDistance = FVector::Distance(GrappleLocation, GetActorLocation());

	RifleParentComponent->SetWorldRotation(UKismetMathLibrary::FindLookAtRotation(GetActorLocation(), GrappleLocation));

	//// Old: Move character towards grapple point (if distance between character and grapple point is bigger than max radius)
	//! New: Re-align the velocity to be perpendicular to the grappledirection if distance gets greater than current radius -- projection on to plane (and alt. DOT-product)!
	// If current velocity makes player go outside current grapple radius
	if (GrappleDistance >= CurrentGrappleRadius)
	{
		// Get current velocity
		FVector CurrentVelocity = GetCharacterMovement()->Velocity;
		// Get new velocity from the plane projection of the current velocity onto the normalize grapple direction vector
		// -- makes the new velocity be perpendicular to the grapple direction
		FVector NewVelocity = FVector::VectorPlaneProject(CurrentVelocity, NormalizedGrappleDirection);
		// Setting current velocity to new velocity, this new velocity guarantees that the player will not go outside the current grapple radius during a swing
		GetCharacterMovement()->Velocity = NewVelocity;
	}
}

void AProj_SwingCharacter::AddSwingForce(FVector force)
{
	// Let character steer itself a bit
	GetCharacterMovement()->AddForce(force * GrappleSwingStrength);
}
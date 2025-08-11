// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "Proj_SwingCharacter.generated.h"

class UInputComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;
class UTP_WeaponComponent;
class UCableComponent;
class USceneComponent;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

UCLASS(config = Game)
class AProj_SwingCharacter : public ACharacter
{
	GENERATED_BODY()

	/** First person camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	UCameraComponent *FirstPersonCameraComponent;

	/** First person camera */
	UPROPERTY(VisibleDefaultsOnly, Category = Rifle)
	USceneComponent *RifleParentComponent;

	/** MappingContext */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputMappingContext *DefaultMappingContext;

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction *JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction *MoveAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = Grapple, meta = (AllowPrivateAccess = "true"))
	float SphereTraceRadius;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Grapple, meta = (AllowPrivateAccess = "true"))
	float GrappleMaxAttachRadius;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Grapple, meta = (AllowPrivateAccess = "true"))
	class UCableComponent *Grapple;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Grapple, meta = (AllowPrivateAccess = "true"))
	float GrappleConstraintStrength;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Grapple, meta = (AllowPrivateAccess = "true"))
	float GrappleSwingStrength;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Grapple, meta = (AllowPrivateAccess = "true"))
	float GrappleSwingPullForce;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Grapple, meta = (AllowPrivateAccess = "true"))
	float BoostForce;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Grapple, meta = (AllowPrivateAccess = "true"))
	float BoostCooldown;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Grapple, meta = (AllowPrivateAccess = "true"))
	float BoostRefreshRate;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Grapple, meta = (AllowPrivateAccess = "true"))
	float ClimbSpeed;

	FVector GrappleLocation;

	bool bIsGrappling;
	bool bIsPulling;
	bool bIsDescending;
	bool bIsAscending;

	float CurrentGrappleRadius;

	class AInteractableStructureActor *CurrentGrappledActor;

	UPROPERTY(BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	float CurrentBoostCooldown;

	UPROPERTY(BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	bool bPlayerCanGrapple;

	class AActor *fogActor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Reset, meta = (AllowPrivateAccess = "true"))
	float MaxLengthFromSpawn;

	FVector spawnLocation;

public:
	AProj_SwingCharacter();

protected:
	virtual void BeginPlay();

public:
	/** Look Input Action */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction *LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputMappingContext *GrappleMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction *GrappleAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction *PullAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction *BoostAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	class UInputAction *DescendAction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Weapon)
	class UTP_WeaponComponent *Rifle;

	/** Getter for the bool */
	UFUNCTION(BlueprintCallable, Category = Weapon)
	UTP_WeaponComponent *GetRifle();

protected:
	/** Called for movement input */
	void Move(const FInputActionValue &Value);

	/** Called for looking input */
	void Look(const FInputActionValue &Value);

	void ActivateGrappling();
	void DeactivateGrappling();
	FHitResult FindGrapplePoint(bool debug = false);
	void UpdateGrappleAttachment();
	void HandleGrappling();
	void ApplyGrappleConstrain();
	void AddSwingForce(FVector force);
	void ActivateBoost();
	void UpdateBoostCooldown(float DeltaSeconds);
	void ActivateAscent();
	void DeactivateAscent();
	void Ascend(float DeltaSeconds);
	void ActivateDescent();
	void DeactivateDescent();
	void Descend(float DeltaSeconds);
	void ActivatePulling();
	void DeactivatePulling();
	void UpdatePullingAttachment();
	void HandlePulling();
	void ResetGrappleRope();

protected:
	// APawn interface
	virtual void SetupPlayerInputComponent(UInputComponent *InputComponent) override;
	// End of APawn interface

	virtual void Tick(float DeltaSeconds) override;

public:
	/** Returns FirstPersonCameraComponent subobject **/
	UCameraComponent *GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }
};

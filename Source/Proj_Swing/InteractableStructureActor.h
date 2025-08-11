// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractableStructureActor.generated.h"

UENUM(BlueprintType)
enum class EStructureType : uint8
{
	EMoveable UMETA(DisplayName = "Moveable"),
	ECollapsable UMETA(DisplayName = "Collapsable"),
	ENone UMETA(DisplayName = "None"),
};

UCLASS()
class PROJ_SWING_API AInteractableStructureActor : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AInteractableStructureActor();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	EStructureType StructureType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float MoveSpeed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float FatigueRate;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float MaxFatigue;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	int MaxDecay;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	float MaxDistanceFromStart;

	int CurrentDecay;
	float CurrentFatigue;

	bool bPlayerAttached;
	bool bIsMoving;

	FVector startLocation;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	void Move(float DeltaSeconds);
	void Decay(float DeltaSeconds);

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	void SetPlayerAttached(bool state) { bPlayerAttached = state; }
};

// Fill out your copyright notice in the Description page of Project Settings.

#include "InteractableStructureActor.h"

// Sets default values
AInteractableStructureActor::AInteractableStructureActor()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	MoveSpeed = -1000;
	MaxDecay = 3;
	MaxFatigue = 500;
	FatigueRate = 125;
}

// Called when the game starts or when spawned
void AInteractableStructureActor::BeginPlay()
{
	Super::BeginPlay();
	startLocation = GetActorLocation();
	StructureType = static_cast<EStructureType>(FMath::RandRange(0, 2));
}

// Called every frame
void AInteractableStructureActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bPlayerAttached && !bIsMoving)
		return;

	switch (StructureType)
	{
	case EStructureType::EMoveable:
		Move(DeltaTime);
		break;
	case EStructureType::ECollapsable:
		Decay(DeltaTime);
		break;
	default:
		break;
	}
}

void AInteractableStructureActor::Move(float DeltaSeconds)
{
	AddActorWorldOffset(GetActorUpVector() * MoveSpeed * DeltaSeconds);

	if (FVector::Distance(GetActorLocation(), startLocation) > MaxDistanceFromStart)
		Destroy();
}

void AInteractableStructureActor::Decay(float DeltaSeconds)
{
	CurrentFatigue += DeltaSeconds * FatigueRate;
	if (CurrentFatigue >= MaxFatigue)
	{
		CurrentFatigue = 0;
		CurrentDecay++;
	}

	if (CurrentDecay >= MaxDecay)
	{
		Destroy();
	}
}

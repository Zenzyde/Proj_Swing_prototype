// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ProcLevelGenActor.generated.h"

UCLASS()
class PROJ_SWING_API AProcLevelGenActor : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AProcLevelGenActor();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	bool IsValid(FVector2D candidate, FVector2D regionSize, float cellSize, float radius, TArray<FVector2D> grid);
	FVector2D GenerateRandomPointAround(FVector2D Point, float Radius, float MinDist, float MaxDist);

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable)
	TArray<FVector2D> GeneratePoints(float radius, FVector2D RegionSize, int maxSamples = 30);
};

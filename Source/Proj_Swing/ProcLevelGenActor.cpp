// Fill out your copyright notice in the Description page of Project Settings.

#include "ProcLevelGenActor.h"
#include "Kismet/KismetMathLibrary.h"

// Sets default values
AProcLevelGenActor::AProcLevelGenActor()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
}

// Called when the game starts or when spawned
void AProcLevelGenActor::BeginPlay()
{
	Super::BeginPlay();
}

bool AProcLevelGenActor::IsValid(FVector2D candidate, FVector2D regionSize, float cellSize, float radius, TArray<FVector2D> grid)
{
	if (candidate.X < 0 || candidate.X >= regionSize.X * cellSize || candidate.Y < 0 || candidate.Y >= regionSize.Y * cellSize)
	{
		return false;
	}

	auto GetCellCoords = [cellSize](const FVector2D &Point) -> FIntPoint
	{
		return FIntPoint(FMath::FloorToInt(Point.X / cellSize), FMath::FloorToInt(Point.Y / cellSize));
	};

	FIntPoint Cell = GetCellCoords(candidate);
	int32 SearchStartX = FMath::Max(Cell.X - 2, 0);
	int32 SearchStartY = FMath::Max(Cell.Y - 2, 0);
	int32 SearchEndX = FMath::Min(Cell.X + 2, regionSize.X - 1);
	int32 SearchEndY = FMath::Min(Cell.Y + 2, regionSize.Y - 1);

	for (int32 x = SearchStartX; x <= SearchEndX; x++)
	{
		for (int32 y = SearchStartY; y <= SearchEndY; y++)
		{
			FVector2D Neighbor = grid[y * regionSize.X + x];
			if (Neighbor != FVector2D::ZeroVector)
			{
				float Dist = FVector2D::Distance(candidate, Neighbor);
				if (Dist < radius)
				{
					return false;
				}
			}
		}
	}
	return true;
}

FVector2D AProcLevelGenActor::GenerateRandomPointAround(FVector2D Point, float Radius, float MinDist, float MaxDist)
{
	float Angle = FMath::FRandRange(0.0f, 2 * PI);
	float Dist = FMath::FRandRange(MinDist, MaxDist);
	return FVector2D(Point.X + Dist * FMath::Cos(Angle), Point.Y + Dist * FMath::Sin(Angle));
}

// Called every frame
void AProcLevelGenActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

TArray<FVector2D> AProcLevelGenActor::GeneratePoints(float radius, FVector2D RegionSize, int maxSamples)
{
	TArray<FVector2D> ActivePoints;
	TArray<FVector2D> Points;

	float CellSize = radius / FMath::Sqrt(2.0f);
	int32 GridWidth = FMath::CeilToInt(RegionSize.X / CellSize);
	int32 GridHeight = FMath::CeilToInt(RegionSize.Y / CellSize);
	FVector2D gridSize = FVector2D(GridWidth, GridHeight);

	TArray<FVector2D> Grid;
	Grid.SetNumZeroed(GridWidth * GridHeight);

	auto GetCellCoords = [CellSize](const FVector2D &Point) -> FIntPoint
	{
		return FIntPoint(FMath::FloorToInt(Point.X / CellSize), FMath::FloorToInt(Point.Y / CellSize));
	};

	FVector2D InitialPoint(FMath::FRandRange(0.0f, RegionSize.X), FMath::FRandRange(0.0f, RegionSize.Y));
	ActivePoints.Add(InitialPoint);
	Points.Add(InitialPoint);
	Grid[GetCellCoords(InitialPoint).Y * GridWidth + GetCellCoords(InitialPoint).X] = InitialPoint;

	while (ActivePoints.Num() > 0)
	{
		int32 Index = FMath::RandRange(0, ActivePoints.Num() - 1);
		FVector2D Point = ActivePoints[Index];
		bool bFound = false;

		for (int32 i = 0; i < maxSamples; i++)
		{
			FVector2D NewPoint = GenerateRandomPointAround(Point, radius, radius, 2 * radius);
			if (IsValid(NewPoint, gridSize, CellSize, radius, Grid))
			{
				ActivePoints.Add(NewPoint);
				Points.Add(NewPoint);
				Grid[GetCellCoords(NewPoint).Y * GridWidth + GetCellCoords(NewPoint).X] = NewPoint;
				bFound = true;
				break;
			}
		}

		if (!bFound)
		{
			ActivePoints.RemoveAt(Index);
		}
	}

	return Points;
}

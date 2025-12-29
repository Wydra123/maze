// MazeDebugHelper.cpp
#include "MazeDebugHelper.h"
#include "Engine/World.h"

void UMazeDebugHelper::DrawMazeTile(
    UObject* WorldContextObject,
    const FMazeTile& Tile,
    FVector CenterLocation,
    float CellSize,
    float WallHeight,
    float Duration,
    float Thickness,
    FLinearColor WallColor)
{
    UWorld* World = GetWorldFromContext(WorldContextObject);
    if (!World)
    {
        UE_LOG(LogTemp, Error, TEXT("MazeDebugHelper: Invalid World Context"));
        return;
    }

    // Calculate starting position (bottom-left corner of the tile)
    float HalfTileSize = (Tile.Size * CellSize) / 2.0f;
    FVector StartPos = CenterLocation - FVector(HalfTileSize, HalfTileSize, 0);

    float Z = CenterLocation.Z; // Base height
    float ZTop = Z + WallHeight; // Top of walls

    FColor Color = WallColor.ToFColor(true);

    // Draw each cell's walls
    for (int32 Y = 0; Y < Tile.Size; Y++)
    {
        for (int32 X = 0; X < Tile.Size; X++)
        {
            const FMazeCell* Cell = Tile.GetCell(X, Y);
            if (!Cell)
                continue;

            FVector CellPos = StartPos + FVector(X * CellSize, Y * CellSize, 0);

            // North wall (top)
            if (Cell->Walls.IsValidIndex(0) && Cell->Walls[0])
            {
                FVector Start = CellPos + FVector(0, CellSize, Z);
                FVector End = CellPos + FVector(CellSize, CellSize, Z);
                FVector StartTop = CellPos + FVector(0, CellSize, ZTop);
                FVector EndTop = CellPos + FVector(CellSize, CellSize, ZTop);

                DrawDebugLine(World, Start, End, Color, Duration >= 0, Duration, 0, Thickness);
                DrawDebugLine(World, StartTop, EndTop, Color, Duration >= 0, Duration, 0, Thickness);
                DrawDebugLine(World, Start, StartTop, Color, Duration >= 0, Duration, 0, Thickness);
                DrawDebugLine(World, End, EndTop, Color, Duration >= 0, Duration, 0, Thickness);
            }

            // South wall (bottom)
            if (Cell->Walls.IsValidIndex(1) && Cell->Walls[1])
            {
                FVector Start = CellPos + FVector(0, 0, Z);
                FVector End = CellPos + FVector(CellSize, 0, Z);
                FVector StartTop = CellPos + FVector(0, 0, ZTop);
                FVector EndTop = CellPos + FVector(CellSize, 0, ZTop);

                DrawDebugLine(World, Start, End, Color, Duration >= 0, Duration, 0, Thickness);
                DrawDebugLine(World, StartTop, EndTop, Color, Duration >= 0, Duration, 0, Thickness);
                DrawDebugLine(World, Start, StartTop, Color, Duration >= 0, Duration, 0, Thickness);
                DrawDebugLine(World, End, EndTop, Color, Duration >= 0, Duration, 0, Thickness);
            }

            // East wall (right)
            if (Cell->Walls.IsValidIndex(2) && Cell->Walls[2])
            {
                FVector Start = CellPos + FVector(CellSize, 0, Z);
                FVector End = CellPos + FVector(CellSize, CellSize, Z);
                FVector StartTop = CellPos + FVector(CellSize, 0, ZTop);
                FVector EndTop = CellPos + FVector(CellSize, CellSize, ZTop);

                DrawDebugLine(World, Start, End, Color, Duration >= 0, Duration, 0, Thickness);
                DrawDebugLine(World, StartTop, EndTop, Color, Duration >= 0, Duration, 0, Thickness);
                DrawDebugLine(World, Start, StartTop, Color, Duration >= 0, Duration, 0, Thickness);
                DrawDebugLine(World, End, EndTop, Color, Duration >= 0, Duration, 0, Thickness);
            }

            // West wall (left)
            if (Cell->Walls.IsValidIndex(3) && Cell->Walls[3])
            {
                FVector Start = CellPos + FVector(0, 0, Z);
                FVector End = CellPos + FVector(0, CellSize, Z);
                FVector StartTop = CellPos + FVector(0, 0, ZTop);
                FVector EndTop = CellPos + FVector(0, CellSize, ZTop);

                DrawDebugLine(World, Start, End, Color, Duration >= 0, Duration, 0, Thickness);
                DrawDebugLine(World, StartTop, EndTop, Color, Duration >= 0, Duration, 0, Thickness);
                DrawDebugLine(World, Start, StartTop, Color, Duration >= 0, Duration, 0, Thickness);
                DrawDebugLine(World, End, EndTop, Color, Duration >= 0, Duration, 0, Thickness);
            }
        }
    }

    UE_LOG(LogTemp, Log, TEXT("MazeDebugHelper: Drew %dx%d maze at %s"),
        Tile.Size, Tile.Size, *CenterLocation.ToString());
}

void UMazeDebugHelper::DrawMultipleTiles(
    UObject* WorldContextObject,
    const TMap<FTileCoordinates, FMazeTile>& TileMap,
    FVector OriginLocation,
    int32 TileSize,
    float CellSize,
    float WallHeight,
    float Duration,
    float Thickness,
    FLinearColor WallColor)
{
    UWorld* World = GetWorldFromContext(WorldContextObject);
    if (!World)
    {
        UE_LOG(LogTemp, Error, TEXT("MazeDebugHelper: Invalid World Context"));
        return;
    }

    float TileWorldSize = TileSize * CellSize;

    for (const auto& Pair : TileMap)
    {
        const FTileCoordinates& Coords = Pair.Key;
        const FMazeTile& Tile = Pair.Value;

        // Calculate tile center in world space
        FVector TileCenter;
        TileCenter.X = OriginLocation.X + (Coords.X * TileWorldSize) + (TileWorldSize / 2.0f);
        TileCenter.Y = OriginLocation.Y + (Coords.Y * TileWorldSize) + (TileWorldSize / 2.0f);
        TileCenter.Z = OriginLocation.Z;

        // Draw the tile
        DrawMazeTile(WorldContextObject, Tile, TileCenter, CellSize, WallHeight, Duration, Thickness, WallColor);

        // Draw tile center marker
        DrawTileCenterMarker(WorldContextObject, TileCenter, 30.0f, FLinearColor::Green, Duration);
    }

    UE_LOG(LogTemp, Log, TEXT("MazeDebugHelper: Drew %d tiles"), TileMap.Num());
}

void UMazeDebugHelper::DrawTileCenterMarker(
    UObject* WorldContextObject,
    FVector TileCenter,
    float Radius,
    FLinearColor Color,
    float Duration)
{
    UWorld* World = GetWorldFromContext(WorldContextObject);
    if (!World)
        return;

    DrawDebugSphere(World, TileCenter, Radius, 12, Color.ToFColor(true), Duration >= 0, Duration);
}

void UMazeDebugHelper::DrawTileBoundary(
    UObject* WorldContextObject,
    FVector TileCenter,
    int32 TileSize,
    float CellSize,
    FLinearColor Color,
    float Duration,
    float Thickness)
{
    UWorld* World = GetWorldFromContext(WorldContextObject);
    if (!World)
        return;

    float HalfSize = (TileSize * CellSize) / 2.0f;
    float Z = TileCenter.Z + 250.0f; // Draw above walls

    FVector BL = TileCenter + FVector(-HalfSize, -HalfSize, Z); // Bottom-Left
    FVector BR = TileCenter + FVector(HalfSize, -HalfSize, Z);  // Bottom-Right
    FVector TL = TileCenter + FVector(-HalfSize, HalfSize, Z);  // Top-Left
    FVector TR = TileCenter + FVector(HalfSize, HalfSize, Z);   // Top-Right

    FColor LineColor = Color.ToFColor(true);

    DrawDebugLine(World, BL, BR, LineColor, Duration >= 0, Duration, 0, Thickness);
    DrawDebugLine(World, BR, TR, LineColor, Duration >= 0, Duration, 0, Thickness);
    DrawDebugLine(World, TR, TL, LineColor, Duration >= 0, Duration, 0, Thickness);
    DrawDebugLine(World, TL, BL, LineColor, Duration >= 0, Duration, 0, Thickness);
}

void UMazeDebugHelper::ClearDebugDrawing(UObject* WorldContextObject)
{
    UWorld* World = GetWorldFromContext(WorldContextObject);
    if (!World)
        return;

    FlushPersistentDebugLines(World);
    UE_LOG(LogTemp, Log, TEXT("MazeDebugHelper: Cleared all debug drawings"));
}

UWorld* UMazeDebugHelper::GetWorldFromContext(UObject* WorldContextObject)
{
    if (!WorldContextObject)
        return nullptr;

    return WorldContextObject->GetWorld();
}

// MazeDebugHelper.h
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MazeGenerator.h"
#include "TileManager.h"
#include "DrawDebugHelpers.h"
#include "MazeDebugHelper.generated.h"

/**
 * Helper class for visualizing mazes using debug drawing
 */
UCLASS()
class MAZE_API UMazeDebugHelper : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    /**
     * Draw a single maze tile using debug lines
     * @param WorldContextObject - World context (usually Self)
     * @param Tile - The maze tile to draw
     * @param CenterLocation - Center position in world space
     * @param CellSize - Size of each cell in cm (default 100cm = 1m)
     * @param WallHeight - Height of walls in cm (default 200cm = 2m)
     * @param Duration - How long to show lines (-1 = persistent, 0 = one frame)
     * @param Thickness - Line thickness
     * @param WallColor - Color of walls
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Debug", meta = (WorldContext = "WorldContextObject"))
    static void DrawMazeTile(
        UObject* WorldContextObject,
        const FMazeTile& Tile,
        FVector CenterLocation = FVector::ZeroVector,
        float CellSize = 100.0f,
        float WallHeight = 200.0f,
        float Duration = -1.0f,
        float Thickness = 5.0f,
        FLinearColor WallColor = FLinearColor::Red
    );

    /**
     * Draw multiple maze tiles (e.g., from TileManager)
     * @param WorldContextObject - World context
     * @param TileMap - Map of tile coordinates to maze tiles
     * @param OriginLocation - Origin of the tile grid
     * @param TileSize - Size of each tile (number of cells)
     * @param CellSize - Size of each cell in cm
     * @param WallHeight - Height of walls in cm
     * @param Duration - How long to show lines
     * @param Thickness - Line thickness
     * @param WallColor - Color of walls
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Debug", meta = (WorldContext = "WorldContextObject"))
    static void DrawMultipleTiles(
        UObject* WorldContextObject,
        const TMap<FTileCoordinates, FMazeTile>& TileMap,
        FVector OriginLocation = FVector::ZeroVector,
        int32 TileSize = 15,
        float CellSize = 100.0f,
        float WallHeight = 200.0f,
        float Duration = -1.0f,
        float Thickness = 5.0f,
        FLinearColor WallColor = FLinearColor::Red
    );

    /**
     * Draw center marker for a tile (useful for debugging tile positions)
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Debug", meta = (WorldContext = "WorldContextObject"))
    static void DrawTileCenterMarker(
        UObject* WorldContextObject,
        FVector TileCenter,
        float Radius = 50.0f,
        FLinearColor Color = FLinearColor::Green,
        float Duration = -1.0f
    );

    /**
     * Draw tile boundaries (for debugging tile grid)
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Debug", meta = (WorldContext = "WorldContextObject"))
    static void DrawTileBoundary(
        UObject* WorldContextObject,
        FVector TileCenter,
        int32 TileSize,
        float CellSize,
        FLinearColor Color = FLinearColor::Yellow,
        float Duration = -1.0f,
        float Thickness = 3.0f
    );

    /**
     * Clear all debug drawings
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Debug", meta = (WorldContext = "WorldContextObject"))
    static void ClearDebugDrawing(UObject* WorldContextObject);

private:
    /**
     * Helper to get world from context object
     */
    static UWorld* GetWorldFromContext(UObject* WorldContextObject);
};
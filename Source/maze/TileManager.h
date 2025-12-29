// TileManager.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MazeGenerator.h"
#include "TileManager.generated.h"

// Forward declarations - NIE includuj tutaj
class AMazeRenderer;
class UDifficultyManager;
struct FTileMetrics;

/**
 * Struct representing tile coordinates in the 10x10 grid
 */
USTRUCT(BlueprintType)
struct FTileCoordinates
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite)
    int32 X;

    UPROPERTY(BlueprintReadWrite)
    int32 Y;

    FTileCoordinates() : X(0), Y(0) {}
    FTileCoordinates(int32 InX, int32 InY) : X(InX), Y(InY) {}

    bool operator==(const FTileCoordinates& Other) const
    {
        return X == Other.X && Y == Other.Y;
    }

    friend uint32 GetTypeHash(const FTileCoordinates& Coords)
    {
        return HashCombine(GetTypeHash(Coords.X), GetTypeHash(Coords.Y));
    }
};

/**
 * Struct representing a path node in the global maze path
 */
USTRUCT(BlueprintType)
struct FPathNode
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite)
    FTileCoordinates TileCoords;

    UPROPERTY(BlueprintReadWrite)
    EWallDirection EntryDirection;

    UPROPERTY(BlueprintReadWrite)
    EWallDirection ExitDirection;

    FPathNode()
        : TileCoords(0, 0)
        , EntryDirection(EWallDirection::South)
        , ExitDirection(EWallDirection::North)
    {}

    FPathNode(FTileCoordinates InCoords, EWallDirection InEntry, EWallDirection InExit)
        : TileCoords(InCoords)
        , EntryDirection(InEntry)
        , ExitDirection(InExit)
    {}
};

/**
 * TileManager Actor
 * Manages the 10x10 grid of maze tiles
 * Handles on-demand generation and tile persistence
 */
UCLASS()
class MAZE_API ATileManager : public AActor
{
    GENERATED_BODY()

public:
    ATileManager();

protected:
    virtual void BeginPlay() override;

public:
    virtual void Tick(float DeltaTime) override;

    // ==========================================
    // CONFIGURATION
    // ==========================================

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Configuration")
    int32 TileSize;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Configuration")
    float CellSize;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Configuration")
    int32 GridSize;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Configuration")
    FTileCoordinates GlobalEntry;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Configuration")
    FTileCoordinates GlobalExit;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Configuration", meta = (ClampMin = "0", ClampMax = "14"))
    int32 GlobalEntryCellX;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Configuration", meta = (ClampMin = "0", ClampMax = "14"))
    int32 GlobalExitCellX;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Configuration")
    int32 MazeSeed;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Rendering")
    AMazeRenderer* MazeRenderer;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Configuration")
    bool bAutoGenerateOnBeginPlay;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Rendering")
    bool bAutoRenderAfterGeneration;

    // ADAPTIVE DIFFICULTY - TYLKO RAZ!
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Configuration")
    UDifficultyManager* DifficultyManager;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Configuration")
    bool bUseAdaptiveDifficulty;

    // ==========================================
    // TILE STORAGE
    // ==========================================

    UPROPERTY(BlueprintReadOnly, Category = "Maze Data")
    TMap<FTileCoordinates, FMazeTile> TileMap;

    // ==========================================
    // TILE GENERATION
    // ==========================================

    /**
     * Get or generate tile (backward compatibility - no metrics)
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Generation")
    FMazeTile GetOrGenerateTile(int32 TileX, int32 TileY);

    /**
     * Get or generate tile with player metrics for adaptive difficulty
     */
    FMazeTile GetOrGenerateTileWithMetrics(int32 TileX, int32 TileY, const TArray<FTileMetrics>& PlayerMetrics);

    UFUNCTION(BlueprintPure, Category = "Maze Generation")
    bool IsTileGenerated(int32 TileX, int32 TileY) const;

    UFUNCTION(BlueprintCallable, Category = "Maze Generation")
    FMazeTile GenerateTile(int32 TileX, int32 TileY, EMazeAlgorithm Algorithm);

    UFUNCTION(BlueprintCallable, Category = "Maze Generation")
    void GenerateAllTiles();

    UFUNCTION(BlueprintCallable, Category = "Maze Generation")
    void GenerateAllTilesWithSimulatedProgress(float SimulatedSkillLevel = 50.0f);

    UFUNCTION(BlueprintCallable, Category = "Maze Generation")
    void ClearAllTiles();

    UFUNCTION(BlueprintCallable, Category = "Maze")
    const TMap<FTileCoordinates, FMazeTile>& GetTileMapRef() const { return TileMap; }

    // ==========================================
    // RENDERING INTEGRATION
    // ==========================================

    UFUNCTION(BlueprintCallable, Category = "Maze Rendering")
    void RenderAllTiles();

    UFUNCTION(BlueprintCallable, Category = "Maze Rendering")
    void FindMazeRenderer();

    // ==========================================
    // BOUNDARY MANAGEMENT
    // ==========================================

    UFUNCTION(BlueprintPure, Category = "Maze Generation")
    bool IsOnGlobalBoundary(int32 TileX, int32 TileY) const;

    UFUNCTION(BlueprintPure, Category = "Maze Generation")
    TArray<EWallDirection> GetBoundaryWalls(int32 TileX, int32 TileY) const;

    UFUNCTION(BlueprintPure, Category = "Maze Generation")
    bool IsGlobalEntry(int32 TileX, int32 TileY) const;

    UFUNCTION(BlueprintPure, Category = "Maze Generation")
    bool IsGlobalExit(int32 TileX, int32 TileY) const;

    // ==========================================
    // COORDINATE CONVERSION
    // ==========================================

    UFUNCTION(BlueprintPure, Category = "Maze Utilities")
    FTileCoordinates WorldPositionToTileCoords(FVector WorldPosition) const;

    UFUNCTION(BlueprintPure, Category = "Maze Utilities")
    FVector TileCoordsToWorldPosition(FTileCoordinates TileCoords) const;

    UFUNCTION(BlueprintPure, Category = "Maze Utilities")
    float GetTileWorldSize() const;

    // ==========================================
    // STATISTICS
    // ==========================================

    UFUNCTION(BlueprintPure, Category = "Maze Statistics")
    int32 GetGeneratedTileCount() const;

    UFUNCTION(BlueprintPure, Category = "Maze Statistics")
    int32 GetTotalTileCount() const;

    UFUNCTION(BlueprintPure, Category = "Maze Statistics")
    float GetExplorationPercentage() const;

    // ==========================================
    // PATH MANAGEMENT
    // ==========================================

    UFUNCTION(BlueprintCallable, Category = "Maze Generation")
    void GenerateGlobalPath();

    UFUNCTION(BlueprintPure, Category = "Maze Generation")
    bool IsTileOnMainPath(int32 TileX, int32 TileY) const;

    UFUNCTION(BlueprintPure, Category = "Maze Generation")
    bool GetPathNodeForTile(int32 TileX, int32 TileY, FPathNode& OutNode) const;

    UFUNCTION(BlueprintPure, Category = "Maze Generation")
    TArray<FTileCoordinates> GetMainPathTiles() const;

private:
    // ==========================================
    // INTERNAL STATE
    // ==========================================

    UPROPERTY()
    TArray<FPathNode> MainPath;

    UPROPERTY()
    TMap<FTileCoordinates, FPathNode> PathNodeMap;

    // ==========================================
    // INTERNAL HELPERS
    // ==========================================

    void InitializeDefaults();

    EMazeAlgorithm SelectAlgorithmForTile(int32 TileX, int32 TileY, const TArray<FTileMetrics>& PlayerMetrics) const;

    void ApplyBoundaryWalls(FMazeTile& Tile, int32 TileX, int32 TileY);

    void AddSelectiveExternalWall(FMazeTile& Tile, EWallDirection Direction, int32 ExceptionCellIndex);

    bool AreValidTileCoordinates(int32 TileX, int32 TileY) const;

    void DetermineEntryExitForTile(int32 TileX, int32 TileY,
        EWallDirection& OutEntryDir, int32& OutEntryCellIdx,
        EWallDirection& OutExitDir, int32& OutExitCellIdx) const;

    void GenerateRandomPathInternal(FRandomStream& RandomStream);

    static EWallDirection GetOppositeDirection(EWallDirection Direction);

    TArray<EWallDirection> GetValidDirectionsFrom(int32 TileX, int32 TileY, EWallDirection ComingFrom) const;
};
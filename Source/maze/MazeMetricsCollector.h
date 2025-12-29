// MazeMetricsCollector.h
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MazeGenerator.h"
#include "TileManager.h"
#include "MazeMetricsCollector.generated.h"

/**
 * Struct representing metrics for a single cell visit
 */
USTRUCT(BlueprintType)
struct FCellVisitData
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    int32 CellX;

    UPROPERTY(BlueprintReadOnly)
    int32 CellY;

    UPROPERTY(BlueprintReadOnly)
    float Timestamp;

    UPROPERTY(BlueprintReadOnly)
    int32 VisitCount;

    FCellVisitData()
        : CellX(0), CellY(0), Timestamp(0.0f), VisitCount(1)
    {}

    FCellVisitData(int32 X, int32 Y, float Time)
        : CellX(X), CellY(Y), Timestamp(Time), VisitCount(1)
    {}
};

/**
 * Struct representing complete metrics for a tile
 */
USTRUCT(BlueprintType)
struct FTileMetrics
{
    GENERATED_BODY()

    // Tile identification
    UPROPERTY(BlueprintReadOnly)
    FTileCoordinates TileCoords;

    // Time metrics
    UPROPERTY(BlueprintReadOnly)
    float EntryTime;

    UPROPERTY(BlueprintReadOnly)
    float ExitTime;

    UPROPERTY(BlueprintReadOnly)
    float TotalTimeInTile;

    // Movement metrics
    UPROPERTY(BlueprintReadOnly)
    float TotalDistanceTraveled;

    UPROPERTY(BlueprintReadOnly)
    float DirectPathDistance; // Shortest possible distance

    UPROPERTY(BlueprintReadOnly)
    float PathEfficiency; // DirectDistance / TotalDistance (0-1, higher is better)

    // Exploration metrics
    UPROPERTY(BlueprintReadOnly)
    int32 UniqueCellsVisited;

    UPROPERTY(BlueprintReadOnly)
    int32 TotalCellsInTile;

    UPROPERTY(BlueprintReadOnly)
    float ExplorationPercentage; // (UniqueCells / TotalCells) * 100

    UPROPERTY(BlueprintReadOnly)
    int32 TotalCellVisits; // Including revisits

    UPROPERTY(BlueprintReadOnly)
    int32 BacktrackCount; // Number of times player revisited a cell

    // Dead end metrics
    UPROPERTY(BlueprintReadOnly)
    int32 DeadEndsEncountered;

    UPROPERTY(BlueprintReadOnly)
    int32 DeadEndsExplored; // How many dead ends player fully explored

    // Direction changes
    UPROPERTY(BlueprintReadOnly)
    int32 DirectionChanges;

    UPROPERTY(BlueprintReadOnly)
    float AverageSpeed;

    // Entry/Exit points
    UPROPERTY(BlueprintReadOnly)
    FVector EntryPosition;

    UPROPERTY(BlueprintReadOnly)
    FVector ExitPosition;

    UPROPERTY(BlueprintReadOnly)
    EWallDirection EntryDirection;

    UPROPERTY(BlueprintReadOnly)
    EWallDirection ExitDirection;

    // Detailed visit history
    UPROPERTY(BlueprintReadOnly)
    TArray<FCellVisitData> CellVisitHistory;

    // Success metrics
    UPROPERTY(BlueprintReadOnly)
    bool bCompletedTile; // Did player reach exit?

    UPROPERTY(BlueprintReadOnly)
    bool bUsedOptimalPath; // Did player follow shortest path?

    FTileMetrics()
        : TileCoords(0, 0)
        , EntryTime(0.0f)
        , ExitTime(0.0f)
        , TotalTimeInTile(0.0f)
        , TotalDistanceTraveled(0.0f)
        , DirectPathDistance(0.0f)
        , PathEfficiency(0.0f)
        , UniqueCellsVisited(0)
        , TotalCellsInTile(0)
        , ExplorationPercentage(0.0f)
        , TotalCellVisits(0)
        , BacktrackCount(0)
        , DeadEndsEncountered(0)
        , DeadEndsExplored(0)
        , DirectionChanges(0)
        , AverageSpeed(0.0f)
        , EntryPosition(FVector::ZeroVector)
        , ExitPosition(FVector::ZeroVector)
        , EntryDirection(EWallDirection::South)
        , ExitDirection(EWallDirection::North)
        , bCompletedTile(false)
        , bUsedOptimalPath(false)
    {}
};

/**
 * Component that tracks player metrics within maze tiles
 * Attach to player character/pawn
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class MAZE_API UMazeMetricsCollector : public UActorComponent
{
    GENERATED_BODY()

public:
    UMazeMetricsCollector();

protected:
    virtual void BeginPlay() override;

public:
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    // ==========================================
    // CONFIGURATION
    // ==========================================

    /** Reference to TileManager */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics Configuration")
    ATileManager* TileManager;

    /** Enable automatic tracking */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics Configuration")
    bool bAutoTrackMetrics;

    /** Update frequency in seconds (0 = every frame) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics Configuration")
    float UpdateFrequency;

    /** Minimum distance to count as movement (cm) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Metrics Configuration")
    float MinimumMovementThreshold;

    // ==========================================
    // TRACKING CONTROL
    // ==========================================

    /**
     * Start tracking metrics for current tile
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Metrics")
    void StartTracking();

    /**
     * Stop tracking and finalize metrics
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Metrics")
    FTileMetrics StopTracking();

    /**
     * Reset all metrics (keeps historical data)
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Metrics")
    void ResetCurrentMetrics();

    /**
     * Check if currently tracking
     */
    UFUNCTION(BlueprintPure, Category = "Maze Metrics")
    bool IsTracking() const { return bIsTracking; }

    // ==========================================
    // METRIC ACCESS
    // ==========================================

    /**
     * Get current (incomplete) metrics
     */
    UFUNCTION(BlueprintPure, Category = "Maze Metrics")
    FTileMetrics GetCurrentMetrics() const { return CurrentMetrics; }

    /**
     * Get metrics for a specific tile from history
     */
    UFUNCTION(BlueprintPure, Category = "Maze Metrics")
    bool GetMetricsForTile(FTileCoordinates TileCoords, FTileMetrics& OutMetrics) const;

    /**
     * Get all historical metrics
     */
    UFUNCTION(BlueprintPure, Category = "Maze Metrics")
    TArray<FTileMetrics> GetAllMetrics() const { return MetricsHistory; }

    /**
     * Get average metrics across all tiles
     */
    UFUNCTION(BlueprintPure, Category = "Maze Metrics")
    FTileMetrics GetAverageMetrics() const;

    /**
     * Get total tiles completed
     */
    UFUNCTION(BlueprintPure, Category = "Maze Metrics")
    int32 GetCompletedTileCount() const;

    // ==========================================
    // EVENTS
    // ==========================================

    /** Called when player enters a new tile */
    DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTileEntered, FTileCoordinates, TileCoords);
    UPROPERTY(BlueprintAssignable, Category = "Maze Metrics")
    FOnTileEntered OnTileEntered;

    /** Called when player exits a tile */
    DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTileExited, FTileMetrics, Metrics);
    UPROPERTY(BlueprintAssignable, Category = "Maze Metrics")
    FOnTileExited OnTileExited;

    /** Called when player visits a new cell */
    DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCellVisited, int32, CellX, int32, CellY);
    UPROPERTY(BlueprintAssignable, Category = "Maze Metrics")
    FOnCellVisited OnCellVisited;

    // ==========================================
    // DATA EXPORT
    // ==========================================

    /**
     * Export metrics to JSON string
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Metrics")
    FString ExportMetricsToJSON() const;

    /**
     * Save metrics to file
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Metrics")
    bool SaveMetricsToFile(const FString& Filename);

    /**
     * Print metrics summary to log
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Metrics")
    void PrintMetricsSummary() const;

private:
    // ==========================================
    // INTERNAL STATE
    // ==========================================

    /** Currently tracking? */
    bool bIsTracking;

    /** Current tile being tracked */
    FTileCoordinates CurrentTileCoords;

    /** Current metrics being collected */
    FTileMetrics CurrentMetrics;

    /** Historical metrics for all tiles */
    TArray<FTileMetrics> MetricsHistory;

    /** Map of visited cells in current tile [CellCoord -> VisitCount] */
    TMap<FIntPoint, int32> VisitedCellsMap;

    /** Last known position */
    FVector LastPosition;

    /** Last known cell coordinates */
    FIntPoint LastCellCoords;

    /** Time accumulator for update frequency */
    float UpdateTimer;

    /** Current tile data (cached) */
    FMazeTile CurrentTileData;

    /** Last movement direction */
    FVector LastMovementDirection;

    // ==========================================
    // INTERNAL METHODS
    // ==========================================

    /** Update metrics (called every frame or at intervals) */
    void UpdateMetrics(float DeltaTime);

    /** Check if player changed tiles */
    void CheckTileTransition();

    /** Update cell visit tracking */
    void UpdateCellVisits();

    /** Calculate distance metrics */
    void CalculateDistanceMetrics();

    /** Calculate exploration metrics */
    void CalculateExplorationMetrics();

    /** Detect dead ends */
    void UpdateDeadEndMetrics();

    /** Track direction changes */
    void UpdateDirectionChanges(FVector NewDirection);

    /** Finalize metrics when leaving tile */
    void FinalizeMetrics();

    /** Get cell coordinates from world position */
    FIntPoint GetCellCoordsFromWorldPosition(FVector WorldPosition) const;

    /** Check if cell is a dead end */
    bool IsCellDeadEnd(int32 CellX, int32 CellY) const;

    /** Calculate shortest path distance in tile */
    float CalculateShortestPathDistance() const;

    /** Find TileManager if not set */
    void FindTileManager();
};
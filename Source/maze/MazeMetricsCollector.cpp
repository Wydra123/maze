// MazeMetricsCollector.cpp
#include "MazeMetricsCollector.h"
#include "TileManager.h"
#include "DifficultyManager.h" // DODAJ TEN INCLUDE!
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "JsonObjectConverter.h"

UMazeMetricsCollector::UMazeMetricsCollector()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickInterval = 0.0f; // Every frame by default

    TileManager = nullptr;
    bAutoTrackMetrics = true;
    UpdateFrequency = 0.1f; // 10 times per second
    MinimumMovementThreshold = 1.0f; // 1cm

    bIsTracking = false;
    UpdateTimer = 0.0f;
    LastPosition = FVector::ZeroVector;
    LastCellCoords = FIntPoint(-1, -1);
    LastMovementDirection = FVector::ZeroVector;
}

void UMazeMetricsCollector::BeginPlay()
{
    Super::BeginPlay();

    if (!TileManager)
    {
        FindTileManager();
    }

    if (bAutoTrackMetrics && TileManager)
    {
        StartTracking();
    }
}

void UMazeMetricsCollector::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (!bIsTracking || !TileManager)
        return;

    // Update frequency control
    UpdateTimer += DeltaTime;
    if (UpdateTimer >= UpdateFrequency)
    {
        UpdateMetrics(UpdateTimer);
        UpdateTimer = 0.0f;
    }
}

// ==========================================
// TRACKING CONTROL
// ==========================================

void UMazeMetricsCollector::StartTracking()
{
    if (!TileManager)
    {
        UE_LOG(LogTemp, Error, TEXT("MazeMetricsCollector: Cannot start tracking - TileManager not set!"));
        return;
    }

    AActor* Owner = GetOwner();
    if (!Owner)
    {
        UE_LOG(LogTemp, Error, TEXT("MazeMetricsCollector: No owner actor!"));
        return;
    }

    bIsTracking = true;
    LastPosition = Owner->GetActorLocation();

    // Determine current tile 
    CurrentTileCoords = TileManager->WorldPositionToTileCoords(LastPosition);

    // Initialize metrics
    ResetCurrentMetrics();
    CurrentMetrics.TileCoords = CurrentTileCoords;
    CurrentMetrics.EntryTime = GetWorld()->GetTimeSeconds();
    CurrentMetrics.EntryPosition = LastPosition;

    // Get tile data
    if (TileManager->IsTileGenerated(CurrentTileCoords.X, CurrentTileCoords.Y))
    {
        CurrentTileData = TileManager->GetOrGenerateTile(CurrentTileCoords.X, CurrentTileCoords.Y);
        CurrentMetrics.TotalCellsInTile = CurrentTileData.Size * CurrentTileData.Size;
    }

    // Get entry direction (if on main path)
    FPathNode PathNode;
    if (TileManager->GetPathNodeForTile(CurrentTileCoords.X, CurrentTileCoords.Y, PathNode))
    {
        CurrentMetrics.EntryDirection = PathNode.EntryDirection;
        CurrentMetrics.ExitDirection = PathNode.ExitDirection;
    }

    // Initialize cell tracking
    LastCellCoords = GetCellCoordsFromWorldPosition(LastPosition);
    VisitedCellsMap.Empty();
    VisitedCellsMap.Add(LastCellCoords, 1);

    OnTileEntered.Broadcast(CurrentTileCoords);

    UE_LOG(LogTemp, Log, TEXT("MazeMetricsCollector: Started tracking tile (%d, %d)"),
        CurrentTileCoords.X, CurrentTileCoords.Y);
}

// W metodzie StopTracking(), dodaj:
FTileMetrics UMazeMetricsCollector::StopTracking()
{
    if (!bIsTracking)
    {
        UE_LOG(LogTemp, Warning, TEXT("MazeMetricsCollector: Not currently tracking!"));
        return FTileMetrics();
    }

    FinalizeMetrics();

    // Powiadom DifficultyManager
    if (TileManager && TileManager->DifficultyManager && TileManager->bUseAdaptiveDifficulty)
    {
        TileManager->DifficultyManager->UpdateDifficulty(CurrentMetrics);
        UE_LOG(LogTemp, Log, TEXT("MazeMetricsCollector: Updated difficulty manager with metrics"));
    }

    MetricsHistory.Add(CurrentMetrics);
    OnTileExited.Broadcast(CurrentMetrics);

    bIsTracking = false;

    PrintMetricsSummary();

    return CurrentMetrics;
}

void UMazeMetricsCollector::ResetCurrentMetrics()
{
    CurrentMetrics = FTileMetrics();
    VisitedCellsMap.Empty();
    LastCellCoords = FIntPoint(-1, -1);
    LastMovementDirection = FVector::ZeroVector;
}

// ==========================================
// UPDATE LOGIC
// ==========================================

void UMazeMetricsCollector::UpdateMetrics(float DeltaTime)
{
    AActor* Owner = GetOwner();
    if (!Owner)
        return;

    FVector CurrentPosition = Owner->GetActorLocation();

    // Check for tile transition
    CheckTileTransition();

    // Update distance traveled
    float FrameDistance = FVector::Dist(CurrentPosition, LastPosition);
    if (FrameDistance >= MinimumMovementThreshold)
    {
        CurrentMetrics.TotalDistanceTraveled += FrameDistance;

        // Update direction tracking
        FVector MovementDirection = (CurrentPosition - LastPosition).GetSafeNormal();
        UpdateDirectionChanges(MovementDirection);

        LastPosition = CurrentPosition;
    }

    // Update cell visits
    UpdateCellVisits();

    // Calculate real-time metrics
    CalculateExplorationMetrics();
    CalculateDistanceMetrics();
    UpdateDeadEndMetrics();

    // Update average speed
    float ElapsedTime = GetWorld()->GetTimeSeconds() - CurrentMetrics.EntryTime;
    if (ElapsedTime > 0.0f)
    {
        CurrentMetrics.AverageSpeed = CurrentMetrics.TotalDistanceTraveled / ElapsedTime;
    }
}

void UMazeMetricsCollector::CheckTileTransition()
{
    AActor* Owner = GetOwner();
    if (!Owner)
        return;

    FVector CurrentPosition = Owner->GetActorLocation();
    FTileCoordinates NewTileCoords = TileManager->WorldPositionToTileCoords(CurrentPosition);

    // Check if player changed tiles
    if (NewTileCoords != CurrentTileCoords)
    {
        UE_LOG(LogTemp, Log, TEXT("MazeMetricsCollector: Tile transition detected: (%d, %d) -> (%d, %d)"),
            CurrentTileCoords.X, CurrentTileCoords.Y,
            NewTileCoords.X, NewTileCoords.Y);

        // Finalize current tile metrics
        StopTracking();

        // Start tracking new tile
        CurrentTileCoords = NewTileCoords;
        StartTracking();
    }
}

void UMazeMetricsCollector::UpdateCellVisits()
{
    AActor* Owner = GetOwner();
    if (!Owner)
        return;

    FVector CurrentPosition = Owner->GetActorLocation();
    FIntPoint CurrentCell = GetCellCoordsFromWorldPosition(CurrentPosition);

    // Check if moved to new cell
    if (CurrentCell != LastCellCoords)
    {
        // Update visit count
        int32* VisitCount = VisitedCellsMap.Find(CurrentCell);
        if (VisitCount)
        {
            (*VisitCount)++;
            CurrentMetrics.BacktrackCount++;
        }
        else
        {
            VisitedCellsMap.Add(CurrentCell, 1);
            CurrentMetrics.UniqueCellsVisited++;
        }

        // Add to visit history
        FCellVisitData VisitData(CurrentCell.X, CurrentCell.Y, GetWorld()->GetTimeSeconds());
        VisitData.VisitCount = VisitedCellsMap[CurrentCell];
        CurrentMetrics.CellVisitHistory.Add(VisitData);

        CurrentMetrics.TotalCellVisits++;

        // Broadcast event
        OnCellVisited.Broadcast(CurrentCell.X, CurrentCell.Y);

        LastCellCoords = CurrentCell;

        UE_LOG(LogTemp, Verbose, TEXT("MazeMetricsCollector: Visited cell (%d, %d) - Visit count: %d"),
            CurrentCell.X, CurrentCell.Y, VisitedCellsMap[CurrentCell]);
    }
}

void UMazeMetricsCollector::CalculateDistanceMetrics()
{
    // Calculate direct path distance (entry to exit)
    CurrentMetrics.DirectPathDistance = CalculateShortestPathDistance();

    // Calculate path efficiency
    if (CurrentMetrics.TotalDistanceTraveled > 0.0f)
    {
        CurrentMetrics.PathEfficiency = CurrentMetrics.DirectPathDistance / CurrentMetrics.TotalDistanceTraveled;
        CurrentMetrics.PathEfficiency = FMath::Clamp(CurrentMetrics.PathEfficiency, 0.0f, 1.0f);
    }
}

void UMazeMetricsCollector::CalculateExplorationMetrics()
{
    CurrentMetrics.UniqueCellsVisited = VisitedCellsMap.Num();

    if (CurrentMetrics.TotalCellsInTile > 0)
    {
        CurrentMetrics.ExplorationPercentage =
            (static_cast<float>(CurrentMetrics.UniqueCellsVisited) / static_cast<float>(CurrentMetrics.TotalCellsInTile)) * 100.0f;
    }
}

void UMazeMetricsCollector::UpdateDeadEndMetrics()
{
    // Check if current cell is a dead end
    if (IsCellDeadEnd(LastCellCoords.X, LastCellCoords.Y))
    {
        // Check if we haven't counted this dead end yet
        bool bAlreadyCounted = false;
        for (const FCellVisitData& Visit : CurrentMetrics.CellVisitHistory)
        {
            if (Visit.CellX == LastCellCoords.X && Visit.CellY == LastCellCoords.Y)
            {
                if (Visit.VisitCount > 1) // If we've been here before, already counted
                {
                    bAlreadyCounted = true;
                    break;
                }
            }
        }

        if (!bAlreadyCounted)
        {
            CurrentMetrics.DeadEndsEncountered++;
            CurrentMetrics.DeadEndsExplored++;
        }
    }
}

void UMazeMetricsCollector::UpdateDirectionChanges(FVector NewDirection)
{
    if (!LastMovementDirection.IsNearlyZero())
    {
        float DotProduct = FVector::DotProduct(LastMovementDirection, NewDirection);

        // Significant direction change (>45 degrees)
        if (DotProduct < 0.707f) // cos(45°)
        {
            CurrentMetrics.DirectionChanges++;
        }
    }

    LastMovementDirection = NewDirection;
}

void UMazeMetricsCollector::FinalizeMetrics()
{
    AActor* Owner = GetOwner();
    if (!Owner)
        return;

    CurrentMetrics.ExitTime = GetWorld()->GetTimeSeconds();
    CurrentMetrics.ExitPosition = Owner->GetActorLocation();
    CurrentMetrics.TotalTimeInTile = CurrentMetrics.ExitTime - CurrentMetrics.EntryTime;

    // Final calculations
    CalculateDistanceMetrics();
    CalculateExplorationMetrics();

    // Determine if tile was completed (reached exit)
    FIntPoint CurrentCell = GetCellCoordsFromWorldPosition(CurrentMetrics.ExitPosition);
    int32 TileSize = CurrentTileData.Size;

    // Check if player is at edge in exit direction
    switch (CurrentMetrics.ExitDirection)
    {
    case EWallDirection::North:
        CurrentMetrics.bCompletedTile = (CurrentCell.Y == TileSize - 1);
        break;
    case EWallDirection::South:
        CurrentMetrics.bCompletedTile = (CurrentCell.Y == 0);
        break;
    case EWallDirection::East:
        CurrentMetrics.bCompletedTile = (CurrentCell.X == TileSize - 1);
        break;
    case EWallDirection::West:
        CurrentMetrics.bCompletedTile = (CurrentCell.X == 0);
        break;
    }

    // Check if used optimal path (simplified: efficiency > 90%)
    CurrentMetrics.bUsedOptimalPath = (CurrentMetrics.PathEfficiency > 0.9f);

    UE_LOG(LogTemp, Log, TEXT("MazeMetricsCollector: Finalized metrics - Completed: %s, Optimal: %s"),
        CurrentMetrics.bCompletedTile ? TEXT("Yes") : TEXT("No"),
        CurrentMetrics.bUsedOptimalPath ? TEXT("Yes") : TEXT("No"));
}

// ==========================================
// HELPER METHODS
// ==========================================

FIntPoint UMazeMetricsCollector::GetCellCoordsFromWorldPosition(FVector WorldPosition) const
{
    if (!TileManager)
        return FIntPoint(-1, -1);

    // Get tile-local position
    FVector TileCenter = TileManager->TileCoordsToWorldPosition(CurrentTileCoords);
    float CellSize = TileManager->CellSize;
    int32 TileSize = CurrentTileData.Size;

    FVector LocalPos = WorldPosition - TileCenter;
    float HalfTileSize = (TileSize * CellSize) / 2.0f;

    // Convert to cell coordinates
    int32 CellX = FMath::FloorToInt((LocalPos.X + HalfTileSize) / CellSize);
    int32 CellY = FMath::FloorToInt((LocalPos.Y + HalfTileSize) / CellSize);

    // Clamp to tile bounds
    CellX = FMath::Clamp(CellX, 0, TileSize - 1);
    CellY = FMath::Clamp(CellY, 0, TileSize - 1);

    return FIntPoint(CellX, CellY);
}

bool UMazeMetricsCollector::IsCellDeadEnd(int32 CellX, int32 CellY) const
{
    const FMazeCell* Cell = CurrentTileData.GetCell(CellX, CellY);
    if (!Cell)
        return false;

    // Count open passages (walls that are NOT present)
    int32 OpenPassages = 0;
    for (int32 i = 0; i < 4; i++)
    {
        if (Cell->Walls.IsValidIndex(i) && !Cell->Walls[i])
        {
            OpenPassages++;
        }
    }

    // Dead end = only 1 opening
    return (OpenPassages == 1);
}

float UMazeMetricsCollector::CalculateShortestPathDistance() const
{
    if (!TileManager)
        return 0.0f;

    // Simple estimation: Manhattan distance from entry to exit
    // In real scenario, you'd want to use A* pathfinding

    float CellSize = TileManager->CellSize;
    int32 TileSize = CurrentTileData.Size;

    // Get entry and exit cell positions
    int32 EntryCellX = TileSize / 2;
    int32 EntryCellY = 0; // Assuming entry from south

    int32 ExitCellX = TileSize / 2;
    int32 ExitCellY = TileSize - 1; // Assuming exit to north

    // Adjust based on actual entry/exit directions
    switch (CurrentMetrics.EntryDirection)
    {
    case EWallDirection::South:
        EntryCellY = 0;
        break;
    case EWallDirection::North:
        EntryCellY = TileSize - 1;
        break;
    case EWallDirection::West:
        EntryCellX = 0;
        break;
    case EWallDirection::East:
        EntryCellX = TileSize - 1;
        break;
    }

    switch (CurrentMetrics.ExitDirection)
    {
    case EWallDirection::South:
        ExitCellY = 0;
        break;
    case EWallDirection::North:
        ExitCellY = TileSize - 1;
        break;
    case EWallDirection::West:
        ExitCellX = 0;
        break;
    case EWallDirection::East:
        ExitCellX = TileSize - 1;
        break;
    }

    // Manhattan distance
    int32 DeltaX = FMath::Abs(ExitCellX - EntryCellX);
    int32 DeltaY = FMath::Abs(ExitCellY - EntryCellY);

    return (DeltaX + DeltaY) * CellSize;
}

void UMazeMetricsCollector::FindTileManager()
{
    TArray<AActor*> FoundActors;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), ATileManager::StaticClass(), FoundActors);

    if (FoundActors.Num() > 0)
    {
        TileManager = Cast<ATileManager>(FoundActors[0]);
        UE_LOG(LogTemp, Log, TEXT("MazeMetricsCollector: Found TileManager: %s"), *TileManager->GetName());
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("MazeMetricsCollector: No TileManager found in level!"));
    }
}

// ==========================================
// METRIC ACCESS
// ==========================================

bool UMazeMetricsCollector::GetMetricsForTile(FTileCoordinates TileCoords, FTileMetrics& OutMetrics) const
{
    for (const FTileMetrics& Metrics : MetricsHistory)
    {
        if (Metrics.TileCoords == TileCoords)
        {
            OutMetrics = Metrics;
            return true;
        }
    }
    return false;
}

FTileMetrics UMazeMetricsCollector::GetAverageMetrics() const
{
    if (MetricsHistory.Num() == 0)
        return FTileMetrics();

    FTileMetrics Average;
    int32 Count = MetricsHistory.Num();

    for (const FTileMetrics& Metrics : MetricsHistory)
    {
        Average.TotalTimeInTile += Metrics.TotalTimeInTile;
        Average.TotalDistanceTraveled += Metrics.TotalDistanceTraveled;
        Average.PathEfficiency += Metrics.PathEfficiency;
        Average.ExplorationPercentage += Metrics.ExplorationPercentage;
        Average.BacktrackCount += Metrics.BacktrackCount;
        Average.DeadEndsEncountered += Metrics.DeadEndsEncountered;
        Average.DirectionChanges += Metrics.DirectionChanges;
        Average.AverageSpeed += Metrics.AverageSpeed;
    }

    Average.TotalTimeInTile /= Count;
    Average.TotalDistanceTraveled /= Count;
    Average.PathEfficiency /= Count;
    Average.ExplorationPercentage /= Count;
    Average.BacktrackCount /= Count;
    Average.DeadEndsEncountered /= Count;
    Average.DirectionChanges /= Count;
    Average.AverageSpeed /= Count;

    return Average;
}

int32 UMazeMetricsCollector::GetCompletedTileCount() const
{
    int32 Count = 0;
    for (const FTileMetrics& Metrics : MetricsHistory)
    {
        if (Metrics.bCompletedTile)
        {
            Count++;
        }
    }
    return Count;
}

// ==========================================
// DATA EXPORT
// ==========================================

FString UMazeMetricsCollector::ExportMetricsToJSON() const
{
    FString JSONString;
    TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JSONString);

    Writer->WriteObjectStart();
    Writer->WriteArrayStart("metrics");

    for (const FTileMetrics& Metrics : MetricsHistory)
    {
        Writer->WriteObjectStart();

        Writer->WriteValue("tile_x", Metrics.TileCoords.X);
        Writer->WriteValue("tile_y", Metrics.TileCoords.Y);
        Writer->WriteValue("time_in_tile", Metrics.TotalTimeInTile);
        Writer->WriteValue("distance_traveled", Metrics.TotalDistanceTraveled);
        Writer->WriteValue("path_efficiency", Metrics.PathEfficiency);
        Writer->WriteValue("exploration_percentage", Metrics.ExplorationPercentage);
        Writer->WriteValue("backtrack_count", Metrics.BacktrackCount);
        Writer->WriteValue("dead_ends_encountered", Metrics.DeadEndsEncountered);
        Writer->WriteValue("direction_changes", Metrics.DirectionChanges);
        Writer->WriteValue("average_speed", Metrics.AverageSpeed);
        Writer->WriteValue("completed", Metrics.bCompletedTile);
        Writer->WriteValue("optimal_path", Metrics.bUsedOptimalPath);

        Writer->WriteObjectEnd();
    }

    Writer->WriteArrayEnd();
    Writer->WriteObjectEnd();
    Writer->Close();

    return JSONString;
}

bool UMazeMetricsCollector::SaveMetricsToFile(const FString& Filename)
{
    FString JSONString = ExportMetricsToJSON();
    FString FilePath = FPaths::ProjectSavedDir() + TEXT("Metrics/") + Filename + TEXT(".json");

    if (FFileHelper::SaveStringToFile(JSONString, *FilePath))
    {
        UE_LOG(LogTemp, Log, TEXT("MazeMetricsCollector: Metrics saved to %s"), *FilePath);
        return true;
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("MazeMetricsCollector: Failed to save metrics to %s"), *FilePath);
        return false;
    }
}

void UMazeMetricsCollector::PrintMetricsSummary() const
{
    UE_LOG(LogTemp, Warning, TEXT("=== MAZE METRICS SUMMARY ==="));
    UE_LOG(LogTemp, Warning, TEXT("Total Tiles Tracked: %d"), MetricsHistory.Num());
    UE_LOG(LogTemp, Warning, TEXT("Tiles Completed: %d"), GetCompletedTileCount());

    if (MetricsHistory.Num() > 0)
    {
        FTileMetrics Avg = GetAverageMetrics();

        UE_LOG(LogTemp, Warning, TEXT("Average Time per Tile: %.2f seconds"), Avg.TotalTimeInTile);
        UE_LOG(LogTemp, Warning, TEXT("Average Distance: %.2f cm"), Avg.TotalDistanceTraveled);
        UE_LOG(LogTemp, Warning, TEXT("Average Path Efficiency: %.2f%%"), Avg.PathEfficiency * 100.0f);
        UE_LOG(LogTemp, Warning, TEXT("Average Exploration: %.2f%%"), Avg.ExplorationPercentage);
        UE_LOG(LogTemp, Warning, TEXT("Average Backtracks: %d"), Avg.BacktrackCount);
        UE_LOG(LogTemp, Warning, TEXT("Average Dead Ends: %d"), Avg.DeadEndsEncountered);
        UE_LOG(LogTemp, Warning, TEXT("Average Speed: %.2f cm/s"), Avg.AverageSpeed);
    }

    UE_LOG(LogTemp, Warning, TEXT("============================"));
}
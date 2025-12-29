// TileManager.cpp
#include "TileManager.h"
#include "MazeRenderer.h"
#include "DifficultyManager.h"
#include "MazeMetricsCollector.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/GameplayStatics.h"

ATileManager::ATileManager()
{
    PrimaryActorTick.bCanEverTick = false;

    // Default values
    TileSize = 15;
    CellSize = 100.0f;
    GridSize = 10;
    GlobalEntry = FTileCoordinates(5, 0);
    GlobalExit = FTileCoordinates(5, 9);
    MazeSeed = -1;

    // Entry/Exit cell positions (center of tile)
    GlobalEntryCellX = 7;  // Center of 15x15 tile (0-14, middle = 7)
    GlobalExitCellX = 7;   // Center of 15x15 tile

    // Rendering defaults
    MazeRenderer = nullptr;
    bAutoGenerateOnBeginPlay = true;
    bAutoRenderAfterGeneration = true;

    DifficultyManager = nullptr;
    bUseAdaptiveDifficulty = true;
}

void ATileManager::BeginPlay()
{
    Super::BeginPlay();

    InitializeDefaults();

    UE_LOG(LogTemp, Log, TEXT("TileManager: Initialized with %dx%d grid, TileSize=%d, CellSize=%.1f"),
        GridSize, GridSize, TileSize, CellSize);

    // Auto-generate if enabled
    if (bAutoGenerateOnBeginPlay)
    {
        // Use timer to allow other actors to initialize
        FTimerHandle TimerHandle;
        GetWorld()->GetTimerManager().SetTimer(TimerHandle, [this]()
            {
                if (!MazeRenderer)
                {
                    FindMazeRenderer();
                }

                UE_LOG(LogTemp, Warning, TEXT("TileManager: Auto-generating all tiles..."));
                GenerateAllTiles();

            }, 0.1f, false);
    }
}

void ATileManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void ATileManager::InitializeDefaults()
{
    // Ensure tile size is odd
    if (TileSize % 2 == 0)
    {
        TileSize++;
        UE_LOG(LogTemp, Warning, TEXT("TileManager: TileSize adjusted to %d (must be odd)"), TileSize);
    }

    // Clamp entry/exit cell positions
    GlobalEntryCellX = FMath::Clamp(GlobalEntryCellX, 0, TileSize - 1);
    GlobalExitCellX = FMath::Clamp(GlobalExitCellX, 0, TileSize - 1);

    // Clear any existing tiles
    TileMap.Empty();

    // Generate global path
    GenerateGlobalPath();
}

// ==========================================
// PATH GENERATION
// ==========================================

void ATileManager::GenerateGlobalPath()
{
    MainPath.Empty();
    PathNodeMap.Empty();

    FRandomStream RandomStream;
    if (MazeSeed == -1)
    {
        RandomStream.Initialize(FMath::Rand());
    }
    else
    {
        RandomStream.Initialize(MazeSeed);
    }

    GenerateRandomPathInternal(RandomStream);

    UE_LOG(LogTemp, Warning, TEXT("TileManager: Generated main path with %d tiles"), MainPath.Num());
}

void ATileManager::GenerateRandomPathInternal(FRandomStream& RandomStream)
{
    FTileCoordinates CurrentTile = GlobalEntry;
    FTileCoordinates ExitTile = GlobalExit;

    EWallDirection LastDirection = EWallDirection::North; // Initial direction

    // Add entry node
    FPathNode EntryNode(CurrentTile, EWallDirection::South, EWallDirection::North);
    MainPath.Add(EntryNode);
    PathNodeMap.Add(CurrentTile, EntryNode);

    int32 MaxIterations = GridSize * GridSize * 2; // Safety limit
    int32 Iterations = 0;

    while (CurrentTile != ExitTile && Iterations < MaxIterations)
    {
        Iterations++;

        // Get valid directions (can't go back)
        TArray<EWallDirection> ValidDirections = GetValidDirectionsFrom(
            CurrentTile.X, CurrentTile.Y, GetOppositeDirection(LastDirection));

        if (ValidDirections.Num() == 0)
        {
            UE_LOG(LogTemp, Error, TEXT("TileManager: No valid directions from (%d, %d)! Path generation failed."),
                CurrentTile.X, CurrentTile.Y);
            break;
        }

        // Weighted selection: prefer direction toward exit
        EWallDirection ChosenDirection;

        // Calculate direction toward exit
        int32 DeltaX = ExitTile.X - CurrentTile.X;
        int32 DeltaY = ExitTile.Y - CurrentTile.Y;

        EWallDirection PreferredDirection;
        if (FMath::Abs(DeltaY) > FMath::Abs(DeltaX))
        {
            // Prefer vertical movement
            PreferredDirection = (DeltaY > 0) ? EWallDirection::North : EWallDirection::South;
        }
        else
        {
            // Prefer horizontal movement
            PreferredDirection = (DeltaX > 0) ? EWallDirection::East : EWallDirection::West;
        }

        // 70% chance to go toward exit, 30% random (for interesting paths)
        bool bUsePreferred = RandomStream.FRand() < 0.7f;

        if (bUsePreferred && ValidDirections.Contains(PreferredDirection))
        {
            ChosenDirection = PreferredDirection;
        }
        else
        {
            // Random choice from valid directions
            int32 RandomIndex = RandomStream.RandRange(0, ValidDirections.Num() - 1);
            ChosenDirection = ValidDirections[RandomIndex];
        }

        // Move to next tile
        FTileCoordinates NextTile = CurrentTile;
        switch (ChosenDirection)
        {
        case EWallDirection::North:
            NextTile.Y++;
            break;
        case EWallDirection::South:
            NextTile.Y--;
            break;
        case EWallDirection::East:
            NextTile.X++;
            break;
        case EWallDirection::West:
            NextTile.X--;
            break;
        }

        // Create path node
        EWallDirection EntryDir = GetOppositeDirection(ChosenDirection);
        EWallDirection ExitDir = ChosenDirection; // Default, will be updated if not at exit

        FPathNode Node(NextTile, EntryDir, ExitDir);

        // Update previous node's exit direction
        if (MainPath.Num() > 0)
        {
            MainPath.Last().ExitDirection = ChosenDirection;
            PathNodeMap[CurrentTile].ExitDirection = ChosenDirection;
        }

        MainPath.Add(Node);
        PathNodeMap.Add(NextTile, Node);

        CurrentTile = NextTile;
        LastDirection = ChosenDirection;

        UE_LOG(LogTemp, Log, TEXT("TileManager: Path step %d: (%d, %d) Entry=%s Exit=%s"),
            MainPath.Num(), CurrentTile.X, CurrentTile.Y,
            *UEnum::GetValueAsString(EntryDir),
            *UEnum::GetValueAsString(ExitDir));
    }

    // Fix the last node (exit tile)
    if (MainPath.Num() > 0)
    {
        FPathNode& LastNode = MainPath.Last();
        LastNode.ExitDirection = EWallDirection::North; // Exit goes north
        PathNodeMap[LastNode.TileCoords] = LastNode;
    }

    if (Iterations >= MaxIterations)
    {
        UE_LOG(LogTemp, Error, TEXT("TileManager: Path generation exceeded max iterations!"));
    }
}

TArray<EWallDirection> ATileManager::GetValidDirectionsFrom(int32 TileX, int32 TileY,
    EWallDirection ComingFrom) const
{
    TArray<EWallDirection> Directions;

    // Check North
    if (TileY < GridSize - 1 && ComingFrom != EWallDirection::North)
    {
        FTileCoordinates NextCoords(TileX, TileY + 1);
        if (!PathNodeMap.Contains(NextCoords)) // Don't revisit tiles
        {
            Directions.Add(EWallDirection::North);
        }
    }

    // Check South
    if (TileY > 0 && ComingFrom != EWallDirection::South)
    {
        FTileCoordinates NextCoords(TileX, TileY - 1);
        if (!PathNodeMap.Contains(NextCoords))
        {
            Directions.Add(EWallDirection::South);
        }
    }

    // Check East
    if (TileX < GridSize - 1 && ComingFrom != EWallDirection::East)
    {
        FTileCoordinates NextCoords(TileX + 1, TileY);
        if (!PathNodeMap.Contains(NextCoords))
        {
            Directions.Add(EWallDirection::East);
        }
    }

    // Check West
    if (TileX > 0 && ComingFrom != EWallDirection::West)
    {
        FTileCoordinates NextCoords(TileX - 1, TileY);
        if (!PathNodeMap.Contains(NextCoords))
        {
            Directions.Add(EWallDirection::West);
        }
    }

    return Directions;
}

EWallDirection ATileManager::GetOppositeDirection(EWallDirection Direction)
{
    switch (Direction)
    {
    case EWallDirection::North: return EWallDirection::South;
    case EWallDirection::South: return EWallDirection::North;
    case EWallDirection::East: return EWallDirection::West;
    case EWallDirection::West: return EWallDirection::East;
    default: return EWallDirection::North;
    }
}

bool ATileManager::IsTileOnMainPath(int32 TileX, int32 TileY) const
{
    FTileCoordinates Coords(TileX, TileY);
    return PathNodeMap.Contains(Coords);
}

bool ATileManager::GetPathNodeForTile(int32 TileX, int32 TileY, FPathNode& OutNode) const
{
    FTileCoordinates Coords(TileX, TileY);
    if (const FPathNode* Node = PathNodeMap.Find(Coords))
    {
        OutNode = *Node;
        return true;
    }
    return false;
}

void ATileManager::DetermineEntryExitForTile(int32 TileX, int32 TileY,
    EWallDirection& OutEntryDir, int32& OutEntryCellIdx,
    EWallDirection& OutExitDir, int32& OutExitCellIdx) const
{
    int32 CenterCell = TileSize / 2;

    // Check if tile is on main path
    FPathNode PathNode;
    if (GetPathNodeForTile(TileX, TileY, PathNode))
    {
        // Use path information
        OutEntryDir = PathNode.EntryDirection;
        OutExitDir = PathNode.ExitDirection;

        // Special handling for global entry/exit
        if (IsGlobalEntry(TileX, TileY))
        {
            OutEntryCellIdx = GlobalEntryCellX;
        }
        else
        {
            OutEntryCellIdx = CenterCell;
        }

        if (IsGlobalExit(TileX, TileY))
        {
            OutExitCellIdx = GlobalExitCellX;
        }
        else
        {
            OutExitCellIdx = CenterCell;
        }

        UE_LOG(LogTemp, Log, TEXT("TileManager: Tile (%d, %d) on main path - Entry=%s Exit=%s"),
            TileX, TileY,
            *UEnum::GetValueAsString(OutEntryDir),
            *UEnum::GetValueAsString(OutExitDir));

        return;
    }

    // Tile NOT on main path - use default logic (dead-end tiles)
    OutEntryDir = EWallDirection::South;
    OutEntryCellIdx = CenterCell;
    OutExitDir = EWallDirection::South; // Same as entry = dead end
    OutExitCellIdx = CenterCell;

    UE_LOG(LogTemp, Log, TEXT("TileManager: Tile (%d, %d) NOT on main path - creating dead-end tile"),
        TileX, TileY);
}

// ==========================================
// TILE GENERATION
// ==========================================

FMazeTile ATileManager::GetOrGenerateTile(int32 TileX, int32 TileY)
{
    TArray<FTileMetrics> EmptyMetrics;
    return GetOrGenerateTileWithMetrics(TileX, TileY, EmptyMetrics);
}

bool ATileManager::IsTileGenerated(int32 TileX, int32 TileY) const
{
    FTileCoordinates Coords(TileX, TileY);
    return TileMap.Contains(Coords);
}

FMazeTile ATileManager::GenerateTile(int32 TileX, int32 TileY, EMazeAlgorithm Algorithm)
{
    // Generate base maze
    int32 Seed = (MazeSeed == -1) ? FMath::Rand() : (MazeSeed + TileX * 1000 + TileY);
    FMazeTile Tile = UMazeGenerator::GenerateMaze(TileSize, Algorithm, Seed);

    // Determine entry and exit for this tile
    EWallDirection EntryDir, ExitDir;
    int32 EntryCellIdx, ExitCellIdx;

    DetermineEntryExitForTile(TileX, TileY, EntryDir, EntryCellIdx, ExitDir, ExitCellIdx);

    // Add border walls with entry/exit openings
    UMazeGenerator::AddBorderWalls(Tile, EntryDir, EntryCellIdx, ExitDir, ExitCellIdx, false);

    // Apply global boundary walls (overrides local borders where needed)
    ApplyBoundaryWalls(Tile, TileX, TileY);

    return Tile;
}

void ATileManager::GenerateAllTiles()
{
    UE_LOG(LogTemp, Warning, TEXT("TileManager: Generating ALL tiles (%dx%d = %d tiles)..."),
        GridSize, GridSize, GridSize * GridSize);

    for (int32 Y = 0; Y < GridSize; Y++)
    {
        for (int32 X = 0; X < GridSize; X++)
        {
            GetOrGenerateTile(X, Y);
        }
    }

    UE_LOG(LogTemp, Warning, TEXT("TileManager: All tiles generated! Total: %d"), TileMap.Num());

    // Auto-render if enabled
    if (bAutoRenderAfterGeneration)
    {
        RenderAllTiles();
    }
}

void ATileManager::ClearAllTiles()
{
    int32 Count = TileMap.Num();
    TileMap.Empty();

    UE_LOG(LogTemp, Warning, TEXT("TileManager: Cleared %d tiles"), Count);

    // Clear renderer if available
    if (MazeRenderer)
    {
        MazeRenderer->ClearAllWalls();
    }
}

// ==========================================
// RENDERING INTEGRATION
// ==========================================

void ATileManager::RenderAllTiles()
{
    if (!MazeRenderer)
    {
        UE_LOG(LogTemp, Warning, TEXT("TileManager: No MazeRenderer assigned. Attempting to find one..."));
        FindMazeRenderer();
    }

    if (MazeRenderer)
    {
        UE_LOG(LogTemp, Log, TEXT("TileManager: Triggering render of %d tiles..."), TileMap.Num());
        MazeRenderer->RenderAllTiles(this);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("TileManager: Cannot render - MazeRenderer not found!"));
    }
}

void ATileManager::FindMazeRenderer()
{
    TArray<AActor*> FoundActors;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), AMazeRenderer::StaticClass(), FoundActors);

    if (FoundActors.Num() > 0)
    {
        MazeRenderer = Cast<AMazeRenderer>(FoundActors[0]);
        UE_LOG(LogTemp, Log, TEXT("TileManager: Found MazeRenderer: %s"), *MazeRenderer->GetName());
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("TileManager: No MazeRenderer found in level. Please add one or assign manually."));
    }
}

// ==========================================
// BOUNDARY MANAGEMENT
// ==========================================

bool ATileManager::IsOnGlobalBoundary(int32 TileX, int32 TileY) const
{
    return (TileX == 0 || TileX == GridSize - 1 || TileY == 0 || TileY == GridSize - 1);
}

TArray<EWallDirection> ATileManager::GetBoundaryWalls(int32 TileX, int32 TileY) const
{
    TArray<EWallDirection> Walls;

    if (TileX == 0) Walls.Add(EWallDirection::West);
    if (TileX == GridSize - 1) Walls.Add(EWallDirection::East);
    if (TileY == 0) Walls.Add(EWallDirection::South);
    if (TileY == GridSize - 1) Walls.Add(EWallDirection::North);

    return Walls;
}

bool ATileManager::IsGlobalEntry(int32 TileX, int32 TileY) const
{
    return (TileX == GlobalEntry.X && TileY == GlobalEntry.Y);
}

bool ATileManager::IsGlobalExit(int32 TileX, int32 TileY) const
{
    return (TileX == GlobalExit.X && TileY == GlobalExit.Y);
}

void ATileManager::ApplyBoundaryWalls(FMazeTile& Tile, int32 TileX, int32 TileY)
{
    // Get which walls this tile should have
    TArray<EWallDirection> BoundaryWalls = GetBoundaryWalls(TileX, TileY);

    // Special case: Global entry and exit should NOT have wall in entry/exit direction
    bool bIsEntry = IsGlobalEntry(TileX, TileY);
    bool bIsExit = IsGlobalExit(TileX, TileY);

    for (EWallDirection Direction : BoundaryWalls)
    {
        // Entry/Exit: Add selective walls (all except center cell)
        if (bIsEntry && Direction == EWallDirection::South)
        {
            AddSelectiveExternalWall(Tile, Direction, GlobalEntryCellX);
            UE_LOG(LogTemp, Log, TEXT("TileManager: Added selective ENTRY wall at cell %d for tile (%d, %d)"),
                GlobalEntryCellX, TileX, TileY);
            continue;
        }

        if (bIsExit && Direction == EWallDirection::North)
        {
            AddSelectiveExternalWall(Tile, Direction, GlobalExitCellX);
            UE_LOG(LogTemp, Log, TEXT("TileManager: Added selective EXIT wall at cell %d for tile (%d, %d)"),
                GlobalExitCellX, TileX, TileY);
            continue;
        }

        // Normal boundary walls (full wall)
        UMazeGenerator::AddExternalWall(Tile, Direction);
    }

    if (BoundaryWalls.Num() > 0)
    {
        UE_LOG(LogTemp, Log, TEXT("TileManager: Applied %d boundary walls to tile (%d, %d)"),
            BoundaryWalls.Num(), TileX, TileY);
    }
}

void ATileManager::AddSelectiveExternalWall(FMazeTile& Tile, EWallDirection Direction, int32 ExceptionCellIndex)
{
    for (int32 i = 0; i < Tile.Size; i++)
    {
        if (i == ExceptionCellIndex)
        {
            continue;
        }

        FMazeCell* Cell = nullptr;
        int32 WallIndex = -1;

        switch (Direction)
        {
        case EWallDirection::North:
            Cell = Tile.GetCell(i, Tile.Size - 1);
            WallIndex = 0;
            break;

        case EWallDirection::South:
            Cell = Tile.GetCell(i, 0);
            WallIndex = 1;
            break;

        case EWallDirection::East:
            Cell = Tile.GetCell(Tile.Size - 1, i);
            WallIndex = 2;
            break;

        case EWallDirection::West:
            Cell = Tile.GetCell(0, i);
            WallIndex = 3;
            break;
        }

        if (Cell && WallIndex >= 0 && WallIndex < 4)
        {
            Cell->Walls[WallIndex] = true;
        }
    }
}

// ==========================================
// ALGORITHM SELECTION
// ==========================================


// ==========================================
// COORDINATE CONVERSION
// ==========================================

FTileCoordinates ATileManager::WorldPositionToTileCoords(FVector WorldPosition) const
{
    FVector LocalPosition = WorldPosition - GetActorLocation();

    float TileWorldSize = GetTileWorldSize();
    int32 TileX = FMath::FloorToInt(LocalPosition.X / TileWorldSize);
    int32 TileY = FMath::FloorToInt(LocalPosition.Y / TileWorldSize);

    TileX = FMath::Clamp(TileX, 0, GridSize - 1);
    TileY = FMath::Clamp(TileY, 0, GridSize - 1);

    return FTileCoordinates(TileX, TileY);
}

FVector ATileManager::TileCoordsToWorldPosition(FTileCoordinates TileCoords) const
{
    float TileWorldSize = GetTileWorldSize();

    FVector TilePosition;
    TilePosition.X = TileCoords.X * TileWorldSize + (TileWorldSize / 2.0f);
    TilePosition.Y = TileCoords.Y * TileWorldSize + (TileWorldSize / 2.0f);
    TilePosition.Z = 0.0f;

    return GetActorLocation() + TilePosition;
}

float ATileManager::GetTileWorldSize() const
{
    return TileSize * CellSize;
}

// ==========================================
// STATISTICS
// ==========================================

int32 ATileManager::GetGeneratedTileCount() const
{
    return TileMap.Num();
}

int32 ATileManager::GetTotalTileCount() const
{
    return GridSize * GridSize;
}

float ATileManager::GetExplorationPercentage() const
{
    if (GetTotalTileCount() == 0) return 0.0f;
    return (static_cast<float>(GetGeneratedTileCount()) / static_cast<float>(GetTotalTileCount())) * 100.0f;
}

// ==========================================
// VALIDATION
// ==========================================

bool ATileManager::AreValidTileCoordinates(int32 TileX, int32 TileY) const
{
    return (TileX >= 0 && TileX < GridSize && TileY >= 0 && TileY < GridSize);
}
TArray<FTileCoordinates> ATileManager::GetMainPathTiles() const
{
    TArray<FTileCoordinates> PathTiles;

    for (const FPathNode& Node : MainPath)
    {
        PathTiles.Add(Node.TileCoords);
    }

    return PathTiles;
}



FMazeTile ATileManager::GetOrGenerateTileWithMetrics(int32 TileX, int32 TileY, const TArray<FTileMetrics>& PlayerMetrics)
{
    if (!AreValidTileCoordinates(TileX, TileY))
    {
        UE_LOG(LogTemp, Error, TEXT("TileManager: Invalid tile coordinates (%d, %d)"), TileX, TileY);
        return FMazeTile();
    }

    FTileCoordinates Coords(TileX, TileY);
    if (TileMap.Contains(Coords))
    {
        UE_LOG(LogTemp, Log, TEXT("TileManager: Returning existing tile at (%d, %d)"), TileX, TileY);
        return TileMap[Coords];
    }

    UE_LOG(LogTemp, Log, TEXT("TileManager: Generating new tile at (%d, %d)"), TileX, TileY);

    EMazeAlgorithm Algorithm = SelectAlgorithmForTile(TileX, TileY, PlayerMetrics);
    FMazeTile NewTile = GenerateTile(TileX, TileY, Algorithm); //funkja ktora  danym punkcie siatki potrafi wygenerowac tile 

    TileMap.Add(Coords, NewTile);

    UE_LOG(LogTemp, Log, TEXT("TileManager: Tile (%d, %d) generated with %s. Total tiles: %d"),
        TileX, TileY, *UEnum::GetValueAsString(Algorithm), TileMap.Num());

    return NewTile;
}


EMazeAlgorithm ATileManager::SelectAlgorithmForTile(int32 TileX, int32 TileY,
    const TArray<FTileMetrics>& PlayerMetrics) const
{
    // Tile nie na g³ównej œcie¿ce = zawsze Prima (³atwy)
    if (!IsTileOnMainPath(TileX, TileY))
    {
        return EMazeAlgorithm::Prima;
    }

    // Adaptacyjna trudnoœæ wy³¹czona = Prima
    if (!bUseAdaptiveDifficulty || !DifficultyManager)
    {
        return EMazeAlgorithm::Prima;
    }

    // Pierwszy tile = zawsze Prima
    if (PlayerMetrics.Num() == 0)
    {
        UE_LOG(LogTemp, Log, TEXT("TileManager: First tile - using Prima"));
        return EMazeAlgorithm::Prima;
    }

    // U¿yj DifficultyManager
    EMazeAlgorithm RecommendedAlgorithm = DifficultyManager->GetRecommendedAlgorithm(PlayerMetrics);

    UE_LOG(LogTemp, Warning, TEXT("TileManager: Adaptive difficulty selected %s for tile (%d, %d) based on %d metrics"),
        *UEnum::GetValueAsString(RecommendedAlgorithm), TileX, TileY, PlayerMetrics.Num());

    return RecommendedAlgorithm;
}


void ATileManager::GenerateAllTilesWithSimulatedProgress(float SimulatedSkillLevel)
{
    UE_LOG(LogTemp, Warning, TEXT("TileManager: Generating ALL tiles with simulated skill level %.1f..."),
        SimulatedSkillLevel);

    TArray<FTileMetrics> SimulatedMetrics;

    for (int32 i = 0; i < 3; i++)
    {
        FTileMetrics Simulated;
        Simulated.PathEfficiency = FMath::FRandRange(0.6f, 0.9f);
        Simulated.ExplorationPercentage = FMath::FRandRange(30.0f, 60.0f);
        Simulated.TotalTimeInTile = FMath::FRandRange(25.0f, 40.0f);
        SimulatedMetrics.Add(Simulated);
    }

    for (int32 Y = 0; Y < GridSize; Y++)
    {
        for (int32 X = 0; X < GridSize; X++)
        {
            GetOrGenerateTileWithMetrics(X, Y, SimulatedMetrics);
        }
    }

    UE_LOG(LogTemp, Warning, TEXT("TileManager: All tiles generated! Total: %d"), TileMap.Num());

    if (bAutoRenderAfterGeneration)
    {
        RenderAllTiles();
    }
}
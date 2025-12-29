// MazeGenerator.cpp - POPRAWIONA WERSJA
#include "MazeGenerator.h"

FMazeTile UMazeGenerator::GenerateMaze(int32 Size, EMazeAlgorithm Algorithm, int32 RandomSeed)
{
    // Ensure size is odd (for proper center point and spanning tree)
    if (Size % 2 == 0)
    {
        Size++;
        UE_LOG(LogTemp, Warning, TEXT("MazeGenerator: Size adjusted to %d (must be odd)"), Size);
    }

    // Ensure minimum size
    if (Size < 5)
    {
        Size = 5;
        UE_LOG(LogTemp, Warning, TEXT("MazeGenerator: Size adjusted to minimum (5)"));
    }

    FMazeTile Tile;
    InitializeMazeTile(Tile, Size, Algorithm);

    FRandomStream RandomStream;
    if (RandomSeed == -1)
    {
        RandomStream.Initialize(FMath::Rand());
    }
    else
    {
        RandomStream.Initialize(RandomSeed);
    }

    // Generate based on selected algorithm
    switch (Algorithm)
    {
    case EMazeAlgorithm::Prima:
        GeneratePrimInternal(Tile, RandomStream);
        break;
    case EMazeAlgorithm::Kruskal:
        GenerateKruskalInternal(Tile, RandomStream);
        break;
    case EMazeAlgorithm::RecursiveBacktracking:
        GenerateBacktrackingInternal(Tile, RandomStream);
        break;
    default:
        GeneratePrimInternal(Tile, RandomStream);
        break;
    }

    // CRITICAL: Remove external walls for seamless connection
    RemoveExternalWalls(Tile);

    UE_LOG(LogTemp, Log, TEXT("MazeGenerator: Generated %dx%d maze using %s algorithm"),
        Size, Size, *UEnum::GetValueAsString(Algorithm));

    return Tile;
}

FMazeTile UMazeGenerator::GeneratePrimMaze(int32 Size, int32 RandomSeed)
{
    return GenerateMaze(Size, EMazeAlgorithm::Prima, RandomSeed);
}

FMazeTile UMazeGenerator::GenerateKruskalMaze(int32 Size, int32 RandomSeed)
{
    return GenerateMaze(Size, EMazeAlgorithm::Kruskal, RandomSeed);
}

FMazeTile UMazeGenerator::GenerateBacktrackingMaze(int32 Size, int32 RandomSeed)
{
    return GenerateMaze(Size, EMazeAlgorithm::RecursiveBacktracking, RandomSeed);
}

void UMazeGenerator::InitializeMazeTile(FMazeTile& Tile, int32 Size, EMazeAlgorithm Algorithm)
{
    Tile.Size = Size;
    Tile.Algorithm = Algorithm;
    Tile.Cells.Empty();
    Tile.Cells.Reserve(Size * Size);

    // Initialize all cells with walls
    for (int32 Y = 0; Y < Size; Y++)
    {
        for (int32 X = 0; X < Size; X++)
        {
            FMazeCell Cell(X, Y);
            Tile.Cells.Add(Cell);
        }
    }

    // Initialize external walls as not present (will be removed)
    Tile.ExternalWalls.SetNum(4);
    Tile.ExternalWalls[0] = false; // North
    Tile.ExternalWalls[1] = false; // South
    Tile.ExternalWalls[2] = false; // East
    Tile.ExternalWalls[3] = false; // West
}

void UMazeGenerator::GeneratePrimInternal(FMazeTile& Tile, FRandomStream& RandomStream)
{
    // Prim's Algorithm for Maze Generation
    TArray<FMazeEdge> WallList;

    // Start from center cell (for odd-sized grids)
    int32 StartX = Tile.Size / 2;
    int32 StartY = Tile.Size / 2;

    FMazeCell* StartCell = Tile.GetCell(StartX, StartY);
    if (StartCell)
    {
        StartCell->bVisited = true;

        // Add walls of starting cell
        TArray<FIntPoint> Neighbors = GetAllNeighbors(Tile, StartX, StartY);
        for (const FIntPoint& Neighbor : Neighbors)
        {
            int32 CellIndex1 = CoordToIndex(StartX, StartY, Tile.Size);
            int32 CellIndex2 = CoordToIndex(Neighbor.X, Neighbor.Y, Tile.Size);

            EWallDirection Dir = EWallDirection::North;
            if (Neighbor.Y < StartY) Dir = EWallDirection::South;
            else if (Neighbor.Y > StartY) Dir = EWallDirection::North;
            else if (Neighbor.X > StartX) Dir = EWallDirection::East;
            else if (Neighbor.X < StartX) Dir = EWallDirection::West;

            WallList.Add(FMazeEdge(CellIndex1, CellIndex2, Dir));
        }
    }

    // Process wall list
    while (WallList.Num() > 0)
    {
        // Pick random wall
        int32 RandomIndex = RandomStream.RandRange(0, WallList.Num() - 1);
        FMazeEdge Edge = WallList[RandomIndex];
        WallList.RemoveAt(RandomIndex);

        FIntPoint Coord1 = IndexToCoord(Edge.CellIndex1, Tile.Size);
        FIntPoint Coord2 = IndexToCoord(Edge.CellIndex2, Tile.Size);

        FMazeCell* Cell1 = Tile.GetCell(Coord1.X, Coord1.Y);
        FMazeCell* Cell2 = Tile.GetCell(Coord2.X, Coord2.Y);

        if (Cell1 && Cell2)
        {
            // If one cell is visited and the other is not
            if (Cell1->bVisited && !Cell2->bVisited)
            {
                // Remove wall between them
                RemoveWallBetween(Tile, Coord1.X, Coord1.Y, Coord2.X, Coord2.Y);
                Cell2->bVisited = true;

                // Add walls of newly visited cell
                TArray<FIntPoint> Neighbors = GetAllNeighbors(Tile, Coord2.X, Coord2.Y);
                for (const FIntPoint& Neighbor : Neighbors)
                {
                    FMazeCell* NeighborCell = Tile.GetCell(Neighbor.X, Neighbor.Y);
                    if (NeighborCell && !NeighborCell->bVisited)
                    {
                        int32 CellIdx = CoordToIndex(Coord2.X, Coord2.Y, Tile.Size);
                        int32 NeighborIdx = CoordToIndex(Neighbor.X, Neighbor.Y, Tile.Size);

                        EWallDirection Dir = EWallDirection::North;
                        if (Neighbor.Y < Coord2.Y) Dir = EWallDirection::South;
                        else if (Neighbor.Y > Coord2.Y) Dir = EWallDirection::North;
                        else if (Neighbor.X > Coord2.X) Dir = EWallDirection::East;
                        else if (Neighbor.X < Coord2.X) Dir = EWallDirection::West;

                        WallList.Add(FMazeEdge(CellIdx, NeighborIdx, Dir));
                    }
                }
            }
            else if (!Cell1->bVisited && Cell2->bVisited)
            {
                // Same logic, reversed
                RemoveWallBetween(Tile, Coord1.X, Coord1.Y, Coord2.X, Coord2.Y);
                Cell1->bVisited = true;

                TArray<FIntPoint> Neighbors = GetAllNeighbors(Tile, Coord1.X, Coord1.Y);
                for (const FIntPoint& Neighbor : Neighbors)
                {
                    FMazeCell* NeighborCell = Tile.GetCell(Neighbor.X, Neighbor.Y);
                    if (NeighborCell && !NeighborCell->bVisited)
                    {
                        int32 CellIdx = CoordToIndex(Coord1.X, Coord1.Y, Tile.Size);
                        int32 NeighborIdx = CoordToIndex(Neighbor.X, Neighbor.Y, Tile.Size);

                        EWallDirection Dir = EWallDirection::North;
                        if (Neighbor.Y < Coord1.Y) Dir = EWallDirection::South;
                        else if (Neighbor.Y > Coord1.Y) Dir = EWallDirection::North;
                        else if (Neighbor.X > Coord1.X) Dir = EWallDirection::East;
                        else if (Neighbor.X < Coord1.X) Dir = EWallDirection::West;

                        WallList.Add(FMazeEdge(CellIdx, NeighborIdx, Dir));
                    }
                }
            }
        }
    }
}

void UMazeGenerator::GenerateKruskalInternal(FMazeTile& Tile, FRandomStream& RandomStream)
{
    // Kruskal's Algorithm for Maze Generation
    FUnionFind UnionFind;
    int32 TotalCells = Tile.Size * Tile.Size;
    UnionFind.Initialize(TotalCells);

    // Create list of all possible edges (walls)
    TArray<FMazeEdge> AllEdges;

    for (int32 Y = 0; Y < Tile.Size; Y++)
    {
        for (int32 X = 0; X < Tile.Size; X++)
        {
            int32 CellIndex = CoordToIndex(X, Y, Tile.Size);

            // East neighbor
            if (X < Tile.Size - 1)
            {
                int32 EastIndex = CoordToIndex(X + 1, Y, Tile.Size);
                AllEdges.Add(FMazeEdge(CellIndex, EastIndex, EWallDirection::East));
            }

            // North neighbor
            if (Y < Tile.Size - 1)
            {
                int32 NorthIndex = CoordToIndex(X, Y + 1, Tile.Size);
                AllEdges.Add(FMazeEdge(CellIndex, NorthIndex, EWallDirection::North));
            }
        }
    }

    // Shuffle edges randomly
    for (int32 i = AllEdges.Num() - 1; i > 0; i--)
    {
        int32 j = RandomStream.RandRange(0, i);
        AllEdges.Swap(i, j);
    }

    // Process edges
    for (const FMazeEdge& Edge : AllEdges)
    {
        // If cells are in different sets, remove wall and union sets
        if (UnionFind.Union(Edge.CellIndex1, Edge.CellIndex2))
        {
            FIntPoint Coord1 = IndexToCoord(Edge.CellIndex1, Tile.Size);
            FIntPoint Coord2 = IndexToCoord(Edge.CellIndex2, Tile.Size);
            RemoveWallBetween(Tile, Coord1.X, Coord1.Y, Coord2.X, Coord2.Y);
        }
    }

    // Mark all cells as visited
    for (FMazeCell& Cell : Tile.Cells)
    {
        Cell.bVisited = true;
    }
}

void UMazeGenerator::GenerateBacktrackingInternal(FMazeTile& Tile, FRandomStream& RandomStream)
{
    // Recursive Backtracking Algorithm for Maze Generation
    // Start from center
    int32 StartX = Tile.Size / 2;
    int32 StartY = Tile.Size / 2;

    RecursiveBacktrackStep(Tile, StartX, StartY, RandomStream);
}

void UMazeGenerator::RecursiveBacktrackStep(FMazeTile& Tile, int32 X, int32 Y, FRandomStream& RandomStream)
{
    FMazeCell* CurrentCell = Tile.GetCell(X, Y);
    if (!CurrentCell)
        return;

    CurrentCell->bVisited = true;

    // Get unvisited neighbors
    TArray<FIntPoint> UnvisitedNeighbors = GetUnvisitedNeighbors(Tile, X, Y);

    // Shuffle neighbors for randomness
    for (int32 i = UnvisitedNeighbors.Num() - 1; i > 0; i--)
    {
        int32 j = RandomStream.RandRange(0, i);
        UnvisitedNeighbors.Swap(i, j);
    }

    // Visit each unvisited neighbor
    for (const FIntPoint& Neighbor : UnvisitedNeighbors)
    {
        FMazeCell* NeighborCell = Tile.GetCell(Neighbor.X, Neighbor.Y);
        if (NeighborCell && !NeighborCell->bVisited)
        {
            // Remove wall between current and neighbor
            RemoveWallBetween(Tile, X, Y, Neighbor.X, Neighbor.Y);

            // Recursively visit neighbor
            RecursiveBacktrackStep(Tile, Neighbor.X, Neighbor.Y, RandomStream);
        }
    }
}

void UMazeGenerator::RemoveExternalWalls(FMazeTile& Tile)
{
    // Remove all walls on the edges of the tile
    // This is CRITICAL for seamless tile connection

    int32 MaxIndex = Tile.Size - 1;

    for (int32 i = 0; i < Tile.Size; i++)
    {
        // North edge (top row) - remove North walls
        FMazeCell* NorthCell = Tile.GetCell(i, MaxIndex);
        if (NorthCell && NorthCell->Walls.IsValidIndex(0))
        {
            NorthCell->Walls[0] = false; // North wall
        }

        // South edge (bottom row) - remove South walls
        FMazeCell* SouthCell = Tile.GetCell(i, 0);
        if (SouthCell && SouthCell->Walls.IsValidIndex(1))
        {
            SouthCell->Walls[1] = false; // South wall
        }

        // East edge (right column) - remove East walls
        FMazeCell* EastCell = Tile.GetCell(MaxIndex, i);
        if (EastCell && EastCell->Walls.IsValidIndex(2))
        {
            EastCell->Walls[2] = false; // East wall
        }

        // West edge (left column) - remove West walls
        FMazeCell* WestCell = Tile.GetCell(0, i);
        if (WestCell && WestCell->Walls.IsValidIndex(3))
        {
            WestCell->Walls[3] = false; // West wall
        }
    }

    // Update tile's external wall status
    if (Tile.ExternalWalls.Num() == 4)
    {
        Tile.ExternalWalls[0] = false; // North
        Tile.ExternalWalls[1] = false; // South
        Tile.ExternalWalls[2] = false; // East
        Tile.ExternalWalls[3] = false; // West
    }

    UE_LOG(LogTemp, Log, TEXT("MazeGenerator: Removed all external walls for seamless connection"));
}

void UMazeGenerator::AddExternalWall(FMazeTile& Tile, EWallDirection Direction)
{
    // Add external wall in specific direction
    // Used for tiles on the global boundary (x=0, x=9, y=0, y=9)

    int32 MaxIndex = Tile.Size - 1;
    int32 DirIndex = static_cast<int32>(Direction);

    switch (Direction)
    {
    case EWallDirection::North:
        // Add North walls to top row
        for (int32 X = 0; X < Tile.Size; X++)
        {
            FMazeCell* Cell = Tile.GetCell(X, MaxIndex);
            if (Cell && Cell->Walls.IsValidIndex(0))
            {
                Cell->Walls[0] = true;
            }
        }
        if (Tile.ExternalWalls.IsValidIndex(0))
        {
            Tile.ExternalWalls[0] = true;
        }
        break;

    case EWallDirection::South:
        // Add South walls to bottom row
        for (int32 X = 0; X < Tile.Size; X++)
        {
            FMazeCell* Cell = Tile.GetCell(X, 0);
            if (Cell && Cell->Walls.IsValidIndex(1))
            {
                Cell->Walls[1] = true;
            }
        }
        if (Tile.ExternalWalls.IsValidIndex(1))
        {
            Tile.ExternalWalls[1] = true;
        }
        break;

    case EWallDirection::East:
        // Add East walls to right column
        for (int32 Y = 0; Y < Tile.Size; Y++)
        {
            FMazeCell* Cell = Tile.GetCell(MaxIndex, Y);
            if (Cell && Cell->Walls.IsValidIndex(2))
            {
                Cell->Walls[2] = true;
            }
        }
        if (Tile.ExternalWalls.IsValidIndex(2))
        {
            Tile.ExternalWalls[2] = true;
        }
        break;

    case EWallDirection::West:
        // Add West walls to left column
        for (int32 Y = 0; Y < Tile.Size; Y++)
        {
            FMazeCell* Cell = Tile.GetCell(0, Y);
            if (Cell && Cell->Walls.IsValidIndex(3))
            {
                Cell->Walls[3] = true;
            }
        }
        if (Tile.ExternalWalls.IsValidIndex(3))
        {
            Tile.ExternalWalls[3] = true;
        }
        break;
    }

    UE_LOG(LogTemp, Log, TEXT("MazeGenerator: Added external wall in %s direction"),
        *UEnum::GetValueAsString(Direction));
}

bool UMazeGenerator::HasWallBetween(const FMazeTile& Tile, int32 X1, int32 Y1, int32 X2, int32 Y2)
{
    const FMazeCell* Cell1 = Tile.GetCell(X1, Y1);
    if (!Cell1)
        return true; // Invalid cell = assume wall

    // Determine direction from Cell1 to Cell2
    if (X2 > X1) // East
        return Cell1->Walls.IsValidIndex(2) ? Cell1->Walls[2] : true;
    else if (X2 < X1) // West
        return Cell1->Walls.IsValidIndex(3) ? Cell1->Walls[3] : true;
    else if (Y2 > Y1) // North
        return Cell1->Walls.IsValidIndex(0) ? Cell1->Walls[0] : true;
    else if (Y2 < Y1) // South
        return Cell1->Walls.IsValidIndex(1) ? Cell1->Walls[1] : true;

    return true; // Same cell or invalid
}

void UMazeGenerator::RemoveWallBetween(FMazeTile& Tile, int32 X1, int32 Y1, int32 X2, int32 Y2)
{
    FMazeCell* Cell1 = Tile.GetCell(X1, Y1);
    FMazeCell* Cell2 = Tile.GetCell(X2, Y2);

    if (!Cell1 || !Cell2)
        return;

    // Determine direction and remove walls
    if (X2 > X1) // Cell2 is East of Cell1
    {
        if (Cell1->Walls.IsValidIndex(2)) Cell1->Walls[2] = false; // Remove East wall of Cell1
        if (Cell2->Walls.IsValidIndex(3)) Cell2->Walls[3] = false; // Remove West wall of Cell2
    }
    else if (X2 < X1) // Cell2 is West of Cell1
    {
        if (Cell1->Walls.IsValidIndex(3)) Cell1->Walls[3] = false; // Remove West wall of Cell1
        if (Cell2->Walls.IsValidIndex(2)) Cell2->Walls[2] = false; // Remove East wall of Cell2
    }
    else if (Y2 > Y1) // Cell2 is North of Cell1
    {
        if (Cell1->Walls.IsValidIndex(0)) Cell1->Walls[0] = false; // Remove North wall of Cell1
        if (Cell2->Walls.IsValidIndex(1)) Cell2->Walls[1] = false; // Remove South wall of Cell2
    }
    else if (Y2 < Y1) // Cell2 is South of Cell1
    {
        if (Cell1->Walls.IsValidIndex(1)) Cell1->Walls[1] = false; // Remove South wall of Cell1
        if (Cell2->Walls.IsValidIndex(0)) Cell2->Walls[0] = false; // Remove North wall of Cell2
    }
}

TArray<FIntPoint> UMazeGenerator::GetUnvisitedNeighbors(const FMazeTile& Tile, int32 X, int32 Y)
{
    TArray<FIntPoint> Neighbors;

    // Check all four directions
    TArray<FIntPoint> Directions = {
        FIntPoint(0, 1),  // North
        FIntPoint(0, -1), // South
        FIntPoint(1, 0),  // East
        FIntPoint(-1, 0)  // West
    };

    for (const FIntPoint& Dir : Directions)
    {
        int32 NewX = X + Dir.X;
        int32 NewY = Y + Dir.Y;

        // Check bounds
        if (NewX >= 0 && NewX < Tile.Size && NewY >= 0 && NewY < Tile.Size)
        {
            const FMazeCell* Neighbor = Tile.GetCell(NewX, NewY);
            if (Neighbor && !Neighbor->bVisited)
            {
                Neighbors.Add(FIntPoint(NewX, NewY));
            }
        }
    }

    return Neighbors;
}

TArray<FIntPoint> UMazeGenerator::GetAllNeighbors(const FMazeTile& Tile, int32 X, int32 Y)
{
    TArray<FIntPoint> Neighbors;

    // Check all four directions
    TArray<FIntPoint> Directions = {
        FIntPoint(0, 1),  // North
        FIntPoint(0, -1), // South
        FIntPoint(1, 0),  // East
        FIntPoint(-1, 0)  // West
    };

    for (const FIntPoint& Dir : Directions)
    {
        int32 NewX = X + Dir.X;
        int32 NewY = Y + Dir.Y;

        // Check bounds
        if (NewX >= 0 && NewX < Tile.Size && NewY >= 0 && NewY < Tile.Size)
        {
            Neighbors.Add(FIntPoint(NewX, NewY));
        }
    }

    return Neighbors;
}

int32 UMazeGenerator::CoordToIndex(int32 X, int32 Y, int32 Size)
{
    return Y * Size + X;
}

FIntPoint UMazeGenerator::IndexToCoord(int32 Index, int32 Size)
{
    return FIntPoint(Index % Size, Index / Size);
}

void UMazeGenerator::AddBorderWalls(FMazeTile& Tile,
    EWallDirection EntryDirection,
    int32 EntryCellIndex,
    EWallDirection ExitDirection,
    int32 ExitCellIndex,
    bool bSkipGlobalBorders)
{
    int32 MaxIndex = Tile.Size - 1;

    // North border (top edge)
    for (int32 X = 0; X < Tile.Size; X++)
    {
        FMazeCell* Cell = Tile.GetCell(X, MaxIndex);
        if (Cell && Cell->Walls.IsValidIndex(0))
        {
            // Skip if this is exit point
            if (ExitDirection == EWallDirection::North && X == ExitCellIndex)
            {
                Cell->Walls[0] = false; // Leave opening for exit
                UE_LOG(LogTemp, Log, TEXT("MazeGenerator: Created EXIT opening at North edge, cell %d"), X);
            }
            // Skip if this is entry point
            else if (EntryDirection == EWallDirection::North && X == EntryCellIndex)
            {
                Cell->Walls[0] = false; // Leave opening for entry
                UE_LOG(LogTemp, Log, TEXT("MazeGenerator: Created ENTRY opening at North edge, cell %d"), X);
            }
            else if (!bSkipGlobalBorders)
            {
                Cell->Walls[0] = true; // Add wall
            }
        }
    }

    // South border (bottom edge)
    for (int32 X = 0; X < Tile.Size; X++)
    {
        FMazeCell* Cell = Tile.GetCell(X, 0);
        if (Cell && Cell->Walls.IsValidIndex(1))
        {
            if (ExitDirection == EWallDirection::South && X == ExitCellIndex)
            {
                Cell->Walls[1] = false;
                UE_LOG(LogTemp, Log, TEXT("MazeGenerator: Created EXIT opening at South edge, cell %d"), X);
            }
            else if (EntryDirection == EWallDirection::South && X == EntryCellIndex)
            {
                Cell->Walls[1] = false;
                UE_LOG(LogTemp, Log, TEXT("MazeGenerator: Created ENTRY opening at South edge, cell %d"), X);
            }
            else if (!bSkipGlobalBorders)
            {
                Cell->Walls[1] = true;
            }
        }
    }

    // East border (right edge)
    for (int32 Y = 0; Y < Tile.Size; Y++)
    {
        FMazeCell* Cell = Tile.GetCell(MaxIndex, Y);
        if (Cell && Cell->Walls.IsValidIndex(2))
        {
            if (ExitDirection == EWallDirection::East && Y == ExitCellIndex)
            {
                Cell->Walls[2] = false;
                UE_LOG(LogTemp, Log, TEXT("MazeGenerator: Created EXIT opening at East edge, cell %d"), Y);
            }
            else if (EntryDirection == EWallDirection::East && Y == EntryCellIndex)
            {
                Cell->Walls[2] = false;
                UE_LOG(LogTemp, Log, TEXT("MazeGenerator: Created ENTRY opening at East edge, cell %d"), Y);
            }
            else if (!bSkipGlobalBorders)
            {
                Cell->Walls[2] = true;
            }
        }
    }

    // West border (left edge)
    for (int32 Y = 0; Y < Tile.Size; Y++)
    {
        FMazeCell* Cell = Tile.GetCell(0, Y);
        if (Cell && Cell->Walls.IsValidIndex(3))
        {
            if (ExitDirection == EWallDirection::West && Y == ExitCellIndex)
            {
                Cell->Walls[3] = false;
                UE_LOG(LogTemp, Log, TEXT("MazeGenerator: Created EXIT opening at West edge, cell %d"), Y);
            }
            else if (EntryDirection == EWallDirection::West && Y == EntryCellIndex)
            {
                Cell->Walls[3] = false;
                UE_LOG(LogTemp, Log, TEXT("MazeGenerator: Created ENTRY opening at West edge, cell %d"), Y);
            }
            else if (!bSkipGlobalBorders)
            {
                Cell->Walls[3] = true;
            }
        }
    }

    UE_LOG(LogTemp, Log, TEXT("MazeGenerator: Added border walls with entry at %s[%d] and exit at %s[%d]"),
        *UEnum::GetValueAsString(EntryDirection), EntryCellIndex,
        *UEnum::GetValueAsString(ExitDirection), ExitCellIndex);
}
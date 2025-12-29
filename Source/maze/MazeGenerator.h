// MazeGenerator.h - POPRAWIONA WERSJA

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MazeGenerator.generated.h"

/**
 * Enum representing maze generation algorithms
 */
UENUM(BlueprintType)
enum class EMazeAlgorithm : uint8
{
    Prima UMETA(DisplayName = "Prim's Algorithm (Easy)"),
    Kruskal UMETA(DisplayName = "Kruskal's Algorithm (Medium)"),
    RecursiveBacktracking UMETA(DisplayName = "Recursive Backtracking (Hard)")
};

/**
 * Enum representing wall directions
 */
UENUM(BlueprintType)
enum class EWallDirection : uint8
{
    North UMETA(DisplayName = "North"),
    South UMETA(DisplayName = "South"),
    East UMETA(DisplayName = "East"),
    West UMETA(DisplayName = "West")
};

/**
 * Struct representing a single cell in the maze
 */
USTRUCT(BlueprintType)
struct FMazeCell
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    int32 X;

    UPROPERTY(BlueprintReadOnly)
    int32 Y;

    // Walls: [North, South, East, West] - ZMIENIONE NA TArray!
    UPROPERTY(BlueprintReadOnly)
    TArray<bool> Walls;

    UPROPERTY(BlueprintReadOnly)
    bool bVisited;

    FMazeCell()
        : X(0), Y(0), bVisited(false)
    {
        // Initialize all walls as present
        Walls.SetNum(4);
        Walls[0] = true; // North
        Walls[1] = true; // South
        Walls[2] = true; // East
        Walls[3] = true; // West
    }

    FMazeCell(int32 InX, int32 InY)
        : X(InX), Y(InY), bVisited(false)
    {
        Walls.SetNum(4);
        Walls[0] = true;
        Walls[1] = true;
        Walls[2] = true;
        Walls[3] = true;
    }

    // Helper functions to access walls by direction
    FORCEINLINE bool HasWall(EWallDirection Direction) const
    {
        return Walls.IsValidIndex(static_cast<int32>(Direction)) ? Walls[static_cast<int32>(Direction)] : true;
    }

    FORCEINLINE void SetWall(EWallDirection Direction, bool bHasWall)
    {
        if (Walls.IsValidIndex(static_cast<int32>(Direction)))
        {
            Walls[static_cast<int32>(Direction)] = bHasWall;
        }
    }
};

/**
 * Struct representing a complete maze tile (15x15 or configurable size)
 */
USTRUCT(BlueprintType)
struct FMazeTile
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    int32 Size;

    UPROPERTY(BlueprintReadOnly)
    TArray<FMazeCell> Cells;

    UPROPERTY(BlueprintReadOnly)
    EMazeAlgorithm Algorithm;

    // External walls status [North, South, East, West] - ZMIENIONE NA TArray!
    UPROPERTY(BlueprintReadOnly)
    TArray<bool> ExternalWalls;

    FMazeTile()
        : Size(15), Algorithm(EMazeAlgorithm::Prima)
    {
        // By default, no external walls (they will be removed)
        ExternalWalls.SetNum(4);
        ExternalWalls[0] = false; // North
        ExternalWalls[1] = false; // South
        ExternalWalls[2] = false; // East
        ExternalWalls[3] = false; // West
    }

    // Get cell at specific position
    FMazeCell* GetCell(int32 X, int32 Y)
    {
        if (X < 0 || X >= Size || Y < 0 || Y >= Size)
            return nullptr;

        int32 Index = Y * Size + X;
        if (Index >= 0 && Index < Cells.Num())
            return &Cells[Index];

        return nullptr;
    }

    // Get cell at specific position (const version)
    const FMazeCell* GetCell(int32 X, int32 Y) const
    {
        if (X < 0 || X >= Size || Y < 0 || Y >= Size)
            return nullptr;

        int32 Index = Y * Size + X;
        if (Index >= 0 && Index < Cells.Num())
            return &Cells[Index];

        return nullptr;
    }

    // Helper functions for external walls
    FORCEINLINE bool HasExternalWall(EWallDirection Direction) const
    {
        return ExternalWalls.IsValidIndex(static_cast<int32>(Direction)) ? ExternalWalls[static_cast<int32>(Direction)] : false;
    }

    FORCEINLINE void SetExternalWall(EWallDirection Direction, bool bHasWall)
    {
        if (ExternalWalls.IsValidIndex(static_cast<int32>(Direction)))
        {
            ExternalWalls[static_cast<int32>(Direction)] = bHasWall;
        }
    }
};

/**
 * Union-Find (Disjoint Set) helper class for Kruskal's algorithm
 */
USTRUCT()
struct FUnionFind
{
    GENERATED_BODY()

    TArray<int32> Parent;
    TArray<int32> Rank;

    void Initialize(int32 Size)
    {
        Parent.SetNum(Size);
        Rank.SetNum(Size);

        for (int32 i = 0; i < Size; i++)
        {
            Parent[i] = i;
            Rank[i] = 0;
        }
    }

    int32 Find(int32 X)
    {
        if (Parent[X] != X)
        {
            Parent[X] = Find(Parent[X]); // Path compression
        }
        return Parent[X];
    }

    bool Union(int32 X, int32 Y)
    {
        int32 RootX = Find(X);
        int32 RootY = Find(Y);

        if (RootX == RootY)
            return false; // Already in the same set

        // Union by rank
        if (Rank[RootX] < Rank[RootY])
        {
            Parent[RootX] = RootY;
        }
        else if (Rank[RootX] > Rank[RootY])
        {
            Parent[RootY] = RootX;
        }
        else
        {
            Parent[RootY] = RootX;
            Rank[RootX]++;
        }

        return true;
    }
};

/**
 * Struct representing an edge (wall) between two cells
 */
USTRUCT()
struct FMazeEdge
{
    GENERATED_BODY()

    int32 CellIndex1;
    int32 CellIndex2;
    EWallDirection Direction;

    FMazeEdge()
        : CellIndex1(0), CellIndex2(0), Direction(EWallDirection::North)
    {}

    FMazeEdge(int32 InCell1, int32 InCell2, EWallDirection InDirection)
        : CellIndex1(InCell1), CellIndex2(InCell2), Direction(InDirection)
    {}
};

/**
 * Main Maze Generator class
 * Generates mazes using Prim, Kruskal, or Recursive Backtracking algorithms
 * WITHOUT external walls (they are removed for seamless tile connection)
 */
UCLASS()
class MAZE_API UMazeGenerator : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    /**
     * Generate a maze tile using the specified algorithm
     * @param Size - Size of the maze (should be odd number, e.g., 15, 21)
     * @param Algorithm - Algorithm to use (Prim, Kruskal, RecursiveBacktracking)
     * @param RandomSeed - Seed for random generation (use -1 for random seed)
     * @return Generated maze tile
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Generation")
    static FMazeTile GenerateMaze(int32 Size = 15, EMazeAlgorithm Algorithm = EMazeAlgorithm::Prima, int32 RandomSeed = -1);

    /**
     * Generate maze using Prim's algorithm
     * Creates balanced mazes with moderate difficulty
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Generation|Algorithms")
    static FMazeTile GeneratePrimMaze(int32 Size = 15, int32 RandomSeed = -1);

    /**
     * Generate maze using Kruskal's algorithm
     * Creates mazes with long corridors and more branching
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Generation|Algorithms")
    static FMazeTile GenerateKruskalMaze(int32 Size = 15, int32 RandomSeed = -1);

    /**
     * Generate maze using Recursive Backtracking algorithm
     * Creates mazes with long winding paths and many dead ends (hardest)
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Generation|Algorithms")
    static FMazeTile GenerateBacktrackingMaze(int32 Size = 15, int32 RandomSeed = -1);

    /**
     * Remove all external walls from a maze tile
     * CRITICAL: This ensures tiles connect seamlessly
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Generation|Utilities")
    static void RemoveExternalWalls(UPARAM(ref) FMazeTile& Tile);

    /**
     * Add external wall in specific direction (for tiles on global boundary)
     * Used when tile is on the edge of the 10x10 grid
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Generation|Utilities")
    static void AddExternalWall(UPARAM(ref) FMazeTile& Tile, EWallDirection Direction);

    /**
     * Check if a wall exists between two cells
     */
    UFUNCTION(BlueprintPure, Category = "Maze Generation|Utilities")
    static bool HasWallBetween(const FMazeTile& Tile, int32 X1, int32 Y1, int32 X2, int32 Y2);

    /**
     * Remove wall between two adjacent cells
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Generation|Utilities")
    static void RemoveWallBetween(UPARAM(ref) FMazeTile& Tile, int32 X1, int32 Y1, int32 X2, int32 Y2);

    /**
     * Get valid unvisited neighbors of a cell
     */
    static TArray<FIntPoint> GetUnvisitedNeighbors(const FMazeTile& Tile, int32 X, int32 Y);

    /**
     * Get all valid neighbors of a cell (visited or not)
     */
    static TArray<FIntPoint> GetAllNeighbors(const FMazeTile& Tile, int32 X, int32 Y);

    /**
     * Convert 2D coordinates to 1D index
     */
    UFUNCTION(BlueprintPure, Category = "Maze Generation|Utilities")
    static int32 CoordToIndex(int32 X, int32 Y, int32 Size);

    /**
     * Convert 1D index to 2D coordinates
     */
    UFUNCTION(BlueprintPure, Category = "Maze Generation|Utilities")
    static FIntPoint IndexToCoord(int32 Index, int32 Size);

    /**
 * Add border walls to maze tile with optional entry/exit points
 */
    UFUNCTION(BlueprintCallable, Category = "Maze Generation|Utilities")
    static void AddBorderWalls(UPARAM(ref) FMazeTile& Tile,
        EWallDirection EntryDirection = EWallDirection::South,
        int32 EntryCellIndex = 7,
        EWallDirection ExitDirection = EWallDirection::North,
        int32 ExitCellIndex = 7,
        bool bSkipGlobalBorders = false);

private:
    // Internal implementation methods
    static void InitializeMazeTile(FMazeTile& Tile, int32 Size, EMazeAlgorithm Algorithm);

    // Prim's algorithm implementation
    static void GeneratePrimInternal(FMazeTile& Tile, FRandomStream& RandomStream);

    // Kruskal's algorithm implementation
    static void GenerateKruskalInternal(FMazeTile& Tile, FRandomStream& RandomStream);

    // Recursive Backtracking implementation
    static void GenerateBacktrackingInternal(FMazeTile& Tile, FRandomStream& RandomStream);
    static void RecursiveBacktrackStep(FMazeTile& Tile, int32 X, int32 Y, FRandomStream& RandomStream);


};
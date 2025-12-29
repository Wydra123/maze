#include "MazeRenderer.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

AMazeRenderer::AMazeRenderer()
{
    PrimaryActorTick.bCanEverTick = false;

    USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = Root;

    WallInstances = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("WallInstances"));
    WallInstances->SetupAttachment(RootComponent);
    WallInstances->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    WallInstances->SetCollisionObjectType(ECollisionChannel::ECC_WorldStatic);
    WallInstances->SetCollisionResponseToAllChannels(ECR_Block);

    FloorInstances = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("FloorInstances"));
    FloorInstances->SetupAttachment(RootComponent);
    FloorInstances->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    FloorInstances->SetCollisionObjectType(ECollisionChannel::ECC_WorldStatic);

    // NEW: Main path floor instances
    MainPathFloorInstances = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("MainPathFloorInstances"));
    MainPathFloorInstances->SetupAttachment(RootComponent);
    MainPathFloorInstances->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    MainPathFloorInstances->SetCollisionObjectType(ECollisionChannel::ECC_WorldStatic);

    CellSize = 100.0f;
    WallHeight = 200.0f;
    WallThickness = 10.0f;
    bEnableCollision = true;
    bRenderFloor = true;
    bHighlightMainPath = true; // NEW

    WallMesh = nullptr;
    FloorMesh = nullptr;
    WallMaterial = nullptr;
    FloorMaterial = nullptr;
    MainPathFloorMaterial = nullptr; // NEW

    // Load default meshes
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube"));
    if (CubeMesh.Succeeded())
    {
        WallMesh = CubeMesh.Object;
        WallInstances->SetStaticMesh(WallMesh);
    }

    static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane"));
    if (PlaneMesh.Succeeded())
    {
        FloorMesh = PlaneMesh.Object;
        FloorInstances->SetStaticMesh(FloorMesh);
        MainPathFloorInstances->SetStaticMesh(FloorMesh); // NEW
    }
}


void AMazeRenderer::BeginPlay()
{
    Super::BeginPlay();

    if (WallMaterial)
    {
        WallInstances->SetMaterial(0, WallMaterial);
    }

    if (FloorMaterial)
    {
        FloorInstances->SetMaterial(0, FloorMaterial);
    }

    // NEW: Set main path material
    if (MainPathFloorMaterial)
    {
        MainPathFloorInstances->SetMaterial(0, MainPathFloorMaterial);
    }
}

void AMazeRenderer::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void AMazeRenderer::RenderTile(const FMazeTile& Tile, FVector TileCenter, bool bIsOnMainPath)
{
    if (!WallMesh)
    {
        UE_LOG(LogTemp, Error, TEXT("MazeRenderer: No wall mesh set!"));
        return;
    }

    float HalfTileSize = (Tile.Size * CellSize) / 2.0f;
    FVector StartPos = TileCenter - FVector(HalfTileSize, HalfTileSize, 0);

    int32 WallsRendered = 0;
    int32 FloorsRendered = 0;

    for (int32 Y = 0; Y < Tile.Size; Y++)
    {
        for (int32 X = 0; X < Tile.Size; X++)
        {
            const FMazeCell* Cell = Tile.GetCell(X, Y);
            if (!Cell)
                continue;

            FVector CellCenter = StartPos + FVector(
                X * CellSize + CellSize / 2.0f,
                Y * CellSize + CellSize / 2.0f,
                0
            );

            // Render floor - choose component based on path status
            if (bRenderFloor && FloorMesh)
            {
                FVector FloorPos = CellCenter + FVector(0, 0, -5.0f);
                FVector FloorScale = FVector(CellSize / 100.0f, CellSize / 100.0f, 0.1f);

                // NEW: Use different instance component for main path
                if (bHighlightMainPath && bIsOnMainPath)
                {
                    AddMainPathFloorInstance(FloorPos, FloorScale);
                }
                else
                {
                    AddFloorInstance(FloorPos, FloorScale);
                }
                FloorsRendered++;
            }

            float HalfHeight = WallHeight / 2.0f;
            float HalfThickness = WallThickness / 2.0f;

            // North wall
            if (Cell->Walls.IsValidIndex(0) && Cell->Walls[0])
            {
                FVector WallPos = CellCenter + FVector(0, CellSize / 2.0f, HalfHeight);
                FRotator WallRot = FRotator(0, 90, 0);
                FVector WallScale = FVector(WallThickness / 100.0f, CellSize / 100.0f, WallHeight / 100.0f);
                AddWallInstance(WallPos, WallRot, WallScale);
                WallsRendered++;
            }

            // South wall
            if (Cell->Walls.IsValidIndex(1) && Cell->Walls[1])
            {
                FVector WallPos = CellCenter + FVector(0, -CellSize / 2.0f, HalfHeight);
                FRotator WallRot = FRotator(0, 90, 0);
                FVector WallScale = FVector(WallThickness / 100.0f, CellSize / 100.0f, WallHeight / 100.0f);
                AddWallInstance(WallPos, WallRot, WallScale);
                WallsRendered++;
            }

            // East wall
            if (Cell->Walls.IsValidIndex(2) && Cell->Walls[2])
            {
                FVector WallPos = CellCenter + FVector(CellSize / 2.0f, 0, HalfHeight);
                FRotator WallRot = FRotator(0, 0, 0);
                FVector WallScale = FVector(WallThickness / 100.0f, CellSize / 100.0f, WallHeight / 100.0f);
                AddWallInstance(WallPos, WallRot, WallScale);
                WallsRendered++;
            }

            // West wall
            if (Cell->Walls.IsValidIndex(3) && Cell->Walls[3])
            {
                FVector WallPos = CellCenter + FVector(-CellSize / 2.0f, 0, HalfHeight);
                FRotator WallRot = FRotator(0, 0, 0);
                FVector WallScale = FVector(WallThickness / 100.0f, CellSize / 100.0f, WallHeight / 100.0f);
                AddWallInstance(WallPos, WallRot, WallScale);
                WallsRendered++;
            }
        }
    }
}

void AMazeRenderer::RenderAllTiles(ATileManager* TileManager)
{
    if (!TileManager)
    {
        UE_LOG(LogTemp, Error, TEXT("MazeRenderer: TileManager is null!"));
        return;
    }

    ClearAllWalls();

    const TMap<FTileCoordinates, FMazeTile>& TileMap = TileManager->GetTileMapRef();

    // NEW: Get main path tiles for highlighting
    TArray<FTileCoordinates> MainPathTiles = TileManager->GetMainPathTiles();

    UE_LOG(LogTemp, Warning, TEXT("MazeRenderer: Main path has %d tiles"), MainPathTiles.Num());

    for (const auto& Pair : TileMap)
    {
        const FTileCoordinates& Coords = Pair.Key;
        const FMazeTile& Tile = Pair.Value;

        FVector TileCenter = TileManager->TileCoordsToWorldPosition(Coords);

        // NEW: Check if tile is on main path
        bool bIsOnMainPath = MainPathTiles.Contains(Coords);

        RenderTile(Tile, TileCenter, bIsOnMainPath);
    }

    UE_LOG(LogTemp, Warning, TEXT("MazeRenderer: Rendered %d tiles with %d walls, %d normal floors, %d path floors"),
        TileMap.Num(),
        WallInstances->GetInstanceCount(),
        FloorInstances->GetInstanceCount(),
        MainPathFloorInstances->GetInstanceCount());
}

void AMazeRenderer::ClearAllWalls()
{
    WallInstances->ClearInstances();
    FloorInstances->ClearInstances();
    MainPathFloorInstances->ClearInstances(); // NEW
}

void AMazeRenderer::AddMainPathFloorInstance(FVector Position, FVector Scale)
{
    FTransform Transform;
    Transform.SetLocation(Position);
    Transform.SetRotation(FQuat::Identity);
    Transform.SetScale3D(Scale);
    MainPathFloorInstances->AddInstance(Transform, true);
}

void AMazeRenderer::AddWallInstance(FVector Position, FRotator Rotation, FVector Scale)
{
    FTransform Transform;
    Transform.SetLocation(Position);
    Transform.SetRotation(Rotation.Quaternion());
    Transform.SetScale3D(Scale);
    WallInstances->AddInstance(Transform, true);
}

void AMazeRenderer::AddFloorInstance(FVector Position, FVector Scale)
{
    FTransform Transform;
    Transform.SetLocation(Position);
    Transform.SetRotation(FQuat::Identity);
    Transform.SetScale3D(Scale);
    FloorInstances->AddInstance(Transform, true);
}
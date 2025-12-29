// MazeRenderer.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MazeGenerator.h"
#include "TileManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "MazeRenderer.generated.h"

/**
 * Renders maze tiles using 3D meshes with collision
 */
UCLASS()
class MAZE_API AMazeRenderer : public AActor
{
    GENERATED_BODY()

public:
    AMazeRenderer();

protected:
    virtual void BeginPlay() override;

public:
    virtual void Tick(float DeltaTime) override;

    // === RENDERING ===

    /**
 * Render a single maze tile using 3D meshes
 * @param bIsOnMainPath - If true, uses main path floor material
 */
    UFUNCTION(BlueprintCallable, Category = "Maze Rendering")
    void RenderTile(const FMazeTile& Tile, FVector TileCenter, bool bIsOnMainPath = false);


    /**
     * Render multiple tiles from TileManager
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Rendering")
    void RenderAllTiles(ATileManager* TileManager);

    /**
     * Clear all rendered walls
     */
    UFUNCTION(BlueprintCallable, Category = "Maze Rendering")
    void ClearAllWalls();

    // === CONFIGURATION ===

    /** Wall mesh to use (default: cube) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Rendering")
    UStaticMesh* WallMesh;

    /** Floor mesh to use (optional) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Rendering")
    UStaticMesh* FloorMesh;

    /** Wall material */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Rendering")
    UMaterialInterface* WallMaterial;

    /** Floor material */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Rendering")
    UMaterialInterface* FloorMaterial;

    /** Size of each cell in cm (should match TileManager) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Rendering")
    float CellSize;

    /** Height of walls in cm */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Rendering")
    float WallHeight;

    /** Thickness of walls in cm */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Rendering")
    float WallThickness;

    /** Enable collision on walls */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Rendering")
    bool bEnableCollision;

    /** Render floor tiles */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Rendering")
    bool bRenderFloor;

    /** Floor material for main path tiles */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Rendering")
    UMaterialInterface* MainPathFloorMaterial;

    /** Enable different color for main path tiles */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze Rendering")
    bool bHighlightMainPath;


private:
    /** Instanced mesh component for walls */
    UPROPERTY()
    UInstancedStaticMeshComponent* WallInstances;

    /** Instanced mesh component for floors */
    UPROPERTY()
    UInstancedStaticMeshComponent* FloorInstances;

    /** Reference to TileManager */
    UPROPERTY()
    ATileManager* CachedTileManager;

    /** Helper: Add a wall instance */
    void AddWallInstance(FVector Position, FRotator Rotation, FVector Scale);

    /** Helper: Add a floor instance */
    void AddFloorInstance(FVector Position, FVector Scale);

    /** Helper: Create default cube mesh if none provided */
    void SetupDefaultMeshes();

    /** Instanced mesh component for main path floors */
    UPROPERTY()
    UInstancedStaticMeshComponent* MainPathFloorInstances;

    /** Helper: Add a main path floor instance */
    void AddMainPathFloorInstance(FVector Position, FVector Scale);
};
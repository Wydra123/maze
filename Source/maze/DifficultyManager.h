// DifficultyManager.h
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MazeGenerator.h"
// USUÑ: #include "MazeMetricsCollector.h"
#include "DifficultyManager.generated.h"

// Forward declaration zamiast include
struct FTileMetrics;

/**
 * Struct representing player skill assessment
 */
USTRUCT(BlueprintType)
struct FSkillAssessment
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly)
    float SkillScore; // 0-100

    UPROPERTY(BlueprintReadOnly)
    float PathEfficiencyScore; // 0-100

    UPROPERTY(BlueprintReadOnly)
    float ExplorationScore; // 0-100

    UPROPERTY(BlueprintReadOnly)
    float SpeedScore; // 0-100

    UPROPERTY(BlueprintReadOnly)
    EMazeAlgorithm RecommendedAlgorithm;

    UPROPERTY(BlueprintReadOnly)
    int32 TilesAnalyzed;

    FSkillAssessment()
        : SkillScore(50.0f)
        , PathEfficiencyScore(50.0f)
        , ExplorationScore(50.0f)
        , SpeedScore(50.0f)
        , RecommendedAlgorithm(EMazeAlgorithm::Prima)
        , TilesAnalyzed(0)
    {}
};

/**
 * Manages adaptive difficulty based on player metrics
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class MAZE_API UDifficultyManager : public UActorComponent
{
    GENERATED_BODY()

public:
    UDifficultyManager();

    // ==========================================
    // CONFIGURATION
    // ==========================================

    /** Number of recent tiles to analyze for skill assessment */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Difficulty Settings")
    int32 AnalysisWindow;

    /** Skill threshold for easy difficulty (Prim) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Difficulty Settings")
    float EasyThreshold;

    /** Skill threshold for medium difficulty (Kruskal) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Difficulty Settings")
    float MediumThreshold;

    /** Weight for path efficiency in skill calculation (0-1) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Difficulty Settings")
    float PathEfficiencyWeight;

    /** Weight for exploration in skill calculation (0-1) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Difficulty Settings")
    float ExplorationWeight;

    /** Weight for speed in skill calculation (0-1) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Difficulty Settings")
    float SpeedWeight;

    /** Enable smooth difficulty transitions */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Difficulty Settings")
    bool bSmoothTransitions;

    /** Smoothing factor for difficulty changes (0-1, higher = smoother) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Difficulty Settings")
    float SmoothingFactor;

    // ==========================================
    // SKILL ASSESSMENT
    // ==========================================

    /**
     * Analyze player metrics and return skill assessment
     */
    UFUNCTION(BlueprintCallable, Category = "Difficulty Management")
    FSkillAssessment AnalyzePlayerSkill(const TArray<FTileMetrics>& MetricsHistory);

    /**
     * Get recommended algorithm for next tile based on current skill
     */
    UFUNCTION(BlueprintCallable, Category = "Difficulty Management")
    EMazeAlgorithm GetRecommendedAlgorithm(const TArray<FTileMetrics>& MetricsHistory);

    /**
     * Update difficulty based on latest tile completion
     */
    UFUNCTION(BlueprintCallable, Category = "Difficulty Management")
    void UpdateDifficulty(const FTileMetrics& LatestMetrics);

    /**
     * Get current skill assessment
     */
    UFUNCTION(BlueprintPure, Category = "Difficulty Management")
    FSkillAssessment GetCurrentSkillAssessment() const { return CurrentAssessment; }

    /**
     * Reset difficulty tracking
     */
    UFUNCTION(BlueprintCallable, Category = "Difficulty Management")
    void ResetDifficulty();

    // ==========================================
    // EVENTS
    // ==========================================

    /** Called when difficulty level changes */
    DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDifficultyChanged, EMazeAlgorithm, NewAlgorithm, float, SkillScore);

    UPROPERTY(BlueprintAssignable, Category = "Difficulty Management")

    FOnDifficultyChanged OnDifficultyChanged;

private:
    /** Current skill assessment */
    FSkillAssessment CurrentAssessment;

    /** Recent metrics for smoothing */
    TArray<FTileMetrics> RecentMetrics;

    /** Calculate path efficiency score (0-100) */
    float CalculatePathEfficiencyScore(const FTileMetrics& Metrics) const;

    /** Calculate exploration score (0-100) */
    float CalculateExplorationScore(const FTileMetrics& Metrics) const;

    /** Calculate speed score (0-100) */
    float CalculateSpeedScore(const FTileMetrics& Metrics) const;

    /** Calculate overall skill score from components */
    float CalculateOverallSkillScore(float PathEfficiency, float Exploration, float Speed) const;

    /** Select algorithm based on skill score */
    EMazeAlgorithm SelectAlgorithmFromScore(float SkillScore) const;

    /** Apply smoothing to skill score */
    float SmoothSkillScore(float NewScore, float OldScore) const;
};
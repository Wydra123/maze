// DifficultyManager.cpp
#include "DifficultyManager.h"
#include "MazeMetricsCollector.h" 

UDifficultyManager::UDifficultyManager()
{
    PrimaryComponentTick.bCanEverTick = false;

    // Default configuration
    AnalysisWindow = 3;
    EasyThreshold = 40.0f;
    MediumThreshold = 70.0f;

    PathEfficiencyWeight = 0.4f;
    ExplorationWeight = 0.3f;
    SpeedWeight = 0.3f;

    bSmoothTransitions = true;
    SmoothingFactor = 0.3f;

    CurrentAssessment = FSkillAssessment();
}

FSkillAssessment UDifficultyManager::AnalyzePlayerSkill(const TArray<FTileMetrics>& MetricsHistory)
{
    FSkillAssessment Assessment;

    if (MetricsHistory.Num() == 0)
    {
        Assessment.SkillScore = 30.0f;
        Assessment.RecommendedAlgorithm = EMazeAlgorithm::Prima;
        return Assessment;
    }

    int32 StartIndex = FMath::Max(0, MetricsHistory.Num() - AnalysisWindow);
    TArray<FTileMetrics> RecentTiles;

    for (int32 i = StartIndex; i < MetricsHistory.Num(); i++)
    {
        RecentTiles.Add(MetricsHistory[i]);
    }

    Assessment.TilesAnalyzed = RecentTiles.Num();

    float TotalPathEfficiency = 0.0f;
    float TotalExploration = 0.0f;
    float TotalSpeed = 0.0f;

    for (const FTileMetrics& Metrics : RecentTiles)
    {
        TotalPathEfficiency += CalculatePathEfficiencyScore(Metrics);
        TotalExploration += CalculateExplorationScore(Metrics);
        TotalSpeed += CalculateSpeedScore(Metrics);
    }

    Assessment.PathEfficiencyScore = TotalPathEfficiency / RecentTiles.Num();
    Assessment.ExplorationScore = TotalExploration / RecentTiles.Num();
    Assessment.SpeedScore = TotalSpeed / RecentTiles.Num();

    float RawScore = CalculateOverallSkillScore(
        Assessment.PathEfficiencyScore,
        Assessment.ExplorationScore,
        Assessment.SpeedScore
    );

    if (bSmoothTransitions)
    {
        Assessment.SkillScore = SmoothSkillScore(RawScore, CurrentAssessment.SkillScore);
    }
    else
    {
        Assessment.SkillScore = RawScore;
    }

    Assessment.RecommendedAlgorithm = SelectAlgorithmFromScore(Assessment.SkillScore);

    UE_LOG(LogTemp, Log, TEXT("DifficultyManager: Skill Assessment - Score=%.1f, Path=%.1f, Explore=%.1f, Speed=%.1f, Algorithm=%s"),
        Assessment.SkillScore,
        Assessment.PathEfficiencyScore,
        Assessment.ExplorationScore,
        Assessment.SpeedScore,
        *UEnum::GetValueAsString(Assessment.RecommendedAlgorithm));

    return Assessment;
}

EMazeAlgorithm UDifficultyManager::GetRecommendedAlgorithm(const TArray<FTileMetrics>& MetricsHistory)
{
    FSkillAssessment Assessment = AnalyzePlayerSkill(MetricsHistory);
    return Assessment.RecommendedAlgorithm;
}

void UDifficultyManager::UpdateDifficulty(const FTileMetrics& LatestMetrics)
{
    RecentMetrics.Add(LatestMetrics);

    if (RecentMetrics.Num() > AnalysisWindow * 2)
    {
        RecentMetrics.RemoveAt(0);
    }

    FSkillAssessment NewAssessment = AnalyzePlayerSkill(RecentMetrics);

    if (NewAssessment.RecommendedAlgorithm != CurrentAssessment.RecommendedAlgorithm)
    {
        UE_LOG(LogTemp, Warning, TEXT("DifficultyManager: Difficulty changed from %s to %s (Skill: %.1f)"),
            *UEnum::GetValueAsString(CurrentAssessment.RecommendedAlgorithm),
            *UEnum::GetValueAsString(NewAssessment.RecommendedAlgorithm),
            NewAssessment.SkillScore);

        OnDifficultyChanged.Broadcast(NewAssessment.RecommendedAlgorithm, NewAssessment.SkillScore);
    }

    CurrentAssessment = NewAssessment;
}

void UDifficultyManager::ResetDifficulty()
{
    CurrentAssessment = FSkillAssessment();
    RecentMetrics.Empty();

    UE_LOG(LogTemp, Log, TEXT("DifficultyManager: Reset to default difficulty"));
}

float UDifficultyManager::CalculatePathEfficiencyScore(const FTileMetrics& Metrics) const
{
    float Score = Metrics.PathEfficiency * 100.0f;

    if (Metrics.BacktrackCount == 0)
    {
        Score = FMath::Min(100.0f, Score + 10.0f);
    }

    if (Metrics.BacktrackCount > 5)
    {
        Score = FMath::Max(0.0f, Score - (Metrics.BacktrackCount - 5) * 2.0f);
    }

    return FMath::Clamp(Score, 0.0f, 100.0f);
}

float UDifficultyManager::CalculateExplorationScore(const FTileMetrics& Metrics) const
{
    float ExplorationPercent = Metrics.ExplorationPercentage;

    float Score;
    if (ExplorationPercent < 30.0f)
    {
        Score = 100.0f;
    }
    else if (ExplorationPercent < 50.0f)
    {
        Score = 100.0f - (ExplorationPercent - 30.0f) * 1.5f;
    }
    else if (ExplorationPercent < 70.0f)
    {
        Score = 70.0f - (ExplorationPercent - 50.0f) * 2.0f;
    }
    else
    {
        Score = 30.0f - (ExplorationPercent - 70.0f) * 1.0f;
    }

    return FMath::Clamp(Score, 0.0f, 100.0f);
}

float UDifficultyManager::CalculateSpeedScore(const FTileMetrics& Metrics) const
{
    float OptimalTime = 30.0f;
    float ActualTime = Metrics.TotalTimeInTile;

    float Score;
    if (ActualTime <= OptimalTime)
    {
        Score = 100.0f;
    }
    else
    {
        float ExtraTime = ActualTime - OptimalTime;
        Score = 100.0f - (ExtraTime / OptimalTime) * 50.0f;
    }

    return FMath::Clamp(Score, 0.0f, 100.0f);
}

float UDifficultyManager::CalculateOverallSkillScore(float PathEfficiency, float Exploration, float Speed) const
{
    float TotalWeight = PathEfficiencyWeight + ExplorationWeight + SpeedWeight;
    float NormPathWeight = PathEfficiencyWeight / TotalWeight;
    float NormExploreWeight = ExplorationWeight / TotalWeight;
    float NormSpeedWeight = SpeedWeight / TotalWeight;

    float Score = (PathEfficiency * NormPathWeight) +
        (Exploration * NormExploreWeight) +
        (Speed * NormSpeedWeight);

    return FMath::Clamp(Score, 0.0f, 100.0f);
}

EMazeAlgorithm UDifficultyManager::SelectAlgorithmFromScore(float SkillScore) const
{
    if (SkillScore < EasyThreshold)
    {
        return EMazeAlgorithm::Prima;
    }
    else if (SkillScore < MediumThreshold)
    {
        return EMazeAlgorithm::Kruskal;
    }
    else
    {
        return EMazeAlgorithm::RecursiveBacktracking;
    }
}

float UDifficultyManager::SmoothSkillScore(float NewScore, float OldScore) const
{
    return (NewScore * SmoothingFactor) + (OldScore * (1.0f - SmoothingFactor));
}
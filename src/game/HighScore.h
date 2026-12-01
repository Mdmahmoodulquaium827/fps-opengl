#pragma once

#include "world/Map.h"
#include <array>
#include <string>

struct ScoreRecord
{
    bool hasRecord = false;
    float bestTimeSec = 0.0f;
    int highScore = 0;
};

struct MatchSummary
{
    bool victory = false;
    float elapsedSec = 0.0f;
    float bestTimeSec = 0.0f;
    int timeScore = 0;
    int headshotBonus = 0;
    int totalScore = 0;
    int highScore = 0;
    int kills = 0;
    int headshotKills = 0;
    char rank = 'C';
    bool isNewBestTime = false;
    bool isNewHighScore = false;
};

class HighScoreManager
{
public:
    HighScoreManager() = default;

    void load();
    void save() const;

    const ScoreRecord& getRecord(MapId map, Difficulty diff) const;
    int getOverallHighScore() const { return mOverallHighScore; }

    MatchSummary submitVictory(MapId map, Difficulty diff, float elapsedSec, int kills, int headshotKills);
    MatchSummary makeDefeatSummary(MapId map, Difficulty diff, float elapsedSec, int kills, int headshotKills) const;

    static int computeTimeScore(float elapsedSec, Difficulty diff);
    static char computeRank(float elapsedSec);
    static std::string formatTime(float seconds);

private:
    static std::string resolveSavePath(bool useFallback);

    // Indexed by [mapIdx 0..2][diffIdx 0..2]
    std::array<std::array<ScoreRecord, 3>, 3> mRecords{};
    int mOverallHighScore = 0;
};

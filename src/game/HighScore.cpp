#include "game/HighScore.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace
{

int clampIdx(int v)
{
    return std::clamp(v, 0, 2);
}

} // namespace

std::string HighScoreManager::resolveSavePath(bool useFallback)
{
    if (!useFallback)
    {
#ifdef _WIN32
        char exePath[MAX_PATH] = {};
        DWORD len = GetModuleFileNameA(nullptr, exePath, MAX_PATH);
        if (len > 0 && len < MAX_PATH)
        {
            std::string full(exePath, len);
            size_t slash = full.find_last_of("\\/");
            if (slash != std::string::npos)
            {
                return full.substr(0, slash + 1) + "fps_highscore.dat";
            }
        }
#endif
        return "fps_highscore.dat";
    }

    const char* localApp = std::getenv("LOCALAPPDATA");
    if (localApp && localApp[0] != '\0')
    {
        return std::string(localApp) + "\\fps_highscore.dat";
    }
    return "fps_highscore.dat";
}

void HighScoreManager::load()
{
    for (auto& row : mRecords)
        for (auto& r : row)
            r = ScoreRecord{};
    mOverallHighScore = 0;

    std::ifstream in(resolveSavePath(false));
    if (!in.is_open())
    {
        in.open(resolveSavePath(true));
    }
    if (!in.is_open()) return;

    std::string header;
    if (!(in >> header) || header != "FPSSHOOTER_SCORES_V1")
        return;

    in >> mOverallHighScore;

    int mapIdx = 0, diffIdx = 0, hasRec = 0, hiScore = 0;
    float bestTime = 0.0f;
    while (in >> mapIdx >> diffIdx >> hasRec >> bestTime >> hiScore)
    {
        if (mapIdx >= 0 && mapIdx < 3 && diffIdx >= 0 && diffIdx < 3)
        {
            auto& rec = mRecords[mapIdx][diffIdx];
            rec.hasRecord = (hasRec != 0) && bestTime > 0.0f;
            rec.bestTimeSec = bestTime;
            rec.highScore = hiScore;
            mOverallHighScore = std::max(mOverallHighScore, hiScore);
        }
    }
}

void HighScoreManager::save() const
{
    std::ofstream out(resolveSavePath(false), std::ios::trunc);
    if (!out.is_open())
    {
        out.open(resolveSavePath(true), std::ios::trunc);
    }
    if (!out.is_open()) return;

    out << "FPSSHOOTER_SCORES_V1\n";
    out << mOverallHighScore << "\n";
    for (int m = 0; m < 3; ++m)
    {
        for (int d = 0; d < 3; ++d)
        {
            const auto& r = mRecords[m][d];
            out << m << " " << d << " "
                << (r.hasRecord ? 1 : 0) << " "
                << r.bestTimeSec << " "
                << r.highScore << "\n";
        }
    }
}

const ScoreRecord& HighScoreManager::getRecord(MapId map, Difficulty diff) const
{
    return mRecords[clampIdx(static_cast<int>(map))][clampIdx(static_cast<int>(diff))];
}

int HighScoreManager::computeTimeScore(float elapsedSec, Difficulty diff)
{
    float clampedT = std::max(15.0f, elapsedSec);
    float diffMult = (diff == Difficulty::Easy) ? 0.75f :
                     ((diff == Difficulty::Hard) ? 1.35f : 1.00f);
    float raw = (300000.0f / clampedT) * diffMult;
    return std::max(500, static_cast<int>(std::round(raw)));
}

char HighScoreManager::computeRank(float elapsedSec)
{
    if (elapsedSec < 65.0f)  return 'S';
    if (elapsedSec < 95.0f)  return 'A';
    if (elapsedSec < 135.0f) return 'B';
    return 'C';
}

std::string HighScoreManager::formatTime(float seconds)
{
    if (seconds < 0.0f) seconds = 0.0f;
    int totalCentis = static_cast<int>(std::round(seconds * 100.0f));
    int mins = totalCentis / 6000;
    int secs = (totalCentis / 100) % 60;
    int centis = totalCentis % 100;

    char buf[32];
    std::snprintf(buf, sizeof(buf), "%02d:%02d.%02d", mins, secs, centis);
    return std::string(buf);
}

MatchSummary HighScoreManager::submitVictory(MapId map, Difficulty diff, float elapsedSec, int kills, int headshotKills)
{
    int mIdx = clampIdx(static_cast<int>(map));
    int dIdx = clampIdx(static_cast<int>(diff));
    auto& rec = mRecords[mIdx][dIdx];

    MatchSummary summary{};
    summary.victory = true;
    summary.elapsedSec = elapsedSec;
    summary.kills = kills;
    summary.headshotKills = headshotKills;
    summary.timeScore = computeTimeScore(elapsedSec, diff);
    summary.headshotBonus = headshotKills * 50;
    summary.totalScore = summary.timeScore + summary.headshotBonus;
    summary.rank = computeRank(elapsedSec);

    if (!rec.hasRecord || elapsedSec < rec.bestTimeSec)
    {
        rec.bestTimeSec = elapsedSec;
        summary.isNewBestTime = true;
    }

    if (!rec.hasRecord || summary.totalScore > rec.highScore)
    {
        rec.highScore = summary.totalScore;
        summary.isNewHighScore = true;
    }

    rec.hasRecord = true;
    if (summary.totalScore > mOverallHighScore)
    {
        mOverallHighScore = summary.totalScore;
    }

    summary.bestTimeSec = rec.bestTimeSec;
    summary.highScore = rec.highScore;

    save();
    return summary;
}

MatchSummary HighScoreManager::makeDefeatSummary(MapId map, Difficulty diff, float elapsedSec, int kills, int headshotKills) const
{
    const auto& rec = getRecord(map, diff);
    MatchSummary summary{};
    summary.victory = false;
    summary.elapsedSec = elapsedSec;
    summary.bestTimeSec = rec.hasRecord ? rec.bestTimeSec : 0.0f;
    summary.highScore = rec.hasRecord ? rec.highScore : 0;
    summary.kills = kills;
    summary.headshotKills = headshotKills;
    summary.timeScore = kills * 80;
    summary.headshotBonus = headshotKills * 50;
    summary.totalScore = summary.timeScore + summary.headshotBonus;
    summary.rank = '-';
    return summary;
}

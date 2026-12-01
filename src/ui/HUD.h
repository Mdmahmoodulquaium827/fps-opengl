#pragma once

#include "ui/Renderer2D.h"
#include "game/Player.h"
#include "game/EnemyManager.h"
#include "game/HighScore.h"
#include "world/Map.h"
#include "fx/ScreenFX.h"
#include <glm/glm.hpp>

class HUD
{
public:
    HUD() = default;

    void render(Renderer2D& renderer, int screenWidth, int screenHeight,
                const Player& player, const EnemyManager& enemyManager,
                const Map& map, const ScreenFX& screenFX, int targetKills,
                float matchTimer, Difficulty difficulty, const ScoreRecord& record,
                const glm::mat4& viewProj);

private:
    void renderEnemyHealthBars(Renderer2D& renderer, int screenWidth, int screenHeight,
                               const Player& player, const EnemyManager& enemyManager,
                               const Map& map, const glm::mat4& viewProj);
    void renderDamageIndicators(Renderer2D& renderer, float cx, float cy,
                                const Player& player, const ScreenFX& screenFX);
    void renderCrosshair(Renderer2D& renderer, float cx, float cy, float bloom,
                         const Weapon* weapon, const ScreenFX& screenFX);
    void renderHealthShield(Renderer2D& renderer, int screenWidth, int screenHeight, const Player& player);
    void renderWeaponAmmo(Renderer2D& renderer, int screenWidth, int screenHeight, const Player& player);
    void renderRadar(Renderer2D& renderer, const Player& player, const EnemyManager& enemyManager, const Map& map);
    void renderTopMatchBar(Renderer2D& renderer, int screenWidth, int kills, int targetKills,
                           float matchTimer, const ScoreRecord& record,
                           const ScreenFX& screenFX, Difficulty difficulty);
};

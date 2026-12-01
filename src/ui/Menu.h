#pragma once

#include "ui/Renderer2D.h"
#include "world/Map.h"
#include "game/Player.h"
#include "game/HighScore.h"

enum class GameState
{
    MainMenu,
    Playing,
    BuyMenu,
    Paused,
    GameOver,
    Victory
};

class Menu
{
public:
    Menu();

    void update(float dt, GameState& state, MapId& selectedMap, Difficulty& difficulty, Player& player);
    void render(Renderer2D& renderer, int screenWidth, int screenHeight,
                GameState state, MapId selectedMap, Difficulty difficulty,
                const Player& player, int targetKills,
                const HighScoreManager& highScores, const MatchSummary& summary);

private:
    void renderMainMenu(Renderer2D& renderer, int w, int h, MapId selectedMap, Difficulty difficulty,
                        const HighScoreManager& highScores);
    void renderBuyMenu(Renderer2D& renderer, int w, int h, const Player& player);
    void renderPauseMenu(Renderer2D& renderer, int w, int h, Difficulty difficulty);
    void renderGameOver(Renderer2D& renderer, int w, int h, int targetKills,
                        MapId selectedMap, Difficulty difficulty, const MatchSummary& summary);

    float mMenuAnim = 0.0f;
};

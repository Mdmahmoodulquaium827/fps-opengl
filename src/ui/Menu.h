#pragma once

#include "ui/Renderer2D.h"
#include "world/Map.h"
#include "game/Player.h"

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
                GameState state, MapId selectedMap, Difficulty difficulty, const Player& player, int targetKills);

private:
    void renderMainMenu(Renderer2D& renderer, int w, int h, MapId selectedMap, Difficulty difficulty);
    void renderBuyMenu(Renderer2D& renderer, int w, int h, const Player& player);
    void renderPauseMenu(Renderer2D& renderer, int w, int h, Difficulty difficulty);
    void renderGameOver(Renderer2D& renderer, int w, int h, bool victory, int kills, int targetKills);

    float mMenuAnim = 0.0f;
};

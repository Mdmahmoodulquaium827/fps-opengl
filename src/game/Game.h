#pragma once

#include "core/Window.h"
#include "core/Shader.h"
#include "world/Map.h"
#include "world/MapRenderer.h"
#include "game/Player.h"
#include "game/EnemyManager.h"
#include "game/Pickup.h"
#include "game/HighScore.h"
#include "fx/ParticleSystem.h"
#include "fx/TracerRenderer.h"
#include "fx/DecalSystem.h"
#include "fx/ScreenFX.h"
#include "ui/Renderer2D.h"
#include "ui/HUD.h"
#include "ui/Menu.h"

class Game
{
public:
    Game();
    ~Game();

    bool init();
    void run();

private:
    void loadMap(MapId id);
    void handlePlayerShooting();
    void update(float dt);
    void render();

    Window mWindow;
    GameState mState = GameState::MainMenu;
    MapId mCurrentMapId = MapId::Bind;
    Difficulty mDifficulty = Difficulty::Medium;

    Map mMap;
    MapRenderer mMapRenderer;

    Player mPlayer;
    EnemyManager mEnemyManager;
    std::vector<Pickup> mPickups;

    HighScoreManager mHighScores;
    MatchSummary mLastSummary{};

    ParticleSystem mParticles;
    TracerRenderer mTracers;
    DecalSystem mDecals;
    ScreenFX mScreenFX;

    Renderer2D mRenderer2D;
    HUD mHUD;
    Menu mMenu;

    Shader mWorldShader;
    Shader mEntityShader;

    int mTargetKills = 25;
    float mMatchTimer = 0.0f;
};

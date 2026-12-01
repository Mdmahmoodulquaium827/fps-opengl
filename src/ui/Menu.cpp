#include "ui/Menu.h"
#include "ui/Text.h"
#include "core/Audio.h"
#include "core/Input.h"
#include <GLFW/glfw3.h>
#include <string>
#include <cmath>

Menu::Menu()
{
}

void Menu::update(float dt, GameState& state, MapId& selectedMap, Difficulty& difficulty, Player& player)
{
    mMenuAnim += dt;

    if (state == GameState::MainMenu)
    {
        if (Input::isKeyPressed(GLFW_KEY_1)) selectedMap = MapId::Bind;
        if (Input::isKeyPressed(GLFW_KEY_2)) selectedMap = MapId::Haven;
        if (Input::isKeyPressed(GLFW_KEY_3)) selectedMap = MapId::Ascent;

        if (Input::isKeyPressed(GLFW_KEY_D))
        {
            int nextDiff = (static_cast<int>(difficulty) + 1) % 3;
            difficulty = static_cast<Difficulty>(nextDiff);
        }
        if (Input::isKeyPressed(GLFW_KEY_4)) difficulty = Difficulty::Easy;
        if (Input::isKeyPressed(GLFW_KEY_5)) difficulty = Difficulty::Medium;
        if (Input::isKeyPressed(GLFW_KEY_6)) difficulty = Difficulty::Hard;

        if (Input::isKeyPressed(GLFW_KEY_ENTER) || Input::isKeyPressed(GLFW_KEY_SPACE))
        {
            state = GameState::Playing;
        }
    }
    else if (state == GameState::Playing)
    {
        if (Input::isKeyPressed(GLFW_KEY_B))
        {
            state = GameState::BuyMenu;
        }
        else if (Input::isKeyPressed(GLFW_KEY_ESCAPE))
        {
            state = GameState::Paused;
        }
    }
    else if (state == GameState::BuyMenu)
    {
        if (Input::isKeyPressed(GLFW_KEY_1))
        {
            player.switchWeapon(0); // Phantom
            Audio::play(SoundEffect::Reload, 0.65f);
            state = GameState::Playing;
        }
        else if (Input::isKeyPressed(GLFW_KEY_2))
        {
            player.switchWeapon(1); // Spectre
            Audio::play(SoundEffect::Reload, 0.65f);
            state = GameState::Playing;
        }
        else if (Input::isKeyPressed(GLFW_KEY_3))
        {
            player.switchWeapon(2); // Ghost
            Audio::play(SoundEffect::Reload, 0.65f);
            state = GameState::Playing;
        }
        else if (Input::isKeyPressed(GLFW_KEY_4))
        {
            if (player.getShield() < 50 && player.trySpendCredits(300))
            {
                player.restoreShield(50);
                Audio::play(SoundEffect::Pickup, 0.85f);
                state = GameState::Playing;
            }
        }
        else if (Input::isKeyPressed(GLFW_KEY_5))
        {
            if (player.getHealth() < 100 && player.trySpendCredits(300))
            {
                player.heal(50);
                Audio::play(SoundEffect::Pickup, 0.85f);
                state = GameState::Playing;
            }
        }
        else if (Input::isKeyPressed(GLFW_KEY_6))
        {
            if (player.trySpendCredits(200))
            {
                player.addAmmo(60);
                Audio::play(SoundEffect::Pickup, 0.85f);
                state = GameState::Playing;
            }
        }
        else if (Input::isKeyPressed(GLFW_KEY_B) || Input::isKeyPressed(GLFW_KEY_ESCAPE))
        {
            state = GameState::Playing;
        }
    }
    else if (state == GameState::Paused)
    {
        if (Input::isKeyPressed(GLFW_KEY_ESCAPE))
        {
            state = GameState::Playing;
        }
        else if (Input::isKeyPressed(GLFW_KEY_D))
        {
            int nextDiff = (static_cast<int>(difficulty) + 1) % 3;
            difficulty = static_cast<Difficulty>(nextDiff);
        }
        else if (Input::isKeyPressed(GLFW_KEY_M))
        {
            state = GameState::MainMenu;
        }
    }
    else if (state == GameState::GameOver || state == GameState::Victory)
    {
        if (Input::isKeyPressed(GLFW_KEY_ENTER) || Input::isKeyPressed(GLFW_KEY_SPACE))
        {
            state = GameState::Playing;
        }
        else if (Input::isKeyPressed(GLFW_KEY_M))
        {
            state = GameState::MainMenu;
        }
    }
}

void Menu::render(Renderer2D& renderer, int screenWidth, int screenHeight,
                 GameState state, MapId selectedMap, Difficulty difficulty,
                 const Player& player, int targetKills,
                 const HighScoreManager& highScores, const MatchSummary& summary)
{
    if (state == GameState::MainMenu)
        renderMainMenu(renderer, screenWidth, screenHeight, selectedMap, difficulty, highScores);
    else if (state == GameState::BuyMenu)
        renderBuyMenu(renderer, screenWidth, screenHeight, player);
    else if (state == GameState::Paused)
        renderPauseMenu(renderer, screenWidth, screenHeight, difficulty);
    else if (state == GameState::GameOver || state == GameState::Victory)
        renderGameOver(renderer, screenWidth, screenHeight, targetKills, selectedMap, difficulty, summary);
}

void Menu::renderMainMenu(Renderer2D& renderer, int w, int h, MapId selectedMap, Difficulty difficulty,
                          const HighScoreManager& highScores)
{
    renderer.drawRect(0, 0, static_cast<float>(w), static_cast<float>(h), glm::vec4(0.06f, 0.08f, 0.10f, 0.95f));

    float cx = w * 0.5f;

    std::string title = "FPS SHOOTER";
    float tw = Text::getWidth(title, 3.2f);
    Text::render(renderer, title, cx - tw * 0.5f, 30.0f, 3.2f, glm::vec4(0.0f, 0.95f, 0.90f, 1.0f));

    std::string subtitle = "TACTICAL SINGLE PLAYER COMBAT ARENA";
    float sw = Text::getWidth(subtitle, 1.2f);
    Text::render(renderer, subtitle, cx - sw * 0.5f, 74.0f, 1.2f, glm::vec4(0.7f, 0.75f, 0.8f, 1.0f));

    // All-time overall high score badge
    int overallHi = highScores.getOverallHighScore();
    std::string hiBanner = "ALL-TIME HIGH SCORE: " + (overallHi > 0 ? std::to_string(overallHi) : std::string("----"));
    float hiW = Text::getWidth(hiBanner, 1.05f);
    float pillW = hiW + 34.0f;
    renderer.drawRect(cx - pillW * 0.5f, 97.0f, pillW, 24.0f, glm::vec4(0.14f, 0.14f, 0.08f, 0.88f));
    renderer.drawRectOutline(cx - pillW * 0.5f, 97.0f, pillW, 24.0f, 1.5f,
                             overallHi > 0 ? glm::vec4(0.98f, 0.82f, 0.25f, 0.95f) : glm::vec4(0.35f, 0.40f, 0.45f, 0.7f));
    Text::render(renderer, hiBanner, cx - hiW * 0.5f, 103.0f, 1.05f,
                 overallHi > 0 ? glm::vec4(1.0f, 0.88f, 0.32f, 1.0f) : glm::vec4(0.65f, 0.70f, 0.75f, 1.0f));

    float diffY = 132.0f;
    std::string diffLabel = "DIFFICULTY LEVEL (PRESS [D] OR [4, 5, 6] TO TOGGLE):";
    Text::render(renderer, diffLabel, cx - Text::getWidth(diffLabel, 1.15f) * 0.5f, diffY, 1.15f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

    struct DiffOpt {
        Difficulty id;
        const char* key;
        const char* name;
        const char* desc;
    };
    DiffOpt diffs[] = {
        {Difficulty::Easy,   "[4]", "EASY",   "Relaxed bot aim // 0.85x Score Mult"},
        {Difficulty::Medium, "[5]", "MEDIUM", "Balanced combat // 1.00x Score Mult"},
        {Difficulty::Hard,   "[6]", "HARD",   "Sharp bot precision // 1.35x Score Mult"}
    };

    float dW = 255.0f;
    float dH = 48.0f;
    float dStartX = cx - (dW * 1.5f + 15.0f);
    for (int i = 0; i < 3; ++i)
    {
        float dx = dStartX + i * (dW + 15.0f);
        bool dSel = (difficulty == diffs[i].id);

        glm::vec4 dBg = dSel ? glm::vec4(0.15f, 0.28f, 0.22f, 0.9f) : glm::vec4(0.08f, 0.10f, 0.12f, 0.8f);
        glm::vec4 dBorder = dSel ? glm::vec4(0.2f, 0.95f, 0.45f, 1.0f) : glm::vec4(0.25f, 0.3f, 0.35f, 0.6f);

        renderer.drawRect(dx, diffY + 20.0f, dW, dH, dBg);
        renderer.drawRectOutline(dx, diffY + 20.0f, dW, dH, dSel ? 2.5f : 1.0f, dBorder);

        Text::render(renderer, diffs[i].key, dx + 10.0f, diffY + 26.0f, 1.2f, dSel ? glm::vec4(0.2f, 0.95f, 0.45f, 1.0f) : glm::vec4(0.6f, 0.65f, 0.7f, 1.0f));
        Text::render(renderer, diffs[i].name, dx + 42.0f, diffY + 26.0f, 1.45f, dSel ? glm::vec4(1.0f, 1.0f, 1.0f, 1.0f) : glm::vec4(0.75f, 0.8f, 0.85f, 1.0f));
        Text::render(renderer, diffs[i].desc, dx + 10.0f, diffY + 48.0f, 0.85f, glm::vec4(0.65f, 0.70f, 0.75f, 1.0f));
    }

    std::string mapHeader = "SELECT DEPLOYMENT MAP (PRESS 1, 2, OR 3):";
    Text::render(renderer, mapHeader, cx - Text::getWidth(mapHeader, 1.25f) * 0.5f, 214.0f, 1.25f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

    struct MapInfo {
        MapId id;
        const char* key;
        const char* name;
        const char* desc1;
        const char* desc2;
    };
    MapInfo maps[] = {
        {MapId::Bind,   "[1]", "BIND",   "Desert Outpost // Hookah & Showers",  "Bazaar Awnings, Oasis & 2 Teleporters"},
        {MapId::Haven,  "[2]", "HAVEN",  "Highland Monastery // 3 Sites A/B/C", "Crimson Pagoda, Garage & Sakura Trees"},
        {MapId::Ascent, "[3]", "ASCENT", "Venetian Piazza // Mid Catwalk",      "Marble Market, Tree Atrium & Rafters"}
    };

    float cardW = 292.0f;
    float cardH = 162.0f;
    float startX = cx - (cardW * 1.5f + 20.0f);
    float cardY = 238.0f;

    for (int i = 0; i < 3; ++i)
    {
        float x = startX + i * (cardW + 20.0f);
        bool sel = (selectedMap == maps[i].id);

        glm::vec4 bg = sel ? glm::vec4(0.12f, 0.20f, 0.24f, 0.9f) : glm::vec4(0.08f, 0.10f, 0.12f, 0.8f);
        glm::vec4 border = sel ? glm::vec4(0.0f, 0.95f, 0.95f, 1.0f) : glm::vec4(0.25f, 0.3f, 0.35f, 0.6f);

        renderer.drawRect(x, cardY, cardW, cardH, bg);
        renderer.drawRectOutline(x, cardY, cardW, cardH, sel ? 3.0f : 1.5f, border);

        Text::render(renderer, maps[i].key, x + 14.0f, cardY + 12.0f, 1.4f, sel ? glm::vec4(0.0f, 0.95f, 0.95f, 1.0f) : glm::vec4(0.6f, 0.65f, 0.7f, 1.0f));
        Text::render(renderer, maps[i].name, x + 50.0f, cardY + 12.0f, 1.85f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

        Text::render(renderer, maps[i].desc1, x + 14.0f, cardY + 48.0f, 0.95f, glm::vec4(0.75f, 0.80f, 0.85f, 1.0f));
        Text::render(renderer, maps[i].desc2, x + 14.0f, cardY + 69.0f, 0.88f, glm::vec4(0.58f, 0.65f, 0.70f, 1.0f));

        // Best Time & High Score strip for (Map x Difficulty)
        const ScoreRecord& rec = highScores.getRecord(maps[i].id, difficulty);
        renderer.drawRect(x + 10.0f, cardY + 93.0f, cardW - 20.0f, 36.0f, glm::vec4(0.05f, 0.07f, 0.09f, 0.85f));
        renderer.drawRectOutline(x + 10.0f, cardY + 93.0f, cardW - 20.0f, 36.0f, 1.0f,
                                 rec.hasRecord ? glm::vec4(0.95f, 0.78f, 0.25f, 0.55f) : glm::vec4(0.22f, 0.27f, 0.32f, 0.55f));

        std::string bestStr = "BEST: " + (rec.hasRecord ? HighScoreManager::formatTime(rec.bestTimeSec) : std::string("--:--.--"));
        std::string scoreStr = "HI: " + (rec.hasRecord ? std::to_string(rec.highScore) : std::string("----"));
        glm::vec4 recCol = rec.hasRecord ? glm::vec4(0.98f, 0.86f, 0.34f, 1.0f) : glm::vec4(0.52f, 0.57f, 0.63f, 1.0f);

        Text::render(renderer, bestStr, x + 18.0f, cardY + 105.0f, 0.92f, recCol);
        Text::render(renderer, scoreStr, x + 156.0f, cardY + 105.0f, 0.92f,
                     rec.hasRecord ? glm::vec4(0.30f, 0.95f, 0.65f, 1.0f) : recCol);

        if (rec.hasRecord)
        {
            char rnk = HighScoreManager::computeRank(rec.bestTimeSec);
            std::string rnkBadge = std::string("[") + rnk + "]";
            Text::render(renderer, rnkBadge, x + cardW - 44.0f, cardY + 105.0f, 0.95f, glm::vec4(0.0f, 0.95f, 0.95f, 1.0f));
        }

        if (sel)
        {
            Text::render(renderer, ">> SELECTED <<", x + 14.0f, cardY + 137.0f, 1.02f, glm::vec4(0.0f, 0.95f, 0.95f, 1.0f));
        }
    }

    std::string prompt = "PRESS [ENTER] OR [SPACE] TO DEPLOY";
    float pw = Text::getWidth(prompt, 1.75f);
    float glow = std::sin(mMenuAnim * 4.0f) * 0.2f + 0.8f;
    renderer.drawRect(cx - pw * 0.5f - 25.0f, 418.0f, pw + 50.0f, 48.0f, glm::vec4(0.0f, 0.6f, 0.6f, 0.8f * glow));
    renderer.drawRectOutline(cx - pw * 0.5f - 25.0f, 418.0f, pw + 50.0f, 48.0f, 2.0f, glm::vec4(0.0f, 1.0f, 1.0f, 1.0f));
    Text::render(renderer, prompt, cx - pw * 0.5f, 433.0f, 1.75f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

    float footY = static_cast<float>(h) - 96.0f;
    renderer.drawRect(cx - 430.0f, footY, 860.0f, 70.0f, glm::vec4(0.08f, 0.10f, 0.12f, 0.85f));
    renderer.drawRectOutline(cx - 430.0f, footY, 860.0f, 70.0f, 1.0f, glm::vec4(0.2f, 0.25f, 0.3f, 0.6f));

    Text::render(renderer, "CONTROLS & TACTICAL MECHANICS:", cx - 410.0f, footY + 9.0f, 1.05f, glm::vec4(0.0f, 0.85f, 0.85f, 1.0f));
    Text::render(renderer, "WASD: Move | SHIFT: Sprint | CTRL/C: Crouch | SPACE: Jump | LMB: Shoot | RMB: ADS Zoom", cx - 410.0f, footY + 28.0f, 0.92f, glm::vec4(0.82f, 0.86f, 0.90f, 1.0f));
    Text::render(renderer, "1/2/3: Phantom/Spectre/Ghost | R: Tactical Reload | B: Store | Fast Clear = High Time Score!", cx - 410.0f, footY + 47.0f, 0.92f, glm::vec4(0.2f, 0.95f, 0.45f, 1.0f));
}

void Menu::renderBuyMenu(Renderer2D& renderer, int w, int h, const Player& player)
{
    renderer.drawRect(0, 0, static_cast<float>(w), static_cast<float>(h), glm::vec4(0.05f, 0.07f, 0.09f, 0.88f));

    float cx = w * 0.5f;

    std::string title = "ARSENAL & TACTICAL STORE";
    Text::render(renderer, title, cx - Text::getWidth(title, 2.2f) * 0.5f, 55.0f, 2.2f, glm::vec4(0.0f, 0.95f, 0.95f, 1.0f));

    std::string credBanner = "AVAILABLE CREDITS: $" + std::to_string(player.getCredits()) + "   (+ $300 PER KILL)";
    Text::render(renderer, credBanner, cx - Text::getWidth(credBanner, 1.35f) * 0.5f, 95.0f, 1.35f, glm::vec4(0.25f, 0.95f, 0.55f, 1.0f));

    std::string hint = "PRESS [1..6] TO EQUIP / BUY, OR [B]/[ESC] TO RETURN TO GAME";
    Text::render(renderer, hint, cx - Text::getWidth(hint, 1.05f) * 0.5f, 122.0f, 1.05f, glm::vec4(0.7f, 0.75f, 0.8f, 1.0f));

    struct BuyItem {
        const char* key;
        const char* name;
        const char* costLabel;
        const char* desc;
        int cost;
    };
    BuyItem items[] = {
        {"[1]", "PHANTOM",       "OWNED", "Silenced Rifle (30 Rds) // 39 Body / 140 Headshot", 0},
        {"[2]", "SPECTRE",       "OWNED", "Silenced SMG (30 Rds) // 22 Body / 66 Headshot",    0},
        {"[3]", "GHOST",         "OWNED", "Silenced Sidearm (15 Rds) // 30 Body / 105 Head",   0},
        {"[4]", "HEAVY SHIELD",  "$300",  "Restores Shield to 50 (Absorbs 66% Incoming Dmg)",  300},
        {"[5]", "TACTICAL MED",  "$300",  "Restores +50 Health Immediately (Up to 100 HP)",    300},
        {"[6]", "AMMO CRATE",    "$200",  "Adds +60 Reserve Rounds to All Weapons",            200}
    };

    float cardW = 520.0f;
    float cardH = 66.0f;
    float startY = 152.0f;

    for (int i = 0; i < 6; ++i)
    {
        float y = startY + i * (cardH + 12.0f);
        bool affordable = (player.getCredits() >= items[i].cost);

        renderer.drawRect(cx - cardW * 0.5f, y, cardW, cardH, glm::vec4(0.10f, 0.12f, 0.16f, 0.92f));
        glm::vec4 border = affordable ? glm::vec4(0.0f, 0.8f, 0.8f, 0.75f) : glm::vec4(0.55f, 0.25f, 0.25f, 0.65f);
        renderer.drawRectOutline(cx - cardW * 0.5f, y, cardW, cardH, 2.0f, border);

        Text::render(renderer, items[i].key, cx - cardW * 0.5f + 15.0f, y + 12.0f, 1.55f, glm::vec4(0.0f, 0.95f, 0.95f, 1.0f));
        Text::render(renderer, items[i].name, cx - cardW * 0.5f + 58.0f, y + 12.0f, 1.55f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

        glm::vec4 costCol = (items[i].cost == 0) ? glm::vec4(0.5f, 0.85f, 0.9f, 1.0f) :
                            (affordable ? glm::vec4(0.25f, 0.95f, 0.55f, 1.0f) : glm::vec4(0.95f, 0.35f, 0.35f, 1.0f));
        Text::render(renderer, items[i].costLabel, cx + cardW * 0.5f - 85.0f, y + 13.0f, 1.35f, costCol);

        Text::render(renderer, items[i].desc, cx - cardW * 0.5f + 15.0f, y + 40.0f, 1.02f, glm::vec4(0.78f, 0.83f, 0.88f, 1.0f));
    }
}

void Menu::renderPauseMenu(Renderer2D& renderer, int w, int h, Difficulty difficulty)
{
    renderer.drawRect(0, 0, static_cast<float>(w), static_cast<float>(h), glm::vec4(0.05f, 0.07f, 0.09f, 0.85f));

    float cx = w * 0.5f;
    float cy = h * 0.5f;

    std::string title = "FPS SHOOTER // PAUSED";
    Text::render(renderer, title, cx - Text::getWidth(title, 2.8f) * 0.5f, cy - 105.0f, 2.8f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

    const char* diffNames[] = {"EASY", "MEDIUM", "HARD"};
    std::string diffStr = "CURRENT DIFFICULTY: " + std::string(diffNames[static_cast<int>(difficulty)]) + " (PRESS [D] TO CHANGE & RESTART RUN)";
    Text::render(renderer, diffStr, cx - Text::getWidth(diffStr, 1.25f) * 0.5f, cy - 42.0f, 1.25f, glm::vec4(0.2f, 0.95f, 0.45f, 1.0f));

    std::string sfxStr = std::string("AUDIO SFX: ") + (Audio::isMuted() ? "MUTED" : "ON") + " (PRESS [V] TO TOGGLE)";
    Text::render(renderer, sfxStr, cx - Text::getWidth(sfxStr, 1.15f) * 0.5f, cy - 10.0f, 1.15f, glm::vec4(0.75f, 0.82f, 0.88f, 1.0f));

    std::string opt1 = "PRESS [ESC] TO RESUME";
    Text::render(renderer, opt1, cx - Text::getWidth(opt1, 1.6f) * 0.5f, cy + 32.0f, 1.6f, glm::vec4(0.0f, 0.95f, 0.95f, 1.0f));

    std::string opt2 = "PRESS [M] TO RETURN TO MAIN MENU";
    Text::render(renderer, opt2, cx - Text::getWidth(opt2, 1.5f) * 0.5f, cy + 78.0f, 1.5f, glm::vec4(0.8f, 0.85f, 0.9f, 1.0f));
}

void Menu::renderGameOver(Renderer2D& renderer, int w, int h, int targetKills,
                          MapId selectedMap, Difficulty difficulty, const MatchSummary& summary)
{
    renderer.drawRect(0, 0, static_cast<float>(w), static_cast<float>(h), glm::vec4(0.05f, 0.07f, 0.09f, 0.93f));

    float cx = w * 0.5f;
    float cy = h * 0.5f;

    std::string title = summary.victory ? "VICTORY // AREA SECURED" : "DEFEAT // ELIMINATED";
    glm::vec4 titleColor = summary.victory ? glm::vec4(0.0f, 0.95f, 0.88f, 1.0f) : glm::vec4(0.95f, 0.22f, 0.22f, 1.0f);
    Text::render(renderer, title, cx - Text::getWidth(title, 2.9f) * 0.5f, cy - 236.0f, 2.9f, titleColor);

    const char* mapNames[] = {"BIND", "HAVEN", "ASCENT"};
    const char* diffNames[] = {"EASY", "MEDIUM", "HARD"};
    int mapIdx = static_cast<int>(selectedMap);
    int diffIdx = static_cast<int>(difficulty);
    if (mapIdx < 0 || mapIdx > 2) mapIdx = 0;
    if (diffIdx < 0 || diffIdx > 2) diffIdx = 1;

    std::string bracketStr = std::string("MAP: ") + mapNames[mapIdx] + "   //   DIFFICULTY: " + diffNames[diffIdx];
    Text::render(renderer, bracketStr, cx - Text::getWidth(bracketStr, 1.15f) * 0.5f, cy - 190.0f, 1.15f, glm::vec4(0.72f, 0.78f, 0.84f, 1.0f));

    // Pulsing New Record banner on Victory
    if (summary.victory && (summary.isNewBestTime || summary.isNewHighScore))
    {
        float pulse = 0.75f + 0.25f * std::sin(mMenuAnim * 6.0f);
        std::string recBanner = (summary.isNewBestTime && summary.isNewHighScore)
            ? ">> NEW BEST TIME & HIGH SCORE RECORD! <<"
            : (summary.isNewBestTime ? ">> NEW BEST CLEAR TIME RECORD! <<" : ">> NEW HIGH SCORE RECORD! <<");
        float rw = Text::getWidth(recBanner, 1.22f);
        renderer.drawRect(cx - rw * 0.5f - 22.0f, cy - 162.0f, rw + 44.0f, 30.0f, glm::vec4(0.28f, 0.22f, 0.04f, 0.85f * pulse));
        renderer.drawRectOutline(cx - rw * 0.5f - 22.0f, cy - 162.0f, rw + 44.0f, 30.0f, 2.0f, glm::vec4(1.0f, 0.86f, 0.25f, 1.0f));
        Text::render(renderer, recBanner, cx - rw * 0.5f, cy - 154.0f, 1.22f, glm::vec4(1.0f, 0.92f, 0.35f, 1.0f));
    }

    // Structured Match Summary Card
    float panelW = 590.0f;
    float panelH = 218.0f;
    float px = cx - panelW * 0.5f;
    float py = cy - 118.0f;

    renderer.drawRect(px, py, panelW, panelH, glm::vec4(0.08f, 0.11f, 0.14f, 0.94f));
    glm::vec4 panelBorder = summary.victory ? glm::vec4(0.0f, 0.85f, 0.85f, 0.85f) : glm::vec4(0.65f, 0.22f, 0.22f, 0.85f);
    renderer.drawRectOutline(px, py, panelW, panelH, 2.0f, panelBorder);

    float col1 = px + 24.0f;
    float col2 = cx + 18.0f;

    std::string runTimeStr = "RUN TIME:  " + HighScoreManager::formatTime(summary.elapsedSec);
    std::string bestTimeVal = (summary.bestTimeSec > 0.0f) ? HighScoreManager::formatTime(summary.bestTimeSec) : std::string("--:--.--");
    std::string bestTimeStr = "BEST TIME: " + bestTimeVal + (summary.isNewBestTime ? " (NEW!)" : "");

    Text::render(renderer, runTimeStr, col1, py + 18.0f, 1.25f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
    Text::render(renderer, bestTimeStr, col2, py + 18.0f, 1.25f,
                 summary.isNewBestTime ? glm::vec4(1.0f, 0.88f, 0.30f, 1.0f) : glm::vec4(0.30f, 0.95f, 0.65f, 1.0f));

    std::string killsStr = "ELIMINATIONS: " + std::to_string(summary.kills) + " / " + std::to_string(targetKills);
    std::string hsStr = "HEADSHOTS: " + std::to_string(summary.headshotKills);
    if (summary.victory && summary.headshotBonus > 0)
    {
        hsStr += " (+" + std::to_string(summary.headshotBonus) + " PTS)";
    }

    Text::render(renderer, killsStr, col1, py + 52.0f, 1.18f, glm::vec4(0.88f, 0.92f, 0.96f, 1.0f));
    Text::render(renderer, hsStr, col2, py + 52.0f, 1.18f, glm::vec4(0.88f, 0.92f, 0.96f, 1.0f));

    renderer.drawRect(col1, py + 86.0f, panelW - 48.0f, 1.5f, glm::vec4(0.25f, 0.32f, 0.38f, 0.8f));

    if (summary.victory)
    {
        std::string timePtsStr = "SPEED SCORE: " + std::to_string(summary.timeScore);
        std::string bonusPtsStr = "PRECISION BONUS: +" + std::to_string(summary.headshotBonus);
        Text::render(renderer, timePtsStr, col1, py + 102.0f, 1.15f, glm::vec4(0.75f, 0.85f, 0.92f, 1.0f));
        Text::render(renderer, bonusPtsStr, col2, py + 102.0f, 1.15f, glm::vec4(0.75f, 0.85f, 0.92f, 1.0f));

        std::string finalScoreStr = "FINAL SCORE: " + std::to_string(summary.totalScore);
        std::string hiScoreStr = "HIGH SCORE:  " + std::to_string(summary.highScore);
        Text::render(renderer, finalScoreStr, col1, py + 138.0f, 1.48f, glm::vec4(0.0f, 0.95f, 0.95f, 1.0f));
        Text::render(renderer, hiScoreStr, col2, py + 138.0f, 1.42f,
                     summary.isNewHighScore ? glm::vec4(1.0f, 0.88f, 0.30f, 1.0f) : glm::vec4(0.30f, 0.95f, 0.65f, 1.0f));

        const char* rankTitle = "CLEARED";
        glm::vec4 rankCol(0.78f, 0.84f, 0.90f, 1.0f);
        if (summary.rank == 'S') { rankTitle = "ELITE SPEEDRUNNER (< 1:05)"; rankCol = glm::vec4(1.0f, 0.88f, 0.25f, 1.0f); }
        else if (summary.rank == 'A') { rankTitle = "VANGUARD PACE (< 1:35)"; rankCol = glm::vec4(0.0f, 0.95f, 0.95f, 1.0f); }
        else if (summary.rank == 'B') { rankTitle = "TACTICAL OPERATIVE (< 2:15)"; rankCol = glm::vec4(0.25f, 0.95f, 0.55f, 1.0f); }

        std::string rankLine = std::string("SPEED RANK: [") + summary.rank + "] " + rankTitle;
        Text::render(renderer, rankLine, cx - Text::getWidth(rankLine, 1.25f) * 0.5f, py + 182.0f, 1.25f, rankCol);
    }
    else
    {
        std::string note = "CLEAR ALL " + std::to_string(targetKills) + " HOSTILES TO QUALIFY FOR TIME & HIGH SCORE RECORDS";
        Text::render(renderer, note, cx - Text::getWidth(note, 0.96f) * 0.5f, py + 114.0f, 0.96f, glm::vec4(0.85f, 0.65f, 0.65f, 1.0f));

        std::string hiStr = "BRACKET HIGH SCORE: " + (summary.highScore > 0 ? std::to_string(summary.highScore) : std::string("----"));
        Text::render(renderer, hiStr, cx - Text::getWidth(hiStr, 1.25f) * 0.5f, py + 158.0f, 1.25f, glm::vec4(0.75f, 0.82f, 0.88f, 1.0f));
    }

    std::string restart = "PRESS [ENTER] OR [SPACE] TO PLAY AGAIN";
    Text::render(renderer, restart, cx - Text::getWidth(restart, 1.65f) * 0.5f, cy + 122.0f, 1.65f, glm::vec4(0.0f, 0.95f, 0.95f, 1.0f));

    std::string menu = "PRESS [M] FOR MAIN MENU (CHANGE MAP / DIFFICULTY)";
    Text::render(renderer, menu, cx - Text::getWidth(menu, 1.3f) * 0.5f, cy + 162.0f, 1.3f, glm::vec4(0.7f, 0.75f, 0.8f, 1.0f));
}

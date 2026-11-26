#include "ui/Menu.h"
#include "ui/Text.h"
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
        // Map Selection (Keys 1, 2, 3)
        if (Input::isKeyPressed(GLFW_KEY_1)) selectedMap = MapId::Bind;
        if (Input::isKeyPressed(GLFW_KEY_2)) selectedMap = MapId::Haven;
        if (Input::isKeyPressed(GLFW_KEY_3)) selectedMap = MapId::Ascent;

        // Difficulty Selection (Key D or Keys 4, 5, 6)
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
            state = GameState::Playing;
        }
        else if (Input::isKeyPressed(GLFW_KEY_2))
        {
            player.switchWeapon(1); // Spectre
            state = GameState::Playing;
        }
        else if (Input::isKeyPressed(GLFW_KEY_3))
        {
            player.switchWeapon(2); // Ghost
            state = GameState::Playing;
        }
        else if (Input::isKeyPressed(GLFW_KEY_4))
        {
            player.restoreShield(50);
            state = GameState::Playing;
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
                 GameState state, MapId selectedMap, Difficulty difficulty, const Player& player, int targetKills)
{
    if (state == GameState::MainMenu)
        renderMainMenu(renderer, screenWidth, screenHeight, selectedMap, difficulty);
    else if (state == GameState::BuyMenu)
        renderBuyMenu(renderer, screenWidth, screenHeight, player);
    else if (state == GameState::Paused)
        renderPauseMenu(renderer, screenWidth, screenHeight, difficulty);
    else if (state == GameState::GameOver)
        renderGameOver(renderer, screenWidth, screenHeight, false, player.getKills(), targetKills);
    else if (state == GameState::Victory)
        renderGameOver(renderer, screenWidth, screenHeight, true, player.getKills(), targetKills);
}

void Menu::renderMainMenu(Renderer2D& renderer, int w, int h, MapId selectedMap, Difficulty difficulty)
{
    renderer.drawRect(0, 0, static_cast<float>(w), static_cast<float>(h), glm::vec4(0.06f, 0.08f, 0.10f, 0.95f));

    float cx = w * 0.5f;

    // Title: FPS SHOOTER
    std::string title = "FPS SHOOTER";
    float tw = Text::getWidth(title, 3.4f);
    Text::render(renderer, title, cx - tw * 0.5f, 50.0f, 3.4f, glm::vec4(0.0f, 0.95f, 0.90f, 1.0f));

    std::string subtitle = "TACTICAL SINGLE PLAYER COMBAT ARENA";
    float sw = Text::getWidth(subtitle, 1.3f);
    Text::render(renderer, subtitle, cx - sw * 0.5f, 95.0f, 1.3f, glm::vec4(0.7f, 0.75f, 0.8f, 1.0f));

    // Difficulty Selector Bar
    float diffY = 130.0f;
    std::string diffLabel = "DIFFICULTY LEVEL (PRESS [D] OR [4, 5, 6] TO TOGGLE):";
    Text::render(renderer, diffLabel, cx - Text::getWidth(diffLabel, 1.2f) * 0.5f, diffY, 1.2f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

    struct DiffOpt {
        Difficulty id;
        const char* key;
        const char* name;
        const char* desc;
    };
    DiffOpt diffs[] = {
        {Difficulty::Easy,   "[4]", "EASY",   "Relaxed bot aim // 0.75x bot damage"},
        {Difficulty::Medium, "[5]", "MEDIUM", "Balanced tactical combat // 1.0x damage"},
        {Difficulty::Hard,   "[6]", "HARD",   "Deadly bot precision // 1.35x damage"}
    };

    float dW = 240.0f;
    float dH = 45.0f;
    float dStartX = cx - (dW * 1.5f + 15.0f);
    for (int i = 0; i < 3; ++i)
    {
        float dx = dStartX + i * (dW + 15.0f);
        bool dSel = (difficulty == diffs[i].id);

        glm::vec4 dBg = dSel ? glm::vec4(0.15f, 0.28f, 0.22f, 0.9f) : glm::vec4(0.08f, 0.10f, 0.12f, 0.8f);
        glm::vec4 dBorder = dSel ? glm::vec4(0.2f, 0.95f, 0.45f, 1.0f) : glm::vec4(0.25f, 0.3f, 0.35f, 0.6f);

        renderer.drawRect(dx, diffY + 20.0f, dW, dH, dBg);
        renderer.drawRectOutline(dx, diffY + 20.0f, dW, dH, dSel ? 2.5f : 1.0f, dBorder);

        Text::render(renderer, diffs[i].key, dx + 10.0f, diffY + 28.0f, 1.2f, dSel ? glm::vec4(0.2f, 0.95f, 0.45f, 1.0f) : glm::vec4(0.6f, 0.65f, 0.7f, 1.0f));
        Text::render(renderer, diffs[i].name, dx + 38.0f, diffY + 28.0f, 1.5f, dSel ? glm::vec4(1.0f, 1.0f, 1.0f, 1.0f) : glm::vec4(0.75f, 0.8f, 0.85f, 1.0f));
        Text::render(renderer, diffs[i].desc, dx + 10.0f, diffY + 48.0f, 0.85f, glm::vec4(0.6f, 0.65f, 0.7f, 1.0f));
    }

    // Map selection label
    std::string mapHeader = "SELECT DEPLOYMENT MAP (PRESS 1, 2, OR 3):";
    Text::render(renderer, mapHeader, cx - Text::getWidth(mapHeader, 1.3f) * 0.5f, 225.0f, 1.3f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

    // 3 Map Cards
    struct MapInfo {
        MapId id;
        const char* key;
        const char* name;
        const char* desc1;
        const char* desc2;
    };
    MapInfo maps[] = {
        {MapId::Bind, "[1]", "BIND", "Moroccan Desert // Sites A & B", "Desert Palms, Oasis & Teleporters"},
        {MapId::Haven, "[2]", "HAVEN", "Monastery Pagoda // 3 Sites A, B, C", "Pagoda Trees, Lanterns & Courtyards"},
        {MapId::Ascent, "[3]", "ASCENT", "Venetian Courtyard // Sites A & B", "Mid Catwalk, Cypress Trees & Arches"}
    };

    float cardW = 280.0f;
    float cardH = 135.0f;
    float startX = cx - (cardW * 1.5f + 25.0f);
    float cardY = 250.0f;

    for (int i = 0; i < 3; ++i)
    {
        float x = startX + i * (cardW + 25.0f);
        bool sel = (selectedMap == maps[i].id);

        glm::vec4 bg = sel ? glm::vec4(0.12f, 0.20f, 0.24f, 0.9f) : glm::vec4(0.08f, 0.10f, 0.12f, 0.8f);
        glm::vec4 border = sel ? glm::vec4(0.0f, 0.95f, 0.95f, 1.0f) : glm::vec4(0.25f, 0.3f, 0.35f, 0.6f);

        renderer.drawRect(x, cardY, cardW, cardH, bg);
        renderer.drawRectOutline(x, cardY, cardW, cardH, sel ? 3.0f : 1.5f, border);

        Text::render(renderer, maps[i].key, x + 15.0f, cardY + 15.0f, 1.5f, sel ? glm::vec4(0.0f, 0.95f, 0.95f, 1.0f) : glm::vec4(0.6f, 0.65f, 0.7f, 1.0f));
        Text::render(renderer, maps[i].name, x + 48.0f, cardY + 15.0f, 2.0f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

        Text::render(renderer, maps[i].desc1, x + 15.0f, cardY + 55.0f, 1.0f, glm::vec4(0.7f, 0.75f, 0.8f, 1.0f));
        Text::render(renderer, maps[i].desc2, x + 15.0f, cardY + 80.0f, 1.0f, glm::vec4(0.55f, 0.6f, 0.65f, 1.0f));

        if (sel)
        {
            Text::render(renderer, ">> SELECTED <<", x + 15.0f, cardY + 110.0f, 1.1f, glm::vec4(0.0f, 0.95f, 0.95f, 1.0f));
        }
    }

    // Deploy Button Prompt
    std::string prompt = "PRESS [ENTER] OR [SPACE] TO DEPLOY";
    float pw = Text::getWidth(prompt, 1.8f);
    float glow = std::sin(mMenuAnim * 4.0f) * 0.2f + 0.8f;
    renderer.drawRect(cx - pw * 0.5f - 25.0f, 415.0f, pw + 50.0f, 48.0f, glm::vec4(0.0f, 0.6f, 0.6f, 0.8f * glow));
    renderer.drawRectOutline(cx - pw * 0.5f - 25.0f, 415.0f, pw + 50.0f, 48.0f, 2.0f, glm::vec4(0.0f, 1.0f, 1.0f, 1.0f));
    Text::render(renderer, prompt, cx - pw * 0.5f, 430.0f, 1.8f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

    // Controls Footer
    float footY = static_cast<float>(h) - 100.0f;
    renderer.drawRect(cx - 390.0f, footY, 780.0f, 65.0f, glm::vec4(0.08f, 0.10f, 0.12f, 0.8f));
    renderer.drawRectOutline(cx - 390.0f, footY, 780.0f, 65.0f, 1.0f, glm::vec4(0.2f, 0.25f, 0.3f, 0.6f));

    Text::render(renderer, "CONTROLS & COMBAT MECHANICS:", cx - 370.0f, footY + 10.0f, 1.1f, glm::vec4(0.0f, 0.85f, 0.85f, 1.0f));
    Text::render(renderer, "WASD: Move  |  SHIFT: Sprint  |  SPACE: Jump  |  LEFT CLICK: Shoot  |  R: Reload", cx - 370.0f, footY + 26.0f, 0.95f, glm::vec4(0.8f, 0.85f, 0.9f, 1.0f));
    Text::render(renderer, "1: Phantom  |  2: Spectre  |  3: Ghost  |  B: Arsenal Buy  |  Enemy Defeat: Auto +HP & +Ammo Refill!", cx - 370.0f, footY + 44.0f, 0.95f, glm::vec4(0.2f, 0.95f, 0.45f, 1.0f));
}

void Menu::renderBuyMenu(Renderer2D& renderer, int w, int h, const Player& /*player*/)
{
    renderer.drawRect(0, 0, static_cast<float>(w), static_cast<float>(h), glm::vec4(0.05f, 0.07f, 0.09f, 0.88f));

    float cx = w * 0.5f;

    std::string title = "ARSENAL // SELECT WEAPONS & SHIELDS";
    Text::render(renderer, title, cx - Text::getWidth(title, 2.2f) * 0.5f, 80.0f, 2.2f, glm::vec4(0.0f, 0.95f, 0.95f, 1.0f));

    std::string hint = "PRESS [1..4] TO EQUIP, OR [B]/[ESC] TO RETURN TO GAME";
    Text::render(renderer, hint, cx - Text::getWidth(hint, 1.2f) * 0.5f, 120.0f, 1.2f, glm::vec4(0.7f, 0.75f, 0.8f, 1.0f));

    struct BuyItem {
        const char* key;
        const char* name;
        const char* type;
        const char* dmg;
        const char* fireRate;
    };
    BuyItem items[] = {
        {"[1]", "PHANTOM", "Silenced Rifle (30 Rds)", "Damage: 35 Body / 140 Head", "Fire Rate: High Auto"},
        {"[2]", "SPECTRE", "Silenced SMG (30 Rds)", "Damage: 22 Body / 66 Head", "Fire Rate: Rapid Spray"},
        {"[3]", "GHOST", "Silenced Pistol (15 Rds)", "Damage: 30 Body / 105 Head", "Fire Rate: Semi-Auto Tap"},
        {"[4]", "HEAVY SHIELD", "Full Armor Protection", "Restores +50 Shield Capacity", "Absorbs 66% Damage"}
    };

    float cardW = 460.0f;
    float cardH = 75.0f;
    float startY = 170.0f;

    for (int i = 0; i < 4; ++i)
    {
        float y = startY + i * (cardH + 20.0f);
        renderer.drawRect(cx - cardW * 0.5f, y, cardW, cardH, glm::vec4(0.10f, 0.12f, 0.16f, 0.9f));
        renderer.drawRectOutline(cx - cardW * 0.5f, y, cardW, cardH, 2.0f, glm::vec4(0.0f, 0.8f, 0.8f, 0.7f));

        Text::render(renderer, items[i].key, cx - cardW * 0.5f + 15.0f, y + 15.0f, 1.8f, glm::vec4(0.0f, 0.95f, 0.95f, 1.0f));
        Text::render(renderer, items[i].name, cx - cardW * 0.5f + 55.0f, y + 15.0f, 1.8f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
        Text::render(renderer, items[i].type, cx - cardW * 0.5f + 200.0f, y + 18.0f, 1.2f, glm::vec4(0.7f, 0.75f, 0.8f, 1.0f));

        Text::render(renderer, items[i].dmg, cx - cardW * 0.5f + 15.0f, y + 45.0f, 1.1f, glm::vec4(0.85f, 0.9f, 0.95f, 1.0f));
        Text::render(renderer, items[i].fireRate, cx - cardW * 0.5f + 250.0f, y + 45.0f, 1.1f, glm::vec4(0.5f, 0.85f, 0.85f, 1.0f));
    }
}

void Menu::renderPauseMenu(Renderer2D& renderer, int w, int h, Difficulty difficulty)
{
    renderer.drawRect(0, 0, static_cast<float>(w), static_cast<float>(h), glm::vec4(0.05f, 0.07f, 0.09f, 0.85f));

    float cx = w * 0.5f;
    float cy = h * 0.5f;

    std::string title = "FPS SHOOTER // PAUSED";
    Text::render(renderer, title, cx - Text::getWidth(title, 2.8f) * 0.5f, cy - 100.0f, 2.8f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

    const char* diffNames[] = {"EASY", "MEDIUM", "HARD"};
    std::string diffStr = "CURRENT DIFFICULTY: " + std::string(diffNames[static_cast<int>(difficulty)]) + " (PRESS [D] TO TOGGLE)";
    Text::render(renderer, diffStr, cx - Text::getWidth(diffStr, 1.3f) * 0.5f, cy - 40.0f, 1.3f, glm::vec4(0.2f, 0.95f, 0.45f, 1.0f));

    std::string opt1 = "PRESS [ESC] TO RESUME";
    Text::render(renderer, opt1, cx - Text::getWidth(opt1, 1.6f) * 0.5f, cy + 15.0f, 1.6f, glm::vec4(0.0f, 0.95f, 0.95f, 1.0f));

    std::string opt2 = "PRESS [M] TO RETURN TO MAIN MENU";
    Text::render(renderer, opt2, cx - Text::getWidth(opt2, 1.6f) * 0.5f, cy + 65.0f, 1.6f, glm::vec4(0.8f, 0.85f, 0.9f, 1.0f));
}

void Menu::renderGameOver(Renderer2D& renderer, int w, int h, bool victory, int kills, int targetKills)
{
    renderer.drawRect(0, 0, static_cast<float>(w), static_cast<float>(h), glm::vec4(0.05f, 0.07f, 0.09f, 0.92f));

    float cx = w * 0.5f;
    float cy = h * 0.5f;

    std::string title = victory ? "VICTORY // MATCH WON" : "DEFEAT // ELIMINATED";
    glm::vec4 titleColor = victory ? glm::vec4(0.0f, 0.95f, 0.85f, 1.0f) : glm::vec4(0.95f, 0.2f, 0.2f, 1.0f);
    Text::render(renderer, title, cx - Text::getWidth(title, 3.2f) * 0.5f, cy - 100.0f, 3.2f, titleColor);

    std::string score = "FINAL KILLS: " + std::to_string(kills) + " / " + std::to_string(targetKills);
    Text::render(renderer, score, cx - Text::getWidth(score, 2.0f) * 0.5f, cy - 30.0f, 2.0f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

    std::string restart = "PRESS [ENTER] TO PLAY AGAIN";
    Text::render(renderer, restart, cx - Text::getWidth(restart, 1.8f) * 0.5f, cy + 40.0f, 1.8f, glm::vec4(0.0f, 0.95f, 0.95f, 1.0f));

    std::string menu = "PRESS [M] FOR MAIN MENU (CHANGE MAP / DIFFICULTY)";
    Text::render(renderer, menu, cx - Text::getWidth(menu, 1.4f) * 0.5f, cy + 90.0f, 1.4f, glm::vec4(0.7f, 0.75f, 0.8f, 1.0f));
}

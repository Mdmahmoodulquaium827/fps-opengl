#include "ui/HUD.h"
#include "ui/Text.h"
#include "core/Audio.h"
#include "core/Time.h"
#include <cmath>
#include <algorithm>
#include <string>

void HUD::render(Renderer2D& renderer, int screenWidth, int screenHeight,
                 const Player& player, const EnemyManager& enemyManager,
                 const Map& map, const ScreenFX& screenFX, int targetKills,
                 float matchTimer, Difficulty difficulty, const ScoreRecord& record,
                 const glm::mat4& viewProj)
{
    float cx = screenWidth * 0.5f;
    float cy = screenHeight * 0.5f;

    renderEnemyHealthBars(renderer, screenWidth, screenHeight, player, enemyManager, map, viewProj);

    float damageFlash = screenFX.getDamageFlash();
    if (damageFlash > 0.01f)
    {
        renderer.drawRect(0, 0, static_cast<float>(screenWidth), static_cast<float>(screenHeight),
                          glm::vec4(0.85f, 0.08f, 0.08f, damageFlash * 0.35f));
    }

    if (player.getHealth() < 35 && player.isAlive())
    {
        float pulse = (std::sin(matchTimer * 8.0f) * 0.5f + 0.5f) * 0.35f;
        renderer.drawRectOutline(0, 0, static_cast<float>(screenWidth), static_cast<float>(screenHeight),
                                 10.0f, glm::vec4(0.9f, 0.05f, 0.05f, pulse));
    }

    renderDamageIndicators(renderer, cx, cy, player, screenFX);

    const Weapon* weapon = player.getActiveWeapon();
    float recoilKick = weapon ? weapon->getRecoilPitch() : 0.0f;
    float spreadBloom = (player.isMoving() ? 5.5f : 0.0f)
                      * (player.isCrouching() ? 0.55f : 1.0f)
                      * (player.isADS() ? 0.50f : 1.0f);
    renderCrosshair(renderer, cx, cy, recoilKick * 3.5f + spreadBloom, weapon, screenFX);

    renderHealthShield(renderer, screenWidth, screenHeight, player);
    renderWeaponAmmo(renderer, screenWidth, screenHeight, player);
    renderRadar(renderer, player, enemyManager, map);
    renderTopMatchBar(renderer, screenWidth, player.getKills(), targetKills, matchTimer, record, screenFX, difficulty);
}

void HUD::renderEnemyHealthBars(Renderer2D& renderer, int screenWidth, int screenHeight,
                                const Player& player, const EnemyManager& enemyManager,
                                const Map& map, const glm::mat4& viewProj)
{
    glm::vec3 eye = player.getCamera().getEyePosition();

    for (const auto& enemy : enemyManager.getEnemies())
    {
        if (!enemy.isAlive()) continue;

        bool damaged = (enemy.getHealth() < enemy.getMaxHealth()) || (enemy.getShield() < enemy.getMaxShield());
        float dist = glm::length(enemy.getPosition() - player.getPosition());
        if (!damaged && dist > 22.0f) continue;

        glm::vec3 headWorld = enemy.getPosition() + glm::vec3(0.0f, 1.98f, 0.0f);
        if (!map.hasLineOfSight(eye, enemy.getPosition() + glm::vec3(0.0f, 1.55f, 0.0f)))
            continue;

        glm::vec4 clip = viewProj * glm::vec4(headWorld, 1.0f);
        if (clip.w <= 0.2f) continue;

        glm::vec3 ndc = glm::vec3(clip) / clip.w;
        if (ndc.x < -1.0f || ndc.x > 1.0f || ndc.y < -1.0f || ndc.y > 1.0f)
            continue;

        float sx = (ndc.x * 0.5f + 0.5f) * static_cast<float>(screenWidth);
        float sy = (1.0f - (ndc.y * 0.5f + 0.5f)) * static_cast<float>(screenHeight);

        float barW = 44.0f;
        float barH = 5.0f;
        float bx = sx - barW * 0.5f;
        float by = sy;

        renderer.drawRect(bx - 1.0f, by - 1.0f, barW + 2.0f, barH + 2.0f, glm::vec4(0.05f, 0.06f, 0.08f, 0.85f));
        float hpPct = std::clamp(static_cast<float>(enemy.getHealth()) / static_cast<float>(enemy.getMaxHealth()), 0.0f, 1.0f);
        renderer.drawRect(bx, by, barW * hpPct, barH, glm::vec4(0.95f, 0.25f, 0.20f, 0.92f));

        if (enemy.getMaxShield() > 0 && enemy.getShield() > 0)
        {
            float shPct = std::clamp(static_cast<float>(enemy.getShield()) / static_cast<float>(enemy.getMaxShield()), 0.0f, 1.0f);
            renderer.drawRect(bx, by - 5.0f, barW * shPct, 3.0f, glm::vec4(0.15f, 0.80f, 0.95f, 0.92f));
        }
    }
}

void HUD::renderDamageIndicators(Renderer2D& renderer, float cx, float cy,
                                 const Player& player, const ScreenFX& screenFX)
{
    const auto& indicators = screenFX.getDamageIndicators();
    if (indicators.empty()) return;

    glm::vec3 fwd3 = player.getCamera().getForward();
    glm::vec3 right3 = player.getCamera().getRight();
    glm::vec2 fwdXZ(fwd3.x, fwd3.z);
    glm::vec2 rightXZ(right3.x, right3.z);
    if (glm::length(fwdXZ) > 0.001f) fwdXZ = glm::normalize(fwdXZ);
    if (glm::length(rightXZ) > 0.001f) rightXZ = glm::normalize(rightXZ);

    for (const auto& ind : indicators)
    {
        float alpha = std::clamp(ind.life / ind.maxLife, 0.0f, 1.0f);
        glm::vec2 toAttacker(std::sin(ind.worldAngle), std::cos(ind.worldAngle));

        float dirX = glm::dot(toAttacker, rightXZ);
        float dirY = -glm::dot(toAttacker, fwdXZ);
        glm::vec2 screenDir(dirX, dirY);
        if (glm::length(screenDir) < 0.001f) continue;
        screenDir = glm::normalize(screenDir);

        glm::vec2 perp(-screenDir.y, screenDir.x);
        float radius = 68.0f;
        glm::vec2 tip = glm::vec2(cx, cy) + screenDir * (radius + 14.0f);
        glm::vec2 baseL = glm::vec2(cx, cy) + screenDir * radius + perp * 14.0f;
        glm::vec2 baseR = glm::vec2(cx, cy) + screenDir * radius - perp * 14.0f;

        glm::vec4 col(1.0f, 0.18f, 0.15f, alpha * 0.90f);
        renderer.drawLine(baseL.x, baseL.y, tip.x, tip.y, col, 3.5f);
        renderer.drawLine(baseR.x, baseR.y, tip.x, tip.y, col, 3.5f);
    }
}

void HUD::renderCrosshair(Renderer2D& renderer, float cx, float cy, float bloom,
                          const Weapon* weapon, const ScreenFX& screenFX)
{
    float gap = std::max(3.0f, 5.0f + bloom);
    float len = 7.0f;
    float thick = 2.0f;

    glm::vec4 chColor(0.0f, 0.95f, 0.95f, 0.95f);

    renderer.drawRect(cx - 1.0f, cy - 1.0f, 2.0f, 2.0f, chColor);
    renderer.drawRect(cx - thick * 0.5f, cy - gap - len, thick, len, chColor);
    renderer.drawRect(cx - thick * 0.5f, cy + gap, thick, len, chColor);
    renderer.drawRect(cx - gap - len, cy - thick * 0.5f, len, thick, chColor);
    renderer.drawRect(cx + gap, cy - thick * 0.5f, len, thick, chColor);

    if (screenFX.hasHitMarker())
    {
        float alpha = screenFX.getHitMarkerAlpha();
        glm::vec4 hitColor = screenFX.isHitMarkerHeadshot() ?
                             glm::vec4(1.0f, 0.18f, 0.18f, alpha) :
                             glm::vec4(1.0f, 1.0f, 1.0f, alpha);

        float hLen = 8.0f;
        float hGap = 6.0f;
        renderer.drawLine(cx - hGap, cy - hGap, cx - hGap - hLen, cy - hGap - hLen, hitColor, 2.0f);
        renderer.drawLine(cx + hGap, cy - hGap, cx + hGap + hLen, cy - hGap - hLen, hitColor, 2.0f);
        renderer.drawLine(cx - hGap, cy + hGap, cx - hGap - hLen, cy + hGap + hLen, hitColor, 2.0f);
        renderer.drawLine(cx + hGap, cy + hGap, cx + hGap + hLen, cy + hGap + hLen, hitColor, 2.0f);
    }

    // Center-screen segmented reload progress bar
    if (weapon && weapon->isReloading())
    {
        float p = std::clamp(weapon->getReloadProgress(), 0.0f, 1.0f);
        float barW = 84.0f;
        float barH = 6.0f;
        float bx = cx - barW * 0.5f;
        float by = cy + 30.0f;

        renderer.drawRect(bx - 2.0f, by - 2.0f, barW + 4.0f, barH + 4.0f, glm::vec4(0.05f, 0.07f, 0.09f, 0.85f));
        renderer.drawRect(bx, by, barW * p, barH, glm::vec4(0.0f, 0.95f, 0.90f, 0.95f));

        // Phase tick markers (Mag Out 18%, Mag In 68%, Bolt Rack 77%)
        const float ticks[3] = {0.18f, 0.68f, 0.77f};
        for (float tk : ticks)
        {
            renderer.drawRect(bx + barW * tk, by - 1.0f, 1.5f, barH + 2.0f, glm::vec4(1.0f, 1.0f, 1.0f, 0.65f));
        }

        const char* phaseLbl = (p < 0.45f) ? "MAG OUT" : ((p < 0.74f) ? "MAG IN" : "CHAMBER");
        float lw = Text::getWidth(phaseLbl, 0.85f);
        Text::render(renderer, phaseLbl, cx - lw * 0.5f, by + 10.0f, 0.85f, glm::vec4(0.85f, 0.95f, 0.98f, 0.90f));
    }
}

void HUD::renderHealthShield(Renderer2D& renderer, int /*screenWidth*/, int screenHeight, const Player& player)
{
    float x = 40.0f;
    float y = static_cast<float>(screenHeight) - 80.0f;

    renderer.drawRect(x - 10.0f, y - 25.0f, 245.0f, 75.0f, glm::vec4(0.08f, 0.10f, 0.12f, 0.85f));
    renderer.drawRectOutline(x - 10.0f, y - 25.0f, 245.0f, 75.0f, 2.0f, glm::vec4(0.2f, 0.25f, 0.3f, 0.6f));

    std::string hpStr = std::to_string(player.getHealth());
    Text::render(renderer, hpStr, x, y, 2.6f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
    Text::render(renderer, "HP", x + 62.0f, y + 8.0f, 1.1f, glm::vec4(0.6f, 0.7f, 0.75f, 1.0f));

    float hpPercent = static_cast<float>(player.getHealth()) / 100.0f;
    renderer.drawRect(x, y + 32.0f, 100.0f, 6.0f, glm::vec4(0.2f, 0.2f, 0.25f, 0.8f));
    glm::vec4 hpBarColor = (player.getHealth() > 30) ? glm::vec4(0.2f, 0.95f, 0.45f, 1.0f) : glm::vec4(0.95f, 0.2f, 0.2f, 1.0f);
    renderer.drawRect(x, y + 32.0f, 100.0f * hpPercent, 6.0f, hpBarColor);

    std::string shStr = std::to_string(player.getShield());
    float sx = x + 120.0f;
    Text::render(renderer, shStr, sx, y, 2.6f, glm::vec4(0.2f, 0.85f, 0.95f, 1.0f));
    Text::render(renderer, "SHIELD", sx + 48.0f, y + 8.0f, 1.0f, glm::vec4(0.4f, 0.75f, 0.85f, 1.0f));

    float shPercent = static_cast<float>(player.getShield()) / 50.0f;
    renderer.drawRect(sx, y + 32.0f, 95.0f, 6.0f, glm::vec4(0.2f, 0.2f, 0.25f, 0.8f));
    renderer.drawRect(sx, y + 32.0f, 95.0f * shPercent, 6.0f, glm::vec4(0.15f, 0.75f, 0.95f, 1.0f));

    if (player.isCrouching() || player.isADS())
    {
        std::string stance = player.isCrouching() ? (player.isADS() ? "CROUCH + ADS" : "CROUCHING") : "ADS ZOOM";
        Text::render(renderer, stance, x - 6.0f, y - 46.0f, 1.05f, glm::vec4(0.0f, 0.95f, 0.90f, 0.95f));
    }
}

void HUD::renderWeaponAmmo(Renderer2D& renderer, int screenWidth, int screenHeight, const Player& player)
{
    float x = static_cast<float>(screenWidth) - 275.0f;
    float y = static_cast<float>(screenHeight) - 80.0f;

    renderer.drawRect(x, y - 25.0f, 240.0f, 75.0f, glm::vec4(0.08f, 0.10f, 0.12f, 0.85f));
    renderer.drawRectOutline(x, y - 25.0f, 240.0f, 75.0f, 2.0f, glm::vec4(0.2f, 0.25f, 0.3f, 0.6f));

    const Weapon* weapon = player.getActiveWeapon();
    if (!weapon) return;

    std::string magStr = std::to_string(weapon->getAmmo());
    std::string resStr = "/ " + std::to_string(weapon->getReserveAmmo());

    glm::vec4 ammoColor = (weapon->getAmmo() > 5) ? glm::vec4(1.0f, 1.0f, 1.0f, 1.0f) : glm::vec4(0.95f, 0.25f, 0.25f, 1.0f);
    Text::render(renderer, magStr, x + 16.0f, y - 2.0f, 2.6f, ammoColor);
    Text::render(renderer, resStr, x + 68.0f, y + 6.0f, 1.4f, glm::vec4(0.65f, 0.70f, 0.75f, 1.0f));

    std::string credStr = "$" + std::to_string(player.getCredits());
    Text::render(renderer, credStr, x + 150.0f, y + 4.0f, 1.45f, glm::vec4(0.25f, 0.95f, 0.55f, 1.0f));
    Text::render(renderer, "[B] BUY", x + 150.0f, y + 29.0f, 0.95f, glm::vec4(0.65f, 0.75f, 0.80f, 1.0f));

    if (weapon->isReloading())
    {
        float p = std::clamp(weapon->getReloadProgress(), 0.0f, 1.0f);
        Text::render(renderer, "RELOADING...", x + 16.0f, y + 26.0f, 1.0f, glm::vec4(0.95f, 0.85f, 0.2f, 1.0f));
        renderer.drawRect(x + 16.0f, y + 41.0f, 118.0f, 4.0f, glm::vec4(0.18f, 0.20f, 0.24f, 0.9f));
        renderer.drawRect(x + 16.0f, y + 41.0f, 118.0f * p, 4.0f, glm::vec4(0.0f, 0.95f, 0.90f, 1.0f));
    }
    else
    {
        Text::render(renderer, weapon->getDef().name, x + 16.0f, y + 29.0f, 1.25f, glm::vec4(0.0f, 0.85f, 0.85f, 1.0f));
    }

    float pillY = y - 54.0f;
    const char* slotNames[] = {"1:PHANTOM", "2:SPECTRE", "3:GHOST"};
    for (int i = 0; i < 3; ++i)
    {
        float px = x + i * 80.0f;
        bool active = (player.getActiveWeaponSlot() == i);
        glm::vec4 pillBg = active ? glm::vec4(0.0f, 0.75f, 0.75f, 0.85f) : glm::vec4(0.12f, 0.15f, 0.18f, 0.75f);
        renderer.drawRect(px, pillY, 76.0f, 22.0f, pillBg);
        renderer.drawRectOutline(px, pillY, 76.0f, 22.0f, 1.0f, glm::vec4(0.3f, 0.35f, 0.4f, 0.6f));
        Text::render(renderer, slotNames[i], px + 5.0f, pillY + 5.0f, 0.90f,
                     active ? glm::vec4(0.05f, 0.05f, 0.1f, 1.0f) : glm::vec4(0.8f, 0.85f, 0.9f, 1.0f));
    }
}

void HUD::renderRadar(Renderer2D& renderer, const Player& player, const EnemyManager& enemyManager, const Map& map)
{
    float rx = 24.0f;
    float ry = 20.0f;
    float rSize = 168.0f;

    renderer.drawRect(rx, ry, rSize, rSize, glm::vec4(0.05f, 0.07f, 0.09f, 0.90f));

    float mapWorldW = Map::WIDTH * Map::TILE_SIZE;
    float mapWorldH = Map::HEIGHT * Map::TILE_SIZE;
    float scaleX = rSize / mapWorldW;
    float scaleZ = rSize / mapWorldH;
    float cellW = Map::TILE_SIZE * scaleX + 0.35f;
    float cellH = Map::TILE_SIZE * scaleZ + 0.35f;

    // Render 1x1 tactical blueprint of carved lanes, indoor rooms, elevated decks, ramps & cover
    for (int z = 0; z < Map::HEIGHT; ++z)
    {
        for (int x = 0; x < Map::WIDTH; ++x)
        {
            TileType t = map.getTile(x, z);
            if (t == TileType::Wall)
                continue;

            float mx = rx + (x * Map::TILE_SIZE) * scaleX;
            float mz = ry + (z * Map::TILE_SIZE) * scaleZ;
            CeilingType ceil = map.getCeiling(x, z);

            glm::vec4 cellCol(0.18f, 0.24f, 0.30f, 0.92f); // Outdoor walkable lane
            if (t == TileType::Platform)
            {
                cellCol = glm::vec4(0.16f, 0.44f, 0.50f, 0.96f); // 2m High-ground deck
            }
            else if (Map::isRamp(t))
            {
                cellCol = glm::vec4(0.24f, 0.58f, 0.60f, 0.96f); // Walk-up ramp
            }
            else if (t == TileType::RadianiteBox)
            {
                cellCol = glm::vec4(0.10f, 0.72f, 0.70f, 0.95f); // Radianite stack
            }
            else if (t == TileType::MetalBox || t == TileType::StepBox ||
                     t == TileType::HalfWall || t == TileType::Pillar || t == TileType::Fountain)
            {
                cellCol = glm::vec4(0.46f, 0.52f, 0.58f, 0.95f); // Solid cover block
            }
            else if (ceil == CeilingType::IndoorVault || ceil == CeilingType::PagodaRoof)
            {
                cellCol = glm::vec4(0.25f, 0.28f, 0.36f, 0.94f); // Indoor room floor
            }
            else if (ceil == CeilingType::MarketCanopy)
            {
                cellCol = glm::vec4(0.28f, 0.25f, 0.24f, 0.94f); // Market canopy lane
            }

            renderer.drawRect(mx, mz, cellW, cellH, cellCol);
        }
    }

    renderer.drawRectOutline(rx, ry, rSize, rSize, 2.0f, glm::vec4(0.0f, 0.78f, 0.78f, 0.85f));

    for (const auto& tp : map.getTeleporters())
    {
        float tx = rx + tp.x * scaleX;
        float tz = ry + tp.z * scaleZ;
        renderer.drawCircle(tx, tz, 4.0f, glm::vec4(0.1f, 0.95f, 0.95f, 0.95f));
    }

    auto drawSiteDot = [&](const glm::vec3& pos, const std::string& label) {
        if (glm::length(pos) > 0.1f)
        {
            float sx = rx + pos.x * scaleX;
            float sz = ry + pos.z * scaleZ;
            renderer.drawCircle(sx, sz, 5.5f, glm::vec4(0.0f, 0.75f, 0.78f, 0.90f));
            Text::render(renderer, label, sx - 3.5f, sz - 5.0f, 0.95f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
        }
    };
    drawSiteDot(map.getSiteAPos(), "A");
    drawSiteDot(map.getSiteBPos(), "B");
    drawSiteDot(map.getSiteCPos(), "C");

    for (const auto& enemy : enemyManager.getEnemies())
    {
        if (!enemy.isAlive()) continue;
        float ex = rx + enemy.getPosition().x * scaleX;
        float ez = ry + enemy.getPosition().z * scaleZ;
        renderer.drawCircle(ex, ez, 3.8f, glm::vec4(0.95f, 0.20f, 0.20f, 0.95f));
    }

    glm::vec3 playerPos = player.getPosition();
    float px = rx + playerPos.x * scaleX;
    float pz = ry + playerPos.z * scaleZ;
    renderer.drawCircle(px, pz, 4.2f, glm::vec4(0.0f, 0.95f, 0.95f, 1.0f));

    glm::vec3 fwd = player.getCamera().getForward();
    renderer.drawLine(px, pz, px + fwd.x * 12.0f, pz + fwd.z * 12.0f, glm::vec4(0.0f, 1.0f, 1.0f, 1.0f), 2.0f);

    const char* mapLabel = (map.getMapId() == MapId::Bind) ? "MAP // BIND"
                         : ((map.getMapId() == MapId::Haven) ? "MAP // HAVEN" : "MAP // ASCENT");
    Text::render(renderer, mapLabel, rx + 4.0f, ry + rSize + 5.0f, 0.92f, glm::vec4(0.75f, 0.85f, 0.90f, 0.92f));
}

void HUD::renderTopMatchBar(Renderer2D& renderer, int screenWidth, int kills, int targetKills,
                           float matchTimer, const ScoreRecord& record,
                           const ScreenFX& screenFX, Difficulty difficulty)
{
    float cx = screenWidth * 0.5f;
    float barW = 500.0f;
    float barH = 48.0f;
    float barY = 16.0f;
    float barX = cx - barW * 0.5f;

    renderer.drawRect(barX, barY, barW, barH, glm::vec4(0.08f, 0.10f, 0.12f, 0.88f));
    renderer.drawRectOutline(barX, barY, barW, barH, 2.0f, glm::vec4(0.0f, 0.75f, 0.75f, 0.75f));

    // Left: Kills counter
    std::string scoreText = "KILLS: " + std::to_string(kills) + " / " + std::to_string(targetKills);
    Text::render(renderer, scoreText, barX + 16.0f, barY + 14.0f, 1.45f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

    // Center: Live stopwatch + Best Time target
    std::string timeStr = "TIME " + HighScoreManager::formatTime(matchTimer);
    float tw = Text::getWidth(timeStr, 1.35f);
    Text::render(renderer, timeStr, cx - tw * 0.5f + 12.0f, barY + 6.0f, 1.35f, glm::vec4(0.0f, 0.95f, 0.95f, 1.0f));

    std::string bestStr = record.hasRecord
        ? ("BEST " + HighScoreManager::formatTime(record.bestTimeSec))
        : "BEST --:--.--";
    glm::vec4 bestColor = !record.hasRecord
        ? glm::vec4(0.58f, 0.65f, 0.72f, 1.0f)
        : ((matchTimer <= record.bestTimeSec) ? glm::vec4(0.25f, 0.95f, 0.50f, 1.0f)
                                              : glm::vec4(0.95f, 0.72f, 0.25f, 1.0f));
    float bw = Text::getWidth(bestStr, 0.95f);
    Text::render(renderer, bestStr, cx - bw * 0.5f + 12.0f, barY + 28.0f, 0.95f, bestColor);

    // Right: Difficulty badge
    const char* diffNames[] = {"EASY", "MEDIUM", "HARD"};
    std::string diffBadge = diffNames[static_cast<int>(difficulty)];
    glm::vec4 diffColor = (difficulty == Difficulty::Easy) ? glm::vec4(0.2f, 0.95f, 0.45f, 1.0f) :
                          ((difficulty == Difficulty::Hard) ? glm::vec4(0.95f, 0.25f, 0.25f, 1.0f) :
                           glm::vec4(0.95f, 0.80f, 0.20f, 1.0f));
    float dw = Text::getWidth(diffBadge, 1.35f);
    Text::render(renderer, diffBadge, barX + barW - dw - 16.0f, barY + 14.0f, 1.35f, diffColor);

    // Top-right FPS + Audio status
    std::string sysText = "FPS: " + std::to_string(Time::getFPS()) + (Audio::isMuted() ? "  |  [V] MUTED" : "  |  [V] SFX ON");
    float sw = Text::getWidth(sysText, 0.95f);
    Text::render(renderer, sysText, static_cast<float>(screenWidth) - sw - 20.0f, 24.0f, 0.95f, glm::vec4(0.70f, 0.78f, 0.85f, 0.90f));

    if (screenFX.hasKillNotification())
    {
        float alpha = screenFX.getKillNotificationAlpha();
        std::string killText = screenFX.getKillText();
        float kw = Text::getWidth(killText, 1.55f);
        float ky = barY + 58.0f;

        renderer.drawRect(cx - kw * 0.5f - 18.0f, ky - 6.0f, kw + 36.0f, 32.0f, glm::vec4(0.1f, 0.12f, 0.15f, alpha * 0.9f));
        renderer.drawRectOutline(cx - kw * 0.5f - 18.0f, ky - 6.0f, kw + 36.0f, 32.0f, 2.0f, glm::vec4(0.2f, 0.95f, 0.45f, alpha));
        Text::render(renderer, killText, cx - kw * 0.5f, ky + 4.0f, 1.55f, glm::vec4(0.2f, 0.95f, 0.45f, alpha));
    }
}

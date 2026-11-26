#include "ui/HUD.h"
#include "ui/Text.h"
#include <cmath>
#include <algorithm>
#include <string>

void HUD::render(Renderer2D& renderer, int screenWidth, int screenHeight,
                 const Player& player, const EnemyManager& enemyManager,
                 const Map& map, const ScreenFX& screenFX, int targetKills,
                 float matchTimer, Difficulty difficulty)
{
    float cx = screenWidth * 0.5f;
    float cy = screenHeight * 0.5f;

    // 1. Damage Screen Flash / Vignette
    float damageFlash = screenFX.getDamageFlash();
    if (damageFlash > 0.01f)
    {
        renderer.drawRect(0, 0, static_cast<float>(screenWidth), static_cast<float>(screenHeight),
                          glm::vec4(0.85f, 0.1f, 0.1f, damageFlash * 0.45f));
    }

    // Low HP pulsing border
    if (player.getHealth() < 35 && player.isAlive())
    {
        float pulse = (std::sin(matchTimer * 8.0f) * 0.5f + 0.5f) * 0.35f;
        renderer.drawRectOutline(0, 0, static_cast<float>(screenWidth), static_cast<float>(screenHeight),
                                 12.0f, glm::vec4(0.9f, 0.05f, 0.05f, pulse));
    }

    // 2. Crosshair & Hit Markers
    const Weapon* weapon = player.getActiveWeapon();
    float recoilKick = weapon ? weapon->getRecoilPitch() : 0.0f;
    float spreadBloom = player.isMoving() ? 6.0f : 0.0f;
    renderCrosshair(renderer, cx, cy, recoilKick * 4.0f + spreadBloom, screenFX);

    // 3. Health & Shield (Bottom Left)
    renderHealthShield(renderer, screenWidth, screenHeight, player);

    // 4. Weapon & Ammo (Bottom Right)
    renderWeaponAmmo(renderer, screenWidth, screenHeight, player);

    // 5. Radar / Minimap (Top Left)
    renderRadar(renderer, player, enemyManager, map);

    // 6. Top Match Bar & Kill Feed (Top Center)
    renderTopMatchBar(renderer, screenWidth, player.getKills(), targetKills, matchTimer, screenFX, difficulty);
}

void HUD::renderCrosshair(Renderer2D& renderer, float cx, float cy, float bloom, const ScreenFX& screenFX)
{
    float gap = 5.0f + bloom;
    float len = 7.0f;
    float thick = 2.0f;

    glm::vec4 chColor(0.0f, 0.95f, 0.95f, 0.95f);

    // Center dot
    renderer.drawRect(cx - 1.0f, cy - 1.0f, 2.0f, 2.0f, chColor);

    // 4 Crosshair lines
    renderer.drawRect(cx - thick * 0.5f, cy - gap - len, thick, len, chColor);
    renderer.drawRect(cx - thick * 0.5f, cy + gap, thick, len, chColor);
    renderer.drawRect(cx - gap - len, cy - thick * 0.5f, len, thick, chColor);
    renderer.drawRect(cx + gap, cy - thick * 0.5f, len, thick, chColor);

    // Hit Marker (X ticks on hitting enemy)
    if (screenFX.hasHitMarker())
    {
        float alpha = screenFX.getHitMarkerAlpha();
        glm::vec4 hitColor = screenFX.isHitMarkerHeadshot() ?
                             glm::vec4(1.0f, 0.15f, 0.15f, alpha) :
                             glm::vec4(1.0f, 1.0f, 1.0f, alpha);

        float hLen = 8.0f;
        float hGap = 6.0f;
        renderer.drawLine(cx - hGap, cy - hGap, cx - hGap - hLen, cy - hGap - hLen, hitColor, 2.0f);
        renderer.drawLine(cx + hGap, cy - hGap, cx + hGap + hLen, cy - hGap - hLen, hitColor, 2.0f);
        renderer.drawLine(cx - hGap, cy + hGap, cx - hGap - hLen, cy + hGap + hLen, hitColor, 2.0f);
        renderer.drawLine(cx + hGap, cy + hGap, cx + hGap + hLen, cy + hGap + hLen, hitColor, 2.0f);
    }
}

void HUD::renderHealthShield(Renderer2D& renderer, int /*screenWidth*/, int screenHeight, const Player& player)
{
    float x = 40.0f;
    float y = static_cast<float>(screenHeight) - 80.0f;

    renderer.drawRect(x - 10.0f, y - 25.0f, 240.0f, 75.0f, glm::vec4(0.08f, 0.10f, 0.12f, 0.85f));
    renderer.drawRectOutline(x - 10.0f, y - 25.0f, 240.0f, 75.0f, 2.0f, glm::vec4(0.2f, 0.25f, 0.3f, 0.6f));

    std::string hpStr = std::to_string(player.getHealth());
    Text::render(renderer, hpStr, x, y, 2.8f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
    Text::render(renderer, "HP", x + 65.0f, y + 10.0f, 1.2f, glm::vec4(0.6f, 0.7f, 0.75f, 1.0f));

    float hpPercent = static_cast<float>(player.getHealth()) / 100.0f;
    renderer.drawRect(x, y + 32.0f, 100.0f, 6.0f, glm::vec4(0.2f, 0.2f, 0.25f, 0.8f));
    glm::vec4 hpBarColor = (player.getHealth() > 30) ? glm::vec4(0.2f, 0.95f, 0.45f, 1.0f) : glm::vec4(0.95f, 0.2f, 0.2f, 1.0f);
    renderer.drawRect(x, y + 32.0f, 100.0f * hpPercent, 6.0f, hpBarColor);

    std::string shStr = std::to_string(player.getShield());
    float sx = x + 120.0f;
    Text::render(renderer, shStr, sx, y, 2.8f, glm::vec4(0.2f, 0.85f, 0.95f, 1.0f));
    Text::render(renderer, "SHIELD", sx + 50.0f, y + 10.0f, 1.0f, glm::vec4(0.4f, 0.75f, 0.85f, 1.0f));

    float shPercent = static_cast<float>(player.getShield()) / 50.0f;
    renderer.drawRect(sx, y + 32.0f, 95.0f, 6.0f, glm::vec4(0.2f, 0.2f, 0.25f, 0.8f));
    renderer.drawRect(sx, y + 32.0f, 95.0f * shPercent, 6.0f, glm::vec4(0.15f, 0.75f, 0.95f, 1.0f));
}

void HUD::renderWeaponAmmo(Renderer2D& renderer, int screenWidth, int screenHeight, const Player& player)
{
    float x = static_cast<float>(screenWidth) - 270.0f;
    float y = static_cast<float>(screenHeight) - 80.0f;

    renderer.drawRect(x, y - 25.0f, 235.0f, 75.0f, glm::vec4(0.08f, 0.10f, 0.12f, 0.85f));
    renderer.drawRectOutline(x, y - 25.0f, 235.0f, 75.0f, 2.0f, glm::vec4(0.2f, 0.25f, 0.3f, 0.6f));

    const Weapon* weapon = player.getActiveWeapon();
    if (!weapon) return;

    std::string magStr = std::to_string(weapon->getAmmo());
    std::string resStr = " / " + std::to_string(weapon->getReserveAmmo());

    glm::vec4 ammoColor = (weapon->getAmmo() > 5) ? glm::vec4(1.0f, 1.0f, 1.0f, 1.0f) : glm::vec4(0.95f, 0.25f, 0.25f, 1.0f);
    Text::render(renderer, magStr, x + 18.0f, y - 2.0f, 2.8f, ammoColor);
    Text::render(renderer, resStr, x + 72.0f, y + 6.0f, 1.5f, glm::vec4(0.6f, 0.65f, 0.7f, 1.0f));

    if (weapon->isReloading())
    {
        Text::render(renderer, "RELOADING...", x + 18.0f, y + 30.0f, 1.1f, glm::vec4(0.95f, 0.85f, 0.2f, 1.0f));
    }
    else
    {
        Text::render(renderer, weapon->getDef().name, x + 18.0f, y + 30.0f, 1.3f, glm::vec4(0.0f, 0.85f, 0.85f, 1.0f));
    }

    float pillY = y - 55.0f;
    const char* slotNames[] = {"1:PHANTOM", "2:SPECTRE", "3:GHOST"};
    for (int i = 0; i < 3; ++i)
    {
        float px = x + i * 78.0f;
        bool active = (player.getActiveWeaponSlot() == i);
        glm::vec4 pillBg = active ? glm::vec4(0.0f, 0.75f, 0.75f, 0.8f) : glm::vec4(0.12f, 0.15f, 0.18f, 0.7f);
        renderer.drawRect(px, pillY, 74.0f, 22.0f, pillBg);
        renderer.drawRectOutline(px, pillY, 74.0f, 22.0f, 1.0f, glm::vec4(0.3f, 0.35f, 0.4f, 0.6f));
        Text::render(renderer, slotNames[i], px + 6.0f, pillY + 5.0f, 0.95f, active ? glm::vec4(0.05f, 0.05f, 0.1f, 1.0f) : glm::vec4(0.8f, 0.85f, 0.9f, 1.0f));
    }
}

void HUD::renderRadar(Renderer2D& renderer, const Player& player, const EnemyManager& enemyManager, const Map& map)
{
    float rx = 30.0f;
    float ry = 30.0f;
    float rSize = 150.0f;

    renderer.drawRect(rx, ry, rSize, rSize, glm::vec4(0.06f, 0.08f, 0.10f, 0.85f));
    renderer.drawRectOutline(rx, ry, rSize, rSize, 2.0f, glm::vec4(0.0f, 0.75f, 0.75f, 0.8f));

    float mapWorldW = Map::WIDTH * Map::TILE_SIZE;
    float mapWorldH = Map::HEIGHT * Map::TILE_SIZE;
    float scaleX = rSize / mapWorldW;
    float scaleZ = rSize / mapWorldH;

    for (int z = 0; z < Map::HEIGHT; z += 2)
    {
        for (int x = 0; x < Map::WIDTH; x += 2)
        {
            if (map.isSolid(x, z))
            {
                float mx = rx + (x * Map::TILE_SIZE) * scaleX;
                float mz = ry + (z * Map::TILE_SIZE) * scaleZ;
                renderer.drawRect(mx, mz, Map::TILE_SIZE * scaleX * 2.0f, Map::TILE_SIZE * scaleZ * 2.0f,
                                  glm::vec4(0.25f, 0.30f, 0.35f, 0.8f));
            }
        }
    }

    auto drawSiteDot = [&](const glm::vec3& pos, const std::string& label) {
        if (glm::length(pos) > 0.1f)
        {
            float sx = rx + pos.x * scaleX;
            float sz = ry + pos.z * scaleZ;
            renderer.drawCircle(sx, sz, 5.0f, glm::vec4(0.0f, 0.85f, 0.85f, 0.8f));
            Text::render(renderer, label, sx - 3.0f, sz - 4.0f, 0.9f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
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
        renderer.drawCircle(ex, ez, 4.0f, glm::vec4(0.95f, 0.2f, 0.2f, 0.95f));
    }

    glm::vec3 playerPos = player.getPosition();
    float px = rx + playerPos.x * scaleX;
    float pz = ry + playerPos.z * scaleZ;
    renderer.drawCircle(px, pz, 4.5f, glm::vec4(0.0f, 0.95f, 0.95f, 1.0f));

    glm::vec3 fwd = player.getCamera().getForward();
    renderer.drawLine(px, pz, px + fwd.x * 12.0f, pz + fwd.z * 12.0f, glm::vec4(0.0f, 1.0f, 1.0f, 1.0f), 2.0f);
}

void HUD::renderTopMatchBar(Renderer2D& renderer, int screenWidth, int kills, int targetKills, float /*timer*/,
                           const ScreenFX& screenFX, Difficulty difficulty)
{
    float cx = screenWidth * 0.5f;
    float barW = 340.0f;
    float barH = 40.0f;
    float barY = 20.0f;

    renderer.drawRect(cx - barW * 0.5f, barY, barW, barH, glm::vec4(0.08f, 0.10f, 0.12f, 0.85f));
    renderer.drawRectOutline(cx - barW * 0.5f, barY, barW, barH, 2.0f, glm::vec4(0.0f, 0.75f, 0.75f, 0.7f));

    // Kills counter
    std::string scoreText = "KILLS: " + std::to_string(kills) + " / " + std::to_string(targetKills);
    Text::render(renderer, scoreText, cx - barW * 0.5f + 16.0f, barY + 12.0f, 1.5f, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

    // Difficulty badge
    const char* diffNames[] = {"EASY", "MEDIUM", "HARD"};
    std::string diffBadge = diffNames[static_cast<int>(difficulty)];
    glm::vec4 diffColor = (difficulty == Difficulty::Easy) ? glm::vec4(0.2f, 0.95f, 0.45f, 1.0f) :
                          ((difficulty == Difficulty::Hard) ? glm::vec4(0.95f, 0.25f, 0.25f, 1.0f) :
                           glm::vec4(0.95f, 0.80f, 0.20f, 1.0f));

    Text::render(renderer, diffBadge, cx + barW * 0.5f - 85.0f, barY + 12.0f, 1.4f, diffColor);

    // Kill & Refill notification banner
    if (screenFX.hasKillNotification())
    {
        float alpha = screenFX.getKillNotificationAlpha();
        std::string killText = screenFX.getKillText();
        float kw = Text::getWidth(killText, 1.8f);
        float ky = barY + 55.0f;

        renderer.drawRect(cx - kw * 0.5f - 18.0f, ky - 6.0f, kw + 36.0f, 32.0f, glm::vec4(0.1f, 0.12f, 0.15f, alpha * 0.9f));
        renderer.drawRectOutline(cx - kw * 0.5f - 18.0f, ky - 6.0f, kw + 36.0f, 32.0f, 2.0f, glm::vec4(0.2f, 0.95f, 0.45f, alpha));
        Text::render(renderer, killText, cx - kw * 0.5f, ky + 4.0f, 1.8f, glm::vec4(0.2f, 0.95f, 0.45f, alpha));
    }
}

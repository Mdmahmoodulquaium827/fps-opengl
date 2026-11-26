#pragma once

#include "ui/Renderer2D.h"
#include <string>
#include <glm/glm.hpp>

class Text
{
public:
    static void init();
    static void render(Renderer2D& renderer, const std::string& text, float x, float y, float scale, const glm::vec4& color);
    static float getWidth(const std::string& text, float scale);
    static float getHeight(float scale);
};

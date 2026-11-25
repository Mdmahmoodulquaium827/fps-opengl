#pragma once

#include "world/Map.h"

class MapGen
{
public:
    static void generate(Map& map, MapId id);

private:
    static void generateBind(Map& map);
    static void generateHaven(Map& map);
    static void generateAscent(Map& map);
};

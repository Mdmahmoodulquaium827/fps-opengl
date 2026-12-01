#include "game/Game.h"
#include <iostream>

int main(int /*argc*/, char* /*argv*/[])
{
    Game game;

    if (!game.init())
    {
        std::cerr << "Failed to initialize game engine.\n";
        return -1;
    }

    game.run();

    return 0;
}

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

int WINAPI WinMain(HINSTANCE /*hInstance*/, HINSTANCE /*hPrevInstance*/, LPSTR /*lpCmdLine*/, int /*nCmdShow*/)
{
    return main(__argc, __argv);
}
#endif

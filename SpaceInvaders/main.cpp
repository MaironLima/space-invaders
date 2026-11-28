#include "Game.h"
#include "Exceptions.h"
#include <cstdlib>
#include <ctime>
#include <iostream>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

int main()
{
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    try
    {
#ifdef __EMSCRIPTEN__
        // No browser nao pode haver laco infinito: o browser chama um quadro por vez.
        // main retorna e o jogo continua vivo (por isso Game fica no heap e nunca e destruido).
        static Game *game = new Game();
        emscripten_set_main_loop([]
                                 {
            try
            {
                game->frame();
            }
            catch (const std::exception &e)
            {
                std::cerr << "[Erro inesperado] " << e.what() << "\n";
                emscripten_cancel_main_loop();
            } }, 0, false);
#else
        Game game;
        game.run();
#endif
    }
    catch (const AssetLoadException &e)
    {
        std::cerr << "[Erro] " << e.what()
                  << "\nVerifique se a pasta assets/ esta ao lado do executavel.\n";
        return 2;
    }
    catch (const GameException &e)
    {
        std::cerr << "[Erro] " << e.what() << "\n";
        return 3;
    }
    catch (const std::exception &e)
    {
        std::cerr << "[Erro inesperado] " << e.what() << "\n";
        return 1;
    }
    return 0;
}

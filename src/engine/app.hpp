#include <SDL2/SDL.h>

#include <memory>
#include <string>
#include <stdexcept>

#include <log/log.hpp>

#include "render/renderer.hpp"

class App
{
  public:

    App();
    int run(int argc, char* argv[]);

  private:

    bool running = true;

    SDL_Window* window = NULL;
    Render::Renderer renderer;

    int windowWidth = 640;
    int windowHeight = 480;

    bool init();
    void cleanup();
    void render();

//  event handling
    void onEvent(SDL_Event*);
    // window
    void onWindowEvent(SDL_WindowEvent*);
    void onWindowResize(int width, int height);
    //mouse
    void onMouseButtonDown(SDL_MouseButtonEvent*);
    void onMouseButtonUp(SDL_MouseButtonEvent*);
    void onMouseMotion(SDL_MouseMotionEvent*);
    // keyboard
    void onKeyDown(SDL_KeyboardEvent*);
    void onKeyUp(SDL_KeyboardEvent*);

};

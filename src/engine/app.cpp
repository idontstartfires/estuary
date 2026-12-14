#include "app.hpp"

App::App()
{}

bool App::init()
{

    Log::Console::init();

    if (SDL_Init(SDL_INIT_VIDEO) < 0)
    {
        LOG_error("Unable to Init SDL: {}", SDL_GetError());
        return false;
    }

    if (!SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1"))
    {
        LOG_error("Unable to Init hinting: {}", SDL_GetError());
        return false;
    }

    window = SDL_CreateWindow(
        "Estuary",
        SDL_WINDOWPOS_UNDEFINED,
        SDL_WINDOWPOS_UNDEFINED,
        windowWidth, windowHeight,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_VULKAN
    );
    if (window == NULL)
    {
        LOG_error("Unable to create window: {}", SDL_GetError());
        return false;
    }

    renderer.init(window);

    return true;
}

void App::cleanup()
{
    renderer.destroy();

    if (window) {
        SDL_DestroyWindow(window);
        window = NULL;
    }

    SDL_Quit();
}

void App::render()
{
    renderer.drawFrame();
}

int App::run(int argc, char* argv[])
{
    if (!init()) return 1;

    SDL_Event event;
    while (running) {
        while (SDL_PollEvent(&event) != 0) onEvent(&event);
        if (running) render();
        SDL_Delay(10);
    }

    cleanup();
    return 0;
}

void App::onEvent(SDL_Event* event)
{
    switch (event->type) {
        case SDL_QUIT:
            running = false;
            break;
        case SDL_WINDOWEVENT:
            onWindowEvent(&event->window); break;
        case SDL_MOUSEBUTTONDOWN:
            onMouseButtonDown(&event->button); break;
        case SDL_MOUSEBUTTONUP:
            onMouseButtonUp(&event->button);break;
        case SDL_MOUSEMOTION:
            onMouseMotion(&event->motion);break;
        case SDL_KEYDOWN:
            onKeyDown(&event->key); break;
        case SDL_KEYUP:
            onKeyUp(&event->key);break;
    }
}

void App::onWindowEvent(SDL_WindowEvent* event)
{
    switch (event->event) {
        case SDL_WINDOWEVENT_RESIZED:
        case SDL_WINDOWEVENT_SIZE_CHANGED:
            onWindowResize(event->data1, event->data2);
            break;
        case SDL_WINDOWEVENT_ENTER:
            // may be used to start rendering a custom cursor and hide system cursor
            break;
        case SDL_WINDOWEVENT_LEAVE:
            // may be used to stop rendering a custom cursor and reveal system cursor
            break;
        case SDL_WINDOWEVENT_FOCUS_GAINED:
            break;
        case SDL_WINDOWEVENT_FOCUS_LOST:
            break;
    }
}

void App::onMouseButtonDown(SDL_MouseButtonEvent* event)
{
    if (event->button == SDL_BUTTON_LEFT) {
    }
    if (event->button == SDL_BUTTON_RIGHT) {
    }
}

void App::onMouseButtonUp(SDL_MouseButtonEvent* event)
{}

void App::onMouseMotion(SDL_MouseMotionEvent* event)
{}

void App::onKeyUp(SDL_KeyboardEvent* event)
{}

void App::onKeyDown(SDL_KeyboardEvent* event)
{
    if (event->keysym.sym == SDLK_ESCAPE) {
        SDL_Event event;
        event.type = SDL_QUIT;
        SDL_PushEvent(&event);
    }
}

void App::onWindowResize(int width, int height)
{
    windowWidth = width;
    windowHeight = height;
    renderer.windowResized();
    LOG_info("window resized ({}, {})", width, height);
}

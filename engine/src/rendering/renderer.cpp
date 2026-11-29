#include <engine/core.hpp>
#include <iostream>
#include <cmath>
#include <SDL3/SDL.h>
#include "imgui.h"
#include "backends/imgui_impl_sdl3.h"
#include "backends/imgui_impl_opengl3.h"

#if defined(__APPLE__)
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

bool Renderer::init(int width, int height, const char* title)
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        std::cerr << "[SDL Error] Failed to initialize video: " << SDL_GetError() << std::endl;
        return false;
    }
    sdlInitialized = true;

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);

    SDL_Window* wnd = SDL_CreateWindow(title, width, height, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (!wnd)
    {
        std::cerr << "[SDL Error] Failed to create window: " << SDL_GetError() << std::endl;
        shutdown();
        return false;
    }

    window = static_cast<void*>(wnd);
    SDL_GLContext ctx = SDL_GL_CreateContext(wnd);
    if (!ctx)
    {
        std::cerr << "[SDL Error] Failed to create OpenGL context: " << SDL_GetError() << std::endl;
        shutdown();
        return false;
    }

    window = static_cast<void*>(wnd);
    gl_context = static_cast<void*>(ctx);
    if (!SDL_GL_MakeCurrent(wnd, ctx))
    {
        std::cerr << "[SDL Error] Failed to activate OpenGL context: " << SDL_GetError() << std::endl;
        shutdown();
        return false;
    }
    SDL_GL_SetSwapInterval(1); // VSync

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    imguiContextCreated = true;
    if (!ImGui_ImplSDL3_InitForOpenGL(wnd, ctx))
    {
        std::cerr << "[ImGui Error] SDL3 backend initialization failed.\n";
        shutdown();
        return false;
    }
    imguiSdlBackendInitialized = true;
    if (!ImGui_ImplOpenGL3_Init("#version 120"))
    {
        std::cerr << "[ImGui Error] OpenGL backend initialization failed.\n";
        shutdown();
        return false;
    }
    imguiOpenGLBackendInitialized = true;

    last_counter = SDL_GetPerformanceCounter();

    return true;
}

bool Renderer::isRunning()
{
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        ImGui_ImplSDL3_ProcessEvent(&event);
        if (event.type == SDL_EVENT_QUIT ||
           (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
            event.window.windowID == SDL_GetWindowID((SDL_Window*)window)))
        {
            app_running = false;
        }
    }

    uint64_t current_counter = SDL_GetPerformanceCounter();
    uint64_t frequency = SDL_GetPerformanceFrequency();
    delta_time = static_cast<float>(current_counter - last_counter) / static_cast<float>(frequency);
    last_counter = current_counter;

    return app_running;
}

void Renderer::beginFrame(Camera& camera)
{
    glViewport(0, 0, (int)camera.width, (int)camera.height);
    glClearColor(0.1f, 0.12f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, camera.width, camera.height, 0.0, -1.0, 1.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
}

void Renderer::drawAnimation(const Animation& anim, int currentFrame, float worldX, float worldY, float scale, const Camera& camera, bool flipX)
{
    if (anim.textureId == 0) return;

    float screenX = (worldX - camera.position.x) * camera.zoom + (camera.width * 0.5f);
    float screenY = (worldY - camera.position.y) * camera.zoom + (camera.height * 0.5f);

    // Frame aspect calculation:
    // With 6 columns, height = 113, aspect is ~0.71 : 1
    float baseH = 140.0f * scale * camera.zoom;
    float baseW = baseH * (80.0f / 113.0f); // Preserves natural kingwalk proportions

    float left   = screenX - (baseW * 0.5f);
    float right  = screenX + (baseW * 0.5f);
    float bottom = screenY;
    float top    = screenY - baseH;

    // Viewport frustum culling
    if (right < 0 || left > camera.width || bottom < 0 || top > camera.height)
        return;

    int cols = (anim.sheetColumns > 0) ? anim.sheetColumns : 1;
    int rows = (anim.sheetRows > 0) ? anim.sheetRows : 1;

    int column = currentFrame % cols;
    int row = currentFrame / cols;

    float uvWidth  = 1.0f / static_cast<float>(cols);
    float uvHeight = 1.0f / static_cast<float>(rows);

    float uMin = column * uvWidth;
    float uMax = (column + 1) * uvWidth;
    float vMin = row * uvHeight;
    float vMax = (row + 1) * uvHeight;

    // Flip UV coordinates horizontally when facing left
    if (flipX)
    {
        float temp = uMin;
        uMin = uMax;
        uMax = temp;
    }

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, anim.textureId);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    glBegin(GL_QUADS);
        glTexCoord2f(uMin, vMin); glVertex2f(left,  top);
        glTexCoord2f(uMax, vMin); glVertex2f(right, top);
        glTexCoord2f(uMax, vMax); glVertex2f(right, bottom);
        glTexCoord2f(uMin, vMax); glVertex2f(left,  bottom);
    glEnd();

    glDisable(GL_TEXTURE_2D);
}

void Renderer::renderPlayer(const MainPlayer& player, const Camera& camera)
{
    if (player.animator.currentAnim.textureId != 0)
    {
        drawAnimation(player.animator.currentAnim, player.animator.currentFrame, player.position.x, player.position.y, player.scale, camera, player.flipX);
    }
    else
    {
        drawSprite(player.curranim.textureId, player.position.x, player.position.y, player.scale, camera);
    }
}

void Renderer::drawSprite(unsigned int textureID, float worldX, float worldY, float scale, const Camera& camera)
{
    float screenX = (worldX - camera.position.x) * camera.zoom + (camera.width * 0.5f);
    float screenY = (worldY - camera.position.y) * camera.zoom + (camera.height * 0.5f);

    float baseW = 120.0f * scale * camera.zoom;
    float baseH = 160.0f * scale * camera.zoom;

    float left   = screenX - (baseW * 0.5f);
    float right  = screenX + (baseW * 0.5f);
    float bottom = screenY;
    float top    = screenY - baseH;

    if (right < 0 || left > camera.width || bottom < 0 || top > camera.height)
        return;

    if (textureID != 0)
    {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

        glBegin(GL_QUADS);
            glTexCoord2f(0.0f, 0.0f); glVertex2f(left,  top);
            glTexCoord2f(1.0f, 0.0f); glVertex2f(right, top);
            glTexCoord2f(1.0f, 1.0f); glVertex2f(right, bottom);
            glTexCoord2f(0.0f, 1.0f); glVertex2f(left,  bottom);
        glEnd();

        glDisable(GL_TEXTURE_2D);
    }
    else
    {
        glColor4f(0.3f, 0.18f, 0.08f, 1.0f);
        glBegin(GL_QUADS);
            glVertex2f(screenX - 8.0f * scale, bottom);
            glVertex2f(screenX + 8.0f * scale, bottom);
            glVertex2f(screenX + 8.0f * scale, bottom - baseH * 0.5f);
            glVertex2f(screenX - 8.0f * scale, bottom - baseH * 0.5f);
        glEnd();

        glColor4f(0.18f, 0.55f, 0.22f, 1.0f);
        glBegin(GL_TRIANGLES);
            glVertex2f(screenX, top);
            glVertex2f(left, bottom - baseH * 0.3f);
            glVertex2f(right, bottom - baseH * 0.3f);
        glEnd();
    }
}

void Renderer::renderWorld(const WorldStaticAssets& assets, const Camera& camera)
{
    for (std::size_t i = 0; i < assets.count; ++i)
    {
        drawSprite(assets.textureID[i], assets.position[i].x, assets.position[i].y, assets.scale[i], camera);
    }
}

void Renderer::renderScene(const WorldStaticAssets& assets, const MainPlayer& player, const Camera& camera)
{
    renderWorld(assets, camera);
    renderPlayer(player, camera);
}

void Renderer::drawLoginWindow(UIManager& ui)
{
    ImGui::SetNextWindowPos(ImVec2(300, 200), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(300, 200), ImGuiCond_FirstUseEver);

    ImGui::Begin("Login", nullptr, ImGuiWindowFlags_NoResize);

    ImGui::InputText("Username", ui.username, sizeof(ui.username));
    ImGui::InputText("Password", ui.password, sizeof(ui.password), ImGuiInputTextFlags_Password);

    if (ImGui::Button("Connect"))
    {
        ui.connectPressed = true;
    }

    ImGui::End();
}

void Renderer::drawHUD(const MainPlayer& player, const Camera& camera, const WorldStaticAssets& assets)
{
    ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.5f);

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration |
                             ImGuiWindowFlags_AlwaysAutoResize |
                             ImGuiWindowFlags_NoSavedSettings |
                             ImGuiWindowFlags_NoFocusOnAppearing |
                             ImGuiWindowFlags_NoNav |
                             ImGuiWindowFlags_NoMove;

    if (ImGui::Begin("Player Position HUD", nullptr, flags))
    {
        ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.4f, 1.0f), "PLAYER POSITION");
        ImGui::Separator();
        ImGui::Text("X: %.2f", player.position.x);
        ImGui::Text("Y: %.2f", player.position.y);

        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "CAMERA");
        ImGui::Separator();
        ImGui::Text("Cam X: %.2f", camera.position.x);
        ImGui::Text("Cam Y: %.2f", camera.position.y);

        ImGui::Spacing();
        ImGui::Text("World Static Assets: %zu", assets.count);
    }
    ImGui::End();
}

void Renderer::endFrame()
{
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    SDL_GL_SwapWindow((SDL_Window*)window);
}

void Renderer::shutdown()
{
    if (imguiOpenGLBackendInitialized)
    {
        ImGui_ImplOpenGL3_Shutdown();
        imguiOpenGLBackendInitialized = false;
    }
    if (imguiSdlBackendInitialized)
    {
        ImGui_ImplSDL3_Shutdown();
        imguiSdlBackendInitialized = false;
    }
    if (imguiContextCreated)
    {
        ImGui::DestroyContext();
        imguiContextCreated = false;
    }
    if (gl_context)
    {
        SDL_GL_DestroyContext(static_cast<SDL_GLContext>(gl_context));
        gl_context = nullptr;
    }
    if (window)
    {
        SDL_DestroyWindow(static_cast<SDL_Window*>(window));
        window = nullptr;
    }
    if (sdlInitialized)
    {
        SDL_Quit();
        sdlInitialized = false;
    }
}

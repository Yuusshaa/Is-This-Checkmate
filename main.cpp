#include "raylib.h"
#include "gui.h"
#include "theme.h"
#include <cstring>
#include <algorithm>

int main(int argc, char** argv) {
    bool smoke = argc > 1 && std::strcmp(argv[1],"--smoke") == 0;
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1000,720,"Is This Checkmate?");
    if (!IsWindowReady()) return 1;
    SetTargetFPS(60);
    SetWindowMinSize(700,504);
    setupGui();
    // Draw at the design size and map clicks back through the same scale.
    RenderTexture2D canvas = LoadRenderTexture(1000,720);
    SetTextureFilter(canvas.texture,TEXTURE_FILTER_BILINEAR);
    int frames = 0;
    while (!WindowShouldClose() && !quitRequested()) {
        if (IsKeyPressed(KEY_F11) || takeFullscreenRequest()) ToggleBorderlessWindowed();
        float scale = std::min(GetScreenWidth()/1000.0f,GetScreenHeight()/720.0f);
        int left = (GetScreenWidth()-1000*scale)/2;
        int top = (GetScreenHeight()-720*scale)/2;
        SetMouseOffset(-left,-top);
        SetMouseScale(1/scale,1/scale);
        BeginTextureMode(canvas);
        frame();
        EndTextureMode();
        BeginDrawing();
        // Extend the page background to the window edges without stretching squares.
        ClearBackground(background);
        Rectangle area = {float(left),float(top),1000*scale,720*scale};
        DrawTexturePro(canvas.texture,{0,0,1000,-720},area,{0,0},0,WHITE);
        EndDrawing();
        if (smoke && ++frames == 30) break;
    }
    UnloadRenderTexture(canvas);
    closeGui();
    CloseWindow();
    return 0;
}

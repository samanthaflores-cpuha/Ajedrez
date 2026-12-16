#include "raylib.h"
#include <filesystem>
#include <string>

void guardarPiezaPNG(const std::string& ruta, int tipo, bool blanca) {
    const int S = 128;
    RenderTexture2D rt = LoadRenderTexture(S, S);

    BeginTextureMode(rt);
    ClearBackground(BLANK);

    Color cuerpo = blanca ? Color{250, 247, 240, 255} : Color{52, 56, 66, 255};
    Color sombra = blanca ? Color{214, 206, 190, 255} : Color{32, 35, 42, 255};
    Color borde  = blanca ? Color{35, 35, 40, 255}    : Color{230, 234, 242, 255};
    Color acento = blanca ? Color{150, 118, 68, 255}  : Color{218, 178, 52, 255};

    float cx = 64.0f;
    float baseY = 108.0f;

    DrawEllipse((int)cx, (int)(baseY + 4), 38, 9, Fade(BLACK, 0.28f));

    Rectangle base1 = { cx - 34, baseY - 10, 68, 10 };
    DrawRectangleRec(base1, sombra);
    DrawRectangleLinesEx(base1, 3.0f, borde);

    if (tipo == 1) {
        DrawRectangle((int)(cx - 18), (int)(baseY - 30), 36, 20, cuerpo);
        DrawRectangleLines((int)(cx - 18), (int)(baseY - 30), 36, 20, borde);
        DrawCircleV({cx, baseY - 46}, 18.0f, cuerpo);
        DrawCircleLines((int)cx, (int)(baseY - 46), 18.0f, borde);
    } else if (tipo == 2) {
        Vector2 p0 = { cx - 24, baseY - 10 };
        Vector2 p1 = { cx - 22, baseY - 46 };
        Vector2 p2 = { cx - 4,  baseY - 68 };
        Vector2 p3 = { cx + 22, baseY - 56 };
        Vector2 p4 = { cx + 26, baseY - 40 };
        Vector2 p5 = { cx + 10, baseY - 34 };
        Vector2 p6 = { cx + 20, baseY - 10 };

        DrawTriangle(p0, p6, p2, cuerpo);
        DrawTriangle(p0, p2, p1, cuerpo);
        DrawTriangle(p1, p2, p3, cuerpo);
        DrawTriangle(p2, p6, p3, cuerpo);
        DrawTriangle(p3, p6, p4, cuerpo);
        DrawTriangle(p4, p6, p5, cuerpo);

        DrawLineEx(p0, p1, 3.0f, borde);
        DrawLineEx(p1, p2, 3.0f, borde);
        DrawLineEx(p2, p3, 3.0f, borde);
        DrawLineEx(p3, p4, 3.0f, borde);
        DrawLineEx(p4, p5, 3.0f, borde);
        DrawLineEx(p5, p6, 3.0f, borde);
        DrawCircleV({cx + 6, baseY - 50}, 4.0f, borde);
    } else if (tipo == 3) {
        Vector2 izq = { cx - 22, baseY - 26 };
        Vector2 der = { cx + 22, baseY - 26 };
        Vector2 top = { cx,      baseY - 74 };
        DrawTriangle(izq, der, top, cuerpo);
        DrawRectangle((int)(cx - 22), (int)(baseY - 26), 44, 16, cuerpo);
        DrawRectangleLines((int)(cx - 22), (int)(baseY - 26), 44, 16, borde);
        DrawLineEx(izq, top, 3.0f, borde);
        DrawLineEx(top, der, 3.0f, borde);
        DrawCircleV({cx, baseY - 78}, 6.0f, acento);
        DrawLineEx({cx - 9, baseY - 46}, {cx + 9, baseY - 34}, 3.5f, acento);
    } else if (tipo == 4) {
        DrawRectangle((int)(cx - 22), (int)(baseY - 54), 44, 44, cuerpo);
        DrawRectangleLines((int)(cx - 22), (int)(baseY - 54), 44, 44, borde);
        DrawRectangle((int)(cx - 28), (int)(baseY - 64), 56, 10, sombra);
        DrawRectangleLines((int)(cx - 28), (int)(baseY - 64), 56, 10, borde);
        DrawRectangle((int)(cx - 28), (int)(baseY - 74), 13, 10, cuerpo);
        DrawRectangle((int)(cx - 6.5f), (int)(baseY - 74), 13, 10, cuerpo);
        DrawRectangle((int)(cx + 15), (int)(baseY - 74), 13, 10, cuerpo);
    } else if (tipo == 5) {
        Vector2 bL = { cx - 24, baseY - 10 };
        Vector2 bR = { cx + 24, baseY - 10 };
        Vector2 tL = { cx - 30, baseY - 54 };
        Vector2 tR = { cx + 30, baseY - 54 };
        DrawTriangle(bL, bR, tR, cuerpo);
        DrawTriangle(bL, tR, tL, cuerpo);

        DrawTriangle(tL, {cx - 14, baseY - 54}, {cx - 30, baseY - 70}, cuerpo);
        DrawTriangle({cx - 7, baseY - 54}, {cx + 7, baseY - 54}, {cx, baseY - 78}, cuerpo);
        DrawTriangle({cx + 14, baseY - 54}, tR, {cx + 30, baseY - 70}, cuerpo);

        DrawLineEx(bL, tL, 3.0f, borde);
        DrawLineEx(bR, tR, 3.0f, borde);
        DrawCircleV({cx, baseY - 82}, 6.5f, acento);
    } else if (tipo == 6) {
        DrawRectangle((int)(cx - 22), (int)(baseY - 54), 44, 44, cuerpo);
        DrawRectangleLines((int)(cx - 22), (int)(baseY - 54), 44, 44, borde);
        DrawRectangle((int)(cx - 28), (int)(baseY - 64), 56, 10, sombra);
        DrawRectangleLines((int)(cx - 28), (int)(baseY - 64), 56, 10, borde);
        DrawRectangle((int)(cx - 4.5f), (int)(baseY - 86), 9, 22, acento);
        DrawRectangle((int)(cx - 13), (int)(baseY - 79), 26, 8, acento);
    }

    EndTextureMode();

    Image img = LoadImageFromTexture(rt.texture);
    ImageFlipVertical(&img);
    ExportImage(img, ruta.c_str());
    UnloadImage(img);
    UnloadRenderTexture(rt);
}

int main() {
    InitWindow(128, 128, "Generador PNG");
    std::filesystem::create_directories("piezas");

    const char* codW[7] = {"", "wp", "wn", "wb", "wr", "wq", "wk"};
    const char* codB[7] = {"", "bp", "bn", "bb", "br", "bq", "bk"};

    for (int t = 1; t <= 6; t++) {
        guardarPiezaPNG(std::string("piezas/") + codW[t] + ".png", t, true);
        guardarPiezaPNG(std::string("piezas/") + codB[t] + ".png", t, false);
    }

    CloseWindow();
    return 0;
}

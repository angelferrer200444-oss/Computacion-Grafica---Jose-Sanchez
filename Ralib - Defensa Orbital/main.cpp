#include "raylib.h"
#include "objetos.h"

int main() {
    InitWindow(ANCHO, ALTO, "Defensa Orbital");
    SetTargetFPS(60);

    Image colorBuffer = GenImageColor(ANCHO, ALTO, BLACK);
    Texture2D textura = LoadTextureFromImage(colorBuffer);

    Nebulosas nebulosa;
    EstacionCentral estacion;
    EscudoOrbital escudo;
    Asteroides asteroide;
    Personaje personaje(30.0f, GREEN);

    while (!WindowShouldClose()) {
        personaje.Actualizar();

        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexture(textura, 0, 0, WHITE);
        personaje.Dibujar();
        EndDrawing();
    }

    UnloadTexture(textura);
    UnloadImage(colorBuffer);
    CloseWindow();

    return 0;
}
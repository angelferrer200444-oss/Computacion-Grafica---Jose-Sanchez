#include "raylib.h"
#include "objetos.h"
#include "colisiones.h"

int main() {
    InitWindow(ANCHO, ALTO, "Defensa Orbital");
    SetTargetFPS(60);

    Image canvas = GenImageColor(ANCHO, ALTO, BLACK);
    Texture2D textura = LoadTextureFromImage(canvas);

    Nebulosas nebulosa;
    EstacionCentral estacion;
    EscudoOrbital escudo;
    Asteroides asteroide;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        nebulosa.Actualizar(dt);
        asteroide.Actualizar(dt);
        escudo.Actualizar();
        SistemaColisiones::Actualizar(escudo, estacion, asteroide);

        ImageClearBackground(&canvas, BLACK);
        UpdateTexture(textura, canvas.data);

        BeginDrawing();
        DrawTexture(textura, 0, 0, WHITE);
        nebulosa.Dibujar();                     
        asteroide.DibujarPorProfundidad(0.0f, 9.0f); 
        estacion.Dibujar();                     
        asteroide.DibujarPorProfundidad(10.0f, 19.0f);
        escudo.Dibujar();                        
        EndDrawing();
    }

    UnloadTexture(textura);
    UnloadImage(canvas);
    CloseWindow();

    return 0;
}
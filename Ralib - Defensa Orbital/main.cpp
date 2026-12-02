#include "raylib.h"
#include "objetos.h"
#include "colisiones.h"

int main() {
    InitWindow(ANCHO, ALTO, "Defensa Orbital");
    SetTargetFPS(60);

    Image canvas = GenImageColor(ANCHO, ALTO, BLACK);
    Texture2D textura = LoadTextureFromImage(canvas);
    Rasterizador rasterizador(ANCHO, ALTO);

    Nebulosas nebulosa;
    EstacionCentral estacion;
    EscudoOrbital escudo;
    Asteroides asteroide;

    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_O)) {
            rasterizador.CiclarModoOrdenamiento();
        }

        float dt = GetFrameTime();
        nebulosa.Actualizar(dt);
        asteroide.Actualizar(dt);
        escudo.Actualizar();
        SistemaColisiones::Actualizar(escudo, estacion, asteroide);

        ImageClearBackground(&canvas, BLACK);
        rasterizador.IniciarFrame();
        nebulosa.AgregarPoligonos(rasterizador);
        asteroide.AgregarPoligonos(rasterizador);
        estacion.AgregarPoligonos(rasterizador);
        escudo.AgregarPoligonos(rasterizador);
        rasterizador.Procesar(canvas);
        UpdateTexture(textura, canvas.data);

        int pixelesEvaluados = rasterizador.GetPixelesEvaluados();
        float ahorroEscritura = pixelesEvaluados > 0
            ? (1.0f - static_cast<float>(rasterizador.GetPixelesEscritos()) /
                       pixelesEvaluados) * 100.0f
            : 0.0f;

        BeginDrawing();
        DrawTexture(textura, 0, 0, WHITE);
        DrawText(TextFormat("Asteroides destruidos por el escudo: %d",
                            asteroide.GetDestruidosPorEscudo()),
                 10, 10, 20, WHITE);
        DrawText(TextFormat("Colisiones con la estacion central: %d",
                            asteroide.GetColisionesEstacion()),
                 10, 34, 20, WHITE);
        DrawText(TextFormat("Pixeles evaluados: %d",
                            rasterizador.GetPixelesEvaluados()),
                 10, 58, 20, WHITE);
        DrawText(TextFormat("Pixeles escritos: %d",
                            rasterizador.GetPixelesEscritos()),
                 10, 82, 20, WHITE);
        DrawText(TextFormat("Orden: %s ", rasterizador.GetNombreModoOrdenamiento()),
                 10, 106, 20, WHITE);
        DrawText(TextFormat("Ahorro de escritura: %.1f%%", ahorroEscritura),
                 10, 130, 20, WHITE);
        EndDrawing();
    }

    UnloadTexture(textura);
    UnloadImage(canvas);
    CloseWindow();

    return 0;
}
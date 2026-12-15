#include "raylib.h"
#include "colisiones.h"
// #include "depurador_colisiones.h" // Descomentar para activar la depuracion de hitboxes.

int main() {
    InitWindow(ANCHO, ALTO, "STAR WARS - DEFENSA ORBITAL 2");
    SetTargetFPS(60);

    Font fuenteDerrota = LoadFontEx("sprites/tipografia/Starjedi.ttf", 64, nullptr, 0);
    if (fuenteDerrota.texture.id == 0) {
        fuenteDerrota = LoadFontEx(TextFormat("%ssprites/tipografia/Starjedi.ttf", GetApplicationDirectory()), 64, nullptr, 0);
    }
    bool fuenteDerrotaCargada = fuenteDerrota.texture.id != 0;
    if (!fuenteDerrotaCargada) {
        TraceLog(LOG_ERROR, "No se pudo cargar sprites/tipografia/Starjedi.ttf");
        fuenteDerrota = GetFontDefault();
    }

    Image canvas = GenImageColor(ANCHO, ALTO, BLACK);
    Texture2D textura = LoadTextureFromImage(canvas);
    Rasterizador rasterizador(ANCHO, ALTO);

    while (!WindowShouldClose()) {
        FondoEndor fondo;
        Nebulosas nebulosa;
        EstacionCentral estacion;
        BarraDeVida barraDeVida;
        EscudoOrbital escudo;
        Proyectiles proyectiles;
        Asteroides asteroide;
        Vader vader;
        bool faseVader = false;
        bool reiniciarPartida = false;
        // bool mostrarCajasColision = true; // Descomentar para activar la depuracion de hitboxes.

        while (!WindowShouldClose() && !reiniciarPartida) {
            int metaDestrucciones = asteroide.GetMetaDestrucciones();
            bool victoriaInicial =
                asteroide.GetDestruidosPorEscudo() +
                asteroide.GetDestruidosPorProyectil() >= metaDestrucciones;
            bool derrota = barraDeVida.EstaDerrotado() &&
                (!victoriaInicial || faseVader);

            if ((victoriaInicial || derrota) && IsKeyPressed(KEY_R)) {
                reiniciarPartida = true;
                continue;
            }
            if (victoriaInicial && !faseVader && IsKeyPressed(KEY_V)) {
                faseVader = true;
            }
            // if (IsKeyPressed(KEY_F3)) {
            //     mostrarCajasColision = !mostrarCajasColision;
            // }

            bool victoriaVader = faseVader && vader.EstaDerrotado();
            bool partidaTerminada = derrota || victoriaVader;

            if (!partidaTerminada && (!victoriaInicial || faseVader)) {
                if (IsKeyPressed(KEY_O)) {
                    rasterizador.CiclarModoOrdenamiento();
                }

                float dt = GetFrameTime();
                nebulosa.Actualizar(dt);
                asteroide.Actualizar(dt);
                escudo.Actualizar(dt);
                proyectiles.Actualizar(dt);
                if (faseVader) {
                    vader.Actualizar(dt);
                }
                if (IsKeyPressed(KEY_SPACE)) {
                    proyectiles.Disparar(escudo);
                }
                SistemaColisiones::Actualizar(escudo, estacion, proyectiles, asteroide, barraDeVida, vader, faseVader);
            }

            victoriaInicial =
                asteroide.GetDestruidosPorEscudo() +
                asteroide.GetDestruidosPorProyectil() >= metaDestrucciones;
            derrota = barraDeVida.EstaDerrotado() &&
                (!victoriaInicial || faseVader);
            victoriaVader = faseVader && vader.EstaDerrotado();
            bool mostrarVictoria = victoriaVader ||
                (victoriaInicial && !faseVader);
            partidaTerminada = derrota || victoriaVader;

            ImageClearBackground(&canvas, BLACK);
            rasterizador.IniciarFrame();
            fondo.AgregarPoligonos(rasterizador);
            nebulosa.AgregarPoligonos(rasterizador);
            asteroide.AgregarPoligonos(rasterizador);
            if (faseVader) {
                vader.AgregarPoligonos(rasterizador);
            }
            estacion.AgregarPoligonos(rasterizador);
            escudo.AgregarPoligonos(rasterizador);
            proyectiles.AgregarPoligonos(rasterizador);
            barraDeVida.AgregarPoligonos(rasterizador);
            rasterizador.Procesar(canvas);
            UpdateTexture(textura, canvas.data);

            int pixelesEvaluados = rasterizador.GetPixelesEvaluados();
            float ahorroEscritura = pixelesEvaluados > 0
                ? (1.0f - static_cast<float>(rasterizador.GetPixelesEscritos()) / pixelesEvaluados) * 100.0f
                : 0.0f;
            int destruidosPorSpeeder = asteroide.GetDestruidosPorEscudo();
            int destruidosPorProyectil = asteroide.GetDestruidosPorProyectil();
            int objetivoRestanteSpeeder = metaDestrucciones - destruidosPorProyectil;
            int objetivoRestanteProyectiles = metaDestrucciones - destruidosPorSpeeder;
            if (objetivoRestanteSpeeder < 0) objetivoRestanteSpeeder = 0;
            if (objetivoRestanteProyectiles < 0) objetivoRestanteProyectiles = 0;

            BeginDrawing();
            DrawTexture(textura, 0, 0, WHITE);
            // if (mostrarCajasColision) {
            //     DepuradorColisiones::Dibujar(escudo, estacion, proyectiles, asteroide, vader, faseVader);
            // }
            DrawText(TextFormat("Droides destruidos por el speeder: %d/%d", destruidosPorSpeeder, objetivoRestanteSpeeder), 10, 10, 20, GOLD);
            DrawText(TextFormat("Droides destruidos por proyectiles: %d/%d", destruidosPorProyectil, objetivoRestanteProyectiles), 10, 34, 20, SKYBLUE);
            DrawText(TextFormat("Impactos en la estacion: %d/3", barraDeVida.GetImpactos()), 10, 58, 20, ORANGE);
            if (faseVader) {
                DrawText(TextFormat("Impactos contra Vader: %d/15", vader.GetImpactos()), 10, 82, 20, RED);
            }
            DrawText(TextFormat("Pixeles evaluados: %d", rasterizador.GetPixelesEvaluados()), 10, 106, 20, SKYBLUE);
            DrawText(TextFormat("Pixeles escritos: %d", rasterizador.GetPixelesEscritos()), 10, 130, 20, LIME);
            DrawText(TextFormat("Orden: %s ", rasterizador.GetNombreModoOrdenamiento()), 10, 154, 20, rasterizador.GetColorModoOrdenamiento());
            DrawText(TextFormat("Ahorro de escritura: %.1f%%", ahorroEscritura), 10, 178, 20, PINK);
            // DrawText(TextFormat("Hitboxes: %s (F3)", mostrarCajasColision ? "ON" : "OFF"), 10, 202, 18, WHITE);
            if (partidaTerminada || (victoriaInicial && !faseVader)) {
                DrawRectangle(0, 0, ANCHO, ALTO, Fade(BLACK, 0.7f));
                const char *mensaje = mostrarVictoria ? "victoria" : "DERRoTA";
                const char *simbolo = mostrarVictoria ? "$" : "#";
                if (fuenteDerrotaCargada) {
                    float tamanoTitulo = 96.0f;
                    float tamanoSimbolo = 128.0f;
                    Vector2 medidaTitulo = MeasureTextEx(fuenteDerrota, mensaje, tamanoTitulo, 2.0f);
                    Vector2 medidaSimbolo = MeasureTextEx(fuenteDerrota, simbolo, tamanoSimbolo, 2.0f);
                    float anchoMaximo = ANCHO - 80.0f;

                    if (medidaTitulo.x > anchoMaximo) {
                        tamanoTitulo *= anchoMaximo / medidaTitulo.x;
                        medidaTitulo = MeasureTextEx(
                            fuenteDerrota, mensaje, tamanoTitulo, 2.0f);
                    }
                    if (medidaSimbolo.x > anchoMaximo) {
                        tamanoSimbolo *= anchoMaximo / medidaSimbolo.x;
                        medidaSimbolo = MeasureTextEx(fuenteDerrota, simbolo, tamanoSimbolo, 2.0f);
                    }

                    float espacio = 12.0f;
                    float altoTotal = medidaTitulo.y + espacio + medidaSimbolo.y;
                    float inicioY = (ALTO - altoTotal) * 0.5f;

                    DrawTextEx(fuenteDerrota, mensaje, { (ANCHO - medidaTitulo.x) * 0.5f, inicioY },tamanoTitulo, 2.0f, YELLOW);
                    DrawTextEx(fuenteDerrota, simbolo, { (ANCHO - medidaSimbolo.x) * 0.5f, inicioY + medidaTitulo.y + espacio }, tamanoSimbolo, 2.0f, YELLOW);
                
                } else {
                    int tamanoTitulo = 96;
                    int tamanoSimbolo = 128;
                    int anchoTitulo = MeasureText(mensaje, tamanoTitulo);
                    int anchoSimbolo = MeasureText(simbolo, tamanoSimbolo);
                    int espacio = 12;
                    int altoTotal = tamanoTitulo + espacio + tamanoSimbolo;
                    int inicioY = (ALTO - altoTotal) / 2;
                    DrawText(mensaje, (ANCHO - anchoTitulo) / 2, inicioY, tamanoTitulo, YELLOW);
                    DrawText(simbolo, (ANCHO - anchoSimbolo) / 2, inicioY + tamanoTitulo + espacio, tamanoSimbolo, YELLOW);
                }
                const char *mensajeReintentar =
                    victoriaInicial && !faseVader
                    ? "R: reintentar    V: combatir con Darth Vader"
                    : "Presiona R para volver a intentar";
                int tamanoReintentar = 20;
                int anchoReintentar = MeasureText(mensajeReintentar, tamanoReintentar);
                DrawText(mensajeReintentar, (ANCHO - anchoReintentar) / 2, ALTO - 42, tamanoReintentar, RAYWHITE);
            }
            EndDrawing();
        }
    }

    if (fuenteDerrotaCargada) {
        UnloadFont(fuenteDerrota);
    }
    UnloadTexture(textura);
    UnloadImage(canvas);
    CloseWindow();

    return 0;
}
#include <iostream>
#include <string>
#include "raylib.h"
using namespace std;

const int ANCHO = 800;
const int ALTO = 450;

// ==========================================
// CLASE: PERSONAJE
// ==========================================

class Personaje {
public:
};

// ==========================================
// CLASE: NEBULOSAS
// ==========================================

class Nebulosas {
public:
};

// ==========================================
// CLASE: ESTACION CENTRAL
// ==========================================

class EstacionCentral {
public:
};

// ==========================================
// CLASE: ESCUDO ORBITAL
// ==========================================

class EscudoOrbital {
public:
};

// ==========================================
// CLASE: ASTEROIDES
// ==========================================

class Asteroides {
public:
};

// ==========================================
// FUNCION PRINCIPAL
// ==========================================

int main() {
    InitWindow(ANCHO, ALTO, "Defensa Orbital");
    SetTargetFPS(60);

    Image colorBuffer = GenImageColor(ANCHO, ALTO, BLACK);
    Texture2D textura = LoadTextureFromImage(colorBuffer);

    Nebulosas nebulosa;
    EstacionCentral estacion;
    EscudoOrbital escudo;
    Asteroides asteroide;
    Personaje piloto;

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexture(textura, 0, 0, WHITE);
        EndDrawing();
    }

    UnloadTexture(textura);
    UnloadImage(colorBuffer);
    CloseWindow();

    return 0;
}
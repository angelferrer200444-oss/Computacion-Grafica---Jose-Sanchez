#pragma once

#include "raylib.h"

const int ANCHO = 800;
const int ALTO = 450;

class Personaje {
private:
    Vector2 posicion;
    float radio;
    Color color;
    Texture2D textura;

public:
    Personaje(float r = 10.0f, Color col = GREEN) {
        posicion = { ANCHO / 2.0f, ALTO / 2.0f };
        radio = r;
        color = col;

        const int escalaTextura = 4;
        const int radioTextura = static_cast<int>(radio * escalaTextura);
        int tamano = radioTextura * 2 + 3;
        Image img = GenImageColor(tamano, tamano, BLANK);
        Vector2 centroLocal = { tamano / 2.0f, tamano / 2.0f };
        ImageDrawCircleV(&img, centroLocal, static_cast<float>(radioTextura), color);

        textura = LoadTextureFromImage(img);
        SetTextureFilter(textura, TEXTURE_FILTER_BILINEAR);
        UnloadImage(img);
    }

    ~Personaje() {
        if (textura.id > 0) {
            UnloadTexture(textura);
        }
    }

    void Actualizar() {
        Vector2 mouse = GetMousePosition();
        bool dentroVentana = mouse.x >= 0 && mouse.x <= ANCHO && mouse.y >= 0 && mouse.y <= ALTO;

        if (dentroVentana && (GetMouseDelta().x != 0 || GetMouseDelta().y != 0)) {
            posicion = mouse;
        }
    }

    void Dibujar() const {
        Vector2 esquinaSupIzq = { posicion.x - radio, posicion.y - radio };
        Rectangle destino = { esquinaSupIzq.x, esquinaSupIzq.y, radio * 2.0f, radio * 2.0f };
        Rectangle origen = { 0.0f, 0.0f, static_cast<float>(textura.width), static_cast<float>(textura.height) };
        DrawTexturePro(textura, origen, destino, { 0.0f, 0.0f }, 0.0f, WHITE);
    }
};

class Nebulosas {
public:
};

class EstacionCentral {
public:
};

class EscudoOrbital {
public:
};

class Asteroides {
public:
};

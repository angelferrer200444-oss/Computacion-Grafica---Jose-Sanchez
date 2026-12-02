#pragma once

#include "raylib.h"
#include "algoritmo.h"
#include <cmath>

const int ANCHO = 800;
const int ALTO = 450;

class EscudoOrbital {
private:
    Vector2 posicion;
    float radio;
    float z;
    Texture2D textura;

    static constexpr int VERTICES = 24;

public:
    EscudoOrbital(float radioPx = 45.0f, float profundidadZ = 20.0f, Color col = GREEN) {
        posicion = { static_cast<float>(GetMouseX()), static_cast<float>(GetMouseY()) };
        radio = radioPx;
        z = profundidadZ;

        const int escala = 4;
        float radioImg = radio * escala;
        int tamano = static_cast<int>(radioImg * 2.0f) + 6;
        float centroLocal = tamano * 0.5f;

        Image mascara = GenImageColor(tamano, tamano, BLANK);
        Image img = GenImageColor(tamano, tamano, BLANK);
        Color borde = WHITE;

        Vector2 vertices[VERTICES];
        const float paso = (2.0f * PI) / static_cast<float>(VERTICES);

        for (int i = 0; i < VERTICES; i++) {
            float angulo = paso * static_cast<float>(i);
            vertices[i] = {
                centroLocal + std::cos(angulo) * radioImg,
                centroLocal + std::sin(angulo) * radioImg
            };
        }

        for (int i = 0; i < VERTICES; i++) {
            Vector2 a = vertices[i];
            Vector2 b = vertices[(i + 1) % VERTICES];
            ImageDrawLineEx(&mascara, a, b, 1.0f, borde);
        }

        static Punto puntos[MAX_COLA];
        int cantidad = 0;
        scanlineFill(&mascara, static_cast<int>(centroLocal), static_cast<int>(centroLocal), puntos, cantidad);

        for (int i = 0; i < cantidad; i++) {
            ImageDrawPixel(&img, static_cast<int>(puntos[i].x), static_cast<int>(puntos[i].y), col);
        }

        for (int i = 0; i < VERTICES; i++) {
            Vector2 a = vertices[i];
            Vector2 b = vertices[(i + 1) % VERTICES];
            ImageDrawLineEx(&img, a, b, 1.5f, col);
        }

        textura = LoadTextureFromImage(img);
        SetTextureFilter(textura, TEXTURE_FILTER_BILINEAR);
        UnloadImage(img);
        UnloadImage(mascara);
    }

    ~EscudoOrbital() {
        if (textura.id > 0) UnloadTexture(textura);
    }

    float GetZ() const { return z; }
    Vector2 GetPosicion() const { return posicion; }
    float GetRadio() const { return radio; }

    void Actualizar() {
        posicion.x = static_cast<float>(GetMouseX());
        posicion.y = static_cast<float>(GetMouseY());
    }

    void Dibujar() const {
        float diametro = radio * 2.0f;
        Rectangle destino = {
            posicion.x - radio,
            posicion.y - radio,
            diametro,
            diametro
        };
        Rectangle origen = {
            0.0f,
            0.0f,
            static_cast<float>(textura.width),
            static_cast<float>(textura.height)
        };
        DrawTexturePro(textura, origen, destino, { 0.0f, 0.0f }, 0.0f, WHITE);
    }
};

class Nebulosas {
private:
    struct RectNebulosa {
        float x;
        float y;
        float anchoBase;
        float altoBase;
        float dirX;
        float velocidadBase;
        float z;
        Texture2D textura;
    };

    RectNebulosa izq;
    RectNebulosa der;

    void crearTexturaRectangulo(RectNebulosa &nebulosa, Color borde, Color relleno) {
        int w = static_cast<int>(nebulosa.anchoBase) + 4;
        int h = static_cast<int>(nebulosa.altoBase) + 4;
        Image img = GenImageColor(w, h, BLANK);

        Rectangle rect = { 2.0f, 2.0f, nebulosa.anchoBase, nebulosa.altoBase };
        ImageDrawRectangleLines(&img, rect, 1, borde);

        int seedX = static_cast<int>(rect.x + rect.width * 0.5f);
        int seedY = static_cast<int>(rect.y + rect.height * 0.5f);

        static Punto puntos[MAX_COLA];
        int cantidad = 0;
        scanlineFill(&img, seedX, seedY, puntos, cantidad);

        for (int i = 0; i < cantidad; i++) {
            ImageDrawPixel(&img, static_cast<int>(puntos[i].x), static_cast<int>(puntos[i].y), relleno);
        }

        for (int py = 0; py < h; py++) {
            for (int px = 0; px < w; px++) {
                if (ColorIsEqual(GetImageColor(img, px, py), borde)) {
                    ImageDrawPixel(&img, px, py, BLANK);
                }
            }
        }

        nebulosa.textura = LoadTextureFromImage(img);
        SetTextureFilter(nebulosa.textura, TEXTURE_FILTER_BILINEAR);
        UnloadImage(img);
    }

    float factorEscalaZ(float z) const {
        return 4.0f / (z + 2.0f);
    }

    void actualizarUna(RectNebulosa &nebulosa, float dt) {
        float escala = factorEscalaZ(nebulosa.z);
        float anchoActual = nebulosa.anchoBase * escala;
        float velocidadReal = nebulosa.velocidadBase * escala;
        float limiteDerecho = static_cast<float>(ANCHO);

        nebulosa.x += nebulosa.dirX * velocidadReal * dt;

        if (nebulosa.x <= 0.0f) {
            nebulosa.x = 0.0f;
            if (nebulosa.dirX < 0.0f) {
                nebulosa.dirX *= -1.0f;
            }
        } else if (nebulosa.x + anchoActual >= limiteDerecho) {
            nebulosa.x = limiteDerecho - anchoActual;
            if (nebulosa.dirX > 0.0f) {
                nebulosa.dirX *= -1.0f;
            }
        }
    }

    void dibujarUna(const RectNebulosa &nebulosa) const {
        float escala = factorEscalaZ(nebulosa.z);
        float anchoActual = nebulosa.anchoBase * escala;
        float altoActual = nebulosa.altoBase * escala;
        float yCentrada = (static_cast<float>(ALTO) - altoActual) * 0.5f;

        Rectangle origen = {
            0.0f,
            0.0f,
            static_cast<float>(nebulosa.textura.width),
            static_cast<float>(nebulosa.textura.height)
        };
        Rectangle destino = {
            nebulosa.x,
            yCentrada,
            anchoActual,
            altoActual
        };

        DrawTexturePro(nebulosa.textura, origen, destino, { 0.0f, 0.0f }, 0.0f, WHITE);
    }

public:
    Nebulosas(float anchoRect = 170.0f, float altoRect = 260.0f, float velocidad = 120.0f,
              Color colIzq = PURPLE, Color colDer = SKYBLUE) {
        Color borde = WHITE;

        izq = { 20.0f, 0.0f, anchoRect, altoRect, -1.0f, velocidad, 2.0f, { 0 } };
        der = { static_cast<float>(ANCHO) - anchoRect - 20.0f, 0.0f, anchoRect, altoRect, 1.0f, velocidad, 5.0f, { 0 } };

        crearTexturaRectangulo(izq, borde, colIzq);
        crearTexturaRectangulo(der, borde, colDer);
    }

    ~Nebulosas() {
        if (izq.textura.id > 0) UnloadTexture(izq.textura);
        if (der.textura.id > 0) UnloadTexture(der.textura);
    }

    void Actualizar(float dt) {
        actualizarUna(izq, dt);
        actualizarUna(der, dt);
    }

    void Dibujar() const {
        if (izq.z >= der.z) {
            dibujarUna(izq);
            dibujarUna(der);
        } else {
            dibujarUna(der);
            dibujarUna(izq);
        }
    }
};

class EstacionCentral {
private:
    float lado;
    float z;
    Rectangle destino;
    Texture2D textura;
    Color colorBase;
    bool enContacto;

    Texture2D crearTextura(Color col) const {
        int w = static_cast<int>(lado) + 4;
        int h = static_cast<int>(lado) + 4;
        Image img = GenImageColor(w, h, BLANK);
        Color borde = WHITE;

        Rectangle rectBase = { 2.0f, 2.0f, lado, lado };
        ImageDrawRectangleLines(&img, rectBase, 1, borde);

        int seedX = static_cast<int>(rectBase.x + rectBase.width * 0.5f);
        int seedY = static_cast<int>(rectBase.y + rectBase.height * 0.5f);

        static Punto puntos[MAX_COLA];
        int cantidad = 0;
        scanlineFill(&img, seedX, seedY, puntos, cantidad);

        for (int i = 0; i < cantidad; i++) {
            ImageDrawPixel(&img, static_cast<int>(puntos[i].x), static_cast<int>(puntos[i].y), col);
        }

        for (int py = 0; py < h; py++) {
            for (int px = 0; px < w; px++) {
                if (ColorIsEqual(GetImageColor(img, px, py), borde)) {
                    ImageDrawPixel(&img, px, py, BLANK);
                }
            }
        }

        Texture2D nuevaTextura = LoadTextureFromImage(img);
        SetTextureFilter(nuevaTextura, TEXTURE_FILTER_BILINEAR);
        UnloadImage(img);
        return nuevaTextura;
    }

public:
    EstacionCentral(float ladoPx = 140.0f, float profundidadZ = 10.0f, Color col = GOLD) {
        lado = ladoPx;
        z = profundidadZ;
        colorBase = col;
        enContacto = false;

        destino = {
            (static_cast<float>(ANCHO) - lado) * 0.5f,
            (static_cast<float>(ALTO) - lado) * 0.5f,
            lado,
            lado
        };
        textura = crearTextura(colorBase);
    }

    ~EstacionCentral() {
        if (textura.id > 0) UnloadTexture(textura);
    }

    Rectangle GetLimites() const { return destino; }

    void EstablecerContacto(bool contacto) {
        if (enContacto == contacto) return;
        enContacto = contacto;

        if (textura.id > 0) UnloadTexture(textura);
        textura = crearTextura(enContacto ? ORANGE : colorBase);
    }

    void Dibujar() const {
        Rectangle origen = {
            0.0f,
            0.0f,
            static_cast<float>(textura.width),
            static_cast<float>(textura.height)
        };
        DrawTexturePro(textura, origen, destino, { 0.0f, 0.0f }, 0.0f, WHITE);
    }
};

class Asteroides {
private:
    enum class TipoFigura {
        CUADRADO,
        CIRCULO
    };

    struct Asteroide {
        bool activo;
        TipoFigura tipo;
        Vector2 posicion;
        Vector2 dir;
        float velocidad;
        float tamano; 
        float z;      
        Color color;
        bool esperandoRespawn;
        float temporizadorRespawn;
        Texture2D textura;
    };

    static constexpr int MAX_ASTEROIDES = 8;
    static constexpr int CANTIDAD_INICIAL = 7;
    static constexpr float DURACION_IMPACTO = 0.8f;

    Asteroide lista[MAX_ASTEROIDES];
    float temporizadorSpawn;
    float intervaloSpawn;

    Texture2D crearTexturaCuadrado(float ladoPx, Color col) {
        const int escala = 4;
        float ladoImg = ladoPx * escala;
        int w = static_cast<int>(ladoImg) + 4;
        int h = static_cast<int>(ladoImg) + 4;

        Image mascara = GenImageColor(w, h, BLANK);
        Image img = GenImageColor(w, h, BLANK);
        Color borde = WHITE;

        Rectangle rect = { 2.0f, 2.0f, ladoImg, ladoImg };
        ImageDrawRectangleLines(&mascara, rect, 1, borde);

        int seedX = static_cast<int>(rect.x + rect.width * 0.5f);
        int seedY = static_cast<int>(rect.y + rect.height * 0.5f);

        static Punto puntos[MAX_COLA];
        int cantidad = 0;
        scanlineFill(&mascara, seedX, seedY, puntos, cantidad);

        for (int i = 0; i < cantidad; i++) {
            ImageDrawPixel(&img, static_cast<int>(puntos[i].x), static_cast<int>(puntos[i].y), col);
        }

        ImageDrawRectangleLines(&img, rect, 1, col);

        Texture2D tex = LoadTextureFromImage(img);
        SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
        UnloadImage(img);
        UnloadImage(mascara);
        return tex;
    }

    Texture2D crearTexturaCirculo(float diametroPx, Color col) {
        const int escala = 4;
        float radioImg = (diametroPx * 0.5f) * escala;
        int tam = static_cast<int>(radioImg * 2.0f) + 6;
        float centro = tam * 0.5f;

        Image mascara = GenImageColor(tam, tam, BLANK);
        Image img = GenImageColor(tam, tam, BLANK);
        Color borde = WHITE;

        const int segmentos = 24;
        const float paso = (2.0f * PI) / static_cast<float>(segmentos);
        for (int i = 0; i < segmentos; i++) {
            float a1 = paso * static_cast<float>(i);
            float a2 = paso * static_cast<float>(i + 1);
            Vector2 p1 = { centro + std::cos(a1) * radioImg, centro + std::sin(a1) * radioImg };
            Vector2 p2 = { centro + std::cos(a2) * radioImg, centro + std::sin(a2) * radioImg };
            ImageDrawLineEx(&mascara, p1, p2, 1.0f, borde);
        }

        static Punto puntos[MAX_COLA];
        int cantidad = 0;
        scanlineFill(&mascara, static_cast<int>(centro), static_cast<int>(centro), puntos, cantidad);

        for (int i = 0; i < cantidad; i++) {
            ImageDrawPixel(&img, static_cast<int>(puntos[i].x), static_cast<int>(puntos[i].y), col);
        }

        for (int i = 0; i < segmentos; i++) {
            float a1 = paso * static_cast<float>(i);
            float a2 = paso * static_cast<float>(i + 1);
            Vector2 p1 = { centro + std::cos(a1) * radioImg, centro + std::sin(a1) * radioImg };
            Vector2 p2 = { centro + std::cos(a2) * radioImg, centro + std::sin(a2) * radioImg };
            ImageDrawLineEx(&img, p1, p2, 1.5f, col);
        }

        Texture2D tex = LoadTextureFromImage(img);
        SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
        UnloadImage(img);
        UnloadImage(mascara);
        return tex;
    }

    Vector2 generarPosicionBorde(float margen) const {
        int borde = GetRandomValue(0, 3); 
        float w = static_cast<float>(ANCHO);
        float h = static_cast<float>(ALTO);

        switch (borde) {
            case 0: return { -margen, static_cast<float>(GetRandomValue(0, ALTO)) };
            case 1: return { w + margen, static_cast<float>(GetRandomValue(0, ALTO)) };
            case 2: return { static_cast<float>(GetRandomValue(0, ANCHO)), -margen };
            default: return { static_cast<float>(GetRandomValue(0, ANCHO)), h + margen };
        }
    }

    Vector2 calcularDireccionHaciaCentro(Vector2 origen) const {
        // Punto aleatorio dentro de la zona central de la pantalla
        float cx = ANCHO * 0.5f + static_cast<float>(GetRandomValue(-90, 90));
        float cy = ALTO * 0.5f + static_cast<float>(GetRandomValue(-70, 70));

        float dx = cx - origen.x;
        float dy = cy - origen.y;
        float mag = std::sqrt(dx * dx + dy * dy);
        if (mag < 0.0001f) return { 1.0f, 0.0f };

        return { dx / mag, dy / mag };
    }

    void reaparecer(Asteroide &a) {
        a.activo = true;
        a.color = WHITE;
        a.esperandoRespawn = false;
        a.temporizadorRespawn = 0.0f;
        a.z = (GetRandomValue(0, 1) == 0) ? 7.0f : 15.0f;
        a.velocidad = static_cast<float>(GetRandomValue(85, 185));
        a.posicion = generarPosicionBorde(a.tamano * 0.5f + 6.0f);
        a.dir = calcularDireccionHaciaCentro(a.posicion);
    }

    void dibujarUno(const Asteroide &a) const {
        if (!a.activo) return;

        Rectangle origen = {
            0.0f,
            0.0f,
            static_cast<float>(a.textura.width),
            static_cast<float>(a.textura.height)
        };
        Rectangle destino = {
            a.posicion.x - a.tamano * 0.5f,
            a.posicion.y - a.tamano * 0.5f,
            a.tamano,
            a.tamano
        };
        DrawTexturePro(a.textura, origen, destino, { 0.0f, 0.0f }, 0.0f, a.color);
    }

public:
    Asteroides(float tamBase = 28.0f, float intervaloSeg = 1.2f) {
        temporizadorSpawn = 0.0f;
        intervaloSpawn = intervaloSeg;

        Texture2D texCuadrado = crearTexturaCuadrado(tamBase, GRAY);
        Texture2D texCirculo = crearTexturaCirculo(tamBase, LIGHTGRAY);

        for (int i = 0; i < MAX_ASTEROIDES; i++) {
            lista[i].activo = false;
            lista[i].tamano = tamBase;
            lista[i].color = WHITE;
            lista[i].esperandoRespawn = false;
            lista[i].temporizadorRespawn = 0.0f;
            if (i % 2 == 0) {
                lista[i].tipo = TipoFigura::CUADRADO;
                lista[i].textura = texCuadrado;
            } else {
                lista[i].tipo = TipoFigura::CIRCULO;
                lista[i].textura = texCirculo;
            }
        }

        for (int i = 0; i < CANTIDAD_INICIAL; i++) {
            reaparecer(lista[i]);
        }
    }

    ~Asteroides() {
        // Evitar doble descarga: los pares comparten textura
        if (lista[0].textura.id > 0) UnloadTexture(lista[0].textura);
        if (lista[1].textura.id > 0) UnloadTexture(lista[1].textura);
    }

    void Actualizar(float dt) {
        temporizadorSpawn += dt;
        if (temporizadorSpawn >= intervaloSpawn) {
            temporizadorSpawn = 0.0f;
            for (int i = 0; i < CANTIDAD_INICIAL; i++) {
                if (!lista[i].activo) {
                    reaparecer(lista[i]);
                    break;
                }
            }
        }

        float margenSalida = 80.0f;
        for (int i = 0; i < CANTIDAD_INICIAL; i++) {
            if (!lista[i].activo) continue;

            if (lista[i].esperandoRespawn) {
                lista[i].temporizadorRespawn -= dt;
                if (lista[i].temporizadorRespawn <= 0.0f) {
                    reaparecer(lista[i]);
                }
                continue;
            }

            lista[i].posicion.x += lista[i].dir.x * lista[i].velocidad * dt;
            lista[i].posicion.y += lista[i].dir.y * lista[i].velocidad * dt;

            if (lista[i].posicion.x < -margenSalida || lista[i].posicion.x > ANCHO + margenSalida ||
                lista[i].posicion.y < -margenSalida || lista[i].posicion.y > ALTO + margenSalida) {
                reaparecer(lista[i]);
            }
        }
    }

    void DibujarPorProfundidad(float zMin, float zMax) const {
        for (int i = 0; i < CANTIDAD_INICIAL; i++) {
            if (lista[i].activo && lista[i].z >= zMin && lista[i].z <= zMax) {
                dibujarUno(lista[i]);
            }
        }
    }

    friend class SistemaColisiones;
};

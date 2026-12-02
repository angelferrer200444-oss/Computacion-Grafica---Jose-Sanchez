#pragma once

#include "raylib.h"
#include "rasterizador.h"
#include <math.h>

const int ANCHO = 1200;
const int ALTO = 800;

class EscudoOrbital {
private:
    Vector2 posicion;
    float radio;
    float z;
    Color color;

    static constexpr int VERTICES = 24;

public:
    EscudoOrbital(float radioPx = 45.0f, float profundidadZ = 20.0f, Color col = GREEN) {
        posicion = { static_cast<float>(GetMouseX()), static_cast<float>(GetMouseY()) };
        radio = radioPx;
        z = profundidadZ;
        color = col;
    }

    float GetZ() const { return z; }
    Vector2 GetPosicion() const { return posicion; }
    float GetRadio() const { return radio; }

    void Actualizar() {
        posicion.x = static_cast<float>(GetMouseX());
        posicion.y = static_cast<float>(GetMouseY());
    }

    void AgregarPoligonos(Rasterizador &rasterizador) const {
        Vector2 vertices[VERTICES];
        const float paso = (2.0f * PI) / static_cast<float>(VERTICES);
        for (int i = 0; i < VERTICES; i++) {
            float angulo = paso * static_cast<float>(i);
            vertices[i] = {
                posicion.x + cos(angulo) * radio,
                posicion.y + sin(angulo) * radio
            };
        }
        rasterizador.AgregarPoligono(vertices, VERTICES, z, color);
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
        Color color;
    };

    RectNebulosa izq;
    RectNebulosa der;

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

    void agregarUna(const RectNebulosa &nebulosa, Rasterizador &rasterizador) const {
        float escala = factorEscalaZ(nebulosa.z);
        float anchoActual = nebulosa.anchoBase * escala;
        float altoActual = nebulosa.altoBase * escala;
        float yCentrada = (static_cast<float>(ALTO) - altoActual) * 0.5f;
        Vector2 vertices[4] = {
            { nebulosa.x, yCentrada },
            { nebulosa.x + anchoActual, yCentrada },
            { nebulosa.x + anchoActual, yCentrada + altoActual },
            { nebulosa.x, yCentrada + altoActual }
        };
        rasterizador.AgregarPoligono(vertices, 4, nebulosa.z, nebulosa.color, false);
    }

public:
    Nebulosas(float anchoRect = 170.0f, float altoRect = 260.0f, float velocidad = 120.0f,
              Color colIzq = PURPLE, Color colDer = SKYBLUE) {
        izq = { 20.0f, 0.0f, anchoRect, altoRect, -1.0f, velocidad, 2.0f, colIzq };
        der = { static_cast<float>(ANCHO) - anchoRect - 20.0f, 0.0f,
                anchoRect, altoRect, 1.0f, velocidad, 5.0f, colDer };
    }

    void Actualizar(float dt) {
        actualizarUna(izq, dt);
        actualizarUna(der, dt);
    }

    void AgregarPoligonos(Rasterizador &rasterizador) const {
        agregarUna(izq, rasterizador);
        agregarUna(der, rasterizador);
    }
};

class EstacionCentral {
private:
    float lado;
    float z;
    Rectangle destino;
    Color colorBase;
    bool enContacto;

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
    }

    Rectangle GetLimites() const { return destino; }

    void EstablecerContacto(bool contacto) {
        if (enContacto == contacto) return;
        enContacto = contacto;
    }

    void AgregarPoligonos(Rasterizador &rasterizador) const {
        Vector2 vertices[4] = {
            { destino.x, destino.y },
            { destino.x + destino.width, destino.y },
            { destino.x + destino.width, destino.y + destino.height },
            { destino.x, destino.y + destino.height }
        };
        rasterizador.AgregarPoligono(
            vertices, 4, z, enContacto ? ORANGE : colorBase);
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
        bool colisionEstacionRegistrada;
    };

    static constexpr int MAX_ASTEROIDES = 8;
    static constexpr int CANTIDAD_INICIAL = 7;
    static constexpr float DURACION_IMPACTO = 0.8f;

    Asteroide lista[MAX_ASTEROIDES];
    float temporizadorSpawn;
    float intervaloSpawn;
    int destruidosPorEscudo;
    int colisionesEstacion;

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
        float cx = ANCHO * 0.5f + static_cast<float>(GetRandomValue(-90, 90));
        float cy = ALTO * 0.5f + static_cast<float>(GetRandomValue(-70, 70));

        float dx = cx - origen.x;
        float dy = cy - origen.y;
        float mag = sqrt(dx * dx + dy * dy);
        if (mag < 0.0001f) return { 1.0f, 0.0f };

        return { dx / mag, dy / mag };
    }

    void reaparecer(Asteroide &a) {
        a.activo = true;
        a.color = WHITE;
        a.esperandoRespawn = false;
        a.temporizadorRespawn = 0.0f;
        a.colisionEstacionRegistrada = false;
        a.z = (GetRandomValue(0, 1) == 0) ? 7.0f : 15.0f;
        a.velocidad = static_cast<float>(GetRandomValue(85, 185));
        a.posicion = generarPosicionBorde(a.tamano * 0.5f + 6.0f);
        a.dir = calcularDireccionHaciaCentro(a.posicion);
    }

    void agregarUno(const Asteroide &a, Rasterizador &rasterizador) const {
        if (!a.activo) return;

        Color colorBase = a.tipo == TipoFigura::CUADRADO ? GRAY : LIGHTGRAY;
        Color color = {
            static_cast<unsigned char>(colorBase.r * a.color.r / 255),
            static_cast<unsigned char>(colorBase.g * a.color.g / 255),
            static_cast<unsigned char>(colorBase.b * a.color.b / 255),
            static_cast<unsigned char>(colorBase.a * a.color.a / 255)
        };

        if (a.tipo == TipoFigura::CUADRADO) {
            float mitad = a.tamano * 0.5f;
            Vector2 vertices[4] = {
                { a.posicion.x - mitad, a.posicion.y - mitad },
                { a.posicion.x + mitad, a.posicion.y - mitad },
                { a.posicion.x + mitad, a.posicion.y + mitad },
                { a.posicion.x - mitad, a.posicion.y + mitad }
            };
            rasterizador.AgregarPoligono(vertices, 4, a.z, color);
            return;
        }

        const int segmentos = 24;
        Vector2 vertices[segmentos];
        float radio = a.tamano * 0.5f;
        float paso = (2.0f * PI) / segmentos;
        for (int i = 0; i < segmentos; i++) {
            float angulo = paso * i;
            vertices[i] = {
                a.posicion.x + cos(angulo) * radio,
                a.posicion.y + sin(angulo) * radio
            };
        }
        rasterizador.AgregarPoligono(vertices, segmentos, a.z, color);
    }

public:
    Asteroides(float tamBase = 28.0f, float intervaloSeg = 1.2f) {
        temporizadorSpawn = 0.0f;
        intervaloSpawn = intervaloSeg;
        destruidosPorEscudo = 0;
        colisionesEstacion = 0;

        for (int i = 0; i < MAX_ASTEROIDES; i++) {
            lista[i].activo = false;
            lista[i].tamano = tamBase;
            lista[i].color = WHITE;
            lista[i].esperandoRespawn = false;
            lista[i].temporizadorRespawn = 0.0f;
            lista[i].colisionEstacionRegistrada = false;
            if (i % 2 == 0) {
                lista[i].tipo = TipoFigura::CUADRADO;
            } else {
                lista[i].tipo = TipoFigura::CIRCULO;
            }
        }

        for (int i = 0; i < CANTIDAD_INICIAL; i++) {
            reaparecer(lista[i]);
        }
    }

    int GetDestruidosPorEscudo() const { return destruidosPorEscudo; }
    int GetColisionesEstacion() const { return colisionesEstacion; }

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

    void AgregarPoligonos(Rasterizador &rasterizador) const {
        for (int i = 0; i < CANTIDAD_INICIAL; i++) {
            agregarUno(lista[i], rasterizador);
        }
    }

    friend class SistemaColisiones;
};

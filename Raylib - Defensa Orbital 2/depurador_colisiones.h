#pragma once

#include "colisiones.h"

class DepuradorColisiones {
private:
    static void dibujarCaja(Rectangle caja, Color color) {
        DrawRectangleLines(
            static_cast<int>(caja.x),
            static_cast<int>(caja.y),
            static_cast<int>(caja.width),
            static_cast<int>(caja.height),
            color);
    }

    static void dibujarLimitesAsteroide(
        const Asteroides &asteroides,
        const Asteroides::Asteroide &asteroide) {
        if (asteroide.tipo == Asteroides::TipoFigura::CIRCULO) {
            DrawCircleLines(
                static_cast<int>(asteroide.posicion.x),
                static_cast<int>(asteroide.posicion.y),
                asteroide.tamano * 0.5f,
                PURPLE);
            return;
        }

        Vector2 vertices[Asteroides::VERTICES];
        asteroides.obtenerVerticesTransformados(asteroide, vertices);
        float minimoX = vertices[0].x;
        float maximoX = vertices[0].x;
        float minimoY = vertices[0].y;
        float maximoY = vertices[0].y;
        for (int i = 1; i < Asteroides::VERTICES; i++) {
            if (vertices[i].x < minimoX) minimoX = vertices[i].x;
            if (vertices[i].x > maximoX) maximoX = vertices[i].x;
            if (vertices[i].y < minimoY) minimoY = vertices[i].y;
            if (vertices[i].y > maximoY) maximoY = vertices[i].y;
        }
        dibujarCaja(
            { minimoX, minimoY, maximoX - minimoX, maximoY - minimoY },
            PURPLE);
    }

public:
    static void Dibujar(
        const EscudoOrbital &escudo,
        const EstacionCentral &estacion,
        const Proyectiles &proyectiles,
        const Asteroides &asteroides,
        const Vader &vader,
        bool faseVader) {
        DrawCircleLines(
            static_cast<int>(escudo.GetPosicion().x),
            static_cast<int>(escudo.GetPosicion().y),
            escudo.GetRadio(),
            LIME);
        dibujarCaja(estacion.GetLimites(), ORANGE);

        for (int i = 0; i < Asteroides::MAX_ASTEROIDES; i++) {
            const Asteroides::Asteroide &asteroide = asteroides.lista[i];
            if (!asteroide.activo || asteroide.esperandoRespawn) continue;
            dibujarLimitesAsteroide(asteroides, asteroide);
        }

        for (int i = 0; i < Proyectiles::MAX_PROYECTILES; i++) {
            const Proyectiles::Proyectil &proyectil = proyectiles.lista[i];
            if (!proyectil.activo) continue;
            DrawCircleLines(
                static_cast<int>(proyectil.posicion.x),
                static_cast<int>(proyectil.posicion.y),
                proyectiles.GetRadioColision(),
                SKYBLUE);
        }

        if (faseVader) {
            dibujarCaja(vader.GetLimites(), RED);
        }
    }
};

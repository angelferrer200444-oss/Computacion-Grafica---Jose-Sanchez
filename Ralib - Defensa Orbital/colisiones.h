#pragma once

#include "objetos.h"

class SistemaColisiones {
private:
    static float limitar(float valor, float minimo, float maximo) {
        if (valor < minimo) return minimo;
        if (valor > maximo) return maximo;
        return valor;
    }

    static bool circuloContraCirculo(Vector2 centroA, float radioA, Vector2 centroB, float radioB) {
        float dx = centroA.x - centroB.x;
        float dy = centroA.y - centroB.y;
        float radioSuma = radioA + radioB;
        return dx * dx + dy * dy <= radioSuma * radioSuma;
    }

    static bool circuloContraAABB(Vector2 centro, float radio, Rectangle caja) {
        float puntoX = limitar(centro.x, caja.x, caja.x + caja.width);
        float puntoY = limitar(centro.y, caja.y, caja.y + caja.height);
        float dx = centro.x - puntoX;
        float dy = centro.y - puntoY;
        return dx * dx + dy * dy <= radio * radio;
    }

    static bool aabbContraAABB(Rectangle a, Rectangle b) {
        return a.x <= b.x + b.width && a.x + a.width >= b.x &&
               a.y <= b.y + b.height && a.y + a.height >= b.y;
    }

    static Rectangle obtenerCaja(const Asteroides::Asteroide &asteroide) {
        float mitad = asteroide.tamano * 0.5f;
        return {
            asteroide.posicion.x - mitad,
            asteroide.posicion.y - mitad,
            asteroide.tamano,
            asteroide.tamano
        };
    }

    static bool colisionaConEscudo(const EscudoOrbital &escudo,
                                   const Asteroides::Asteroide &asteroide) {
        if (asteroide.tipo == Asteroides::TipoFigura::CIRCULO) {
            return circuloContraCirculo(
                escudo.GetPosicion(), escudo.GetRadio(),
                asteroide.posicion, asteroide.tamano * 0.5f);
        }

        return circuloContraAABB(
            escudo.GetPosicion(), escudo.GetRadio(), obtenerCaja(asteroide));
    }

    static bool colisionaConEstacion(const EstacionCentral &estacion,
                                     const Asteroides::Asteroide &asteroide) {
        Rectangle cajaEstacion = estacion.GetLimites();
        if (asteroide.tipo == Asteroides::TipoFigura::CIRCULO) {
            return circuloContraAABB(
                asteroide.posicion, asteroide.tamano * 0.5f, cajaEstacion);
        }

        return aabbContraAABB(obtenerCaja(asteroide), cajaEstacion);
    }

public:
    static void Actualizar(const EscudoOrbital &escudo, EstacionCentral &estacion,
                          Asteroides &asteroides) {
        for (int i = 0; i < Asteroides::MAX_ASTEROIDES; i++) {
            Asteroides::Asteroide &asteroide = asteroides.lista[i];
            if (!asteroide.activo || asteroide.esperandoRespawn) continue;

            if (colisionaConEscudo(escudo, asteroide)) {
                asteroide.color = RED;
                asteroide.esperandoRespawn = true;
                asteroide.temporizadorRespawn = Asteroides::DURACION_IMPACTO;
                asteroides.destruidosPorEscudo++;
            }
        }

        bool hayContacto = false;
        for (int i = 0; i < Asteroides::MAX_ASTEROIDES; i++) {
            Asteroides::Asteroide &asteroide = asteroides.lista[i];
            bool colision = asteroide.activo && colisionaConEstacion(estacion, asteroide);
            if (colision) {
                hayContacto = true;
                if (!asteroide.colisionEstacionRegistrada) {
                    asteroides.colisionesEstacion++;
                    asteroide.colisionEstacionRegistrada = true;
                }
            } else {
                asteroide.colisionEstacionRegistrada = false;
            }
        }

        estacion.EstablecerContacto(hayContacto);
    }
};

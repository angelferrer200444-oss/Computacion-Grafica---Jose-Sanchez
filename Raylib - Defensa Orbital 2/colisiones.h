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

    static Rectangle obtenerCaja(const Asteroides &asteroides,
                                const Asteroides::Asteroide &asteroide) {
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
        return { minimoX, minimoY, maximoX - minimoX, maximoY - minimoY };
    }

    static bool colisionaConEscudo(const EscudoOrbital &escudo,
                                   const Asteroides &asteroides,
                                   const Asteroides::Asteroide &asteroide) {
        if (asteroide.tipo == Asteroides::TipoFigura::CIRCULO) {
            return circuloContraCirculo(
                escudo.GetPosicion(), escudo.GetRadio(),
                asteroide.posicion, asteroide.tamano * 0.5f);
        }

        return circuloContraAABB(
            escudo.GetPosicion(), escudo.GetRadio(),
            obtenerCaja(asteroides, asteroide));
    }

    static bool colisionaConEstacion(const EstacionCentral &estacion,
                                     const Asteroides &asteroides,
                                     const Asteroides::Asteroide &asteroide) {
        Rectangle cajaEstacion = estacion.GetLimites();
        if (asteroide.tipo == Asteroides::TipoFigura::CIRCULO) {
            return circuloContraAABB(
                asteroide.posicion, asteroide.tamano * 0.5f, cajaEstacion);
        }

        return aabbContraAABB(
            obtenerCaja(asteroides, asteroide), cajaEstacion);
    }

    static bool colisionaConProyectil(Vector2 centro, float radio,
                                      const Asteroides &asteroides,
                                      const Asteroides::Asteroide &asteroide) {
        if (asteroide.tipo == Asteroides::TipoFigura::CIRCULO) {
            return circuloContraCirculo(
                centro, radio, asteroide.posicion, asteroide.tamano * 0.5f);
        }

        return circuloContraAABB(
            centro, radio, obtenerCaja(asteroides, asteroide));
    }

    static bool recibirImpacto(Asteroides::Asteroide &asteroide) {
        if (!asteroide.esBattleDroid && !asteroide.formaAbierta) {
            asteroide.formaAbierta = true;
            asteroide.transformando = true;
            asteroide.temporizadorTransformacion =
                Asteroides::DURACION_TRANSFORMACION;
            asteroide.velocidad *= 0.5f;
            asteroide.rotacion = 0.0f;
            asteroide.velocidadRotacion = 0.0f;
            asteroide.colisionEstacionRegistrada = false;
            return false;
        }

        asteroide.esperandoRespawn = true;
        asteroide.temporizadorRespawn = Asteroides::DURACION_IMPACTO;
        asteroide.colisionEstacionRegistrada = false;
        return true;
    }

    static void registrarImpactosProyectiles(Proyectiles &proyectiles,
                                             Asteroides &asteroides) {
        for (int i = 0; i < Proyectiles::MAX_PROYECTILES; i++) {
            Proyectiles::Proyectil &proyectil = proyectiles.lista[i];
            if (!proyectil.activo) continue;

            for (int j = 0; j < Asteroides::MAX_ASTEROIDES; j++) {
                Asteroides::Asteroide &asteroide = asteroides.lista[j];
                if (!asteroide.activo || asteroide.esperandoRespawn ||
                    asteroide.transformando) continue;

                if (colisionaConProyectil(
                        proyectil.posicion, proyectiles.GetRadioColision(),
                        asteroides, asteroide)) {
                    proyectil.activo = false;
                    if (recibirImpacto(asteroide)) {
                        asteroides.destruidosPorProyectil++;
                    }
                    break;
                }
            }
        }
    }

    static void registrarImpactosVader(Proyectiles &proyectiles, Vader &vader) {
        if (vader.EstaDerrotado()) return;

        Rectangle limites = vader.GetLimites();
        for (int i = 0; i < Proyectiles::MAX_PROYECTILES; i++) {
            Proyectiles::Proyectil &proyectil = proyectiles.lista[i];
            if (!proyectil.activo) continue;

            if (circuloContraAABB(
                    proyectil.posicion, proyectiles.GetRadioColision(), limites)) {
                proyectil.activo = false;
                vader.RecibirImpacto();
                limites = vader.GetLimites();
            }
        }
    }

public:
    static void Actualizar(const EscudoOrbital &escudo, EstacionCentral &estacion,
                           Proyectiles &proyectiles, Asteroides &asteroides,
                           BarraDeVida &barraDeVida, Vader &vader,
                           bool faseVader) {
        registrarImpactosProyectiles(proyectiles, asteroides);
        if (faseVader) {
            registrarImpactosVader(proyectiles, vader);
        }

        bool contactoEscudoVader = faseVader &&
            circuloContraAABB(
                escudo.GetPosicion(), escudo.GetRadio(), vader.GetLimites());
        if (vader.RegistrarContactoEscudo(contactoEscudoVader)) {
            vader.RecibirImpacto();
        }

        for (int i = 0; i < Asteroides::MAX_ASTEROIDES; i++) {
            Asteroides::Asteroide &asteroide = asteroides.lista[i];
            if (!asteroide.activo || asteroide.esperandoRespawn ||
                asteroide.transformando) continue;

            if (colisionaConEscudo(escudo, asteroides, asteroide)) {
                if (recibirImpacto(asteroide)) {
                    asteroides.destruidosPorEscudo++;
                }
            }
        }

        bool hayContacto = false;
        for (int i = 0; i < Asteroides::MAX_ASTEROIDES; i++) {
            Asteroides::Asteroide &asteroide = asteroides.lista[i];
            bool colision = asteroide.activo && !asteroide.esperandoRespawn &&
                colisionaConEstacion(estacion, asteroides, asteroide);
            if (colision) {
                hayContacto = true;
                if (!asteroide.colisionEstacionRegistrada) {
                    asteroides.colisionesEstacion++;
                    barraDeVida.RecibirImpacto();
                    asteroide.colisionEstacionRegistrada = true;
                }
            } else {
                asteroide.colisionEstacionRegistrada = false;
            }
        }

        bool contactoVader = faseVader &&
            aabbContraAABB(vader.GetLimites(), estacion.GetLimites());
        if (vader.RegistrarContactoEstacion(contactoVader)) {
            asteroides.colisionesEstacion++;
            barraDeVida.RecibirImpacto();
        }

        estacion.EstablecerContacto(hayContacto || contactoVader);
    }
};

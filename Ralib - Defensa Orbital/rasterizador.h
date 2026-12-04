#pragma once

#include "algoritmo.h"
#include "raylib.h"
#include <cfloat>
#include <math.h>
#include <vector>

enum class ModoOrdenamiento {
    BACK_TO_FRONT,
    SIN_ORDENAR,
    FRONT_TO_BACK
};

class Rasterizador {
private:
    struct PoligonoPendiente {
        Vector2 *vertices;
        int cantidadVertices;
        float z;
        Color color;
        bool conContorno;

        PoligonoPendiente(const Vector2 origen[], int cantidad, float profundidad, Color colorPoligono, bool contorno)
            : vertices(new Vector2[cantidad]),
              cantidadVertices(cantidad),
              z(profundidad),
              color(colorPoligono),
              conContorno(contorno) {
            for (int i = 0; i < cantidadVertices; i++) {
                vertices[i] = origen[i];
            }
        }

        ~PoligonoPendiente() {
            delete[] vertices;
        }

        PoligonoPendiente(const PoligonoPendiente &) = delete;
        PoligonoPendiente &operator=(const PoligonoPendiente &) = delete;
    };

    struct NodoPoligono { PoligonoPendiente poligono; NodoPoligono *siguiente;

        NodoPoligono(const Vector2 vertices[], int cantidad, float z, Color color,
                     bool conContorno)
            : poligono(vertices, cantidad, z, color, conContorno),
              siguiente(nullptr) {}
    };

    std::vector<std::vector<float>> DepthBuffer;  // Me quise acercar al enunciado
    NodoPoligono *primero;
    NodoPoligono *ultimo;
    ModoOrdenamiento modoOrdenamiento;
    int pixelesEvaluados;
    int pixelesEscritos;

    void limpiarPoligonos() {
        while (primero != nullptr) {
            NodoPoligono *siguiente = primero->siguiente;
            delete primero;
            primero = siguiente;
        }
        ultimo = nullptr;
    }

    void ordenarPoligonos(bool ascendente) {
        NodoPoligono *ordenados = nullptr;
        NodoPoligono *actual = primero;

        while (actual != nullptr) {
            NodoPoligono *siguiente = actual->siguiente;
            NodoPoligono **posicion = &ordenados;
            while (*posicion != nullptr &&
                   (ascendente
                        ? (*posicion)->poligono.z <= actual->poligono.z
                        : (*posicion)->poligono.z >= actual->poligono.z)) {
                posicion = &(*posicion)->siguiente;
            }
            actual->siguiente = *posicion;
            *posicion = actual;
            actual = siguiente;
        }

        primero = ordenados;
        ultimo = nullptr;
        for (actual = primero; actual != nullptr; actual = actual->siguiente) {
            ultimo = actual;
        }
    }

    void escribirPixel(Image &canvas, int x, int y, float z, Color color) {
        if (x < 0 || x >= canvas.width || y < 0 || y >= canvas.height) return;

        pixelesEvaluados++;
        if (z > DepthBuffer[y][x]) {
            ImageDrawPixel(&canvas, x, y, color);
            DepthBuffer[y][x] = z;
            pixelesEscritos++;
        }
    }

    void escribirPixelAntialias(Image &canvas, int x, int y, float z,
                                Color color, float cobertura) {
        if (x < 0 || x >= canvas.width || y < 0 || y >= canvas.height) return;
        if (cobertura <= 0.0f) return;
        if (cobertura > 1.0f) cobertura = 1.0f;

        pixelesEvaluados++;
        if (z > DepthBuffer[y][x]) {
            Color fondo = GetImageColor(canvas, x, y);
            Color mezclado = {
                static_cast<unsigned char>(color.r * cobertura + fondo.r * (1.0f - cobertura) + 0.5f),
                static_cast<unsigned char>(color.g * cobertura + fondo.g * (1.0f - cobertura) + 0.5f),
                static_cast<unsigned char>(color.b * cobertura + fondo.b * (1.0f - cobertura) + 0.5f),
                255
            };
            ImageDrawPixel(&canvas, x, y, mezclado);
            DepthBuffer[y][x] = z;
            pixelesEscritos++;
        }
    }

    void trazarLineaWu(Image &canvas, Vector2 inicio, Vector2 fin, float z, Color color) {
        static Punto puntos[MAX_COLA];
        int cantidad = 0;
        lineaWu(inicio.x, inicio.y, fin.x, fin.y, puntos, cantidad);

        for (int i = 0; i < cantidad; i++) {
            escribirPixelAntialias(canvas,
                                   static_cast<int>(puntos[i].x),
                                   static_cast<int>(puntos[i].y),
                                   z, color, puntos[i].alpha);
        }
    }

    void rellenarPoligono(Image &canvas, const PoligonoPendiente &poligono) {
        rellenarScanline(canvas, poligono.vertices, poligono.cantidadVertices,
                         poligono.z, poligono.color);
    }

    void dibujarContorno(Image &canvas, const PoligonoPendiente &poligono) {
        if (!poligono.conContorno) return;
        trazarContorno(canvas, poligono.vertices, poligono.cantidadVertices,
                       poligono.z + 0.001f, WHITE);
    }

public:
    Rasterizador(int ancho, int alto)
        : DepthBuffer(alto, std::vector<float>(ancho, -FLT_MAX)),
          primero(nullptr),
          ultimo(nullptr),
          modoOrdenamiento(ModoOrdenamiento::BACK_TO_FRONT),
          pixelesEvaluados(0),
          pixelesEscritos(0) {}

    ~Rasterizador() {
        limpiarPoligonos();
    }

    Rasterizador(const Rasterizador &) = delete;
    Rasterizador &operator=(const Rasterizador &) = delete;

    void IniciarFrame() {
        limpiarPoligonos();
        for (std::vector<float> &fila : DepthBuffer) {
            for (float &z : fila) {
                z = -FLT_MAX;
            }
        }
        pixelesEvaluados = 0;
        pixelesEscritos = 0;
    }

    void AgregarPoligono(const Vector2 vertices[], int cantidad, float z, Color color, bool conContorno = true) {
        if (cantidad < 3) return;
        NodoPoligono *nuevo = new NodoPoligono(vertices, cantidad, z, color, conContorno);
        if (ultimo == nullptr) {
            primero = nuevo;
        } else {
            ultimo->siguiente = nuevo;
        }
        ultimo = nuevo;
    }

    void Procesar(Image &canvas) {
        if (modoOrdenamiento == ModoOrdenamiento::BACK_TO_FRONT) {
            ordenarPoligonos(true);
        } else if (modoOrdenamiento == ModoOrdenamiento::FRONT_TO_BACK) {
            ordenarPoligonos(false);
        }

        for (NodoPoligono *nodo = primero; nodo != nullptr; nodo = nodo->siguiente) {
            rellenarPoligono(canvas, nodo->poligono);
        }
        for (NodoPoligono *nodo = primero; nodo != nullptr; nodo = nodo->siguiente) {
            dibujarContorno(canvas, nodo->poligono);
        }
    }

    void CiclarModoOrdenamiento() {
        switch (modoOrdenamiento) {
            case ModoOrdenamiento::BACK_TO_FRONT:
                modoOrdenamiento = ModoOrdenamiento::SIN_ORDENAR;
                break;
            case ModoOrdenamiento::SIN_ORDENAR:
                modoOrdenamiento = ModoOrdenamiento::FRONT_TO_BACK;
                break;
            case ModoOrdenamiento::FRONT_TO_BACK:
                modoOrdenamiento = ModoOrdenamiento::BACK_TO_FRONT;
                break;
        }
    }

    const char *GetNombreModoOrdenamiento() const {
        switch (modoOrdenamiento) {
            case ModoOrdenamiento::BACK_TO_FRONT: return "Back-to-Front";
            case ModoOrdenamiento::SIN_ORDENAR: return "Sin Ordenar";
            case ModoOrdenamiento::FRONT_TO_BACK: return "Front-to-Back";
        }
        return "Desconocido";
    }

    Color GetColorModoOrdenamiento() const {
        switch (modoOrdenamiento) {
            case ModoOrdenamiento::BACK_TO_FRONT: return VIOLET;
            case ModoOrdenamiento::SIN_ORDENAR: return GOLD;
            case ModoOrdenamiento::FRONT_TO_BACK: return SKYBLUE;
        }
        return WHITE;
    }

    void rellenarScanline(Image &canvas, const Vector2 vertices[], int cantidad, float z, Color color)
    {
        if (cantidad < 3) return;

        float minimoY = vertices[0].y;
        float maximoY = vertices[0].y;
        for (int i = 1; i < cantidad; i++) {
            if (vertices[i].y < minimoY) minimoY = vertices[i].y;
            if (vertices[i].y > maximoY) maximoY = vertices[i].y;
        }

        int inicioY = static_cast<int>(ceil(minimoY));
        int finY = static_cast<int>(floor(maximoY));
        if (inicioY < 0) inicioY = 0;
        if (finY >= canvas.height) finY = canvas.height - 1;
        if (inicioY > finY) return;

        float *intersecciones = new float[cantidad];

        for (int y = inicioY; y <= finY; y++) {
            int cantidadIntersecciones = 0;
            for (int i = 0; i < cantidad; i++) {
                Vector2 a = vertices[i];
                Vector2 b = vertices[(i + 1) % cantidad];
                if ((a.y <= y && b.y > y) || (b.y <= y && a.y > y)) {
                    float proporcion = (static_cast<float>(y) - a.y) / (b.y - a.y);
                    float interseccion = a.x + proporcion * (b.x - a.x);
                    int indice = cantidadIntersecciones;
                    while (indice > 0 && intersecciones[indice - 1] > interseccion) {
                        intersecciones[indice] = intersecciones[indice - 1];
                        indice--;
                    }
                    intersecciones[indice] = interseccion;
                    cantidadIntersecciones++;
                }
            }

            for (int i = 0; i + 1 < cantidadIntersecciones; i += 2) {
                int inicioX = static_cast<int>(ceil(intersecciones[i]));
                int finX = static_cast<int>(floor(intersecciones[i + 1]));
                if (inicioX < 0) inicioX = 0;
                if (finX >= canvas.width) finX = canvas.width - 1;
                for (int x = inicioX; x <= finX; x++) {
                    escribirPixel(canvas, x, y, z, color);
                }
            }
        }
        delete[] intersecciones;
    }

    void trazarContorno(Image &canvas, const Vector2 vertices[], int cantidad,
                        float z, Color color) {
        if (cantidad < 2) return;

        for (int i = 0; i < cantidad; i++) {
            trazarLineaWu(canvas, vertices[i], vertices[(i + 1) % cantidad], z, color);
        }
    }

    int GetPixelesEvaluados() const { return pixelesEvaluados; }
    int GetPixelesEscritos() const { return pixelesEscritos; }
};
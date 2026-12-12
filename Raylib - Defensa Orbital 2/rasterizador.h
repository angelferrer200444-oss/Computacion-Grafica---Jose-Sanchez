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
        Vector2 *uvs;
        int cantidadVertices;
        float z;
        Color color;
        const Image *textura;
        bool conContorno;

        PoligonoPendiente(const Vector2 origen[], const Vector2 origenUvs[], int cantidad, float profundidad, Color colorPoligono, const Image *imgTextura, bool contorno)
            : vertices(new Vector2[cantidad]),
              uvs(origenUvs != nullptr ? new Vector2[cantidad] : nullptr),
              cantidadVertices(cantidad),
              z(profundidad),
              color(colorPoligono),
              textura(imgTextura),
              conContorno(contorno) {
            for (int i = 0; i < cantidadVertices; i++) {
                vertices[i] = origen[i];
                if (uvs != nullptr) {
                    uvs[i] = origenUvs[i];
                }
            }
        }

        ~PoligonoPendiente() {
            delete[] vertices;
            delete[] uvs;
        }

        PoligonoPendiente(const PoligonoPendiente &) = delete;
        PoligonoPendiente &operator=(const PoligonoPendiente &) = delete;
    };

    struct NodoPoligono { PoligonoPendiente poligono; NodoPoligono *siguiente;

        NodoPoligono(const Vector2 vertices[], const Vector2 uvs[], int cantidad, float z,
                     Color color, const Image *textura, bool conContorno)
            : poligono(vertices, uvs, cantidad, z, color, textura, conContorno),
              siguiente(nullptr) {}
    };

    struct InterseccionScanline {
        float x;
        float u;
        float v;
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

    Color muestrearTextura(const Image &textura, float u, float v) const {
        if (u < 0.0f) u = 0.0f;
        else if (u > 1.0f) u = 1.0f;
        if (v < 0.0f) v = 0.0f;
        else if (v > 1.0f) v = 1.0f;

        int tx = static_cast<int>(u * textura.width);
        int ty = static_cast<int>(v * textura.height);
        if (tx >= textura.width) tx = textura.width - 1;
        if (ty >= textura.height) ty = textura.height - 1;

        if (textura.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
            const unsigned char *bytes = static_cast<const unsigned char *>(textura.data);
            int idx = (ty * textura.width + tx) * 4;
            return { bytes[idx], bytes[idx + 1], bytes[idx + 2], bytes[idx + 3] };
        }
        return GetImageColor(textura, tx, ty);
    }

    Color aplicarTinte(Color texel, Color tinte) const {
        if (tinte.r == 255 && tinte.g == 255 && tinte.b == 255 && tinte.a == 255) {
            return texel;
        }
        return {
            static_cast<unsigned char>(texel.r * tinte.r / 255),
            static_cast<unsigned char>(texel.g * tinte.g / 255),
            static_cast<unsigned char>(texel.b * tinte.b / 255),
            texel.a
        };
    }

    void rellenarPoligono(Image &canvas, const PoligonoPendiente &poligono) {
        rellenarScanline(canvas, poligono.vertices, poligono.cantidadVertices,
                         poligono.z, poligono.color, poligono.uvs, poligono.textura);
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
        AgregarPoligono(vertices, nullptr, cantidad, z, nullptr, color, conContorno);
    }

    void AgregarPoligono(const Vector2 vertices[], const Vector2 uvs[], int cantidad, float z,
                         const Image *textura, Color tinte = WHITE, bool conContorno = false) {
        if (cantidad < 3) return;
        NodoPoligono *nuevo = new NodoPoligono(vertices, uvs, cantidad, z, tinte, textura, conContorno);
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

    void rellenarScanline(Image &canvas, const Vector2 vertices[], int cantidad, float z, Color color,
                          const Vector2 uvs[] = nullptr, const Image *textura = nullptr)
    {
        if (cantidad < 3) return;

        bool tieneTextura = (textura != nullptr && textura->data != nullptr &&
                             textura->width > 0 && textura->height > 0 && uvs != nullptr);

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

        InterseccionScanline *intersecciones = new InterseccionScanline[cantidad];

        for (int y = inicioY; y <= finY; y++) {
            int cantidadIntersecciones = 0;
            for (int i = 0; i < cantidad; i++) {
                int j = (i + 1) % cantidad;
                Vector2 a = vertices[i];
                Vector2 b = vertices[j];
                if ((a.y <= y && b.y > y) || (b.y <= y && a.y > y)) {
                    float proporcion = (static_cast<float>(y) - a.y) / (b.y - a.y);
                    InterseccionScanline interseccion = {
                        a.x + proporcion * (b.x - a.x),
                        tieneTextura ? (uvs[i].x + proporcion * (uvs[j].x - uvs[i].x)) : 0.0f,
                        tieneTextura ? (uvs[i].y + proporcion * (uvs[j].y - uvs[i].y)) : 0.0f
                    };
                    int indice = cantidadIntersecciones;
                    while (indice > 0 && intersecciones[indice - 1].x > interseccion.x) {
                        intersecciones[indice] = intersecciones[indice - 1];
                        indice--;
                    }
                    intersecciones[indice] = interseccion;
                    cantidadIntersecciones++;
                }
            }

            for (int i = 0; i + 1 < cantidadIntersecciones; i += 2) {
                const InterseccionScanline &izq = intersecciones[i];
                const InterseccionScanline &der = intersecciones[i + 1];
                int inicioX = static_cast<int>(ceil(izq.x));
                int finX = static_cast<int>(floor(der.x));
                if (inicioX < 0) inicioX = 0;
                if (finX >= canvas.width) finX = canvas.width - 1;

                if (!tieneTextura) {
                    for (int x = inicioX; x <= finX; x++) {
                        escribirPixel(canvas, x, y, z, color);
                    }
                } else {
                    float dx = der.x - izq.x;
                    for (int x = inicioX; x <= finX; x++) {
                        float alphaSpan = (dx > 1e-6f) ? (static_cast<float>(x) - izq.x) / dx : 0.0f;
                        float u = izq.u + alphaSpan * (der.u - izq.u);
                        float v = izq.v + alphaSpan * (der.v - izq.v);
                        Color texel = muestrearTextura(*textura, u, v);
                        if (texel.a < 128) continue;
                        escribirPixel(canvas, x, y, z, aplicarTinte(texel, color));
                    }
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

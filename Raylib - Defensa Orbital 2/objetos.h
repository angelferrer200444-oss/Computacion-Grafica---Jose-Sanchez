#include "raylib.h"
#include "rasterizador.h"
#include "HandmadeMath.h"
#include <math.h>

const int ANCHO = 800;
const int ALTO = 600;

HMM_Mat3 CrearMatrizModelo(float tx, float ty, float rotacion,
                           float sx, float sy) {
    HMM_Mat3 T = HMM_M3D(1.0f);
    T.Columns[2] = HMM_V3(tx, ty, 1.0f);

    float c = HMM_CosF(rotacion);
    float s = HMM_SinF(rotacion);
    HMM_Mat3 R = HMM_M3D(1.0f);
    R.Columns[0] = HMM_V3(c, s, 0.0f);
    R.Columns[1] = HMM_V3(-s, c, 0.0f);

    HMM_Mat3 S = HMM_M3D(1.0f);
    S.Columns[0] = HMM_V3(sx, 0.0f, 0.0f);
    S.Columns[1] = HMM_V3(0.0f, sy, 0.0f);

    return HMM_MulM3(T, HMM_MulM3(R, S));
}

Vector2 TransformarPunto(const HMM_Mat3 &matriz, Vector2 punto) {
    HMM_Vec3 transformado = HMM_MulM3V3(
        matriz, HMM_V3(punto.x, punto.y, 1.0f));
    return { transformado.X, transformado.Y };
}

class FondoEndor {
private:
    Image textura;

public:
    FondoEndor() {
        textura = {};
        textura = LoadImage("sprites/Endor.png");
        if (textura.data == nullptr) {
            textura = LoadImage(TextFormat("%ssprites/Endor.png", GetApplicationDirectory()));
        }
        if (textura.data == nullptr) {
            TraceLog(LOG_ERROR, "No se pudo cargar sprites/Endor.png");
            return;
        }
    }

    ~FondoEndor() {
        if (textura.data != nullptr) {
            UnloadImage(textura);
        }
    }

    FondoEndor(const FondoEndor &) = delete;
    FondoEndor &operator=(const FondoEndor &) = delete;

    void AgregarPoligonos(Rasterizador &rasterizador) const {
        if (textura.data == nullptr) return;

        static constexpr Vector2 GEOMETRIA_BASE[4] = {
            { -0.5f, -0.5f },
            {  0.5f, -0.5f },
            {  0.5f,  0.5f },
            { -0.5f,  0.5f }
        };

        float proporcionImagen = static_cast<float>(textura.width) / textura.height;
        float proporcionPantalla = static_cast<float>(ANCHO) / ALTO;
        float uMin = 0.0f;
        float uMax = 1.0f;
        float vMin = 0.0f;
        float vMax = 1.0f;

        if (proporcionImagen > proporcionPantalla) {
            float proporcionVisible = proporcionPantalla / proporcionImagen;
            uMin = (1.0f - proporcionVisible) * 0.5f;
            uMax = 1.0f - uMin;
        } else if (proporcionImagen < proporcionPantalla) {
            float proporcionVisible = proporcionImagen / proporcionPantalla;
            vMin = (1.0f - proporcionVisible) * 0.5f;
            vMax = 1.0f - vMin;
        }

        Vector2 uvs[4] = {
            { uMin, vMin },
            { uMax, vMin },
            { uMax, vMax },
            { uMin, vMax }
        };

        HMM_Mat3 M = CrearMatrizModelo(
            ANCHO * 0.5f, ALTO * 0.5f, 0.0f,
            static_cast<float>(ANCHO), static_cast<float>(ALTO));

        Vector2 vertices[4];
        for (int i = 0; i < 4; i++) {
            vertices[i] = TransformarPunto(M, GEOMETRIA_BASE[i]);
        }

        rasterizador.AgregarPoligono(vertices, uvs, 4, 0.0f, &textura, WHITE, false);
    }
};

class EscudoOrbital {
private:
    Vector2 centroOrbita;
    float radioOrbita;
    float theta;
    float velocidadAngular;
    Vector2 posicion;
    Vector2 escala;
    float rotacion;
    float radio;
    float z;
    Color color;

    static constexpr int VERTICES = 4;
    static constexpr int NUM_FRAMES = 3;
    static constexpr float ANCHO_FRAME = 30.0f;
    static constexpr float ALTO_FRAME = 24.0f;
    static constexpr float DURACION_FRAME = 0.10f;
    static constexpr float OFFSET_ANGULO_SPRITE = 0.65f;

    Image frames[NUM_FRAMES];
    int frameActual;
    float temporizadorAnimacion;

    void actualizarPosicionYRotacion() {
        posicion.x = centroOrbita.x + cosf(theta) * radioOrbita;
        posicion.y = centroOrbita.y + sinf(theta) * radioOrbita;
        rotacion = theta + OFFSET_ANGULO_SPRITE;
    }

    void cargarSprites() {
        for (int i = 0; i < NUM_FRAMES; i++) {
            frames[i] = {};
        }

        Image hoja = LoadImage("sprites/Princess Leia.png");
        if (hoja.data == nullptr) {
            hoja = LoadImage(TextFormat("%ssprites/Princess Leia.png", GetApplicationDirectory()));
        }
        if (hoja.data == nullptr) return;

        ImageFormat(&hoja, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        Color fondo = GetImageColor(hoja, 0, 0);
        ImageColorReplace(&hoja, fondo, BLANK);

        static constexpr Rectangle RECORTES[NUM_FRAMES] = {
            {  0.0f, 28.0f, ANCHO_FRAME, ALTO_FRAME },
            { 31.0f, 28.0f, ANCHO_FRAME, ALTO_FRAME },
            { 61.0f, 28.0f, ANCHO_FRAME, ALTO_FRAME }
        };
        for (int i = 0; i < NUM_FRAMES; i++) {
            frames[i] = ImageFromImage(hoja, RECORTES[i]);
        }
        UnloadImage(hoja);
    }

public:
    EscudoOrbital(float radioPx = 45.0f, float profundidadZ = 20.0f, Color col = WHITE, float distanciaOrbita = 160.0f, float velAngular = 2.8f) {
        centroOrbita = { static_cast<float>(ANCHO) * 0.5f, static_cast<float>(ALTO) * 0.5f };
        radioOrbita = distanciaOrbita;
        theta = -PI * 0.5f;
        velocidadAngular = velAngular;

        float factor = (radioPx * 2.0f) / ANCHO_FRAME;
        escala = { ANCHO_FRAME * factor, ALTO_FRAME * factor };
        radio = radioPx;
        z = profundidadZ;
        color = col;
        frameActual = 0;
        temporizadorAnimacion = 0.0f;
        actualizarPosicionYRotacion();
        cargarSprites();
    }

    ~EscudoOrbital() {
        for (int i = 0; i < NUM_FRAMES; i++) {
            if (frames[i].data != nullptr) {
                UnloadImage(frames[i]);
            }
        }
    }

    EscudoOrbital(const EscudoOrbital &) = delete;
    EscudoOrbital &operator=(const EscudoOrbital &) = delete;

    float GetZ() const { return z; }
    Vector2 GetPosicion() const { return posicion; }
    float GetRadio() const { return radio; }
    float GetTheta() const { return theta; }

    void Actualizar(float dt = 0.0f) {
        if (dt > 0.0f) {
            float direccionAngular = 0.0f;
            if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) {
                direccionAngular += 1.0f;
            }
            if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) {
                direccionAngular -= 1.0f;
            }

            theta += direccionAngular * velocidadAngular * dt;
            if (theta > 2.0f * PI) theta -= 2.0f * PI;
            else if (theta < -2.0f * PI) theta += 2.0f * PI;

            temporizadorAnimacion += dt;
            while (temporizadorAnimacion >= DURACION_FRAME) {
                temporizadorAnimacion -= DURACION_FRAME;
                frameActual = (frameActual + 1) % NUM_FRAMES;
            }
        }

        actualizarPosicionYRotacion();
    }

    void AgregarPoligonos(Rasterizador &rasterizador) const {
        static constexpr Vector2 GEOMETRIA_BASE[VERTICES] = {
            { -0.5f, -0.5f },
            {  0.5f, -0.5f },
            {  0.5f,  0.5f },
            { -0.5f,  0.5f }
        };
        static constexpr Vector2 UV_BASE[VERTICES] = {
            { 0.0f, 0.0f },
            { 1.0f, 0.0f },
            { 1.0f, 1.0f },
            { 0.0f, 1.0f }
        };

        HMM_Mat3 M = CrearMatrizModelo(
            posicion.x, posicion.y, rotacion, escala.x, escala.y);

        Vector2 vertices[VERTICES];
        for (int i = 0; i < VERTICES; i++) {
            vertices[i] = TransformarPunto(M, GEOMETRIA_BASE[i]);
        }

        if (frames[frameActual].data != nullptr) {
            rasterizador.AgregarPoligono(
                vertices, UV_BASE, VERTICES, z, &frames[frameActual], color, false);
        } else {
            rasterizador.AgregarPoligono(vertices, VERTICES, z, GREEN);
        }
    }
};

class Proyectiles {
private:
    struct Proyectil {
        bool activo;
        Vector2 posicion;
        Vector2 direccion;
    };

    static constexpr int MAX_PROYECTILES = 64;
    static constexpr float VELOCIDAD = 480.0f;
    static constexpr float ANCHO_PROYECTIL = 28.0f;
    static constexpr float ALTO_PROYECTIL = 12.0f;
    static constexpr float PROFUNDIDAD = 24.0f;

    Proyectil lista[MAX_PROYECTILES];
    Image textura;

    void cargarTextura() {
        textura = {};
        Image hoja = LoadImage("sprites/Battle Droid.png");
        if (hoja.data == nullptr) {
            hoja = LoadImage(TextFormat("%ssprites/Battle Droid.png", GetApplicationDirectory()));
        }
        if (hoja.data == nullptr) {
            TraceLog(LOG_ERROR, "No se pudo cargar Battle Droid.png para los proyectiles");
            return;
        }

        ImageFormat(&hoja, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        Color fondo = GetImageColor(hoja, 0, 0);
        ImageColorReplace(&hoja, fondo, BLANK);
        textura = ImageFromImage(hoja, { 407.0f, 167.0f, 18.0f, 8.0f });
        UnloadImage(hoja);
    }

public:
    Proyectiles() {
        for (int i = 0; i < MAX_PROYECTILES; i++) {
            lista[i] = {};
        }
        cargarTextura();
    }

    ~Proyectiles() {
        if (textura.data != nullptr) {
            UnloadImage(textura);
        }
    }

    Proyectiles(const Proyectiles &) = delete;
    Proyectiles &operator=(const Proyectiles &) = delete;

    float GetRadioColision() const { return ANCHO_PROYECTIL * 0.5f; }

    void Disparar(const EscudoOrbital &escudo) {
        if (textura.data == nullptr) return;

        for (int i = 0; i < MAX_PROYECTILES; i++) {
            if (lista[i].activo) continue;

            float theta = escudo.GetTheta();
            Vector2 direccion = { cosf(theta), sinf(theta) };
            float distanciaSalida = escudo.GetRadio() + ALTO_PROYECTIL;
            Vector2 posicionEscudo = escudo.GetPosicion();

            lista[i] = {
                true,
                {
                    posicionEscudo.x + direccion.x * distanciaSalida,
                    posicionEscudo.y + direccion.y * distanciaSalida
                },
                direccion
            };
            return;
        }
    }

    void Actualizar(float dt) {
        for (int i = 0; i < MAX_PROYECTILES; i++) {
            Proyectil &proyectil = lista[i];
            if (!proyectil.activo) continue;

            proyectil.posicion.x += proyectil.direccion.x * VELOCIDAD * dt;
            proyectil.posicion.y += proyectil.direccion.y * VELOCIDAD * dt;
            if (proyectil.posicion.x < -ANCHO_PROYECTIL ||
                proyectil.posicion.x > ANCHO + ANCHO_PROYECTIL ||
                proyectil.posicion.y < -ALTO_PROYECTIL ||
                proyectil.posicion.y > ALTO + ALTO_PROYECTIL) {
                proyectil.activo = false;
            }
        }
    }

    void AgregarPoligonos(Rasterizador &rasterizador) const {
        static constexpr Vector2 GEOMETRIA_BASE[4] = {
            { -0.5f, -0.5f },
            {  0.5f, -0.5f },
            {  0.5f,  0.5f },
            { -0.5f,  0.5f }
        };
        static constexpr Vector2 UV_BASE[4] = {
            { 0.0f, 0.0f },
            { 1.0f, 0.0f },
            { 1.0f, 1.0f },
            { 0.0f, 1.0f }
        };

        if (textura.data == nullptr) return;

        for (int i = 0; i < MAX_PROYECTILES; i++) {
            const Proyectil &proyectil = lista[i];
            if (!proyectil.activo) continue;

            float theta = atan2f(proyectil.direccion.y, proyectil.direccion.x) + PI;
            HMM_Mat3 M = CrearMatrizModelo(
                proyectil.posicion.x, proyectil.posicion.y, theta,
                ANCHO_PROYECTIL, ALTO_PROYECTIL);

            Vector2 vertices[4];
            for (int j = 0; j < 4; j++) {
                vertices[j] = TransformarPunto(M, GEOMETRIA_BASE[j]);
            }

            rasterizador.AgregarPoligono(
                vertices, UV_BASE, 4, PROFUNDIDAD, &textura, WHITE, false);
        }
    }

    friend class SistemaColisiones;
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
    Image texturaR2;
    Image texturaBB8;

    float factorEscalaZ(float z) const {
        return 4.0f / (z + 2.0f);
    }

    float factorTexturaBase(const RectNebulosa &nebulosa, const Image &textura) const {
        float escala = factorEscalaZ(nebulosa.z);
        return fminf(
            nebulosa.anchoBase * escala / textura.width,
            nebulosa.altoBase * escala / textura.height);
    }

    void prepararTextura(Image &textura, Color colorFondo, const char *nombre) {
        ImageFormat(&textura, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        if (textura.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
            TraceLog(LOG_ERROR, "No se pudo preparar el canal alfa de %s", nombre);
            UnloadImage(textura);
            textura = {};
            return;
        }
        ImageColorReplace(&textura, colorFondo, BLANK);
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

    void agregarUna(const RectNebulosa &nebulosa, Rasterizador &rasterizador, const Image *textura = nullptr, float escalaRelativa = 0.3f) const {
        float escala = factorEscalaZ(nebulosa.z);
        float anchoActual = nebulosa.anchoBase * escala;
        float altoActual = nebulosa.altoBase * escala;
        float yCentrada = (static_cast<float>(ALTO) - altoActual) * 0.5f;

        if (textura == nullptr || textura->data == nullptr) {
            Vector2 vertices[4] = {
                { nebulosa.x, yCentrada },
                { nebulosa.x + anchoActual, yCentrada },
                { nebulosa.x + anchoActual, yCentrada + altoActual },
                { nebulosa.x, yCentrada + altoActual }
            };
            rasterizador.AgregarPoligono(vertices, 4, nebulosa.z, nebulosa.color);
            return;
        }

        static constexpr Vector2 GEOMETRIA_BASE[4] = {
            { -0.5f, -0.5f },
            {  0.5f, -0.5f },
            {  0.5f,  0.5f },
            { -0.5f,  0.5f }
        };
        static constexpr Vector2 UV_BASE[4] = {
            { 0.0f, 0.0f },
            { 1.0f, 0.0f },
            { 1.0f, 1.0f },
            { 0.0f, 1.0f }
        };

        float factorTextura = factorTexturaBase(nebulosa, *textura) * escalaRelativa;
        float ancho = textura->width * factorTextura;
        float alto = textura->height * factorTextura;
        float centroX = nebulosa.x + anchoActual * 0.5f;
        float centroY = yCentrada + altoActual * 0.5f;
        HMM_Mat3 M = CrearMatrizModelo(centroX, centroY, 0.0f, ancho, alto);

        Vector2 vertices[4] = {
            TransformarPunto(M, GEOMETRIA_BASE[0]),
            TransformarPunto(M, GEOMETRIA_BASE[1]),
            TransformarPunto(M, GEOMETRIA_BASE[2]),
            TransformarPunto(M, GEOMETRIA_BASE[3])
        };
        rasterizador.AgregarPoligono(
            vertices, UV_BASE, 4, nebulosa.z, textura, WHITE, false);
    }

public:
    Nebulosas(float anchoRect = 170.0f, float altoRect = 260.0f, float velocidad = 120.0f,
              Color colIzq = PURPLE, Color colDer = SKYBLUE) {
        texturaR2 = {};
        texturaBB8 = {};
        izq = { 20.0f, 0.0f, anchoRect, altoRect, -1.0f, velocidad, 2.0f, colIzq };
        der = { static_cast<float>(ANCHO) - anchoRect - 20.0f, 0.0f,
                anchoRect, altoRect, 1.0f, velocidad, 5.0f, colDer };

        Image hojaR2 = LoadImage("sprites/r2.png");
        if (hojaR2.data == nullptr) {
            hojaR2 = LoadImage(
                TextFormat("%ssprites/r2.png", GetApplicationDirectory()));
        }
        if (hojaR2.data == nullptr) {
            TraceLog(LOG_ERROR, "No se pudo cargar sprites/r2.png");
            return;
        }

        texturaR2 = ImageFromImage(hojaR2, { 4.0f, 42.0f, 21.0f, 29.0f });
        UnloadImage(hojaR2);
        if (texturaR2.data == nullptr) {
            TraceLog(LOG_ERROR, "No se pudo recortar el fotograma de R2");
        } else {
            prepararTextura(texturaR2, { 37, 102, 26, 255 }, "R2");
        }

        Image hojaBB8 = LoadImage("sprites/BB-8.png");
        if (hojaBB8.data == nullptr) {
            hojaBB8 = LoadImage(
                TextFormat("%ssprites/BB-8.png", GetApplicationDirectory()));
        }
        if (hojaBB8.data == nullptr) {
            TraceLog(LOG_ERROR, "No se pudo cargar sprites/BB-8.png");
        } else {
            texturaBB8 = ImageFromImage(hojaBB8, { 30.0f, 4.0f, 16.0f, 29.0f });
            UnloadImage(hojaBB8);
            if (texturaBB8.data == nullptr) {
                TraceLog(LOG_ERROR, "No se pudo recortar el segundo bloque de BB-8");
            } else {
                prepararTextura(texturaBB8, { 255, 0, 0, 255 }, "BB-8");
            }
        }
    }

    ~Nebulosas() {
        if (texturaR2.data != nullptr) {
            UnloadImage(texturaR2);
        }
        if (texturaBB8.data != nullptr) {
            UnloadImage(texturaBB8);
        }
    }

    Nebulosas(const Nebulosas &) = delete;
    Nebulosas &operator=(const Nebulosas &) = delete;

    void Actualizar(float dt) {
        actualizarUna(izq, dt);
        actualizarUna(der, dt);
    }

    void AgregarPoligonos(Rasterizador &rasterizador) const {
        float escalaRelativaBB8 = 0.3f;
        if (texturaBB8.data != nullptr && texturaR2.data != nullptr) {
            float altoBaseBB8 = factorTexturaBase(izq, texturaBB8) * texturaBB8.height;
            float altoBaseR2 = factorTexturaBase(der, texturaR2) * texturaR2.height;
            if (altoBaseBB8 > 0.0f) {
                escalaRelativaBB8 = altoBaseR2 * 0.3f / altoBaseBB8;
            }
        }
        agregarUna(izq, rasterizador, &texturaBB8, escalaRelativaBB8);
        agregarUna(der, rasterizador, &texturaR2, 0.35f);
    }
};

class EstacionCentral {
private:
    float lado;
    float z;
    Rectangle destino;
    Color colorBase;
    bool enContacto;
    Image textura;

public:
    EstacionCentral(float ladoPx = 140.0f, float profundidadZ = 10.0f, Color col = GOLD) {
        lado = ladoPx;
        z = profundidadZ;
        colorBase = col;
        enContacto = false;
        textura = {};

        destino = {
            (static_cast<float>(ANCHO) - lado) * 0.5f,
            (static_cast<float>(ALTO) - lado) * 0.5f,
            lado,
            lado
        };

        Image hoja = LoadImage("sprites/base.png");
        if (hoja.data == nullptr) {
            hoja = LoadImage(TextFormat("%ssprites/base.png", GetApplicationDirectory()));
        }
        if (hoja.data == nullptr) {
            TraceLog(LOG_ERROR, "No se pudo cargar base.png");
            return;
        }

        textura = ImageFromImage(hoja, { 327.0f, 279.0f, 145.0f, 115.0f });
        UnloadImage(hoja);
        if (textura.data == nullptr) {
            TraceLog(LOG_ERROR, "No se pudo recortar la textura de la base");
        }
    }

    ~EstacionCentral() {
        if (textura.data != nullptr) {
            UnloadImage(textura);
        }
    }

    EstacionCentral(const EstacionCentral &) = delete;
    EstacionCentral &operator=(const EstacionCentral &) = delete;

    Rectangle GetLimites() const { return destino; }

    void EstablecerContacto(bool contacto) {
        if (enContacto == contacto) return;
        enContacto = contacto;
    }

    void AgregarPoligonos(Rasterizador &rasterizador) const {
        static constexpr Vector2 GEOMETRIA_BASE[4] = {
            { -0.5f, -0.5f },
            {  0.5f, -0.5f },
            {  0.5f,  0.5f },
            { -0.5f,  0.5f }
        };
        static constexpr Vector2 UV_BASE[4] = {
            { 0.0f, 0.0f },
            { 1.0f, 0.0f },
            { 1.0f, 1.0f },
            { 0.0f, 1.0f }
        };

        if (textura.data == nullptr) {
            Vector2 verticesFallback[4] = {
                { destino.x, destino.y },
                { destino.x + destino.width, destino.y },
                { destino.x + destino.width, destino.y + destino.height },
                { destino.x, destino.y + destino.height }
            };
            rasterizador.AgregarPoligono(
                verticesFallback, 4, z, enContacto ? ORANGE : colorBase);
            return;
        }

        float factor = fminf(
            destino.width / textura.width, destino.height / textura.height);
        float ancho = textura.width * factor;
        float alto = textura.height * factor;
        float centroX = destino.x + destino.width * 0.5f;
        float centroY = destino.y + destino.height * 0.5f;

        HMM_Mat3 M = CrearMatrizModelo(centroX, centroY, 0.0f, ancho, alto);

        Vector2 vertices[4];
        for (int i = 0; i < 4; i++) {
            vertices[i] = TransformarPunto(M, GEOMETRIA_BASE[i]);
        }

        rasterizador.AgregarPoligono(
            vertices, UV_BASE, 4, z, &textura, enContacto ? ORANGE : WHITE, false);
    }
};

class BarraDeVida {
private:
    static constexpr int CANTIDAD_ESTADOS = 4;
    static constexpr float ANCHO_BARRA = 240.0f;
    static constexpr float ALTO_BARRA = 45.0f;
    static constexpr float MARGEN = 20.0f;
    static constexpr float PROFUNDIDAD = 100.0f;

    Image estados[CANTIDAD_ESTADOS];
    int impactos;

    void cargarTexturas() {
        for (int i = 0; i < CANTIDAD_ESTADOS; i++) {
            estados[i] = {};
        }

        Image hoja = LoadImage("sprites/BarraDeVida.png");
        if (hoja.data == nullptr) {
            hoja = LoadImage(TextFormat("%ssprites/BarraDeVida.png", GetApplicationDirectory()));
        }
        if (hoja.data == nullptr) {
            TraceLog(LOG_ERROR, "No se pudo cargar BarraDeVida.png");
            return;
        }

        static constexpr Rectangle RECORTES[CANTIDAD_ESTADOS] = {
            { 14.0f, 17.0f, 162.0f, 30.0f },
            { 206.0f, 81.0f, 162.0f, 30.0f },
            { 14.0f, 145.0f, 162.0f, 30.0f },
            { 398.0f, 209.0f, 162.0f, 30.0f }
        };
        for (int i = 0; i < CANTIDAD_ESTADOS; i++) {
            estados[i] = ImageFromImage(hoja, RECORTES[i]);
        }
        UnloadImage(hoja);
    }

public:
    BarraDeVida() : impactos(0) {
        cargarTexturas();
    }

    ~BarraDeVida() {
        for (int i = 0; i < CANTIDAD_ESTADOS; i++) {
            if (estados[i].data != nullptr) {
                UnloadImage(estados[i]);
            }
        }
    }

    BarraDeVida(const BarraDeVida &) = delete;
    BarraDeVida &operator=(const BarraDeVida &) = delete;

    void RecibirImpacto() {
        if (impactos < CANTIDAD_ESTADOS - 1) {
            impactos++;
        }
    }

    bool EstaDerrotado() const {
        return impactos >= CANTIDAD_ESTADOS - 1;
    }

    int GetImpactos() const {
        return impactos;
    }

    void AgregarPoligonos(Rasterizador &rasterizador) const {
        const Image &textura = estados[impactos];
        if (textura.data == nullptr) return;

        static constexpr Vector2 GEOMETRIA_BASE[4] = {
            { -0.5f, -0.5f },
            {  0.5f, -0.5f },
            {  0.5f,  0.5f },
            { -0.5f,  0.5f }
        };
        static constexpr Vector2 UV_BASE[4] = {
            { 0.0f, 0.0f },
            { 1.0f, 0.0f },
            { 1.0f, 1.0f },
            { 0.0f, 1.0f }
        };

        Vector2 centro = {
            static_cast<float>(ANCHO) - MARGEN - ANCHO_BARRA * 0.5f,
            MARGEN + ALTO_BARRA * 0.5f
        };
        HMM_Mat3 M = CrearMatrizModelo(
            centro.x, centro.y, 0.0f, ANCHO_BARRA, ALTO_BARRA);

        Vector2 vertices[4];
        for (int i = 0; i < 4; i++) {
            vertices[i] = TransformarPunto(M, GEOMETRIA_BASE[i]);
        }

        rasterizador.AgregarPoligono(
            vertices, UV_BASE, 4, PROFUNDIDAD, &textura, WHITE, false);
    }
};

class Asteroides {
private:
    static constexpr int VERTICES = 4;
    static constexpr float ANCHO_FRAME_DROID = 47.0f;
    static constexpr float ALTO_FRAME_DROID = 55.0f;
    static constexpr float VELOCIDAD_BATTLE_DROID = 75.0f;

    enum class TipoFigura {
        CUADRADO,
        CIRCULO
    };

    struct Asteroide {
        bool activo;
        TipoFigura tipo;
        bool esBattleDroid;
        bool formaAbierta;
        bool transformando;
        Vector2 posicion;
        Vector2 dir;
        float velocidad;
        float rotacion;
        float velocidadRotacion;
        float tamano; 
        float z;      
        float temporizadorTransformacion;
        bool esperandoRespawn;
        float temporizadorRespawn;
        bool colisionEstacionRegistrada;
    };

    static constexpr int MAX_ASTEROIDES = 8;
    static constexpr int CANTIDAD_INICIAL = 4;
    static constexpr float DURACION_TRANSFORMACION = 0.25f;
    static constexpr float DURACION_IMPACTO = 0.25f;
    static constexpr int META_DESTRUCCIONES = 50;

    Asteroide lista[MAX_ASTEROIDES];
    float temporizadorSpawn;
    float intervaloSpawn;
    int destruidosPorEscudo;
    int destruidosPorProyectil;
    int colisionesEstacion;
    Image spriteDroid;
    Image spriteDroidCompacto;
    Image spriteTransformacionDroid;
    Image spriteBattleDroid;
    Image spriteExplosion;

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
        a.esperandoRespawn = false;
        a.temporizadorRespawn = 0.0f;
        a.colisionEstacionRegistrada = false;
        a.z = (GetRandomValue(0, 1) == 0) ? 7.0f : 15.0f;
        a.velocidad = static_cast<float>(GetRandomValue(50, 100));
        a.esBattleDroid = a.velocidad > VELOCIDAD_BATTLE_DROID;
        a.formaAbierta = false;
        a.transformando = false;
        a.temporizadorTransformacion = 0.0f;
        a.rotacion = 0.0f;
        a.velocidadRotacion = a.esBattleDroid
            ? 0.0f
            : (GetRandomValue(0, 1) == 0 ? -1.0f : 1.0f) * 4.0f * PI;
        a.posicion = generarPosicionBorde(a.tamano + 6.0f);
        a.dir = calcularDireccionHaciaCentro(a.posicion);
    }

    void cargarSprites() {
        spriteDroid = {};
        spriteDroidCompacto = {};
        spriteTransformacionDroid = {};
        spriteBattleDroid = {};
        spriteExplosion = {};

        Image hoja = LoadImage("sprites/Destroyer-Droid.png");
        if (hoja.data == nullptr) {
            hoja = LoadImage(TextFormat("%ssprites/Destroyer-Droid.png", GetApplicationDirectory()));
        }
        if (hoja.data == nullptr) {
            TraceLog(LOG_ERROR, "No se pudo cargar Destroyer-Droid.png");
            return;
        }

        ImageFormat(&hoja, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        Color fondo = GetImageColor(hoja, 0, 0);
        ImageColorReplace(&hoja, fondo, BLANK);
        spriteDroidCompacto = ImageFromImage(hoja, { 19.0f, 11.0f, 42.0f, 45.0f });
        spriteTransformacionDroid = ImageFromImage(
            hoja, { 172.0f, 5.0f, 57.0f, 53.0f });
        spriteDroid = ImageFromImage(hoja, { 15.0f, 131.0f, ANCHO_FRAME_DROID, ALTO_FRAME_DROID });
        UnloadImage(hoja);

        Image hojaBattle = LoadImage("sprites/Battle Droid.png");
        if (hojaBattle.data == nullptr) {
            hojaBattle = LoadImage(TextFormat("%ssprites/Battle Droid.png", GetApplicationDirectory()));
        }
        if (hojaBattle.data == nullptr) {
            TraceLog(LOG_ERROR, "No se pudo cargar Battle Droid.png");
            return;
        }

        ImageFormat(&hojaBattle, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        fondo = GetImageColor(hojaBattle, 0, 0);
        ImageColorReplace(&hojaBattle, fondo, BLANK);
        spriteBattleDroid = ImageFromImage(hojaBattle, { 10.0f, 6.0f, 34.0f, 58.0f });
        UnloadImage(hojaBattle);

        Image hojaLeia = LoadImage("sprites/Princess Leia.png");
        if (hojaLeia.data == nullptr) {
            hojaLeia = LoadImage(
                TextFormat("%ssprites/Princess Leia.png", GetApplicationDirectory()));
        }
        if (hojaLeia.data == nullptr) {
            TraceLog(LOG_ERROR, "No se pudo cargar Princess Leia.png para la explosion");
            return;
        }

        ImageFormat(&hojaLeia, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        Color fondoLeia = GetImageColor(hojaLeia, 0, 0);
        ImageColorReplace(&hojaLeia, fondoLeia, BLANK);
        spriteExplosion = ImageFromImage(hojaLeia, { 32.0f, 52.0f, 33.0f, 30.0f });
        UnloadImage(hojaLeia);
        if (spriteExplosion.data == nullptr) {
            TraceLog(LOG_ERROR, "No se pudo recortar la segunda explosion de Princess Leia.png");
        }
    }

    const Image &texturaDe(const Asteroide &a) const {
        if (a.esperandoRespawn) return spriteExplosion;
        if (a.esBattleDroid) return spriteBattleDroid;
        if (a.transformando) return spriteTransformacionDroid;
        return a.formaAbierta ? spriteDroid : spriteDroidCompacto;
    }

    void obtenerVerticesTransformados(const Asteroide &a,
                                      Vector2 vertices[VERTICES]) const {
        static constexpr Vector2 GEOMETRIA_BASE[VERTICES] = {
            { -0.5f, -0.5f },
            {  0.5f, -0.5f },
            {  0.5f,  0.5f },
            { -0.5f,  0.5f }
        };

        const Image &textura = texturaDe(a);
        float ancho = a.tamano;
        float alto = a.tamano;
        if (textura.data != nullptr && textura.width > 0 && textura.height > 0) {
            float anchoMaximo = a.tamano * 4.0f;
            float altoMaximo = a.tamano * 2.0f;
            float factorTextura = fminf(
                anchoMaximo / textura.width, altoMaximo / textura.height);
            ancho = textura.width * factorTextura;
            alto = textura.height * factorTextura;
        }

        float progreso = 1.0f;
        if (a.transformando) {
            progreso = 1.0f -
                a.temporizadorTransformacion / DURACION_TRANSFORMACION;
            if (progreso < 0.0f) progreso = 0.0f;
            else if (progreso > 1.0f) progreso = 1.0f;
            float escalaTransformacion = 1.0f + 0.08f * progreso;
            ancho *= escalaTransformacion;
            alto *= escalaTransformacion;
        } else if (a.esperandoRespawn) {
            progreso = 1.0f - a.temporizadorRespawn / DURACION_IMPACTO;
            if (progreso < 0.0f) progreso = 0.0f;
            else if (progreso > 1.0f) progreso = 1.0f;
            float escalaExplosion = 1.0f + 0.12f * progreso;
            ancho *= escalaExplosion;
            alto *= escalaExplosion;
        }

        float rotacion = (!a.esBattleDroid && !a.formaAbierta &&
                          !a.transformando && !a.esperandoRespawn)
            ? a.rotacion
            : 0.0f;
        HMM_Mat3 M = CrearMatrizModelo(
            a.posicion.x, a.posicion.y, rotacion, ancho, alto);
        for (int i = 0; i < VERTICES; i++) {
            vertices[i] = TransformarPunto(M, GEOMETRIA_BASE[i]);
        }
    }

    void agregarUno(const Asteroide &a, Rasterizador &rasterizador) const {
        if (!a.activo) return;

        const Image &textura = texturaDe(a);
        if (textura.data == nullptr) return;

        static constexpr Vector2 UV_BASE[VERTICES] = {
            { 0.0f, 0.0f },
            { 1.0f, 0.0f },
            { 1.0f, 1.0f },
            { 0.0f, 1.0f }
        };

        Vector2 vertices[VERTICES];
        obtenerVerticesTransformados(a, vertices);

        rasterizador.AgregarPoligono(
            vertices, UV_BASE, VERTICES, a.z, &textura, WHITE, false);
    }

public:
    Asteroides(float tamBase = 42.0f, float intervaloSeg = 2.4f) {
        temporizadorSpawn = 0.0f;
        intervaloSpawn = intervaloSeg;
        destruidosPorEscudo = 0;
        destruidosPorProyectil = 0;
        colisionesEstacion = 0;
        cargarSprites();

        for (int i = 0; i < MAX_ASTEROIDES; i++) {
            lista[i].activo = false;
            lista[i].tamano = tamBase;
            lista[i].esBattleDroid = false;
            lista[i].formaAbierta = false;
            lista[i].transformando = false;
            lista[i].rotacion = 0.0f;
            lista[i].velocidadRotacion = 0.0f;
            lista[i].temporizadorTransformacion = 0.0f;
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

    ~Asteroides() {
        if (spriteDroid.data != nullptr) {
            UnloadImage(spriteDroid);
        }
        if (spriteDroidCompacto.data != nullptr) {
            UnloadImage(spriteDroidCompacto);
        }
        if (spriteTransformacionDroid.data != nullptr) {
            UnloadImage(spriteTransformacionDroid);
        }
        if (spriteBattleDroid.data != nullptr) {
            UnloadImage(spriteBattleDroid);
        }
        if (spriteExplosion.data != nullptr) {
            UnloadImage(spriteExplosion);
        }
    }

    Asteroides(const Asteroides &) = delete;
    Asteroides &operator=(const Asteroides &) = delete;

    int GetDestruidosPorEscudo() const { return destruidosPorEscudo; }
    int GetDestruidosPorProyectil() const { return destruidosPorProyectil; }
    int GetColisionesEstacion() const { return colisionesEstacion; }
    int GetMetaDestrucciones() const { return META_DESTRUCCIONES; }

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

            if (lista[i].transformando) {
                lista[i].temporizadorTransformacion -= dt;
                if (lista[i].temporizadorTransformacion <= 0.0f) {
                    lista[i].temporizadorTransformacion = 0.0f;
                    lista[i].transformando = false;
                }
            }

            lista[i].posicion.x += lista[i].dir.x * lista[i].velocidad * dt;
            lista[i].posicion.y += lista[i].dir.y * lista[i].velocidad * dt;
            if (!lista[i].formaAbierta && !lista[i].esBattleDroid) {
                lista[i].rotacion += lista[i].velocidadRotacion * dt;
                if (lista[i].rotacion > 2.0f * PI) {
                    lista[i].rotacion -= 2.0f * PI;
                } else if (lista[i].rotacion < -2.0f * PI) {
                    lista[i].rotacion += 2.0f * PI;
                }
            }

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

class Vader {
private:
    static constexpr float DURACION_GOLPE = 0.25f;
    static constexpr float ESCALA_EXPANSION_MUERTE = 0.12f;
    static constexpr float VELOCIDAD = 12.0f;
    static constexpr float ANCHO_MAXIMO = 84.0f;
    static constexpr float ALTO_MAXIMO = 132.0f;
    static constexpr float PROFUNDIDAD = 18.0f;

    enum class Estado {
        INTACTO,
        DANADO_1,
        DANADO_2,
        ANIMANDO_GOLPE,
        ANIMANDO_MUERTE,
        DERROTADO
    };

    Image fotogramaInicial;
    Image fotogramaDanado1;
    Image fotogramaAnimacionGolpe;
    Image fotogramaDanado2;
    Image fotogramaDorado;
    Estado estado;
    int impactos;
    float temporizador;
    Vector2 posicion;
    Vector2 direccion;
    float ancho;
    float alto;
    bool colisionEstacionRegistrada;
    bool colisionEscudoRegistrada;

    float factorExpansionMuerte() const {
        float progreso = 0.0f;
        if (estado == Estado::ANIMANDO_MUERTE) {
            progreso = temporizador / DURACION_GOLPE;
        } else if (estado == Estado::DERROTADO) {
            progreso = 1.0f;
        }
        if (progreso < 0.0f) progreso = 0.0f;
        else if (progreso > 1.0f) progreso = 1.0f;
        return 1.0f + ESCALA_EXPANSION_MUERTE * progreso;
    }

    void establecerDimensiones(const Image &imagen) {
        if (imagen.data == nullptr || imagen.width <= 0 || imagen.height <= 0) {
            ancho = ANCHO_MAXIMO;
            alto = ALTO_MAXIMO;
            return;
        }
        float factor = fminf(
            ANCHO_MAXIMO / static_cast<float>(imagen.width),
            ALTO_MAXIMO / static_cast<float>(imagen.height));
        ancho = imagen.width * factor;
        alto = imagen.height * factor;
    }

    const Image &fotogramaActual() const {
        switch (estado) {
            case Estado::INTACTO: return fotogramaInicial;
            case Estado::DANADO_1: return fotogramaDanado1;
            case Estado::DANADO_2: return fotogramaDanado2;
            case Estado::ANIMANDO_GOLPE: return fotogramaAnimacionGolpe;
            case Estado::ANIMANDO_MUERTE: return fotogramaDorado;
            case Estado::DERROTADO: return fotogramaDorado;
        }
        return fotogramaInicial;
    }

    Rectangle obtenerLimites() const {
        float escala = factorExpansionMuerte();
        float anchoActual = ancho * escala;
        float altoActual = alto * escala;
        return {
            posicion.x - anchoActual * 0.5f,
            posicion.y - altoActual * 0.5f,
            anchoActual,
            altoActual
        };
    }

    void cargarSprites() {
        fotogramaInicial = {};
        fotogramaDanado1 = {};
        fotogramaAnimacionGolpe = {};
        fotogramaDanado2 = {};
        fotogramaDorado = {};

        Image hoja = LoadImage(
            "sprites/SNES_Super_Star_Wars_The_Empire_Strikes_Back_Bosses_Darth_Vader.png");
        if (hoja.data == nullptr) {
            hoja = LoadImage(TextFormat(
                "%ssprites/SNES_Super_Star_Wars_The_Empire_Strikes_Back_Bosses_Darth_Vader.png",
                GetApplicationDirectory()));
        }
        if (hoja.data == nullptr) {
            TraceLog(LOG_ERROR, "No se pudo cargar la hoja de sprites de Darth Vader");
            return;
        }

        ImageFormat(&hoja, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        Color fondo = GetImageColor(hoja, 0, 0);
        ImageColorReplace(&hoja, fondo, BLANK);
        fotogramaInicial = ImageFromImage(hoja, { 52.0f, 7.0f, 34.0f, 64.0f });
        fotogramaDanado1 = ImageFromImage(hoja, { 238.0f, 7.0f, 50.0f, 65.0f });
        fotogramaAnimacionGolpe = ImageFromImage(hoja, { 288.0f, 5.0f, 42.0f, 67.0f });
        fotogramaDanado2 = ImageFromImage(hoja, { 330.0f, 5.0f, 51.0f, 68.0f });

        fotogramaDorado = ImageFromImage(hoja, { 408.0f, 658.0f, 84.0f, 66.0f });
        UnloadImage(hoja);

        establecerDimensiones(fotogramaInicial);
        if (fotogramaInicial.data == nullptr || fotogramaDanado1.data == nullptr ||
            fotogramaAnimacionGolpe.data == nullptr || fotogramaDanado2.data == nullptr ||
            fotogramaDorado.data == nullptr) {
            TraceLog(LOG_ERROR, "No se pudieron recortar los fotogramas de Darth Vader");
        }
    }

public:
    Vader()
        : estado(Estado::INTACTO),
          impactos(0),
          temporizador(0.0f),
          posicion({ 0.0f, 0.0f }),
          direccion({ 0.0f, 0.0f }),
          ancho(ANCHO_MAXIMO),
          alto(ALTO_MAXIMO),
          colisionEstacionRegistrada(false),
          colisionEscudoRegistrada(false) {
        int borde = GetRandomValue(0, 3);
        switch (borde) {
            case 0:
                posicion = { -ANCHO_MAXIMO, static_cast<float>(GetRandomValue(0, ALTO)) };
                break;
            case 1:
                posicion = { ANCHO + ANCHO_MAXIMO, static_cast<float>(GetRandomValue(0, ALTO)) };
                break;
            case 2:
                posicion = { static_cast<float>(GetRandomValue(0, ANCHO)), -ALTO_MAXIMO };
                break;
            default:
                posicion = { static_cast<float>(GetRandomValue(0, ANCHO)), ALTO + ALTO_MAXIMO };
                break;
        }
        float dx = ANCHO * 0.5f - posicion.x;
        float dy = ALTO * 0.5f - posicion.y;
        float longitud = sqrtf(dx * dx + dy * dy);
        direccion = longitud > 0.0f
            ? Vector2{ dx / longitud, dy / longitud }
            : Vector2{ 1.0f, 0.0f };
        cargarSprites();
    }

    ~Vader() {
        if (fotogramaInicial.data != nullptr) UnloadImage(fotogramaInicial);
        if (fotogramaDanado1.data != nullptr) UnloadImage(fotogramaDanado1);
        if (fotogramaAnimacionGolpe.data != nullptr) UnloadImage(fotogramaAnimacionGolpe);
        if (fotogramaDanado2.data != nullptr) UnloadImage(fotogramaDanado2);
        if (fotogramaDorado.data != nullptr) UnloadImage(fotogramaDorado);
    }

    Vader(const Vader &) = delete;
    Vader &operator=(const Vader &) = delete;

    int GetImpactos() const { return impactos; }
    bool EstaDerrotado() const { return estado == Estado::DERROTADO; }
    Rectangle GetLimites() const { return obtenerLimites(); }

    bool RegistrarContactoEstacion(bool contacto) {
        if (!contacto) {
            colisionEstacionRegistrada = false;
            return false;
        }
        if (colisionEstacionRegistrada) return false;
        colisionEstacionRegistrada = true;
        return true;
    }

    bool RegistrarContactoEscudo(bool contacto) {
        if (!contacto) {
            colisionEscudoRegistrada = false;
            return false;
        }
        if (colisionEscudoRegistrada) return false;
        if (estado == Estado::ANIMANDO_GOLPE ||
            estado == Estado::ANIMANDO_MUERTE ||
            estado == Estado::DERROTADO) {
            return false;
        }
        colisionEscudoRegistrada = true;
        return true;
    }

    bool RecibirImpacto() {
        if (estado == Estado::ANIMANDO_GOLPE ||
            estado == Estado::ANIMANDO_MUERTE ||
            estado == Estado::DERROTADO) {
            return false;
        }

        impactos++;
        if (impactos >= 15) {
            estado = Estado::ANIMANDO_MUERTE;
            temporizador = 0.0f;
        } else if (impactos == 1) {
            estado = Estado::DANADO_1;
        } else {
            estado = Estado::ANIMANDO_GOLPE;
            temporizador = DURACION_GOLPE;
        }
        establecerDimensiones(fotogramaActual());
        return true;
    }

    void Actualizar(float dt) {
        if (estado == Estado::DERROTADO) return;
        posicion.x += direccion.x * VELOCIDAD * dt;
        posicion.y += direccion.y * VELOCIDAD * dt;

        if (estado == Estado::ANIMANDO_GOLPE) {
            temporizador -= dt;
            if (temporizador <= 0.0f) {
                estado = (impactos % 2 == 0)
                    ? Estado::DANADO_2
                    : Estado::DANADO_1;
                establecerDimensiones(fotogramaActual());
            }
        } else if (estado == Estado::ANIMANDO_MUERTE) {
            temporizador += dt;
            if (temporizador >= DURACION_GOLPE) {
                estado = Estado::DERROTADO;
            }
        }
    }

    void AgregarPoligonos(Rasterizador &rasterizador) const {
        const Image &textura = fotogramaActual();
        if (textura.data == nullptr) return;

        static constexpr Vector2 GEOMETRIA_BASE[4] = {
            { -0.5f, -0.5f },
            {  0.5f, -0.5f },
            {  0.5f,  0.5f },
            { -0.5f,  0.5f }
        };
        static constexpr Vector2 UV_BASE[4] = {
            { 0.0f, 0.0f },
            { 1.0f, 0.0f },
            { 1.0f, 1.0f },
            { 0.0f, 1.0f }
        };

        float escalaMuerte = factorExpansionMuerte();
        HMM_Mat3 M = CrearMatrizModelo(
            posicion.x, posicion.y, 0.0f,
            ancho * escalaMuerte, alto * escalaMuerte);
        Vector2 vertices[4];
        for (int i = 0; i < 4; i++) {
            vertices[i] = TransformarPunto(M, GEOMETRIA_BASE[i]);
        }
        rasterizador.AgregarPoligono(
            vertices, UV_BASE, 4, PROFUNDIDAD, &textura, WHITE, false);
    }
};

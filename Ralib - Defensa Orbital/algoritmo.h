#pragma once

#include "raylib.h"

#define MAX_COLA 200000

struct Punto {
    float x;
    float y;
    float alpha;
};

inline void scanlineFill(Image *imagen, int xInicial, int yInicial, Punto puntos[], int &cantidad)
{
    cantidad = 0;

    if (xInicial < 0 || xInicial >= imagen->width || yInicial < 0 || yInicial >= imagen->height)
        return;

    Color colorOriginal = GetImageColor(*imagen, xInicial, yInicial);

    static Punto cola[MAX_COLA];

    int frente = 0;
    int final = 0;

    Image imagenTrabajo = ImageCopy(*imagen);

    cola[final].x = xInicial;
    cola[final].y = yInicial;
    cola[final].alpha = 1.0f;
    final++;

    while (frente < final && cantidad < MAX_COLA)
    {
        Punto actual = cola[frente];
        frente++;

        int x = (int)actual.x;
        int y = (int)actual.y;

        if (y < 0 || y >= imagen->height || x < 0 || x >= imagen->width)
            continue;

        if (!ColorIsEqual(GetImageColor(imagenTrabajo, x, y), colorOriginal))
            continue;

        int izquierda = x;

        while (izquierda > 0 && ColorIsEqual(GetImageColor(imagenTrabajo, izquierda - 1, y), colorOriginal))
            izquierda--;

        int derecha = x;

        while (derecha < imagen->width - 1 && ColorIsEqual(GetImageColor(imagenTrabajo, derecha + 1, y), colorOriginal))
            derecha++;

        for (int i = izquierda; i <= derecha && cantidad < MAX_COLA; i++)
        {
            puntos[cantidad].x = (float)i;
            puntos[cantidad].y = (float)y;
            puntos[cantidad].alpha = 1.0f;
            cantidad++;

            ImageDrawPixel(&imagenTrabajo, i, y, YELLOW);
        }

        for (int i = izquierda; i <= derecha; i++)
        {
            if (y > 0 && ColorIsEqual(GetImageColor(imagenTrabajo, i, y - 1), colorOriginal) && final < MAX_COLA)
            {
                cola[final].x = i;
                cola[final].y = y - 1;
                cola[final].alpha = 1.0f;
                final++;

                while (i <= derecha && ColorIsEqual(GetImageColor(imagenTrabajo, i, y - 1), colorOriginal))
                    i++;
            }
        }

        for (int i = izquierda; i <= derecha; i++)
        {
            if (y < imagen->height - 1 && ColorIsEqual(GetImageColor(imagenTrabajo, i, y + 1), colorOriginal) && final < MAX_COLA)
            {
                cola[final].x = i;
                cola[final].y = y + 1;
                cola[final].alpha = 1.0f;
                final++;

                while (i <= derecha && ColorIsEqual(GetImageColor(imagenTrabajo, i, y + 1), colorOriginal))
                    i++;
            }
        }
    }

    cantidad = 0;

    for (int y = 0; y < imagen->height; y++)
    {
        for (int x = 0; x < imagen->width; x++)
        {
            Color pixel = GetImageColor(imagenTrabajo, x, y);

            if (ColorIsEqual(pixel, YELLOW) && cantidad < MAX_COLA)
            {
                puntos[cantidad].x = (float)x;
                puntos[cantidad].y = (float)y;
                puntos[cantidad].alpha = 1.0f;
                cantidad++;
            }
        }
    }

    UnloadImage(imagenTrabajo);
}

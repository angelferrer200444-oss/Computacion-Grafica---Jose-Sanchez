Buenos días, prof. Sánchez. Para compilar y ejecutar el programa:

Las transformaciones 2D utilizan Handmade Math v2.0.0, incluido en HandmadeMath.h.
Mantén ese archivo en la misma carpeta que objetos.h.

--- WINDOWS ---

Compilar:
g++ main.cpp -o main.exe -lraylib -lopengl32 -lgdi32 -lwinmm

Ejecutar:
.\main.exe
(o ./main.exe en terminales tipo bash / MSYS2)


--- LINUX ---
Compilar:
g++ main.cpp -o main -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

Ejecutar:
./main

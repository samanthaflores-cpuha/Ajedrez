# Entrenador de ajedrez

Proyecto final de Programacion I en C++ con Raylib.
Banco de 30 ejercicios de mate en 1 y mate en 2: en cada partida se juegan 10 al azar.
Incluye pista, puntos, rachas y anotaciones.

Compilar en Mac:

    clang++ -std=c++17 proyecto_final.cpp -o ajedrez $(pkg-config --cflags --libs raylib)
    ./ajedrez

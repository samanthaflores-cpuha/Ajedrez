#include "raylib.h"
#include <string>
#include <cstdlib>
#include <vector>
#include <cmath>
using namespace std;

// Convierte fila (0..7) y columna (0..7) a notacion "e4", "a8", etc.
void coordANotacion(int f, int c, string &nota) {
    nota = "";
    nota += (char)('a' + c);
    nota += (char)('0' + (8 - f));
}

// ================= CLASE VECTOR (ESTILO EJERCICIO 2) =================
class VectorJugadas {
private:
    static const int MAX = 100;
    string v[MAX];
    int tam;

public:
    VectorJugadas() {
        tam = 0;
    }

    void limpiar() {
        tam = 0;
    }

    void Cargar(string jugada) {
        if (tam < MAX) {
            v[tam] = jugada;
            tam++;
        }
    }

    int getTam() {
        return tam;
    }

    bool obtener(int pos, string &jugada) {
        if (pos >= 0 && pos < tam) {
            jugada = v[pos];
            return true;
        }
        return false;
    }
};

struct JugadaCoord {
    int f1, c1, f2, c2;
};

// ================= CLASE MATRIZ (ESTILO MATRIZ 8x8) =================
// 0 = vacia
// Blancas: 1=Peon, 2=Caballo, 3=Alfil, 4=Torre, 5=Reina, 6=Rey
// Negras: -1=Peon, -2=Caballo, -3=Alfil, -4=Torre, -5=Reina, -6=Rey
class MatrizTablero {
private:
    static const int MAX = 8;
    int m[MAX][MAX];
    bool movida[MAX][MAX];
    int filas;
    int columnas;

    int signo(int df) {
        if (df > 0) return 1;
        if (df < 0) return -1;
        return 0;
    }

    // Recursividad: comprueba si las casillas intermedias entre (f, c) y (f2, c2) estan vacias
    bool caminoLibreRec(int f, int c, int df, int dc, int f2, int c2) {
        int nf = f + df;
        int nc = c + dc;
        if (nf == f2 && nc == c2) return true;
        if (nf < 0 || nf > 7 || nc < 0 || nc > 7) return false;
        if (m[nf][nc] != 0) return false;
        return caminoLibreRec(nf, nc, df, dc, f2, c2);
    }

    bool mismoBando(int a, int b) {
        return (a > 0 && b > 0) || (a < 0 && b < 0);
    }

    char letraPieza(int val) {
        int t = abs(val);
        if (t == 2) return 'C';
        if (t == 3) return 'A';
        if (t == 4) return 'T';
        if (t == 5) return 'D';
        if (t == 6) return 'R';
        return ' ';
    }

    int valorCaptura(int val) {
        int t = abs(val);
        if (t == 1) return 1;
        if (t == 2 || t == 3) return 3;
        if (t == 4) return 5;
        if (t == 5) return 9;
        return 0;
    }

    // Verifica si la casilla (fObj, cObj) esta siendo atacada por atacanteBando ('w' o 'b')
    bool casillaAtacadaPor(int fObj, int cObj, char atacanteBando) {
        for (int f = 0; f < filas; f++) {
            for (int c = 0; c < columnas; c++) {
                int p = m[f][c];
                if (p == 0) continue;
                if (atacanteBando == 'w' && p < 0) continue;
                if (atacanteBando == 'b' && p > 0) continue;

                int t = abs(p);
                int df = abs(fObj - f);
                int dc = abs(cObj - c);

                if (t == 1) {
                    int dir = (p > 0) ? -1 : 1;
                    if (dc == 1 && fObj == f + dir) return true;
                } else if (t == 2) {
                    if ((df == 2 && dc == 1) || (df == 1 && dc == 2)) return true;
                } else if (t == 3) {
                    if (df == dc && df > 0 && caminoLibreRec(f, c, signo(fObj - f), signo(cObj - c), fObj, cObj)) return true;
                } else if (t == 4) {
                    if ((df == 0 || dc == 0) && (df + dc > 0) && caminoLibreRec(f, c, signo(fObj - f), signo(cObj - c), fObj, cObj)) return true;
                } else if (t == 5) {
                    if ((df == dc || df == 0 || dc == 0) && (df + dc > 0) && caminoLibreRec(f, c, signo(fObj - f), signo(cObj - c), fObj, cObj)) return true;
                } else if (t == 6) {
                    if (df <= 1 && dc <= 1 && (df + dc > 0)) return true;
                }
            }
        }
        return false;
    }

    // Valida geometria y reglas basicas del movimiento antes de comprobar jaque propio
    bool esMovimientoPseudoValido(int f1, int c1, int f2, int c2, char turno) {
        if (f1 < 0 || f1 > 7 || c1 < 0 || c1 > 7) return false;
        if (f2 < 0 || f2 > 7 || c2 < 0 || c2 > 7) return false;
        if (f1 == f2 && c1 == c2) return false;

        int origen = obtener(f1, c1);
        int destino = obtener(f2, c2);
        if (origen == 0) return false;
        if (turno == 'w' && origen < 0) return false;
        if (turno == 'b' && origen > 0) return false;
        if (mismoBando(origen, destino)) return false;
        if (abs(destino) == 6) return false;

        int t = abs(origen);
        int df = abs(f2 - f1);
        int dc = abs(c2 - c1);

        if (t == 1) {
            int dir = (origen > 0) ? -1 : 1;
            int filaInicio = (origen > 0) ? 6 : 1;
            if (c1 == c2 && f2 == f1 + dir && destino == 0) return true;
            if (c1 == c2 && f1 == filaInicio && f2 == f1 + 2 * dir &&
                destino == 0 && obtener(f1 + dir, c1) == 0) return true;
            if (dc == 1 && f2 == f1 + dir && destino != 0 && !mismoBando(origen, destino)) return true;
            return false;
        }
        if (t == 2) {
            return (df == 2 && dc == 1) || (df == 1 && dc == 2);
        }
        if (t == 3) {
            return (df == dc) && caminoLibreRec(f1, c1, signo(f2 - f1), signo(c2 - c1), f2, c2);
        }
        if (t == 4) {
            return (df == 0 || dc == 0) && caminoLibreRec(f1, c1, signo(f2 - f1), signo(c2 - c1), f2, c2);
        }
        if (t == 5) {
            return (df == dc || df == 0 || dc == 0) &&
                   caminoLibreRec(f1, c1, signo(f2 - f1), signo(c2 - c1), f2, c2);
        }
        if (t == 6) {
            if (df <= 1 && dc <= 1) return true;
            if (df == 0 && dc == 2 && destino == 0) return puedeEnrocar(f1, c1, f2, c2);
            return false;
        }
        return false;
    }

public:
    MatrizTablero() {
        filas = 8;
        columnas = 8;
        limpiar();
    }

    int getFilas() { return filas; }
    int getColumnas() { return columnas; }

    void limpiar() {
        for (int i = 0; i < filas; i++) {
            for (int j = 0; j < columnas; j++) {
                m[i][j] = 0;
                movida[i][j] = false;
            }
        }
    }

    int obtener(int fila, int columna) {
        if (fila >= 0 && fila < filas && columna >= 0 && columna < columnas) {
            return m[fila][columna];
        }
        return 0;
    }

    void cambiar(int fila, int columna, int valor, bool yaMovida = false) {
        if (fila >= 0 && fila < filas && columna >= 0 && columna < columnas) {
            m[fila][columna] = valor;
            movida[fila][columna] = yaMovida;
        }
    }

    void cargarPosicion(const int pos[8][8]) {
        limpiar();
        for (int f = 0; f < filas; f++) {
            for (int c = 0; c < columnas; c++) {
                m[f][c] = pos[f][c];
                movida[f][c] = false;
            }
        }
    }

    bool estaEnJaque(char bandoRey) {
        int reyBuscado = (bandoRey == 'w') ? 6 : -6;
        int fRey = -1, cRey = -1;

        for (int f = 0; f < filas; f++) {
            for (int c = 0; c < columnas; c++) {
                if (m[f][c] == reyBuscado) {
                    fRey = f;
                    cRey = c;
                }
            }
        }
        if (fRey == -1) return false;

        char turnoAtacante = (bandoRey == 'w') ? 'b' : 'w';
        return casillaAtacadaPor(fRey, cRey, turnoAtacante);
    }

    // Jaque mate: el rey del bando indicado esta en jaque y no tiene ninguna jugada legal
    bool esJaqueMate(char bandoRey) {
        if (!estaEnJaque(bandoRey)) return false;

        for (int f1 = 0; f1 < filas; f1++) {
            for (int c1 = 0; c1 < columnas; c1++) {
                int p = m[f1][c1];
                if ((bandoRey == 'w' && p > 0) || (bandoRey == 'b' && p < 0)) {
                    for (int f2 = 0; f2 < filas; f2++) {
                        for (int c2 = 0; c2 < columnas; c2++) {
                            if (esMovimientoValido(f1, c1, f2, c2, bandoRey)) {
                                return false;
                            }
                        }
                    }
                }
            }
        }
        return true;
    }

    bool puedeEnrocar(int f1, int c1, int f2, int c2) {
        int rey = obtener(f1, c1);
        if (abs(rey) != 6 || movida[f1][c1]) return false;

        bool esBlanca = (rey > 0);
        char bando = esBlanca ? 'w' : 'b';
        char rival = esBlanca ? 'b' : 'w';
        int filaBase = esBlanca ? 7 : 0;
        if (f1 != filaBase || f2 != filaBase || c1 != 4) return false;
        if (estaEnJaque(bando)) return false;

        if (c2 == 6) {
            int torre = obtener(filaBase, 7);
            int valTorre = esBlanca ? 4 : -4;
            if (torre != valTorre || movida[filaBase][7]) return false;
            if (obtener(filaBase, 5) != 0 || obtener(filaBase, 6) != 0) return false;
            if (casillaAtacadaPor(filaBase, 5, rival) || casillaAtacadaPor(filaBase, 6, rival)) return false;
            return true;
        }

        if (c2 == 2) {
            int torre = obtener(filaBase, 0);
            int valTorre = esBlanca ? 4 : -4;
            if (torre != valTorre || movida[filaBase][0]) return false;
            if (obtener(filaBase, 1) != 0 || obtener(filaBase, 2) != 0 || obtener(filaBase, 3) != 0) return false;
            if (casillaAtacadaPor(filaBase, 3, rival) || casillaAtacadaPor(filaBase, 2, rival)) return false;
            return true;
        }

        return false;
    }

    // Movimiento 100% legal: valida reglas Y garantiza que el propio rey NO queda en jaque
    bool esMovimientoValido(int f1, int c1, int f2, int c2, char turno) {
        if (!esMovimientoPseudoValido(f1, c1, f2, c2, turno)) return false;

        MatrizTablero copia = *this;
        int origen = copia.obtener(f1, c1);
        bool esEnroque = (abs(origen) == 6 && abs(c2 - c1) == 2);

        copia.cambiar(f2, c2, origen, true);
        copia.cambiar(f1, c1, 0, false);

        if (esEnroque) {
            int filaBase = (turno == 'w') ? 7 : 0;
            if (c2 == 6) {
                copia.cambiar(filaBase, 5, copia.obtener(filaBase, 7), true);
                copia.cambiar(filaBase, 7, 0, false);
            } else if (c2 == 2) {
                copia.cambiar(filaBase, 3, copia.obtener(filaBase, 0), true);
                copia.cambiar(filaBase, 0, 0, false);
            }
        }

        return !copia.estaEnJaque(turno);
    }

    bool esCoronacion(int f1, int c1, int f2) {
        int p = obtener(f1, c1);
        if (abs(p) != 1) return false;
        if (p > 0 && f2 == 0) return true;
        if (p < 0 && f2 == 7) return true;
        return false;
    }

    bool ejecutarJugada(int f1, int c1, int f2, int c2, char turno, char corona, string &notaOut, int &ptsCap) {
        if (!esMovimientoValido(f1, c1, f2, c2, turno)) return false;

        int origen = obtener(f1, c1);
        int destino = obtener(f2, c2);
        int t = abs(origen);
        bool esEnroque = (t == 6 && abs(c2 - c1) == 2);
        bool captura = (!esEnroque && destino != 0);
        bool coronar = esCoronacion(f1, c1, f2);
        ptsCap = captura ? valorCaptura(destino) : 0;

        if (esEnroque) {
            notaOut = (c2 == 6) ? "O-O" : "O-O-O";
        } else {
            string destStr;
            coordANotacion(f2, c2, destStr);
            notaOut = "";
            if (t != 1) {
                notaOut += letraPieza(origen);
            } else if (captura) {
                string origStr;
                coordANotacion(f1, c1, origStr);
                notaOut += origStr[0];
            }
            if (captura) notaOut += 'x';
            notaOut += destStr;
            if (coronar) {
                notaOut += '=';
                notaOut += corona;
            }
        }

        int nuevoVal = origen;
        if (coronar) {
            int valTipo = 5;
            if (corona == 'T') valTipo = 4;
            else if (corona == 'A') valTipo = 3;
            else if (corona == 'C') valTipo = 2;
            nuevoVal = (origen > 0) ? valTipo : -valTipo;
        }

        cambiar(f2, c2, nuevoVal, true);
        cambiar(f1, c1, 0, false);

        if (esEnroque) {
            int filaBase = (turno == 'w') ? 7 : 0;
            if (c2 == 6) {
                cambiar(filaBase, 5, obtener(filaBase, 7), true);
                cambiar(filaBase, 7, 0, false);
            } else if (c2 == 2) {
                cambiar(filaBase, 3, obtener(filaBase, 0), true);
                cambiar(filaBase, 0, 0, false);
            }
        }

        char rival = (turno == 'w') ? 'b' : 'w';
        if (esJaqueMate(rival)) {
            notaOut += '#';
        } else if (estaEnJaque(rival)) {
            notaOut += '+';
        }
        return true;
    }

    // Busca una jugada 100% legal del bando indicado (priorizando capturas)
    bool elegirJugadaComputadora(char turnoCompu, JugadaCoord &elegida) {
        vector<JugadaCoord> capturas;
        vector<JugadaCoord> normales;

        for (int f1 = 0; f1 < filas; f1++) {
            for (int c1 = 0; c1 < columnas; c1++) {
                int p = m[f1][c1];
                if ((turnoCompu == 'w' && p > 0) || (turnoCompu == 'b' && p < 0)) {
                    for (int f2 = 0; f2 < filas; f2++) {
                        for (int c2 = 0; c2 < columnas; c2++) {
                            if (esMovimientoValido(f1, c1, f2, c2, turnoCompu)) {
                                JugadaCoord jc = {f1, c1, f2, c2};
                                if (m[f2][c2] != 0) capturas.push_back(jc);
                                else normales.push_back(jc);
                            }
                        }
                    }
                }
            }
        }

        if (!capturas.empty()) {
            elegida = capturas[rand() % (int)capturas.size()];
            return true;
        }
        if (!normales.empty()) {
            elegida = normales[rand() % (int)normales.size()];
            return true;
        }
        return false;
    }
};

// ================= CLASE MARCADOR (PUNTOS, RACHAS, BIENES Y MALES) =================
class marcador {
private:
    int puntos;
    int racha;
    int mejorRacha;
    int bienes;
    int males;

public:
    marcador() {
        reiniciar();
    }

    void reiniciar() {
        puntos = 0;
        racha = 0;
        mejorRacha = 0;
        bienes = 0;
        males = 0;
    }

    void sumarAcierto(int basePuzzle, int ptsCap) {
        bienes++;
        racha++;
        if (racha > mejorRacha) mejorRacha = racha;
        puntos += basePuzzle + ptsCap + (racha - 1) * 5;
    }

    void registrarFallo() {
        males++;
        racha = 0;
    }

    int getPuntos() { return puntos; }
    int getRacha() { return racha; }
    int getMejorRacha() { return mejorRacha; }
    int getBienes() { return bienes; }
    int getMales() { return males; }
};

struct Puzzle {
    string titulo;
    char bandoObjetivo;
    string solucion;
    int puntosBase;
    int tableroInicial[8][8];
};

struct AnimPieza {
    bool activa = false;
    int valorPieza = 0;
    Vector2 inicioPx = {0, 0};
    Vector2 finPx = {0, 0};
    float tiempo = 0.0f;
    float duracion = 0.25f;
    int ultF1 = -1, ultC1 = -1, ultF2 = -1, ultC2 = -1;
};

struct SpritesPiezas {
    Texture2D tex[13];
    bool cargado[13];

    void cargar() {
        const char* rutas[13] = {
            "",
            "piezas/wp.png", "piezas/wn.png", "piezas/wb.png", "piezas/wr.png", "piezas/wq.png", "piezas/wk.png",
            "piezas/bp.png", "piezas/bn.png", "piezas/bb.png", "piezas/br.png", "piezas/bq.png", "piezas/bk.png"
        };
        for (int i = 1; i <= 12; i++) {
            if (FileExists(rutas[i])) {
                tex[i] = LoadTexture(rutas[i]);
                SetTextureFilter(tex[i], TEXTURE_FILTER_BILINEAR);
                cargado[i] = (tex[i].id != 0);
            } else {
                cargado[i] = false;
            }
        }
    }

    void liberar() {
        for (int i = 1; i <= 12; i++) {
            if (cargado[i]) UnloadTexture(tex[i]);
        }
    }

    int indicePara(int val) const {
        if (val > 0 && val <= 6) return val;
        if (val < 0 && val >= -6) return 6 + abs(val);
        return 0;
    }
};

void copiarTablero(int dest[8][8], const int src[8][8]) {
    for (int f = 0; f < 8; f++) {
        for (int c = 0; c < 8; c++) {
            dest[f][c] = src[f][c];
        }
    }
}

char simPieza(int val) {
    int t = abs(val);
    if (t == 1) return 'P';
    if (t == 2) return 'C';
    if (t == 3) return 'A';
    if (t == 4) return 'T';
    if (t == 5) return 'D';
    if (t == 6) return 'R';
    return ' ';
}

Vector2 casillaAPixel(int fila, int col, int margen, int casilla) {
    return { (float)(margen + col * casilla), (float)(margen + fila * casilla) };
}

void iniciarAnimacion(AnimPieza &anim, int valPieza, int f1, int c1, int f2, int c2, int margen, int casilla) {
    anim.activa = true;
    anim.valorPieza = valPieza;
    anim.inicioPx = casillaAPixel(f1, c1, margen, casilla);
    anim.finPx = casillaAPixel(f2, c2, margen, casilla);
    anim.tiempo = 0.0f;
    anim.ultF1 = f1;
    anim.ultC1 = c1;
    anim.ultF2 = f2;
    anim.ultC2 = c2;
}

void dibujarFicha(const SpritesPiezas &sprites, int val, float x, float y, int casilla) {
    int idx = sprites.indicePara(val);
    if (idx != 0 && sprites.cargado[idx]) {
        float pad = casilla * 0.07f;
        Rectangle src = { 0.0f, 0.0f, (float)sprites.tex[idx].width, (float)sprites.tex[idx].height };
        Rectangle dst = { x + pad, y + pad, casilla - 2 * pad, casilla - 2 * pad };
        DrawTexturePro(sprites.tex[idx], src, dst, {0.0f, 0.0f}, 0.0f, WHITE);
    } else {
        Color circulo = (val > 0) ? Color{250, 248, 242, 255} : Color{48, 52, 60, 255};
        Color borde = (val > 0) ? Color{40, 40, 45, 255} : Color{220, 224, 230, 255};
        Color letraCol = (val > 0) ? Color{30, 30, 35, 255} : WHITE;
        float cx = x + casilla * 0.5f;
        float cy = y + casilla * 0.5f;
        float r = casilla * 0.38f;
        DrawCircleV({cx, cy + 2}, r, Fade(BLACK, 0.25f));
        DrawCircleV({cx, cy}, r, circulo);
        DrawCircleLines((int)cx, (int)cy, r, borde);
        DrawText(TextFormat("%c", simPieza(val)), (int)cx - 7, (int)cy - 11, 22, letraCol);
    }
}

int main() {
    const int NUM_PROBLEMAS = 10;
    Puzzle puzzles[NUM_PROBLEMAS];

    int t1[8][8] = {
        {-4,-2,-3,-5,-6,-3,-2,-4}, {-1,-1,-1,-1,-1,0,-1,-1}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0},
        {0,0,0,0,1,0,0,0}, {0,0,0,0,0,0,0,0}, {1,1,1,1,0,1,1,1}, {4,2,3,5,6,3,2,4}
    };
    puzzles[0] = {"1. Dama al ataque (Blancas)", 'w', "Dh5+", 15, {}};
    copiarTablero(puzzles[0].tableroInicial, t1);

    int t2[8][8] = {
        {-4,-2,-3,-5,-6,-3,-2,-4}, {-1,-1,-1,-1,0,-1,-1,-1}, {0,0,0,0,0,0,0,0}, {0,0,0,0,-1,0,0,0},
        {0,0,0,1,0,0,0,0}, {0,0,0,0,0,0,0,0}, {1,1,1,0,1,1,1,1}, {4,2,3,5,6,3,2,4}
    };
    puzzles[1] = {"2. Captura central (Negras)", 'b', "exd4", 15, {}};
    copiarTablero(puzzles[1].tableroInicial, t2);

    int t3[8][8] = {
        {0,0,0,0,-6,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,6,0,0,4}
    };
    puzzles[2] = {"3. Enroque corto (Blancas)", 'w', "O-O", 20, {}};
    copiarTablero(puzzles[2].tableroInicial, t3);

    int t4[8][8] = {
        {-4,0,0,0,-6,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,6,0,0,0}
    };
    puzzles[3] = {"4. Enroque largo (Negras)", 'b', "O-O-O", 20, {}};
    copiarTablero(puzzles[3].tableroInicial, t4);

    int t5[8][8] = {
        {0,0,0,0,-6,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {4,0,0,0,0,0,0,6}
    };
    puzzles[4] = {"5. Torre y jaque (Blancas)", 'w', "Ta8+", 20, {}};
    copiarTablero(puzzles[4].tableroInicial, t5);

    int t6[8][8] = {
        {0,0,0,0,-6,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0},
        {0,0,0,-5,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,4,0,0,0,6}
    };
    puzzles[5] = {"6. Captura torre (Negras)", 'b', "Dxd1+", 20, {}};
    copiarTablero(puzzles[5].tableroInicial, t6);

    int t7[8][8] = {
        {0,0,0,0,-6,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0}, {0,0,0,0,0,2,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,6}
    };
    puzzles[6] = {"7. Salto caballo (Blancas)", 'w', "Cg5", 15, {}};
    copiarTablero(puzzles[6].tableroInicial, t7);

    int t8[8][8] = {
        {0,0,0,0,-6,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,-3,0,0,0,0,0},
        {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,6,0}
    };
    puzzles[7] = {"8. Diagonal alfil (Negras)", 'b', "Af2+", 20, {}};
    copiarTablero(puzzles[7].tableroInicial, t8);

    int t9[8][8] = {
        {0,0,0,0,-6,0,0,0}, {1,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,6}
    };
    puzzles[8] = {"9. Coronacion (Blancas)", 'w', "a8=D+", 25, {}};
    copiarTablero(puzzles[8].tableroInicial, t9);

    int t10[8][8] = {
        {0,0,0,0,-6,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0},
        {-4,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,0}, {0,0,0,0,0,0,0,6}
    };
    puzzles[9] = {"10. Columna abierta (Negras)", 'b', "Ta1+", 25, {}};
    copiarTablero(puzzles[9].tableroInicial, t10);

    const int CASILLA = 68;
    const int MARGEN = 45;
    const int PANEL_X = MARGEN + 8 * CASILLA + 25;

    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(1020, 650, "Ajedrez - Problemas Tacticos (Raylib)");
    SetTargetFPS(60);

    SpritesPiezas sprites;
    sprites.cargar();

    MatrizTablero tablero;
    VectorJugadas historial;
    marcador marcadorPuntos;
    AnimPieza anim;

    int actual = 0;
    bool resuelto[10] = {false};
    bool verCompletado = false;
    bool jaqueMateAlcanzado = false;
    string ganadorTexto = "";

    char turnoTablero = puzzles[actual].bandoObjetivo;
    bool turnoCompuPendiente = false;
    float esperaCompu = 0.0f;

    int fSel = -1, cSel = -1;
    bool eligiendoCorona = false;
    int fCorona = -1, cCorona = -1;
    string estado = "Elige una pieza de tu bando.";

    tablero.cargarPosicion(puzzles[actual].tableroInicial);

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        if (anim.activa) {
            anim.tiempo += dt;
            if (anim.tiempo >= anim.duracion) {
                anim.tiempo = anim.duracion;
                anim.activa = false;
            }
        }

        // Respuesta automatica y 100% legal de la computadora (bando rival)
        if (!verCompletado && !jaqueMateAlcanzado && turnoCompuPendiente && !anim.activa) {
            esperaCompu -= dt;
            if (esperaCompu <= 0.0f) {
                turnoCompuPendiente = false;
                char bandoUsuario = puzzles[actual].bandoObjetivo;
                char bandoCompu = (bandoUsuario == 'w') ? 'b' : 'w';

                JugadaCoord jc;
                if (tablero.elegirJugadaComputadora(bandoCompu, jc)) {
                    int piezaCompu = tablero.obtener(jc.f1, jc.c1);
                    char coronaCompu = tablero.esCoronacion(jc.f1, jc.c1, jc.f2) ? 'D' : ' ';
                    if (coronaCompu != ' ') {
                        piezaCompu = (piezaCompu > 0) ? 5 : -5;
                    }
                    string notaCompu;
                    int ptsCapCompu = 0;
                    if (tablero.ejecutarJugada(jc.f1, jc.c1, jc.f2, jc.c2, bandoCompu, coronaCompu, notaCompu, ptsCapCompu)) {
                        historial.Cargar(notaCompu);
                        iniciarAnimacion(anim, piezaCompu, jc.f1, jc.c1, jc.f2, jc.c2, MARGEN, CASILLA);

                        if (tablero.esJaqueMate(bandoUsuario)) {
                            jaqueMateAlcanzado = true;
                            ganadorTexto = (bandoCompu == 'w') ? "Ganan BLANCAS" : "Ganan NEGRAS";
                            estado = "JAQUE MATE! " + ganadorTexto + ". Ve al siguiente ejercicio.";
                        } else {
                            turnoTablero = bandoUsuario;
                            estado = string("Compu respondio: ") + notaCompu + ". Tu turno.";
                        }
                    } else {
                        turnoTablero = bandoUsuario;
                    }
                } else {
                    turnoTablero = bandoUsuario;
                }
            }
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !turnoCompuPendiente) {
            Vector2 mouse = GetMousePosition();

            if (verCompletado) {
                Rectangle btnNuevo = { 370, 440, 280, 50 };
                if (CheckCollisionPointRec(mouse, btnNuevo)) {
                    marcadorPuntos.reiniciar();
                    for (int i = 0; i < NUM_PROBLEMAS; i++) resuelto[i] = false;
                    actual = 0;
                    verCompletado = false;
                    jaqueMateAlcanzado = false;
                    ganadorTexto = "";
                    turnoTablero = puzzles[actual].bandoObjetivo;
                    turnoCompuPendiente = false;
                    fSel = -1;
                    cSel = -1;
                    eligiendoCorona = false;
                    anim.activa = false;
                    anim.ultF1 = anim.ultC1 = anim.ultF2 = anim.ultC2 = -1;
                    historial.limpiar();
                    tablero.cargarPosicion(puzzles[actual].tableroInicial);
                    estado = "Nuevo ciclo iniciado.";
                }
            } else {
                Rectangle btnSig = { (float)PANEL_X, 550, 145, 42 };
                Rectangle btnRein = { (float)PANEL_X + 160, 550, 145, 42 };

                if (CheckCollisionPointRec(mouse, btnSig)) {
                    if (actual < NUM_PROBLEMAS - 1) {
                        actual++;
                        fSel = -1;
                        cSel = -1;
                        eligiendoCorona = false;
                        jaqueMateAlcanzado = false;
                        ganadorTexto = "";
                        turnoTablero = puzzles[actual].bandoObjetivo;
                        turnoCompuPendiente = false;
                        anim.activa = false;
                        anim.ultF1 = anim.ultC1 = anim.ultF2 = anim.ultC2 = -1;
                        tablero.cargarPosicion(puzzles[actual].tableroInicial);
                        estado = "Problema cargado.";
                    } else {
                        verCompletado = true;
                    }
                } else if (CheckCollisionPointRec(mouse, btnRein)) {
                    fSel = -1;
                    cSel = -1;
                    eligiendoCorona = false;
                    jaqueMateAlcanzado = false;
                    ganadorTexto = "";
                    turnoTablero = puzzles[actual].bandoObjetivo;
                    turnoCompuPendiente = false;
                    anim.activa = false;
                    anim.ultF1 = anim.ultC1 = anim.ultF2 = anim.ultC2 = -1;
                    tablero.cargarPosicion(puzzles[actual].tableroInicial);
                    estado = "Problema reiniciado.";
                } else if (!jaqueMateAlcanzado && eligiendoCorona) {
                    const char ops[4] = {'D', 'T', 'A', 'C'};
                    for (int k = 0; k < 4; k++) {
                        Rectangle recOp = { (float)PANEL_X + k * 72, 468, 64, 42 };
                        if (CheckCollisionPointRec(mouse, recOp)) {
                            int piezaMovida = tablero.obtener(fSel, cSel);
                            int valCorona = 5;
                            if (ops[k] == 'T') valCorona = 4;
                            else if (ops[k] == 'A') valCorona = 3;
                            else if (ops[k] == 'C') valCorona = 2;
                            int piezaAnim = (piezaMovida > 0) ? valCorona : -valCorona;

                            string nota;
                            int ptsCap = 0;
                            char bandoUsuario = puzzles[actual].bandoObjetivo;
                            char rival = (bandoUsuario == 'w') ? 'b' : 'w';
                            if (tablero.ejecutarJugada(fSel, cSel, fCorona, cCorona, bandoUsuario, ops[k], nota, ptsCap)) {
                                historial.Cargar(nota);
                                iniciarAnimacion(anim, piezaAnim, fSel, cSel, fCorona, cCorona, MARGEN, CASILLA);

                                if (tablero.esJaqueMate(rival)) {
                                    jaqueMateAlcanzado = true;
                                    ganadorTexto = (bandoUsuario == 'w') ? "Ganan BLANCAS" : "Ganan NEGRAS";
                                    if (!resuelto[actual]) {
                                        resuelto[actual] = true;
                                        marcadorPuntos.sumarAcierto(puzzles[actual].puntosBase, ptsCap);
                                    }
                                    estado = "JAQUE MATE! " + ganadorTexto + ". Ve al siguiente ejercicio.";
                                } else {
                                    if (nota == puzzles[actual].solucion) {
                                        if (!resuelto[actual]) {
                                            resuelto[actual] = true;
                                            marcadorPuntos.sumarAcierto(puzzles[actual].puntosBase, ptsCap);
                                        }
                                        estado = "Correcto! Jugada: " + nota;
                                    } else {
                                        marcadorPuntos.registrarFallo();
                                        estado = "Jugada " + nota + " (esperada: " + puzzles[actual].solucion + ")";
                                    }
                                    turnoTablero = rival;
                                    turnoCompuPendiente = true;
                                    esperaCompu = 0.45f;
                                }
                            }
                            eligiendoCorona = false;
                            fSel = -1;
                            cSel = -1;
                        }
                    }
                } else if (!jaqueMateAlcanzado) {
                    int colClic = ((int)mouse.x - MARGEN) / CASILLA;
                    int filaClic = ((int)mouse.y - MARGEN) / CASILLA;

                    if (filaClic >= 0 && filaClic < 8 && colClic >= 0 && colClic < 8) {
                        char bandoUsuario = puzzles[actual].bandoObjetivo;
                        if (turnoTablero != bandoUsuario) {
                            estado = "Turno del rival en curso...";
                        } else {
                            int piezaClic = tablero.obtener(filaClic, colClic);

                            if (fSel == -1) {
                                if ((bandoUsuario == 'w' && piezaClic > 0) || (bandoUsuario == 'b' && piezaClic < 0)) {
                                    fSel = filaClic;
                                    cSel = colClic;
                                    estado = "Pieza seleccionada. Elige destino.";
                                } else {
                                    estado = "Selecciona una pieza de tu bando.";
                                }
                            } else {
                                if ((bandoUsuario == 'w' && piezaClic > 0) || (bandoUsuario == 'b' && piezaClic < 0)) {
                                    fSel = filaClic;
                                    cSel = colClic;
                                    estado = "Seleccion cambiada.";
                                } else if (tablero.esMovimientoValido(fSel, cSel, filaClic, colClic, bandoUsuario)) {
                                    if (tablero.esCoronacion(fSel, cSel, filaClic)) {
                                        eligiendoCorona = true;
                                        fCorona = filaClic;
                                        cCorona = colClic;
                                        estado = "Elige pieza para coronar.";
                                    } else {
                                        int piezaMovida = tablero.obtener(fSel, cSel);
                                        string nota;
                                        int ptsCap = 0;
                                        char rival = (bandoUsuario == 'w') ? 'b' : 'w';
                                        if (tablero.ejecutarJugada(fSel, cSel, filaClic, colClic, bandoUsuario, 'D', nota, ptsCap)) {
                                            historial.Cargar(nota);
                                            iniciarAnimacion(anim, piezaMovida, fSel, cSel, filaClic, colClic, MARGEN, CASILLA);

                                            if (tablero.esJaqueMate(rival)) {
                                                jaqueMateAlcanzado = true;
                                                ganadorTexto = (bandoUsuario == 'w') ? "Ganan BLANCAS" : "Ganan NEGRAS";
                                                if (!resuelto[actual]) {
                                                    resuelto[actual] = true;
                                                    marcadorPuntos.sumarAcierto(puzzles[actual].puntosBase, ptsCap);
                                                }
                                                estado = "JAQUE MATE! " + ganadorTexto + ". Ve al siguiente ejercicio.";
                                            } else {
                                                if (nota == puzzles[actual].solucion) {
                                                    if (!resuelto[actual]) {
                                                        resuelto[actual] = true;
                                                        marcadorPuntos.sumarAcierto(puzzles[actual].puntosBase, ptsCap);
                                                    }
                                                    estado = "Correcto! Jugada: " + nota;
                                                } else {
                                                    marcadorPuntos.registrarFallo();
                                                    estado = "Jugada " + nota + " (esperada: " + puzzles[actual].solucion + ")";
                                                }
                                                turnoTablero = rival;
                                                turnoCompuPendiente = true;
                                                esperaCompu = 0.45f;
                                            }
                                        }
                                        fSel = -1;
                                        cSel = -1;
                                    }
                                } else {
                                    marcadorPuntos.registrarFallo();
                                    estado = "Movimiento ilegal o deja al rey en jaque.";
                                    fSel = -1;
                                    cSel = -1;
                                }
                            }
                        }
                    }
                }
            }
        }

        BeginDrawing();
        ClearBackground(Color{242, 239, 233, 255});

        if (verCompletado) {
            DrawText("RESUMEN DE COMPLETADO", 310, 110, 32, DARKBLUE);
            DrawText(TextFormat("Bienes (Aciertos): %d", marcadorPuntos.getBienes()), 350, 190, 26, DARKGREEN);
            DrawText(TextFormat("Males (Fallos): %d", marcadorPuntos.getMales()), 350, 235, 26, MAROON);
            DrawText(TextFormat("Puntos totales: %d", marcadorPuntos.getPuntos()), 350, 285, 26, BLACK);
            DrawText(TextFormat("Racha: %d | Mejor racha: %d", marcadorPuntos.getRacha(), marcadorPuntos.getMejorRacha()), 350, 330, 22, DARKGRAY);

            Rectangle btnNuevo = { 370, 440, 280, 50 };
            DrawRectangleRec(btnNuevo, DARKBLUE);
            DrawText("JUGAR DE NUEVO", 415, 455, 20, WHITE);
        } else {
            for (int f = 0; f < tablero.getFilas(); f++) {
                for (int c = 0; c < tablero.getColumnas(); c++) {
                    int x = MARGEN + c * CASILLA;
                    int y = MARGEN + f * CASILLA;
                    Color colorCasilla = ((f + c) % 2 == 0) ? Color{238, 214, 175, 255} : Color{166, 118, 78, 255};

                    if ((f == anim.ultF1 && c == anim.ultC1) || (f == anim.ultF2 && c == anim.ultC2)) {
                        colorCasilla = Color{246, 218, 92, 255};
                    }
                    if (f == fSel && c == cSel) {
                        colorCasilla = Color{118, 184, 224, 255};
                    }

                    int val = tablero.obtener(f, c);
                    if (abs(val) == 6 && tablero.estaEnJaque(val > 0 ? 'w' : 'b')) {
                        colorCasilla = Color{216, 72, 72, 255};
                    }

                    DrawRectangle(x, y, CASILLA, CASILLA, colorCasilla);
                    DrawRectangleLines(x, y, CASILLA, CASILLA, Color{95, 72, 52, 255});

                    bool esDestinoAnim = anim.activa && (f == anim.ultF2 && c == anim.ultC2);
                    if (val != 0 && !esDestinoAnim) {
                        dibujarFicha(sprites, val, (float)x, (float)y, CASILLA);
                    }

                    if (!eligiendoCorona && !jaqueMateAlcanzado && !turnoCompuPendiente &&
                        turnoTablero == puzzles[actual].bandoObjetivo &&
                        fSel != -1 && cSel != -1 &&
                        tablero.esMovimientoValido(fSel, cSel, f, c, turnoTablero)) {
                        DrawCircle(x + CASILLA / 2, y + CASILLA / 2, 8, Fade(DARKGREEN, 0.72f));
                    }
                }
            }

            if (anim.activa) {
                float t = (anim.duracion > 0.0f) ? (anim.tiempo / anim.duracion) : 1.0f;
                float ease = 1.0f - (1.0f - t) * (1.0f - t);
                float px = anim.inicioPx.x + (anim.finPx.x - anim.inicioPx.x) * ease;
                float py = anim.inicioPx.y + (anim.finPx.y - anim.inicioPx.y) * ease;
                dibujarFicha(sprites, anim.valorPieza, px, py, CASILLA);
            }

            for (int i = 0; i < 8; i++) {
                DrawText(TextFormat("%c", 'a' + i), MARGEN + i * CASILLA + CASILLA / 2 - 6, MARGEN + 8 * CASILLA + 8, 20, BLACK);
                DrawText(TextFormat("%d", 8 - i), 18, MARGEN + i * CASILLA + CASILLA / 2 - 10, 20, BLACK);
            }

            DrawText(puzzles[actual].titulo.c_str(), PANEL_X, 35, 22, BLACK);

            for (int i = 0; i < NUM_PROBLEMAS; i++) {
                Rectangle pill = { (float)PANEL_X + i * 30, 64, 24, 14 };
                Color colPill = resuelto[i] ? DARKGREEN : (i == actual ? DARKBLUE : LIGHTGRAY);
                DrawRectangleRec(pill, colPill);
                DrawRectangleLinesEx(pill, 1, DARKGRAY);
            }

            const char* turnoTxt = (turnoTablero == 'w') ? "Turno actual: BLANCAS" : "Turno actual: NEGRAS";
            DrawText(turnoTxt, PANEL_X, 88, 19, DARKBLUE);

            DrawText(TextFormat("Puntos: %d", marcadorPuntos.getPuntos()), PANEL_X, 118, 20, BLACK);
            DrawText(TextFormat("Racha: %d (Max: %d)", marcadorPuntos.getRacha(), marcadorPuntos.getMejorRacha()), PANEL_X, 146, 20, BLACK);
            DrawText(TextFormat("Bienes: %d | Males: %d", marcadorPuntos.getBienes(), marcadorPuntos.getMales()), PANEL_X, 174, 20, DARKGREEN);

            DrawText("Estado:", PANEL_X, 208, 19, DARKGRAY);
            DrawText(estado.c_str(), PANEL_X, 232, 16, MAROON);

            DrawText("Historial (notacion):", PANEL_X, 265, 19, BLACK);
            int totalNotas = historial.getTam();
            int inicio = (totalNotas > 5) ? (totalNotas - 5) : 0;
            int linea = 0;
            for (int i = inicio; i < totalNotas; i++) {
                string jTxt;
                if (historial.obtener(i, jTxt)) {
                    DrawText(TextFormat("%d. %s", i + 1, jTxt.c_str()), PANEL_X, 290 + linea * 20, 17, DARKGRAY);
                    linea++;
                }
            }

            if (jaqueMateAlcanzado) {
                Rectangle bannerMate = { (float)PANEL_X, 412, 305, 82 };
                DrawRectangleRec(bannerMate, Color{255, 244, 214, 255});
                DrawRectangleLinesEx(bannerMate, 2, DARKGREEN);
                DrawText("JAQUE MATE!", (int)bannerMate.x + 12, (int)bannerMate.y + 8, 20, MAROON);
                DrawText(ganadorTexto.c_str(), (int)bannerMate.x + 12, (int)bannerMate.y + 32, 18, DARKBLUE);
                DrawText("Ve al siguiente ejercicio.", (int)bannerMate.x + 12, (int)bannerMate.y + 55, 17, DARKGREEN);
            } else if (eligiendoCorona) {
                DrawText("Coronar a:", PANEL_X, 442, 19, DARKBLUE);
                const char ops[4] = {'D', 'T', 'A', 'C'};
                for (int k = 0; k < 4; k++) {
                    Rectangle r = { (float)PANEL_X + k * 72, 468, 64, 42 };
                    DrawRectangleRec(r, LIGHTGRAY);
                    DrawRectangleLinesEx(r, 2, BLACK);
                    DrawText(TextFormat("%c", ops[k]), (int)r.x + 24, (int)r.y + 10, 22, BLACK);
                }
            }

            Rectangle btnSig = { (float)PANEL_X, 550, 145, 42 };
            Rectangle btnRein = { (float)PANEL_X + 160, 550, 145, 42 };

            DrawRectangleRec(btnSig, DARKGREEN);
            DrawText((actual < NUM_PROBLEMAS - 1) ? "Siguiente" : "Completado", (int)btnSig.x + 24, (int)btnSig.y + 11, 20, WHITE);

            DrawRectangleRec(btnRein, GRAY);
            DrawText("Reiniciar", (int)btnRein.x + 28, (int)btnRein.y + 11, 20, BLACK);
        }

        EndDrawing();
    }

    sprites.liberar();
    CloseWindow();
    return 0;
}

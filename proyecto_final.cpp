#include "raylib.h"
#include <cstdlib>   // abs, rand
#include <ctime>     // time

const int CASILLA = 80;   // tamano de cada casilla en pixeles
const int MARGEN = 40;    // espacio para letras y numeros
const int PANEL = 720;    // donde empieza el panel derecho

// Devuelve el color contrario
char rival(char color) {
    if (color == 'w') return 'b';
    return 'w';
}

// ================= PIEZA =================
class Pieza {
private:
    char tipo;     // K Q R B N P  (espacio = vacia)
    char color;    // w = blanca, b = negra
    bool movida;   // sirve para el enroque
public:
    Pieza() { cambiar(' ', ' '); }
    void cambiar(char t, char c) {
        tipo = t;
        color = c;
        movida = false;
    }
    void marcarMovida() { movida = true; }
    char getTipo() { return tipo; }
    char getColor() { return color; }
    bool seMovio() { return movida; }
    bool estaVacia() { return tipo == ' '; }
};

// ================= TABLERO =================
class Tablero {
private:
    Pieza casillas[8][8];   // fila 0 = fila 8 del ajedrez

    // Revisa que no haya piezas entre el origen y el destino
    bool caminoLibre(int f1, int c1, int f2, int c2) {
        int pasoF = 0, pasoC = 0;
        if (f2 > f1) pasoF = 1;
        if (f2 < f1) pasoF = -1;
        if (c2 > c1) pasoC = 1;
        if (c2 < c1) pasoC = -1;

        int f = f1 + pasoF;
        int c = c1 + pasoC;
        while (f != f2 || c != c2) {
            if (!casillas[f][c].estaVacia()) return false;
            f += pasoF;
            c += pasoC;
        }
        return true;
    }

    bool movimientoPeon(int f1, int c1, int f2, int c2) {
        int avance = 1;          // las negras bajan
        int filaInicial = 1;
        if (casillas[f1][c1].getColor() == 'w') {
            avance = -1;         // las blancas suben
            filaInicial = 6;
        }
        bool vacio = casillas[f2][c2].estaVacia();

        // Un paso adelante
        if (c1 == c2 && f2 == f1 + avance && vacio) return true;
        // Dos pasos desde la fila inicial
        if (c1 == c2 && f1 == filaInicial && f2 == f1 + 2 * avance &&
            vacio && casillas[f1 + avance][c1].estaVacia()) return true;
        // Captura en diagonal
        if (abs(c2 - c1) == 1 && f2 == f1 + avance && !vacio) return true;
        return false;
    }

    // Enroque: el rey avanza 2 casillas hacia una torre
    bool puedeEnrocar(int f1, int c1, int f2, int c2) {
        char color = casillas[f1][c1].getColor();
        int filaRey = 0;
        if (color == 'w') filaRey = 7;

        // El rey debe estar en su casilla y sin haberse movido
        if (f1 != filaRey || f2 != filaRey || c1 != 4) return false;
        if (casillas[f1][c1].seMovio()) return false;

        int colTorre = 0;             // enroque largo
        int paso = -1;
        if (c2 > c1) {                // enroque corto
            colTorre = 7;
            paso = 1;
        }

        Pieza torre = casillas[filaRey][colTorre];
        if (torre.getTipo() != 'R' || torre.getColor() != color || torre.seMovio()) return false;
        if (!caminoLibre(filaRey, c1, filaRey, colTorre)) return false;

        // No se puede enrocar estando en jaque ni pasando por una casilla atacada
        if (enJaque(color)) return false;
        Tablero copia = *this;
        copia.casillas[filaRey][c1 + paso] = copia.casillas[filaRey][c1];
        copia.casillas[filaRey][c1].cambiar(' ', ' ');
        return !copia.enJaque(color);
    }

public:
    // Mayuscula = blanca, minuscula = negra, punto = vacia
    void cargar(const char posicion[8][9]) {
        for (int f = 0; f < 8; f++) {
            for (int c = 0; c < 8; c++) {
                char letra = posicion[f][c];
                if (letra == '.')
                    casillas[f][c].cambiar(' ', ' ');
                else if (letra >= 'A' && letra <= 'Z')
                    casillas[f][c].cambiar(letra, 'w');
                else
                    casillas[f][c].cambiar(letra - 'a' + 'A', 'b');
            }
        }
    }

    // Devuelve un puntero a la casilla
    Pieza* obtener(int f, int c) { return &casillas[f][c]; }

    // Regla de cada pieza (todavia sin revisar si el rey queda en jaque)
    bool movimientoValido(int f1, int c1, int f2, int c2) {
        Pieza* origen = &casillas[f1][c1];
        Pieza* destino = &casillas[f2][c2];

        if (origen->estaVacia()) return false;
        if (f1 == f2 && c1 == c2) return false;
        if (origen->getColor() == destino->getColor()) return false;

        int df = abs(f2 - f1);
        int dc = abs(c2 - c1);
        bool recto = (df == 0 || dc == 0);
        bool diagonal = (df == dc);

        switch (origen->getTipo()) {
            case 'P': return movimientoPeon(f1, c1, f2, c2);
            case 'N': return (df == 2 && dc == 1) || (df == 1 && dc == 2);
            case 'B': return diagonal && caminoLibre(f1, c1, f2, c2);
            case 'R': return recto && caminoLibre(f1, c1, f2, c2);
            case 'Q': return (recto || diagonal) && caminoLibre(f1, c1, f2, c2);
            case 'K':
                if (df <= 1 && dc <= 1) return true;
                if (df == 0 && dc == 2 && destino->estaVacia())
                    return puedeEnrocar(f1, c1, f2, c2);
                return false;
        }
        return false;
    }

    bool esCoronacion(int f1, int c1, int f2) {
        return casillas[f1][c1].getTipo() == 'P' && (f2 == 0 || f2 == 7);
    }

    // nueva es la pieza elegida al coronar (Q, R, B o N)
    void mover(int f1, int c1, int f2, int c2, char nueva) {
        bool coronar = esCoronacion(f1, c1, f2);
        bool enroque = casillas[f1][c1].getTipo() == 'K' && abs(c2 - c1) == 2;

        casillas[f2][c2] = casillas[f1][c1];
        casillas[f2][c2].marcarMovida();
        casillas[f1][c1].cambiar(' ', ' ');

        if (coronar) casillas[f2][c2].cambiar(nueva, casillas[f2][c2].getColor());

        if (enroque) {   // tambien se mueve la torre
            int desde = 0, hasta = 3;
            if (c2 == 6) {
                desde = 7;
                hasta = 5;
            }
            casillas[f2][hasta] = casillas[f2][desde];
            casillas[f2][hasta].marcarMovida();
            casillas[f2][desde].cambiar(' ', ' ');
        }
    }

    // Jaque: alguna pieza rival puede llegar a la casilla del rey
    bool enJaque(char color) {
        for (int fr = 0; fr < 8; fr++) {
            for (int cr = 0; cr < 8; cr++) {
                if (casillas[fr][cr].getTipo() != 'K' || casillas[fr][cr].getColor() != color) continue;

                for (int f = 0; f < 8; f++) {
                    for (int c = 0; c < 8; c++) {
                        if (casillas[f][c].getColor() == rival(color) &&
                            movimientoValido(f, c, fr, cr)) return true;
                    }
                }
            }
        }
        return false;
    }

    // Legal: cumple la regla y no deja a su rey en jaque
    bool esLegal(int f1, int c1, int f2, int c2) {
        if (!movimientoValido(f1, c1, f2, c2)) return false;
        if (casillas[f2][c2].getTipo() == 'K') return false;   // el rey no se captura

        Tablero copia = *this;               // se prueba en una copia
        copia.mover(f1, c1, f2, c2, 'Q');
        return !copia.enJaque(casillas[f1][c1].getColor());
    }

    bool tieneJugadas(char color) {
        for (int f1 = 0; f1 < 8; f1++) {
            for (int c1 = 0; c1 < 8; c1++) {
                if (casillas[f1][c1].getColor() != color) continue;
                for (int f2 = 0; f2 < 8; f2++) {
                    for (int c2 = 0; c2 < 8; c2++) {
                        if (esLegal(f1, c1, f2, c2)) return true;
                    }
                }
            }
        }
        return false;
    }

    bool esMate(char color) {
        return enJaque(color) && !tieneJugadas(color);
    }

    // RECURSIVIDAD: color debe jugar. Puede dar mate en n jugadas?
    bool buscarMate(char color, int n) {
        const char opciones[] = "QRBN";
        for (int f1 = 0; f1 < 8; f1++) {
            for (int c1 = 0; c1 < 8; c1++) {
                if (casillas[f1][c1].getColor() != color) continue;
                for (int f2 = 0; f2 < 8; f2++) {
                    for (int c2 = 0; c2 < 8; c2++) {
                        if (!esLegal(f1, c1, f2, c2)) continue;

                        int cantidad = 1;
                        if (esCoronacion(f1, c1, f2)) cantidad = 4;

                        for (int i = 0; i < cantidad; i++) {
                            Tablero copia = *this;
                            copia.mover(f1, c1, f2, c2, opciones[i]);
                            if (copia.mateForzado(color, n)) return true;
                        }
                    }
                }
            }
        }
        return false;
    }

    // color acaba de jugar: es mate, o cualquier respuesta rival pierde?
    bool mateForzado(char color, int n) {
        char otro = rival(color);
        if (!tieneJugadas(otro)) return enJaque(otro);   // mate o ahogado
        if (n <= 1) return false;                        // caso base

        for (int f1 = 0; f1 < 8; f1++) {
            for (int c1 = 0; c1 < 8; c1++) {
                if (casillas[f1][c1].getColor() != otro) continue;
                for (int f2 = 0; f2 < 8; f2++) {
                    for (int c2 = 0; c2 < 8; c2++) {
                        if (!esLegal(f1, c1, f2, c2)) continue;
                        Tablero copia = *this;
                        copia.mover(f1, c1, f2, c2, 'Q');
                        if (!copia.buscarMate(color, n - 1)) return false;   // hay defensa
                    }
                }
            }
        }
        return true;
    }
};

// ================= EJERCICIO =================
class Ejercicio {
private:
    char posicion[8][9];
    char turno;       // quien debe ganar
    int mate;         // mate en 1 o en 2
    bool resuelto;
public:
    Ejercicio() {
        turno = 'w';
        mate = 1;
        resuelto = false;
    }
    void cargar(const char p[8][9], char t, int m) {
        for (int f = 0; f < 8; f++) {
            for (int c = 0; c < 9; c++) posicion[f][c] = p[f][c];
        }
        turno = t;
        mate = m;
    }
    void preparar(Tablero* t) { t->cargar(posicion); }
    char getTurno() { return turno; }
    int getMate() { return mate; }
    bool estaResuelto() { return resuelto; }
    void marcarResuelto() { resuelto = true; }
};

// ================= LISTA DE EJERCICIOS =================
class ListaEjercicios {
private:
    static const int MAX = 40;
    Ejercicio v[MAX];
    int tam;
public:
    ListaEjercicios() { tam = 0; }

    void agregar(const char p[8][9], char turno, int mate) {
        if (tam >= MAX) return;   // validacion
        v[tam].cargar(p, turno, mate);
        tam++;
    }

    // Mezcla el banco (Fisher-Yates) y se queda solo con cantidad ejercicios
    void elegirAlAzar(int cantidad) {
        for (int i = tam - 1; i > 0; i--) {
            int j = rand() % (i + 1);
            Ejercicio aux = v[i];
            v[i] = v[j];
            v[j] = aux;
        }
        if (cantidad < tam) tam = cantidad;
    }

    // Ordenamiento burbuja: primero los mas faciles
    void ordenarPorDificultad() {
        for (int i = 0; i < tam - 1; i++) {
            for (int j = 0; j < tam - 1 - i; j++) {
                if (v[j].getMate() > v[j + 1].getMate()) {
                    Ejercicio aux = v[j];
                    v[j] = v[j + 1];
                    v[j + 1] = aux;
                }
            }
        }
    }

    bool todosResueltos() {
        for (int i = 0; i < tam; i++) {
            if (!v[i].estaResuelto()) return false;
        }
        return tam > 0;
    }

    Ejercicio* obtener(int i) { return &v[i]; }
    int getTam() { return tam; }
};

// ================= PUNTAJE =================
class Puntaje {
private:
    int puntos;
    int racha;
    int mejorRacha;
public:
    Puntaje() {
        puntos = 0;
        racha = 0;
        mejorRacha = 0;
    }
    // Mate en 1 = 10, mate en 2 = 20, y 5 extra por cada acierto seguido
    void acierto(int mate) {
        racha++;
        puntos += mate * 10 + (racha - 1) * 5;
        if (racha > mejorRacha) mejorRacha = racha;
    }
    void error() { racha = 0; }
    int getPuntos() { return puntos; }
    int getRacha() { return racha; }
    int getMejorRacha() { return mejorRacha; }
};

// ================= ANOTACIONES =================
class Anotaciones {
private:
    static const int MAX = 12;
    char lista[MAX][12];
    int tam;

    // Letra de la pieza en espanol
    char letraPieza(char tipo) {
        if (tipo == 'K') return 'R';
        if (tipo == 'Q') return 'D';
        if (tipo == 'R') return 'T';
        if (tipo == 'B') return 'A';
        if (tipo == 'N') return 'C';
        return ' ';
    }

public:
    Anotaciones() { limpiar(); }
    void limpiar() { tam = 0; }
    int getTam() { return tam; }
    const char* obtener(int i) { return lista[i]; }

    // t es el tablero ANTES de jugar
    void agregar(Tablero t, int f1, int c1, int f2, int c2, char nueva, bool correcta) {
        if (tam >= MAX) {   // si esta llena se borra la mas antigua
            for (int i = 0; i < MAX - 1; i++) {
                for (int j = 0; j < 12; j++) lista[i][j] = lista[i + 1][j];
            }
            tam = MAX - 1;
        }

        Pieza p = *t.obtener(f1, c1);
        char color = p.getColor();
        bool captura = !t.obtener(f2, c2)->estaVacia();
        char* texto = lista[tam];   // puntero a la fila nueva
        int n = 0;

        if (p.getTipo() == 'K' && abs(c2 - c1) == 2) {
            const char* enroque = "O-O-O";
            if (c2 == 6) enroque = "O-O";
            for (int i = 0; enroque[i] != '\0'; i++) texto[n++] = enroque[i];
        } else {
            if (p.getTipo() != 'P') {
                texto[n++] = letraPieza(p.getTipo());

                // Si otra pieza igual tambien llega, se aclara cual fue
                for (int f = 0; f < 8; f++) {
                    for (int c = 0; c < 8; c++) {
                        Pieza* otra = t.obtener(f, c);
                        if ((f != f1 || c != c1) && otra->getTipo() == p.getTipo() &&
                            otra->getColor() == color && t.esLegal(f, c, f2, c2) && n == 1) {
                            if (c != c1) texto[n++] = 'a' + c1;
                            else texto[n++] = '0' + (8 - f1);
                        }
                    }
                }
            } else if (captura) {
                texto[n++] = 'a' + c1;
            }
            if (captura) texto[n++] = 'x';
            texto[n++] = 'a' + c2;
            texto[n++] = '0' + (8 - f2);
            if (t.esCoronacion(f1, c1, f2)) {
                texto[n++] = '=';
                texto[n++] = letraPieza(nueva);
            }
        }

        t.mover(f1, c1, f2, c2, nueva);   // t es una copia
        if (t.esMate(rival(color))) texto[n++] = '#';
        else if (t.enJaque(rival(color))) texto[n++] = '+';
        if (!correcta) texto[n++] = '?';
        texto[n] = '\0';
        tam++;
    }
};

// ================= INTERFAZ =================
class Interfaz {
private:
    Tablero* tablero;
    ListaEjercicios* ejercicios;
    Puntaje puntaje;
    Anotaciones notas;
    Texture2D imagenes[2][6];   // fila 0 = blancas, fila 1 = negras

    int actual;          // numero de ejercicio
    int faltan;          // jugadas que faltan para el mate
    bool terminado;
    const char* mensaje;
    int filaSel, colSel;
    int pistaF, pistaC;   // casilla de la pista (-1 = sin pista)
    bool finalVisto;      // true cuando se cerro la pantalla final
    bool coronando;
    int filaCor, colCor;

    int indiceTipo(char tipo) {
        const char tipos[] = "KQRBNP";
        for (int i = 0; i < 6; i++) {
            if (tipos[i] == tipo) return i;
        }
        return 0;
    }

    void cargarEjercicio() {
        Ejercicio* e = ejercicios->obtener(actual);
        e->preparar(tablero);
        faltan = e->getMate();
        terminado = false;
        coronando = false;
        filaSel = -1;
        colSel = -1;
        pistaF = -1;
        pistaC = -1;
        if (e->estaResuelto()) mensaje = "Ya lo resolviste (no suma puntos)";
        else mensaje = "Encuentra el mate";
        notas.limpiar();
    }

    // Busca la pieza que hay que mover y marca su casilla
    bool mostrarFinal() {
        return !finalVisto && ejercicios->todosResueltos();
    }

    void dibujarFinal() {
        DrawRectangle(0, 0, 1040, 720, Fade(BLACK, 0.6f));
        DrawRectangle(140, 190, 440, 300, RAYWHITE);
        DrawRectangleLines(140, 190, 440, 300, DARKGRAY);
        DrawText("Terminaste!", 235, 215, 40, DARKGREEN);
        DrawText(TextFormat("Ejercicios resueltos: %d", ejercicios->getTam()), 175, 285, 24, BLACK);
        DrawText(TextFormat("Puntos: %d", puntaje.getPuntos()), 175, 325, 24, BLACK);
        DrawText(TextFormat("Mejor racha: %d", puntaje.getMejorRacha()), 175, 365, 24, BLACK);
        dibujarBoton(315, 425, "Cerrar");
    }

    // Busca la pieza que hay que mover y marca su casilla
    void buscarPista() {
        char color = ejercicios->obtener(actual)->getTurno();
        const char opciones[] = "QRBN";

        for (int f1 = 0; f1 < 8; f1++) {
            for (int c1 = 0; c1 < 8; c1++) {
                if (tablero->obtener(f1, c1)->getColor() != color) continue;
                for (int f2 = 0; f2 < 8; f2++) {
                    for (int c2 = 0; c2 < 8; c2++) {
                        if (!tablero->esLegal(f1, c1, f2, c2)) continue;

                        for (int i = 0; i < 4; i++) {
                            Tablero prueba = *tablero;
                            prueba.mover(f1, c1, f2, c2, opciones[i]);
                            if (prueba.mateForzado(color, faltan)) {
                                pistaF = f1;
                                pistaC = c1;
                                mensaje = "Pista: mueve la pieza azul";
                                return;
                            }
                        }
                    }
                }
            }
        }
    }

    // El rival responde con su primera jugada legal
    void responder(char color) {
        for (int f1 = 0; f1 < 8; f1++) {
            for (int c1 = 0; c1 < 8; c1++) {
                if (tablero->obtener(f1, c1)->getColor() != color) continue;
                for (int f2 = 0; f2 < 8; f2++) {
                    for (int c2 = 0; c2 < 8; c2++) {
                        if (tablero->esLegal(f1, c1, f2, c2)) {
                            notas.agregar(*tablero, f1, c1, f2, c2, 'Q', true);
                            tablero->mover(f1, c1, f2, c2, 'Q');
                            return;
                        }
                    }
                }
            }
        }
    }

    void jugar(int f1, int c1, int f2, int c2, char nueva) {
        Ejercicio* e = ejercicios->obtener(actual);
        char color = e->getTurno();

        Tablero prueba = *tablero;
        prueba.mover(f1, c1, f2, c2, nueva);
        bool correcta = prueba.mateForzado(color, faltan);
        notas.agregar(*tablero, f1, c1, f2, c2, nueva, correcta);
        pistaF = -1;   // la pista ya se uso
        pistaC = -1;

        if (!correcta) {
            puntaje.error();
            mensaje = "Incorrecto, intenta otra vez";
            return;
        }

        *tablero = prueba;
        if (tablero->esMate(rival(color))) {
            terminado = true;
            mensaje = "Correcto! Jaque mate";
            if (e->estaResuelto()) mensaje = "Correcto, pero ya estaba resuelto";
            if (!e->estaResuelto()) {   // no se suma dos veces
                puntaje.acierto(e->getMate());
                e->marcarResuelto();
            }
        } else {
            faltan--;
            responder(rival(color));
            mensaje = "Bien! Ahora remata";
        }
    }

    bool botonPulsado(int x, int y) {
        Rectangle r = { (float)x, (float)y, 90, 36 };
        return CheckCollisionPointRec(GetMousePosition(), r);
    }

    void dibujarBoton(int x, int y, const char* texto) {
        DrawRectangle(x, y, 90, 36, LIGHTGRAY);
        DrawRectangleLines(x, y, 90, 36, DARKGRAY);
        DrawText(texto, x + 8, y + 9, 18, BLACK);
    }

    void dibujarPieza(char tipo, char color, int x, int y) {
        int i = 0;
        if (color == 'b') i = 1;
        Texture2D img = imagenes[i][indiceTipo(tipo)];
        Rectangle origen = { 0, 0, (float)img.width, (float)img.height };
        Rectangle destino = { (float)x, (float)y, (float)CASILLA, (float)CASILLA };
        DrawTexturePro(img, origen, destino, { 0, 0 }, 0, WHITE);
    }

    void dibujarTablero() {
        char turno = ejercicios->obtener(actual)->getTurno();
        char enTurno = turno;
        if (terminado) enTurno = rival(turno);
        bool jaque = tablero->enJaque(enTurno);

        for (int f = 0; f < 8; f++) {
            for (int c = 0; c < 8; c++) {
                int x = MARGEN + c * CASILLA;
                int y = MARGEN + f * CASILLA;
                Pieza* p = tablero->obtener(f, c);

                Color fondo = BROWN;
                if ((f + c) % 2 == 0) fondo = BEIGE;
                if (f == pistaF && c == pistaC) fondo = SKYBLUE;
                if (f == filaSel && c == colSel) fondo = YELLOW;
                if (jaque && p->getTipo() == 'K' && p->getColor() == enTurno) fondo = RED;
                DrawRectangle(x, y, CASILLA, CASILLA, fondo);

                if (!p->estaVacia()) dibujarPieza(p->getTipo(), p->getColor(), x, y);

                // Punto verde en las jugadas legales
                if (filaSel >= 0 && tablero->esLegal(filaSel, colSel, f, c))
                    DrawCircle(x + CASILLA / 2, y + CASILLA / 2, 10, DARKGREEN);
            }
        }

        for (int i = 0; i < 8; i++) {
            // TextFormat funciona como printf y devuelve el texto
            DrawText(TextFormat("%c", 'a' + i), MARGEN + i * CASILLA + 35, MARGEN + 8 * CASILLA + 10, 20, BLACK);
            DrawText(TextFormat("%d", 8 - i), 15, MARGEN + i * CASILLA + 30, 20, BLACK);
        }

        if (coronando) {   // menu para elegir pieza
            const char opciones[] = "QRBN";
            for (int i = 0; i < 4; i++) {
                int x = MARGEN + (i + 2) * CASILLA;
                int y = MARGEN + 3 * CASILLA;
                DrawRectangle(x, y, CASILLA, CASILLA, LIGHTGRAY);
                DrawRectangleLines(x, y, CASILLA, CASILLA, BLACK);
                dibujarPieza(opciones[i], turno, x, y);
            }
        }
    }

    void dibujarPanel() {
        Ejercicio* e = ejercicios->obtener(actual);
        const char* bando = "Juegan negras";
        if (e->getTurno() == 'w') bando = "Juegan blancas";

        DrawText(TextFormat("Ejercicio %d de %d", actual + 1, ejercicios->getTam()), PANEL, 40, 24, BLACK);
        DrawText(bando, PANEL, 76, 20, DARKBLUE);
        DrawText(TextFormat("Mate en %d", e->getMate()), PANEL, 102, 20, DARKBLUE);
        DrawText(mensaje, PANEL, 140, 18, MAROON);
        if (e->estaResuelto()) DrawText("Ejercicio RESUELTO", PANEL, 160, 18, DARKGREEN);

        DrawText(TextFormat("Puntos: %d", puntaje.getPuntos()), PANEL, 185, 22, BLACK);
        DrawText(TextFormat("Racha: %d", puntaje.getRacha()), PANEL, 213, 20, BLACK);
        DrawText(TextFormat("Mejor racha: %d", puntaje.getMejorRacha()), PANEL, 239, 20, BLACK);

        DrawText("Anotaciones", PANEL, 285, 22, BLACK);
        for (int i = 0; i < notas.getTam(); i++) {
            DrawText(TextFormat("%d. %s", i + 1, notas.obtener(i)), PANEL, 315 + i * 24, 20, DARKGRAY);
        }

        dibujarBoton(PANEL + 180, 70, "Pista");
        dibujarBoton(PANEL, 644, "Anterior");
        dibujarBoton(PANEL + 100, 644, "Reiniciar");
        dibujarBoton(PANEL + 200, 644, "Siguiente");
    }

public:
    Interfaz(Tablero* t, ListaEjercicios* l) {
        tablero = t;
        ejercicios = l;
        actual = 0;
        filaCor = 0;
        colCor = 0;
        pistaF = -1;
        pistaC = -1;
        finalVisto = false;
        cargarEjercicio();
    }

    void cargarImagenes() {
        const char colores[] = "wb";
        const char tipos[] = "KQRBNP";
        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 6; j++) {
                imagenes[i][j] = LoadTexture(TextFormat("assets/%c%c.png", colores[i], tipos[j]));
            }
        }
    }

    void liberarImagenes() {
        for (int i = 0; i < 2; i++) {
            for (int j = 0; j < 6; j++) UnloadTexture(imagenes[i][j]);
        }
    }

    void revisarClic() {
        if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return;

        if (mostrarFinal()) {   // con la pantalla final solo funciona el boton
            if (botonPulsado(315, 425)) finalVisto = true;
            return;
        }

        // Botones
        if (botonPulsado(PANEL + 180, 70) && !terminado && !coronando) {
            buscarPista();
            return;
        }
        if (botonPulsado(PANEL, 644) && actual > 0) {
            actual--;
            cargarEjercicio();
            return;
        }
        if (botonPulsado(PANEL + 100, 644)) {
            cargarEjercicio();
            return;
        }
        if (botonPulsado(PANEL + 200, 644) && actual < ejercicios->getTam() - 1) {
            actual++;
            cargarEjercicio();
            return;
        }

        int x = GetMouseX() - MARGEN;
        int y = GetMouseY() - MARGEN;
        if (terminado || x < 0 || y < 0 || x >= 8 * CASILLA || y >= 8 * CASILLA) return;
        int f = y / CASILLA;
        int c = x / CASILLA;

        if (coronando) {
            const char opciones[] = "QRBN";
            if (f == 3 && c >= 2 && c <= 5) {
                coronando = false;
                jugar(filaSel, colSel, filaCor, colCor, opciones[c - 2]);
                filaSel = -1;
                colSel = -1;
            }
            return;
        }

        Pieza* p = tablero->obtener(f, c);
        if (p->getColor() == ejercicios->obtener(actual)->getTurno()) {
            filaSel = f;       // seleccionar una pieza propia
            colSel = c;
        } else if (filaSel >= 0 && tablero->esLegal(filaSel, colSel, f, c)) {
            if (tablero->esCoronacion(filaSel, colSel, f)) {
                coronando = true;
                filaCor = f;
                colCor = c;
            } else {
                jugar(filaSel, colSel, f, c, 'Q');
                filaSel = -1;
                colSel = -1;
            }
        }
    }

    void dibujar() {
        dibujarTablero();
        dibujarPanel();
        if (mostrarFinal()) dibujarFinal();
    }
};

// ================= LOS 10 EJERCICIOS =================
void cargarEjercicios(ListaEjercicios* l) {
    const char e1[8][9] = {"....rkr.", "....p.p.", "........", "........",
                           "........", "........", "........", "....K..R"};   // enroque
    const char e2[8][9] = {"rnbqkbnr", "pppp.ppp", "........", "....p...",
                           "......P.", ".....P..", "PPPPP..P", "RNBQKBNR"};
    const char e3[8][9] = {".....r.k", "......pp", ".......N", "........",
                           "........", ".Q......", "........", "......K."};
    const char e4[8][9] = {"r.bqkb.r", "pppp.ppp", "..n..n..", "....p..Q",
                           "..B.P...", "........", "PPPP.PPP", "RNB.K.NR"};
    const char e5[8][9] = {"...r..k.", ".....ppp", "........", "........",
                           "........", "........", ".....PPP", "......K."};
    const char e6[8][9] = {"..r...k.", ".....ppp", "........", "........",
                           "........", "........", "...R.PPP", "...R..K."};
    const char e7[8][9] = {"......rk", "......pp", "........", "......N.",
                           "........", "........", "........", "......K."};
    const char e8[8][9] = {"......k.", "........", ".q......", "........",
                           "........", ".......n", "......PP", ".....R.K"};
    const char e9[8][9] = {"......k.", "........", "........", "........",
                           "......n.", "........", "......PP", "......RK"};
    const char e10[8][9] = {"...r..k.", "...r.ppp", "........", "........",
                            "........", "........", ".....PPP", "..R...K."};

    l->agregar(e1, 'w', 1);
    l->agregar(e2, 'b', 1);
    l->agregar(e3, 'w', 2);
    l->agregar(e4, 'w', 1);
    l->agregar(e5, 'b', 1);
    l->agregar(e6, 'w', 2);
    l->agregar(e7, 'w', 1);
    l->agregar(e8, 'b', 2);
    l->agregar(e9, 'b', 1);
    l->agregar(e10, 'b', 2);

    // ---- 20 ejercicios nuevos (banco de 30) ----
    const char e11[8][9] = {"......k.", ".....ppp", "........", "........", "........", "........", "........", "R.....K."};
    const char e12[8][9] = {".......k", "......pp", "........", "........", "........", "........", "........", ".R....K."};
    const char e13[8][9] = {".......k", "........", ".....K..", "........", "........", "........", "........", "......Q."};
    const char e14[8][9] = {"k.......", "........", ".K......", "........", "........", "........", "........", ".......R"};
    const char e15[8][9] = {"....r.k.", ".....ppp", "........", "........", "........", "........", ".....PPP", "....R.K."};
    const char e16[8][9] = {"...q..k.", ".....ppp", "........", "........", "........", "........", ".....PPP", "......K."};
    const char e17[8][9] = {"......k.", "........", "........", "........", "......n.", "........", "......PP", "......RK"};
    const char e18[8][9] = {"....r.k.", "........", "........", "........", "........", "........", ".....PPP", "......K."};
    const char e19[8][9] = {"...R....", "....k...", "..Q.....", "........", "........", "..Kn....", "...p....", "........"};
    const char e20[8][9] = {"....R...", "........", ".......Q", "........", "k.......", "..p.....", "........", "......K."};
    const char e21[8][9] = {"........", "........", "p......n", "..R.p...", "........", "........", "k.......", ".R..K..."};
    const char e22[8][9] = {"......Q.", "..R.....", "........", ".k......", "....p.K.", "........", "........", "........"};
    const char e23[8][9] = {".Q......", "........", ".R......", "........", ".K......", "........", ".....p..", ".k......"};
    const char e24[8][9] = {".......Q", ".....p..", "........", "........", "........", "...K....", "........", "....k..."};
    const char e25[8][9] = {"K...k..r", "........", "........", "........", ".....q..", ".P..P...", "........", "........"};
    const char e26[8][9] = {"........", "....PP..", ".......r", "P.q.....", "........", "........", "...k....", ".K......"};
    const char e27[8][9] = {"........", ".q......", "...P.k..", ".......r", "........", "........", "........", ".....K.."};
    const char e28[8][9] = {"....K...", "........", "r.......", "........", "........", "k...P...", "......P.", ".......q"};
    const char e29[8][9] = {".....K..", "........", "q.......", "........", "..r.....", "........", "...P....", "......k."};
    const char e30[8][9] = {"..kr....", "........", "K...P...", "........", "P...q...", ".......P", "........", "........"};

    l->agregar(e11, 'w', 1);
    l->agregar(e12, 'w', 1);
    l->agregar(e13, 'w', 1);
    l->agregar(e14, 'w', 1);
    l->agregar(e15, 'w', 1);
    l->agregar(e16, 'b', 1);
    l->agregar(e17, 'b', 1);
    l->agregar(e18, 'b', 1);
    l->agregar(e19, 'w', 2);
    l->agregar(e20, 'w', 2);
    l->agregar(e21, 'w', 2);
    l->agregar(e22, 'w', 2);
    l->agregar(e23, 'w', 2);
    l->agregar(e24, 'w', 2);
    l->agregar(e25, 'b', 2);
    l->agregar(e26, 'b', 2);
    l->agregar(e27, 'b', 2);
    l->agregar(e28, 'b', 2);
    l->agregar(e29, 'b', 2);
    l->agregar(e30, 'b', 2);
}

int main() {
    Tablero tablero;
    ListaEjercicios ejercicios;
    srand(time(0));                    // cambia el azar en cada partida
    cargarEjercicios(&ejercicios);     // banco de 30 ejercicios
    ejercicios.elegirAlAzar(10);       // se juegan 10
    ejercicios.ordenarPorDificultad();

    SetTraceLogLevel(LOG_WARNING);   // menos texto en la terminal
    InitWindow(1040, 720, "Entrenador de ajedrez");
    SetTargetFPS(60);

    Interfaz interfaz(&tablero, &ejercicios);
    interfaz.cargarImagenes();

    while (!WindowShouldClose()) {
        interfaz.revisarClic();
        BeginDrawing();
        ClearBackground(RAYWHITE);
        interfaz.dibujar();
        EndDrawing();
    }

    interfaz.liberarImagenes();
    CloseWindow();
    return 0;
}

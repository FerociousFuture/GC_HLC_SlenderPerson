// cinematica.h - Cinematica "La nota"
// El heroe camina por el bosque perseguido por Slender, encuentra la linterna,
// mira alrededor y lee una nota: hay que juntar las notas para abrir la puerta.
#ifndef CINEMATICA_H
#define CINEMATICA_H

#include "estructuras.h"
#include "modelos.h"

#define CINE_DUR 108.0f
#define V3(x, y, z) ((Vector3){ x, y, z })
enum { CINE_SIGUE, CINE_SALIR, CINE_JUGAR };
enum { TOMA_FIJA, TOMA_ORBITA, TOMA_SIGUE, TOMA_PRIMER, TOMA_SUBJ };

// Una toma de camara. p y q son los parametros al inicio (0) y al final (1)
typedef struct Toma {
    int tipo, sujeto;               // sujeto: 0 heroe, 1 enemigo
    float t0, t1, fov0, fov1;
    Vector3 p0, p1, q0, q1;
    struct Toma *sig;
} Toma;

typedef struct { const char *titulo; float t0, t1; Toma *tomas; NodoDlg *dialogo; } Escena;

static Escena escenas[5];
static Cola cola;                   // escenas pendientes
static Pila pila;                   // escenas ya vistas
static NodoDlg *historia;           // arbol de dialogos
static Pista pS, pGap, pCabeza, pGiro, pAgacha, pExpr;
static ListaV3 bosque;
static Grafo grafo;
static Ruta ruta;
static float s7;                    // distancia donde esta la linterna
static Vector3 arbolNota;

// Estado actual de la cinematica
static struct {
    float t, s, vel, rumbo, cabeza, agacha, giroE;
    bool pausa, fin, ortho, visE, tiene;
    int vista, expr;                // vista: 0 normal, 1 cenital, 2 lateral
    Escena *esc;
    Vector3 hero, enemigo, lint, nota;
    float dist;
} cn;

// ---------- Construccion de la historia ----------

static void CineGrafo(void) {
    static const float P[10][2] = { {-30,30},{-20,22},{-12,24},{-12,12},{-2,8},{6,14},{4,0},{12,-8},{18,-16},{22,-4} };
    static const int A[][2] = { {0,1},{1,2},{1,3},{2,3},{3,4},{4,5},{4,6},{5,6},{6,7},{7,8},{7,9},{9,8} };
    grafo = (Grafo){ 0 };
    for (int i = 0; i < 10; i++) GrafoPunto(&grafo, (P[i][0] + 4) * 1.8f, (P[i][1] - 7) * 1.8f);
    for (int i = 0; i < TAM(A); i++) GrafoUnir(&grafo, A[i][0], A[i][1]);
    ruta = RutaBuscar(&grafo, 0, 8);
    s7 = RutaDistNodo(&ruta, 7);
    float fin = RutaRumbo(&ruta, ruta.largo);
    arbolNota = Vector3Add(RutaPos(&ruta, ruta.largo), Vector3Scale(Lado(fin), 2.2f));
    cn.nota = Vector3Add(RutaPos(&ruta, ruta.largo), Vector3Scale(Lado(fin), 1.6f));
}

// Arboles al azar lejos de la ruta (siempre los mismos)
static void CineBosque(void) {
    unsigned int semilla = 12345;
    for (int i = 0; i < 260; i++) {
        semilla = semilla * 1664525u + 1013904223u; float x = ((semilla >> 8) & 0xFFFF) / 32768.0f - 1;
        semilla = semilla * 1664525u + 1013904223u; float z = ((semilla >> 8) & 0xFFFF) / 32768.0f - 1;
        Vector3 p = { x * 68, 0, z * 68 };
        float d = 99;
        for (int k = 1; k < ruta.n; k++) d = fminf(d, DistSegmento((Vector2){ p.x, p.z }, ruta.p[k - 1], ruta.p[k]));
        if (d > 3.0f && DistPlano(p, arbolNota) > 2.0f) ListaAgregar(&bosque, p);
    }
}

// Valores que cambian con el tiempo (keyframes)
static void CinePistas(void) {
    float L = ruta.largo;
    float s[][2] = { {0,0}, {20,0.18f*L}, {50,0.80f*L}, {55,s7}, {81,s7}, {91,L}, {CINE_DUR+5,L} };
    for (int i = 0; i < TAM(s); i++) PistaAgregar(&pS, s[i][0], s[i][1]);
    float gap[][2] = { {20,15}, {34,9}, {44,5}, {49,3.2f} };
    for (int i = 0; i < TAM(gap); i++) PistaAgregar(&pGap, gap[i][0], gap[i][1]);
    float cab[][2] = { {0,0}, {70,0}, {72,-45}, {75,-45}, {76,0}, {77,40}, {80,40}, {82,0}, {CINE_DUR,0} };
    for (int i = 0; i < TAM(cab); i++) PistaAgregar(&pCabeza, cab[i][0], cab[i][1]);
    float gi[][2] = { {0,0}, {70,0}, {73,-35}, {77,-35}, {79,40}, {82,40}, {84,0}, {CINE_DUR,0} };
    for (int i = 0; i < TAM(gi); i++) PistaAgregar(&pGiro, gi[i][0], gi[i][1]);
    float ag[][2] = { {0,0}, {55,0}, {57.5f,55}, {59,55}, {61,0}, {CINE_DUR,0} };
    for (int i = 0; i < TAM(ag); i++) PistaAgregar(&pAgacha, ag[i][0], ag[i][1]);
    float ex[][2] = { {0,EXP_NEUTRO}, {20,EXP_ENOJADO}, {44,EXP_LOCURA}, {49,EXP_NEUTRO}, {76,EXP_MALICIA}, {102,EXP_LOCURA} };
    for (int i = 0; i < TAM(ex); i++) PistaAgregar(&pExpr, ex[i][0], ex[i][1]);
}

static void TomaNueva(Escena *e, int tipo, int suj, float t0, float t1, Vector3 p0, Vector3 p1, Vector3 q0, Vector3 q1, float f0, float f1) {
    Toma *t = calloc(1, sizeof *t);
    *t = (Toma){ tipo, suj, t0, t1, f0, f1, p0, p1, q0, q1, NULL };
    Toma **u = &e->tomas;
    while (*u) u = &(*u)->sig;
    *u = t;
}

static void Linea(int escena, const char *quien, const char *texto, float t0, float t1) {
    Color c = !strcmp(quien, "Heroe") ? SKYBLUE : !strcmp(quien, "Slender") ? RED : !strcmp(quien, "Nota") ? GOLD : LIGHTGRAY;
    DlgHijo(escenas[escena].dialogo, DlgNuevo(quien, texto, t0, t1, c));
}

// Tomas de camara y dialogos de cada escena
static void CineEscenas(void) {
    static const char *titulos[5] = { "EL BOSQUE", "LA PERSECUCION", "LA LINTERNA", "MIRANDO ALREDEDOR", "LA NOTA" };
    static const float inicio[6] = { 0, 20, 50, 70, 90, CINE_DUR };
    historia = DlgNuevo("Historia", "", 0, CINE_DUR, WHITE);
    for (int i = 0; i < 5; i++)
        escenas[i] = (Escena){ titulos[i], inicio[i], inicio[i + 1], NULL, DlgHijo(historia, DlgNuevo("Escena", titulos[i], inicio[i], inicio[i + 1], WHITE)) };
    Escena *e = escenas;
    Vector3 z = V3(0, 0, 0);

    // Escena 1: el heroe entra al bosque
    TomaNueva(&e[0], TOMA_ORBITA, 0, 0, 9, V3(9,3,200), V3(7,2,140), V3(0,1.2f,0), V3(0,1.2f,0), 70, 70);
    TomaNueva(&e[0], TOMA_SIGUE, 0, 9, 20, V3(1.2f,2,5), V3(1,1.8f,4), V3(0,1.4f,6), V3(0,1.4f,6), 70, 70);
    Linea(0, "Narrador", "Medianoche. Un bosque del que nadie ha vuelto.", 1, 7);
    Linea(0, "Heroe", "Tengo que encontrar la salida antes del amanecer...", 9, 16);

    // Escena 2: Slender lo persigue
    TomaNueva(&e[1], TOMA_ORBITA, 0, 20, 27, V3(6,1,130), V3(5,0.9f,120), V3(0,1.3f,0), V3(0,1.3f,0), 70, 65);
    TomaNueva(&e[1], TOMA_PRIMER, 1, 27, 34, V3(2.2f,0.1f,25), V3(1.6f,0.1f,0), z, z, 55, 50);
    TomaNueva(&e[1], TOMA_ORBITA, 0, 34, 41, V3(4,0.4f,110), V3(3.5f,0.5f,150), V3(0,1.2f,0), V3(0,1.2f,0), 75, 75);
    TomaNueva(&e[1], TOMA_PRIMER, 1, 41, 46, V3(1.8f,0,0), V3(0.9f,0,0), z, z, 50, 40);
    TomaNueva(&e[1], TOMA_ORBITA, 0, 46, 50, V3(10,9,30), V3(10,10,90), z, z, 60, 60);
    Linea(1, "Heroe", "Quien anda ahi? Que es esa cara?", 21, 26);
    Linea(1, "Slender", "No... puedes... escapar.", 27, 33);
    Linea(1, "Heroe", "Corre! No mires atras!", 34, 39);
    Linea(1, "Slender", "Te estaba esperando.", 40, 46);
    Linea(1, "Heroe", "Donde... se fue?", 46, 50);

    // Escena 3: encuentra la linterna
    TomaNueva(&e[2], TOMA_SIGUE, 0, 50, 56, V3(0.5f,1.8f,3.5f), V3(0.4f,1.6f,3), V3(0,1,4), V3(0,0.6f,4), 70, 70);
    TomaNueva(&e[2], TOMA_ORBITA, 0, 56, 61, V3(3.2f,0.3f,60), V3(2.4f,0.2f,10), V3(0,0.6f,0), V3(0,0.6f,0), 60, 55);
    TomaNueva(&e[2], TOMA_ORBITA, 0, 61, 70, V3(2.6f,0.6f,150), V3(3.5f,1,200), V3(0,1.1f,0), V3(0,1.1f,0), 65, 65);
    Linea(2, "Narrador", "Entre la maleza, algo brilla en el suelo.", 51, 56);
    Linea(2, "Heroe", "Una linterna... todavia funciona.", 57, 62);
    Linea(2, "Heroe", "Siento que alguien me observa.", 63, 69);

    // Escena 4: mira alrededor
    TomaNueva(&e[3], TOMA_ORBITA, 0, 70, 76, V3(5,0.4f,200), V3(5,0.8f,290), V3(0,1.2f,0), V3(0,1.2f,0), 70, 70);
    TomaNueva(&e[3], TOMA_SUBJ, 0, 76, 84, z, z, z, z, 75, 75);
    TomaNueva(&e[3], TOMA_SIGUE, 0, 84, 90, V3(1.6f,1.6f,3), V3(1.4f,1.7f,2.6f), V3(0,1.2f,5), V3(0,1.2f,5), 70, 70);
    Linea(3, "Heroe", "Silencio... demasiado silencio.", 71, 76);
    Linea(3, "Heroe", "Alli habia algo... ya no esta.", 77, 82);
    Linea(3, "Heroe", "Hay un papel clavado en ese arbol.", 83, 89);

    // Escena 5: la nota
    TomaNueva(&e[4], TOMA_ORBITA, 0, 90, 97, V3(3.5f,0.5f,60), V3(3,0.3f,95), V3(0,1.3f,0), V3(0,1.3f,0), 65, 65);
    TomaNueva(&e[4], TOMA_ORBITA, 0, 97, 102, V3(8,1.2f,150), V3(7,1,140), V3(0,1.6f,0), V3(0,1.6f,0), 65, 60);
    TomaNueva(&e[4], TOMA_PRIMER, 1, 102, CINE_DUR, V3(3.2f,0,10), V3(1.2f,0,0), z, z, 60, 45);
    Linea(4, "Nota", "Para escapar de el tienes que encontrar las 5 notas. Solo asi se abrira la puerta.", 91, 100);
    Linea(4, "Heroe", "Cinco notas... y la puerta se abrira.", 100, 105);
    Linea(4, "Slender", "No... las... encontraras.", 105, 108);
}

// ---------- Control ----------

static void CineReiniciar(void) {
    VaciarCola(&cola);
    VaciarPila(&pila);
    for (int i = 1; i < 5; i++) ColaMeter(&cola, &escenas[i]);
    cn.esc = &escenas[0];
    cn.t = 0; cn.pausa = cn.fin = cn.ortho = cn.tiene = cn.visE = false; cn.vista = 0;
}

static void CineIniciar(void) {
    CineGrafo();
    CineBosque();
    CinePistas();
    CineEscenas();
    CineReiniciar();
}

static void CineLiberar(void) {
    for (int i = 0; i < 5; i++)
        for (Toma *t = escenas[i].tomas, *s; t; t = s) { s = t->sig; free(t); }
    DlgLiberar(historia);
    PistaLiberar(&pS); PistaLiberar(&pGap); PistaLiberar(&pCabeza); PistaLiberar(&pGiro); PistaLiberar(&pAgacha); PistaLiberar(&pExpr);
    ListaLiberar(&bosque);
    VaciarCola(&cola); VaciarPila(&pila);
}

// Salta a la escena siguiente (+1) o anterior (-1)
static void CineSaltar(int dir) {
    if (dir > 0) {
        Escena *sig = ColaSacar(&cola);
        if (sig) { PilaMeter(&pila, cn.esc); cn.esc = sig; cn.t = sig->t0; cn.fin = false; }
    } else if (cn.t - cn.esc->t0 > 2) { cn.t = cn.esc->t0; cn.fin = false; }
    else {
        Escena *ant = PilaSacar(&pila);
        if (ant) { ColaAlFrente(&cola, cn.esc); cn.esc = ant; cn.t = ant->t0; cn.fin = false; }
    }
}

// Parpadeo del enemigo al aparecer y desaparecer
static bool Parpadeo(float t, float t0, float t1) {
    return (t > t0 + 0.6f && t < t1 - 0.6f) || fmodf(t * 13, 1) < 0.5f;
}

// Calcula donde esta cada personaje en el tiempo actual
static void CineEstado(void) {
    float t = cn.t, L = ruta.largo;
    cn.s = PistaValor(&pS, t, PISTA_LINEAL);
    cn.vel = (PistaValor(&pS, t + 0.2f, PISTA_LINEAL) - cn.s) / 0.2f;
    cn.hero = RutaPos(&ruta, cn.s);

    // Al final el heroe gira hacia la nota
    float base = RutaRumbo(&ruta, cn.s) + PistaValor(&pGiro, t, PISTA_SUAVE);
    float haciaNota = atan2f(cn.nota.x - cn.hero.x, cn.nota.z - cn.hero.z) * RAD2DEG;
    cn.rumbo = base + DifAngulo(base, haciaNota) * Suave((t - 86) / 4);
    cn.cabeza = PistaValor(&pCabeza, t, PISTA_SUAVE);
    cn.agacha = PistaValor(&pAgacha, t, PISTA_SUAVE);
    cn.tiene = t >= 59;
    cn.lint = RutaPos(&ruta, s7 + 0.9f);
    cn.expr = (int)PistaValor(&pExpr, t, PISTA_ESCALON);

    // Enemigo: persigue, y despues aparece quieto en varios puntos
    float r7 = RutaRumbo(&ruta, s7), rf = RutaRumbo(&ruta, L);
    Vector3 pos = RutaPos(&ruta, cn.s - 15);
    cn.visE = false;
    if (t >= 20 && t < 49) {
        pos = RutaPos(&ruta, cn.s - PistaValor(&pGap, t, PISTA_LINEAL));
        cn.visE = Parpadeo(t, 20, 49);
    } else if (t >= 62 && t < 69) {
        pos = Vector3Add(RutaPos(&ruta, s7 - 14), Vector3Scale(Lado(r7), 3.5f));
        cn.visE = Parpadeo(t, 62, 69);
    } else if (t >= 76 && t < 81) {
        pos = Vector3Add(cn.hero, Vector3Scale(Adelante(r7 + 80), 9));
        cn.visE = Parpadeo(t, 76, 81);
    } else if (t >= 94) {
        float atras = Lerp(10, 5, Clamp((t - 94) / 14, 0, 1));
        pos = Vector3Add(RutaPos(&ruta, L - atras), Vector3Scale(Lado(rf), 1.5f));
        cn.visE = Parpadeo(t, 94, CINE_DUR + 1);
    }
    cn.enemigo = pos;
    cn.giroE = atan2f(cn.hero.x - pos.x, cn.hero.z - pos.z) * RAD2DEG;
}

static int CineActualizar(float dt) {
    if (IsKeyPressed(KEY_ESCAPE)) return CINE_SALIR;
    if (IsKeyPressed(KEY_ENTER)) return CINE_JUGAR;
    if (IsKeyPressed(KEY_SPACE)) cn.pausa = !cn.pausa;
    if (IsKeyPressed(KEY_R)) CineReiniciar();
    if (IsKeyPressed(KEY_O)) cn.ortho = !cn.ortho;
    if (IsKeyPressed(KEY_V)) cn.vista = (cn.vista + 1) % 3;
    if (IsKeyPressed(KEY_RIGHT)) CineSaltar(1);
    if (IsKeyPressed(KEY_LEFT)) CineSaltar(-1);

    // El reloj avanza y cambia de escena con la cola
    if (!cn.pausa && !cn.fin) {
        cn.t += dt;
        if (cn.t >= cn.esc->t1) {
            Escena *sig = ColaSacar(&cola);
            if (sig) { PilaMeter(&pila, cn.esc); cn.esc = sig; }
            else { cn.t = CINE_DUR; cn.fin = true; }
        }
    }
    CineEstado();
    return CINE_SIGUE;
}

// ---------- Camara ----------

static void TomaCamara(const Toma *T, float t, Vector3 *pos, Vector3 *obj, float *fov) {
    float e = Suave((t - T->t0) / (T->t1 - T->t0));
    Vector3 p = Vector3Lerp(T->p0, T->p1, e), q = Vector3Lerp(T->q0, T->q1, e);
    Vector3 suj = T->sujeto == 1 ? cn.enemigo : cn.hero;
    *fov = Lerp(T->fov0, T->fov1, e);
    switch (T->tipo) {
    case TOMA_FIJA:                         // camara fija con dolly
        *pos = p; *obj = q;
        break;
    case TOMA_ORBITA: {                     // gira alrededor del sujeto
        Vector3 c = { suj.x, q.y, suj.z };
        *pos = PosOrbita(c, p.x, p.z * DEG2RAD, p.y);
        *obj = c;
    } break;
    case TOMA_SIGUE: {                      // detras del heroe
        Vector3 f = Adelante(cn.rumbo);
        *pos = Vector3Add(Vector3Add(cn.hero, Vector3Scale(Lado(cn.rumbo), p.x)), Vector3Subtract(V3(0, p.y, 0), Vector3Scale(f, p.z)));
        *obj = Vector3Add(Vector3Add(cn.hero, V3(0, q.y, 0)), Vector3Scale(f, q.z));
    } break;
    case TOMA_PRIMER: {                     // primer plano del rostro
        Vector3 cara = FlotaRostro(cn.enemigo);
        float ang = atan2f(cn.hero.x - cn.enemigo.x, cn.hero.z - cn.enemigo.z) * RAD2DEG + p.z;
        *pos = Vector3Add(Vector3Add(cara, Vector3Scale(Adelante(ang), p.x)), V3(0, p.y, 0));
        *obj = cara;
    } break;
    default: {                              // ojos del heroe
        float h = cn.rumbo + cn.cabeza;
        *pos = Vector3Add(Vector3Add(cn.hero, V3(0, 1.62f, 0)), Vector3Scale(Adelante(h), 0.15f));
        *obj = Vector3Add(Vector3Add(*pos, Adelante(h)), V3(0, -0.05f, 0));
    }
    }
}

// Camara y luces del cuadro actual
static void CinePreparar(Vista *v) {
    Vector3 pos, obj;
    float fov = 70;
    if (cn.vista == 1) { pos = Vector3Add(cn.hero, V3(0, 24, 0.5f)); obj = cn.hero; fov = 60; }
    else if (cn.vista == 2) { pos = Vector3Add(cn.hero, Vector3Add(Vector3Scale(Lado(cn.rumbo), 10), V3(0, 2.5f, 0))); obj = Vector3Add(cn.hero, V3(0, 1.2f, 0)); }
    else {
        Toma *T = NULL, *ant = NULL;
        for (int i = 0; i < 5; i++)
            for (Toma *x = escenas[i].tomas; x; x = x->sig) if (cn.t >= x->t0) { ant = T; T = x; }
        TomaCamara(T, cn.t, &pos, &obj, &fov);
        float w = Suave((cn.t - T->t0) / 0.6f);      // transicion suave entre tomas
        if (ant && w < 1) {
            Vector3 p0, o0; float f0;
            TomaCamara(ant, ant->t1, &p0, &o0, &f0);
            pos = Vector3Lerp(p0, pos, w); obj = Vector3Lerp(o0, obj, w); fov = Lerp(f0, fov, w);
        }
    }
    v->cam = NuevaCamara(pos, obj, fov);
    v->orto = cn.ortho;
    cn.dist = Vector3Distance(pos, obj);

    // Luces: con la linterna sale de la mano del heroe
    Vector3 azul = cn.visE ? LuzAzul(FlotaRostro(cn.enemigo), pos) : V3(0, -500, 0);
    v->luces = (Luces){ pos, Vector3Normalize(Vector3Subtract(obj, pos)), azul, false, false, cn.tiene ? 1.0f : 1.8f };
    if (cn.tiene) {
        float h = cn.rumbo + cn.cabeza;
        v->luces.dir = Vector3Normalize(V3(sinf(h * DEG2RAD), -0.06f, cosf(h * DEG2RAD)));
        v->luces.pos = Vector3Add(Vector3Add(cn.hero, V3(0, 1.25f, 0)), Vector3Scale(Adelante(h), 0.5f));
        v->luces.linterna = true;
    }
    v->fondo = Fondo(false);
    exprObjetivo = cn.expr;
}

// ---------- Dibujo ----------

static void CineDibujar3D(void) {
    float t = cn.t;
    Brillo(MAT_ENTORNO);
    Parte(&suelo, texPasto, V3(0, 0, 0), Vector3One(), WHITE);
    for (int i = 0; i < bosque.n; i++) DibujarArbol(bosque.v[i], 0.8f + (i % 5) * 0.15f, i);
    DibujarArbol(arbolNota, 1.1f, 2);
    DibujarNota(V3(cn.nota.x, 1.35f, cn.nota.z));
    DrawSphere(V3(cn.hero.x + 40, 45, cn.hero.z - 80), 4, (Color){ 220, 225, 240, 255 });

    // Linterna tirada en el suelo
    if (!cn.tiene) {
        Vector3 a = V3(cn.lint.x, 0.05f, cn.lint.z), b = Vector3Add(a, Vector3Scale(Adelante(40), 0.32f));
        DrawCylinderEx(a, b, 0.035f, 0.05f, 12, (Color){ 55, 55, 62, 255 });
        DrawSphere(b, 0.05f + 0.012f * sinf(t * 6), (Color){ 255, 250, 205, 255 });
    }

    bool anda = cn.vel > 0.15f;
    DibujarHeroe(cn.hero, cn.rumbo, (PoseHeroe){ anda ? cn.s * 0.35f : t * 0.3f, anda, cn.cabeza, cn.agacha, cn.tiene });
    if (cn.visE) DibujarRostro(FlotaRostro(cn.enemigo), cn.giroE, 0.8f);
}

// Texto de la nota que lee el heroe
static void NotaPapel(float alpha) {
    static const char *lineas[] = { "PARA ESCAPAR DE EL", "TIENES QUE ENCONTRAR", "LAS 5 NOTAS.", "SOLO ASI SE ABRIRA", "LA PUERTA." };
    int W = GetScreenWidth(), H = GetScreenHeight();
    Rectangle r = { W / 2 - 280, H / 2 - 190, 560, 340 };
    DrawRectangleRec(r, Fade((Color){ 235, 225, 180, 255 }, alpha));
    DrawRectangleLinesEx(r, 4, Fade((Color){ 120, 90, 50, 255 }, alpha));
    for (int i = 0; i < TAM(lineas); i++) {
        int w = MeasureText(lineas[i], 32);
        DrawText(lineas[i], W / 2 - w / 2, (int)r.y + 40 + i * 55, 32, Fade((Color){ 90, 20, 20, 255 }, alpha));
    }
}

// Subtitulos y menus en proyeccion ortografica (rlOrtho)
static void CineUI(void) {
    int W = GetScreenWidth(), H = GetScreenHeight();
    rlDrawRenderBatchActive();
    rlMatrixMode(RL_PROJECTION);
    rlPushMatrix();
    rlLoadIdentity();
    rlOrtho(0, W, H, 0, 0, 1);
    rlMatrixMode(RL_MODELVIEW);
    rlLoadIdentity();

    float t = cn.t;
    DrawRectangle(0, 0, W, 64, BLACK);              // barras de cine
    DrawRectangle(0, H - 64, W, 64, BLACK);

    // Titulo de escena
    int num = (int)(cn.esc - escenas) + 1;
    float aparece = Clamp(3.5f - (t - cn.esc->t0), 0, 1);
    if (aparece > 0) DrawText(TextFormat("ESCENA %d  -  %s", num, cn.esc->titulo), 40, 84, 26, Fade(RAYWHITE, aparece));

    // Dialogo activo (recorre los hijos de la escena en el arbol)
    for (NodoDlg *n = cn.esc->dialogo->hijo; n; n = n->sig) {
        if (t < n->t0 || t >= n->t1) continue;
        if (!strcmp(n->quien, "Nota")) { NotaPapel(Clamp((t - n->t0) * 2, 0, 1)); continue; }
        int letras = (int)((t - n->t0) * 30), y = H - 64 - 85;
        Texto(n->quien, y, 20, n->color);
        DrawText(TextSubtext(n->texto, 0, letras), (W - MeasureText(n->texto, 28)) / 2, y + 30, 28, RAYWHITE);
    }

    // Progreso y controles
    DrawRectangle(40, H - 24, W - 80, 4, Fade(GRAY, 0.5f));
    DrawRectangle(40, H - 24, (int)((W - 80) * t / CINE_DUR), 4, RED);
    DrawText(TextFormat("%d:%02d / %d:%02d", (int)t / 60, (int)t % 60, (int)CINE_DUR / 60, (int)CINE_DUR % 60), W - 150, H - 50, 16, LIGHTGRAY);
    DrawText("ESPACIO pausa | R reiniciar | <- -> escena | O ortografica | V vista | ENTER jugar | ESC menu", 40, H - 50, 16, GRAY);
    if (cn.pausa) DrawText("PAUSA", W - 110, 80, 26, GOLD);
    if (cn.ortho) DrawText("ORTOGRAFICA", W - 200, 110, 20, SKYBLUE);
    if (cn.vista) DrawText(cn.vista == 1 ? "VISTA CENITAL" : "VISTA LATERAL", W - 200, 136, 20, SKYBLUE);

    // Entrada y salida en negro
    float negro = fmaxf(1 - t / 1.5f, (t - (CINE_DUR - 2)) / 2);
    if (negro > 0) DrawRectangle(0, 0, W, H, Fade(BLACK, Clamp(negro, 0, 1)));
    if (cn.fin) {
        Texto("ENCUENTRA LAS NOTAS", H / 2 - 40, 60, RED);
        Texto("ENTER: jugar    R: repetir    ESC: menu", H / 2 + 40, 24, RAYWHITE);
    }

    rlDrawRenderBatchActive();
    rlMatrixMode(RL_PROJECTION);
    rlPopMatrix();
    rlMatrixMode(RL_MODELVIEW);
}

#endif

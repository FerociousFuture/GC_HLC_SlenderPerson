// estructuras de datos: cola, pila, listas, arbol y grafo
#ifndef ESTRUCTURAS_H
#define ESTRUCTURAS_H

#include "utilidades.h"

// cola y pila (guardan punteros)
typedef struct Nodo { void *dato; struct Nodo *sig; } Nodo;
typedef struct { Nodo *frente, *fin; } Cola;
typedef struct { Nodo *tope; } Pila;

static void ColaMeter(Cola *c, void *d) {
    Nodo *n = calloc(1, sizeof *n);
    n->dato = d;
    if (c->fin) c->fin->sig = n; else c->frente = n;
    c->fin = n;
}
static void ColaAlFrente(Cola *c, void *d) {
    Nodo *n = calloc(1, sizeof *n);
    n->dato = d; n->sig = c->frente; c->frente = n;
    if (!c->fin) c->fin = n;
}
static void *ColaSacar(Cola *c) {
    Nodo *n = c->frente;
    if (!n) return NULL;
    void *d = n->dato;
    c->frente = n->sig;
    if (!c->frente) c->fin = NULL;
    free(n);
    return d;
}
static void PilaMeter(Pila *p, void *d) {
    Nodo *n = calloc(1, sizeof *n);
    n->dato = d; n->sig = p->tope; p->tope = n;
}
static void *PilaSacar(Pila *p) {
    Nodo *n = p->tope;
    if (!n) return NULL;
    void *d = n->dato;
    p->tope = n->sig;
    free(n);
    return d;
}
static void VaciarCola(Cola *c) { while (c->frente) ColaSacar(c); }
static void VaciarPila(Pila *p) { while (p->tope) PilaSacar(p); }

// inventario: lista enlazada de objetos recogidos
typedef struct Objeto { char nombre[32]; const char *texto; int id; struct Objeto *sig; } Objeto;
typedef struct { Objeto *ini, *fin; int n; } Inventario;

static void InvAgregar(Inventario *l, const char *nombre, const char *texto, int id) {
    Objeto *o = calloc(1, sizeof *o);
    snprintf(o->nombre, sizeof o->nombre, "%s", nombre);
    o->texto = texto; o->id = id;
    if (l->fin) l->fin->sig = o; else l->ini = o;
    l->fin = o; l->n++;
}
static void InvVaciar(Inventario *l) {
    while (l->ini) { Objeto *o = l->ini; l->ini = o->sig; free(o); }
    *l = (Inventario){ 0 };
}

// listas dinamicas
typedef struct { Vector3 *v; int n, cap; } ListaV3;

static void ListaAgregar(ListaV3 *l, Vector3 p) {
    if (l->n == l->cap) { l->cap = l->cap ? l->cap * 2 : 16; l->v = realloc(l->v, l->cap * sizeof(Vector3)); }
    l->v[l->n++] = p;
}
static void ListaLiberar(ListaV3 *l) { free(l->v); *l = (ListaV3){ 0 }; }

// pista de keyframes: valor que cambia con el tiempo
typedef struct { float t, v; } Key;
typedef struct { Key *k; int n, cap; } Pista;
enum { PISTA_LINEAL, PISTA_SUAVE, PISTA_ESCALON };

static void PistaAgregar(Pista *p, float t, float v) {
    if (p->n == p->cap) { p->cap = p->cap ? p->cap * 2 : 8; p->k = realloc(p->k, p->cap * sizeof(Key)); }
    p->k[p->n++] = (Key){ t, v };
}
static float PistaValor(const Pista *p, float t, int modo) {
    if (p->n == 0) return 0;
    if (t <= p->k[0].t) return p->k[0].v;
    for (int i = 1; i < p->n; i++)
        if (t < p->k[i].t) {
            if (modo == PISTA_ESCALON) return p->k[i - 1].v;
            float u = (t - p->k[i - 1].t) / (p->k[i].t - p->k[i - 1].t);
            return Lerp(p->k[i - 1].v, p->k[i].v, modo == PISTA_SUAVE ? Suave(u) : u);
        }
    return p->k[p->n - 1].v;
}
static void PistaLiberar(Pista *p) { free(p->k); *p = (Pista){ 0 }; }

// arbol de dialogos (primer hijo / siguiente hermano)
typedef struct NodoDlg {
    const char *quien, *texto;
    float t0, t1;
    Color color;
    struct NodoDlg *hijo, *sig;
} NodoDlg;

static NodoDlg *DlgNuevo(const char *quien, const char *texto, float t0, float t1, Color c) {
    NodoDlg *n = calloc(1, sizeof *n);
    n->quien = quien; n->texto = texto; n->t0 = t0; n->t1 = t1; n->color = c;
    return n;
}
static NodoDlg *DlgHijo(NodoDlg *padre, NodoDlg *h) {
    NodoDlg **u = &padre->hijo;
    while (*u) u = &(*u)->sig;
    *u = h;
    return h;
}
static void DlgLiberar(NodoDlg *n) {
    if (!n) return;
    DlgLiberar(n->hijo); DlgLiberar(n->sig); free(n);
}

// grafo de puntos con aristas
#define GRAFO_MAX 16
typedef struct { Vector2 punto[GRAFO_MAX]; bool ady[GRAFO_MAX][GRAFO_MAX]; int n; } Grafo;

static void GrafoPunto(Grafo *g, float x, float z) { g->punto[g->n++] = (Vector2){ x, z }; }
static void GrafoUnir(Grafo *g, int a, int b) { g->ady[a][b] = g->ady[b][a] = true; }

// ruta: camino del grafo convertido en una linea con distancias
typedef struct { int id[GRAFO_MAX]; Vector2 p[GRAFO_MAX]; float acum[GRAFO_MAX]; int n; float largo; } Ruta;

// camino con menos saltos entre dos puntos (BFS)
static Ruta RutaBuscar(const Grafo *g, int ini, int fin) {
    int prev[GRAFO_MAX], cola[GRAFO_MAX], h = 0, t = 0;
    for (int i = 0; i < g->n; i++) prev[i] = -2;
    prev[ini] = -1; cola[t++] = ini;
    while (h < t) {
        int u = cola[h++];
        for (int v = 0; v < g->n; v++) if (g->ady[u][v] && prev[v] == -2) { prev[v] = u; cola[t++] = v; }
    }
    int tmp[GRAFO_MAX], n = 0;
    for (int v = fin; v != -1; v = prev[v]) tmp[n++] = v;
    Ruta r = { 0 };
    r.n = n;
    for (int i = 0; i < n; i++) {
        r.id[i] = tmp[n - 1 - i];
        r.p[i] = g->punto[r.id[i]];
        if (i) r.acum[i] = r.acum[i - 1] + Vector2Distance(r.p[i - 1], r.p[i]);
    }
    r.largo = r.acum[n - 1];
    return r;
}

// distancia recorrida hasta llegar a un punto del grafo
static float RutaDistNodo(const Ruta *r, int id) {
    for (int i = 0; i < r->n; i++) if (r->id[i] == id) return r->acum[i];
    return 0;
}

// posicion a distancia s, Con s < 0 sigue hacia atras del primer tramo
static Vector3 RutaPos(const Ruta *r, float s) {
    if (s <= 0) {
        Vector2 d = Vector2Normalize(Vector2Subtract(r->p[1], r->p[0]));
        return (Vector3){ r->p[0].x + d.x * s, 0, r->p[0].y + d.y * s };
    }
    s = fminf(s, r->largo);
    for (int i = 1; i < r->n; i++)
        if (s <= r->acum[i]) {
            float u = (s - r->acum[i - 1]) / (r->acum[i] - r->acum[i - 1]);
            return (Vector3){ Lerp(r->p[i - 1].x, r->p[i].x, u), 0, Lerp(r->p[i - 1].y, r->p[i].y, u) };
        }
    return (Vector3){ r->p[r->n - 1].x, 0, r->p[r->n - 1].y };
}

// direccion de avance (grados) en la distancia s
static float RutaRumbo(const Ruta *r, float s) {
    s = Clamp(s, 0.4f, r->largo - 0.4f);
    Vector3 a = RutaPos(r, s - 0.4f), b = RutaPos(r, s + 0.4f);
    return atan2f(b.x - a.x, b.z - a.z) * RAD2DEG;
}

#endif

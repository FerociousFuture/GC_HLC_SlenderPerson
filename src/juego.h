// juego.h - Partida: nivel, jugador, enemigo, mundo y HUD
#ifndef JUEGO_H
#define JUEGO_H

#include "modelos.h"

#define ARBOLES 220
#define NOTAS 5
#define NIVELES 2

static Vector3 arbol[ARBOLES], nota[NOTAS], jugador, enemigo;
static bool recogida[NOTAS], linterna, sol;
static float giro, yaw, pitch, vida, energia, reloj, exprForzada;
static int nivel, total;

// Estados del enemigo: espera quieto, persigue o esta oculto
enum { E_ESPERA, E_PERSIGUE, E_OCULTO };
static int modoEnemigo = E_OCULTO;
static float mirada, persigueT;      // tiempo que lo miras / tiempo de persecucion que le queda
static bool vistoAhora, rostroVisible = true;

// ---------- Nivel ----------

static Vector3 PuntoLibre(float minimo) {
    Vector3 p;
    do p = (Vector3){ Azar(MAPA - 3), 0, Azar(MAPA - 3) };
    while (Vector3Length(p) < minimo);
    return p;
}

static void JuegoNuevo(int n) {
    nivel = n; total = 0; vida = energia = 100; yaw = pitch = 0; linterna = true; exprForzada = 0;
    jugador = (Vector3){ 0, 1.7f, 0 };
    for (int i = 0; i < ARBOLES; i++) arbol[i] = PuntoLibre(4);
    for (int i = 0; i < NOTAS; i++) { nota[i] = PuntoLibre(10); recogida[i] = false; }
    // Quita arboles que tapan notas o la salida
    for (int i = 0; i < ARBOLES; i++) {
        for (int j = 0; j < NOTAS; j++) if (Vector3Distance(arbol[i], nota[j]) < 2) arbol[i].x += 4;
        if (Vector3Distance(arbol[i], (Vector3){ 0, 0, -MAPA }) < 6) arbol[i].z += 8;
    }
    modoEnemigo = E_OCULTO; reloj = 5.0f; mirada = 0; vistoAhora = false;   // aparece a los 5 s
}

static int NotaCercana(void) {
    for (int i = 0; i < NOTAS; i++)
        if (!recogida[i] && DistPlano(jugador, nota[i]) < 2.2f) return i;
    return -1;
}

// ---------- Enemigo ----------

// Un punto sirve si esta en el mapa y no cae en un arbol
static bool LugarValido(Vector3 p) {
    if (fabsf(p.x) > MAPA - 1 || fabsf(p.z) > MAPA - 1) return false;
    for (int i = 0; i < ARBOLES; i++)
        if (DistPlano(p, arbol[i]) < 1.2f) return false;
    return true;
}

// Lo ves si esta frente a ti, cerca y sin arbol en medio
static bool LoVes(void) {
    Vector3 obj = FlotaRostro(enemigo);
    Vector3 d = Vector3Normalize(Vector3Subtract(obj, jugador));
    if (Vector3DotProduct(d, Mirada(yaw, pitch)) < 0.82f || Vector3Distance(jugador, obj) > 35) return false;
    for (int i = 0; i < ARBOLES; i++)
        if (DistSegmento((Vector2){ arbol[i].x, arbol[i].z }, (Vector2){ jugador.x, jugador.z }, (Vector2){ obj.x, obj.z }) < 0.7f) return false;
    return true;
}

// Aparece cerca del jugador (mas cerca con mas notas), de preferencia fuera de su vista
static void Teletransportar(void) {
    float radio = fmaxf(7.0f, 20.0f - total * 2.2f - nivel * 1.0f);
    Vector3 frente = { sinf(yaw), 0, -cosf(yaw) }, mejor = { 0 };
    bool hay = false;
    for (int intento = 0; intento < 20; intento++) {
        float a = Azar(PI);
        Vector3 p = { jugador.x + cosf(a) * radio, 0, jugador.z + sinf(a) * radio };
        if (!LugarValido(p)) continue;
        mejor = p; hay = true;
        Vector3 d = Vector3Normalize((Vector3){ p.x - jugador.x, 0, p.z - jugador.z });
        if (Vector3DotProduct(d, frente) < 0.5f) break;   // fuera de tu vision
    }
    if (!hay) mejor = (Vector3){ Clamp(jugador.x - frente.x * radio, -MAPA + 1, MAPA - 1), 0, Clamp(jugador.z - frente.z * radio, -MAPA + 1, MAPA - 1) };
    enemigo = mejor;
    modoEnemigo = E_ESPERA;
    mirada = 0;
    reloj = fmaxf(3.0f, 9.0f - nivel * 1.5f - total * 0.7f);   // tiempo antes de cambiar de lugar
}

// Expresion segun lo que pasa
static int ElegirExpresion(float dist) {
    if (exprForzada > 0) return EXP_SORPRESA;
    if (modoEnemigo == E_OCULTO) return EXP_NEUTRO;
    if (dist < 2.5f) return EXP_LOCURA;
    if (modoEnemigo == E_PERSIGUE) return EXP_ENOJADO;
    if (vida < 30) return EXP_FELIZ;
    if (vistoAhora) return EXP_MALICIA;
    return EXP_NEUTRO;
}

// Mover al enemigo y calcular el dano que te hace. Regresa el dano por segundo
static float EnemigoActualizar(float dt, float *dist) {
    float dano = 0;
    *dist = 99;
    vistoAhora = false;
    if (modoEnemigo == E_OCULTO) {
        if ((reloj -= dt) <= 0) Teletransportar();
        return 0;
    }
    if (modoEnemigo == E_PERSIGUE) {
        Vector3 hacia = { jugador.x - enemigo.x, 0, jugador.z - enemigo.z };
        float vel = 4.6f + nivel * 0.5f + total * 0.15f;
        enemigo = Vector3Add(enemigo, Vector3Scale(Vector3Normalize(hacia), vel * dt));
        enemigo.x = Clamp(enemigo.x, -MAPA, MAPA);
        enemigo.z = Clamp(enemigo.z, -MAPA, MAPA);
        if ((persigueT -= dt) <= 0) { modoEnemigo = E_OCULTO; reloj = 4.0f + GetRandomValue(0, 3); }   // se va
    }
    *dist = DistPlano(jugador, enemigo);
    vistoAhora = modoEnemigo != E_OCULTO && LoVes();
    if (vistoAhora) dano += (6.0f + nivel * 2 + total * 1.5f) * Clamp(1.6f - *dist / 30.0f, 0.6f, 1.6f);
    if (modoEnemigo == E_ESPERA) {
        if (vistoAhora) {
            mirada += dt;
            if (mirada > 1.5f) { modoEnemigo = E_PERSIGUE; persigueT = 4.0f + nivel + total * 0.3f; }
        } else {
            mirada = fmaxf(0, mirada - dt);
            if ((reloj -= dt) <= 0) Teletransportar();   // cambia de lugar si no lo ves
        }
    }
    if (modoEnemigo != E_OCULTO && *dist < 2.5f) dano += 60;   // te toca
    return dano;
}

// ---------- Actualizar ----------

static Estado JuegoActualizar(float dt) {
    // Camara con el mouse
    Vector2 raton = GetMouseDelta();
    yaw += raton.x * 0.003f;
    pitch = Clamp(pitch - raton.y * 0.003f, -1.2f, 1.2f);

    // Movimiento y carrera
    Vector3 frente = { sinf(yaw), 0, -cosf(yaw) }, lado = { cosf(yaw), 0, sinf(yaw) };
    Vector3 dir = Vector3Add(Vector3Scale(frente, IsKeyDown(KEY_W) - IsKeyDown(KEY_S)),
                             Vector3Scale(lado, IsKeyDown(KEY_D) - IsKeyDown(KEY_A)));
    bool corre = IsKeyDown(KEY_LEFT_SHIFT) && energia > 1 && Vector3Length(dir) > 0;
    energia = Clamp(energia + (corre ? -25 : 12) * dt, 0, 100);
    jugador = Vector3Add(jugador, Vector3Scale(Vector3Normalize(dir), (corre ? 8 : 4) * dt));

    // Colisiones con arboles y limites
    for (int i = 0; i < ARBOLES; i++) {
        Vector2 d = { jugador.x - arbol[i].x, jugador.z - arbol[i].z };
        if (Vector2Length(d) < 0.8f) {
            d = Vector2Scale(Vector2Normalize(d), 0.8f);
            jugador.x = arbol[i].x + d.x; jugador.z = arbol[i].z + d.y;
        }
    }
    jugador.x = Clamp(jugador.x, -MAPA, MAPA);
    jugador.z = Clamp(jugador.z, -MAPA, MAPA);

    // Teclas
    if (IsKeyPressed(KEY_F)) linterna = !linterna;
    if (IsKeyPressed(KEY_L)) sol = !sol;
    int n = NotaCercana();
    if (n >= 0 && IsKeyPressed(KEY_E)) { recogida[n] = true; total++; exprForzada = 1.5f; }

    // Enemigo y vida
    float dist, dano = EnemigoActualizar(dt, &dist);
    vida = Clamp(vida + (dano > 0 ? -dano : 3) * dt, 0, 100);
    exprForzada = fmaxf(0, exprForzada - dt);
    exprObjetivo = ElegirExpresion(dist);
    if (vida <= 0) return DERROTA;

    // Salida
    if (total == NOTAS && fabsf(jugador.x) < 2 && jugador.z < -MAPA + 1.5f) {
        if (nivel == NIVELES) return VICTORIA;
        JuegoNuevo(nivel + 1);
    }
    return JUEGO;
}

// ---------- Dibujo ----------

// Bosque, salida, enemigo y notas. "ojo" es la posicion de la camara
static void MundoDibujar(Vector3 ojo) {
    Brillo(MAT_ENTORNO);
    Parte(&suelo, texPasto, (Vector3){ 0 }, Vector3One(), WHITE);
    for (int i = 0; i < ARBOLES; i++) DibujarArbol(arbol[i], 0.8f + (i % 5) * 0.15f, i);
    DibujarSalida(-MAPA, total == NOTAS ? GREEN : GRAY);
    if (rostroVisible) DibujarRostro(FlotaRostro(enemigo), giro, 0.8f);

    // Luna y notas (no usan iluminacion)
    DrawSphere((Vector3){ ojo.x + 40, 45, ojo.z - 80 }, 4, (Color){ 220, 225, 240, 255 });
    for (int i = 0; i < NOTAS; i++) if (!recogida[i])
        DibujarNota((Vector3){ nota[i].x, 1.2f + sinf((float)GetTime() * 2 + i) * 0.1f, nota[i].z });
}

// Linterna en la mano
static void LinternaMano(void) {
    Vector3 f = Mirada(yaw, pitch), der = { cosf(yaw), 0, sinf(yaw) }, arr = Vector3CrossProduct(der, f);
    Vector3 b = Vector3Add(jugador, Vector3Add(Vector3Scale(f, 0.5f), Vector3Add(Vector3Scale(der, 0.24f), Vector3Scale(arr, -0.22f))));
    Vector3 punta = Vector3Add(b, Vector3Scale(f, 0.15f));
    DrawCylinderEx(b, punta, 0.014f, 0.022f, 12, (Color){ 55, 55, 62, 255 });
    DrawCylinderEx(punta, Vector3Add(punta, Vector3Scale(f, 0.012f)), 0.026f, 0.026f, 12, linterna ? (Color){ 255, 250, 205, 255 } : DARKGRAY);
}

// Camara, luces y expresion segun el estado
static void JuegoPreparar(Estado e, Vista *v) {
    Vector3 dir = Mirada(yaw, pitch);
    v->cam = NuevaCamara(jugador, Vector3Add(jugador, dir), 70);
    giro = atan2f(jugador.x - enemigo.x, jugador.z - enemigo.z) * RAD2DEG;
    if (e == DERROTA) exprObjetivo = EXP_FELIZ;
    else if (e == VICTORIA) exprObjetivo = EXP_TRISTE;
    rostroVisible = (e == JUEGO || e == PAUSA || e == VICTORIA) ? modoEnemigo != E_OCULTO : true;
    Vector3 azul = rostroVisible ? LuzAzul(FlotaRostro(enemigo), jugador) : (Vector3){ 0, -500, 0 };
    v->luces = (Luces){ jugador, dir, azul, linterna, sol, 0 };
    v->fondo = Fondo(sol);
}

static void JuegoDibujar3D(Estado e) {
    MundoDibujar(jugador);
    if (e == JUEGO) LinternaMano();
}

static void JuegoHUD(void) {
    int cx = GetScreenWidth() / 2, cy = GetScreenHeight() / 2;
    DrawText(TextFormat("Nivel %d    Notas %d/%d", nivel, total, NOTAS), 20, 20, 24, RAYWHITE);
    Barra(660, vida, MAROON, "Vida");
    Barra(684, energia, DARKGREEN, "Energia");
    DrawCircle(cx, cy, 2, Fade(WHITE, 0.6f));
    if (NotaCercana() >= 0) Texto("[E] Recoger nota", cy + 40, 22, RAYWHITE);
    if (total == NOTAS) Texto("Busca la salida al norte", 20, 22, GREEN);
    DrawRectangle(0, 0, cx * 2, cy * 2, Fade(RED, (100 - vida) / 220));
    if (vistoAhora)   // estatica al mirarlo
        for (int i = 0; i < 40; i++)
            DrawRectangle(GetRandomValue(0, cx * 2), GetRandomValue(0, cy * 2), GetRandomValue(20, 200), 2, Fade(WHITE, 0.15f));
}

// Pantallas de pausa, victoria y derrota
static void JuegoPantalla(Estado e) {
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.65f));
    Texto(e == PAUSA ? "PAUSA" : e == VICTORIA ? "ESCAPASTE" : "TE ATRAPO", 220, 70, e == VICTORIA ? GREEN : RED);
    Texto(e == PAUSA ? "P: continuar    ESC: menu" : "ENTER: reintentar    ESC: menu", 360, 26, RAYWHITE);
}

// Teclas de PAUSA, VICTORIA y DERROTA
static Estado JuegoTeclas(Estado e) {
    if (e == PAUSA) {
        if (IsKeyPressed(KEY_P)) return JUEGO;
        if (IsKeyPressed(KEY_ESCAPE)) return MENU;
    } else {
        if (IsKeyPressed(KEY_ENTER)) { JuegoNuevo(1); return JUEGO; }
        if (IsKeyPressed(KEY_ESCAPE)) return MENU;
    }
    return e;
}

#endif

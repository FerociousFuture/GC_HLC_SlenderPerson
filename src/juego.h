// la partida
#ifndef JUEGO_H
#define JUEGO_H

#include "modelos.h"
#include "estructuras.h"

#define ARBOLES 220
#define NOTAS 5
#define BOTIQUINES 3

static Vector3 arbol[ARBOLES], nota[NOTAS], jugador, enemigo;
static bool recogida[NOTAS], linterna, sol;
static float giro, yaw, pitch, vida, energia, reloj, exprForzada;
static int nivel, total;

// el enemigo espera quieto, persigue o esta escondido
enum { E_ESPERA, E_PERSIGUE, E_OCULTO };
static int modoEnemigo = E_OCULTO;
static float mirada, persigueT;
static bool furia, vistoAhora, rostroVisible = true;

// cada nota es un objeto con nombre, se guardan en el inventario
typedef struct { const char *nombre, *texto; } NotaInfo;
static const NotaInfo NOTAS_INFO[NOTAS] = {
    { "Carta rasgada", "No mires atras, el bosque te escucha" },
    { "Dibujo de ninos", "Un monstruo sin cara rodeado de ninos" },
    { "Pagina de diario", "Dia 9, ya no me deja dormir, siempre esta cerca" },
    { "Foto quemada", "Alguien parado entre los arboles, sin rostro" },
    { "Nota final", "La salida solo abre si juntas todo, corre" },
};

static Inventario inventario;
static bool invAbierto;

// tiempo es lo que le queda, en 0 no existe
typedef struct { Vector3 pos; float tiempo; } Botiquin;
static Botiquin botiquin[BOTIQUINES];
static float botiquinReloj, curado;

static Vector3 PuntoLibre(float minimo) {
    Vector3 p;
    do p = (Vector3){ Azar(MAPA - 3), 0, Azar(MAPA - 3) };
    while (Vector3Length(p) < minimo);
    return p;
}

// cada nivel va mas rapido y aparece mas seguido
static float VelEnemigo(void) { return fminf(3.5f + nivel * 0.5f, 9.0f); }
static float PausaEnemigo(void) { return fmaxf(1.5f, 7.0f - nivel * 0.6f); }

// la vida solo se reinicia en la partida nueva
static void JuegoNuevo(int n) {
    nivel = n; total = 0; energia = 100; yaw = pitch = 0; linterna = true; exprForzada = 0;
    if (n == 1) vida = 100;
    jugador = (Vector3){ 0, 1.7f, 0 };
    for (int i = 0; i < ARBOLES; i++) arbol[i] = PuntoLibre(4);
    for (int i = 0; i < NOTAS; i++) { nota[i] = PuntoLibre(10); recogida[i] = false; }
    // mueve los arboles que tapan notas o la salida
    for (int i = 0; i < ARBOLES; i++) {
        for (int j = 0; j < NOTAS; j++) if (Vector3Distance(arbol[i], nota[j]) < 2) arbol[i].x += 4;
        if (Vector3Distance(arbol[i], (Vector3){ 0, 0, -MAPA }) < 6) arbol[i].z += 8;
    }
    InvVaciar(&inventario);
    invAbierto = false;
    memset(botiquin, 0, sizeof botiquin);
    botiquinReloj = 6;
    modoEnemigo = E_OCULTO; reloj = 5.0f; mirada = 0; furia = false; vistoAhora = false;
}

static int NotaCercana(void) {
    for (int i = 0; i < NOTAS; i++)
        if (!recogida[i] && DistPlano(jugador, nota[i]) < 2.2f) return i;
    return -1;
}

// botiquines

static bool LugarValido(Vector3 p) {
    if (fabsf(p.x) > MAPA - 1 || fabsf(p.z) > MAPA - 1) return false;
    for (int i = 0; i < ARBOLES; i++)
        if (DistPlano(p, arbol[i]) < 1.2f) return false;
    return true;
}

// salen al azar, duran 12 segundos y se curan solo si te falta vida
static void BotiquinesActualizar(float dt) {
    for (int i = 0; i < BOTIQUINES; i++) {
        if (botiquin[i].tiempo <= 0) continue;
        botiquin[i].tiempo -= dt;
        if (vida < 100 && DistPlano(jugador, botiquin[i].pos) < 1.3f) {
            vida = fminf(vida + 35, 100);
            botiquin[i].tiempo = 0;
            curado = 1.5f;
        }
    }
    curado = fmaxf(0, curado - dt);
    if ((botiquinReloj -= dt) > 0) return;
    botiquinReloj = 7 + GetRandomValue(0, 8);
    for (int i = 0; i < BOTIQUINES; i++) {
        if (botiquin[i].tiempo > 0) continue;
        for (int intento = 0; intento < 15; intento++) {
            Vector3 p = PuntoLibre(3);
            if (LugarValido(p)) { botiquin[i] = (Botiquin){ p, 12 }; break; }
        }
        break;
    }
}

// enemigo

// sin arboles en medio
static bool Despejado(Vector3 a, Vector3 b) {
    for (int i = 0; i < ARBOLES; i++)
        if (DistSegmento((Vector2){ arbol[i].x, arbol[i].z }, (Vector2){ a.x, a.z }, (Vector2){ b.x, b.z }) < 0.7f) return false;
    return true;
}

// lo ves si esta al frente, cerca y sin arbol tapando
static bool LoVes(void) {
    Vector3 obj = FlotaRostro(enemigo);
    Vector3 d = Vector3Normalize(Vector3Subtract(obj, jugador));
    if (Vector3DotProduct(d, Mirada(yaw, pitch)) < 0.82f || Vector3Distance(jugador, obj) > 35) return false;
    return Despejado(jugador, obj);
}

// a veces aparece enfrente de ti (susto) y casi siempre alrededor
static void Teletransportar(void) {
    bool susto = GetRandomValue(0, 99) < 30;
    Vector3 p = { Clamp(jugador.x + sinf(yaw) * 9, -MAPA + 1, MAPA - 1), 0, Clamp(jugador.z - cosf(yaw) * 9, -MAPA + 1, MAPA - 1) };
    for (int intento = 0; intento < 40; intento++) {
        float ang = susto ? Azar(0.45f) : Azar(PI), dist = susto ? 7 + GetRandomValue(0, 70) / 10.0f : 8 + GetRandomValue(0, 120) / 10.0f;
        Vector3 q = { jugador.x + sinf(yaw + ang) * dist, 0, jugador.z - cosf(yaw + ang) * dist };
        if (!LugarValido(q)) continue;
        if (susto ? Despejado(jugador, q) : fabsf(ang) > 0.9f) { p = q; break; }
    }
    enemigo = p;
    modoEnemigo = E_ESPERA;
    mirada = 0; furia = false;
    reloj = PausaEnemigo();
}

static int ElegirExpresion(float dist) {
    if (exprForzada > 0) return EXP_SORPRESA;
    if (modoEnemigo == E_OCULTO) return EXP_NEUTRO;
    if (dist < 2.5f) return EXP_LOCURA;
    if (modoEnemigo == E_PERSIGUE) return EXP_ENOJADO;
    if (vida < 30) return EXP_FELIZ;
    if (vistoAhora) return EXP_MALICIA;
    return EXP_NEUTRO;
}

// mueve al enemigo y regresa el daño por segundo que te hace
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
        if (Vector3Length(hacia) > 1.1f) enemigo = Vector3Add(enemigo, Vector3Scale(Vector3Normalize(hacia), VelEnemigo() * dt));
        enemigo.x = Clamp(enemigo.x, -MAPA, MAPA);
        enemigo.z = Clamp(enemigo.z, -MAPA, MAPA);
        if ((persigueT -= dt) <= 0) { modoEnemigo = E_OCULTO; mirada = 0; reloj = PausaEnemigo(); }
    }
    *dist = DistPlano(jugador, enemigo);
    vistoAhora = modoEnemigo != E_OCULTO && LoVes();
    if (modoEnemigo == E_ESPERA) {
        if (vistoAhora) {
            mirada += dt;
            if (mirada >= 1.0f) { modoEnemigo = E_PERSIGUE; persigueT = 5.0f; }   // ya lo viste un segundo y te persigue
        } else {
            mirada = fmaxf(0, mirada - dt * 2);
            if ((reloj -= dt) <= 0) Teletransportar();
        }
    }
    if (vistoAhora && (furia || modoEnemigo == E_PERSIGUE)) dano += 45;
    if (modoEnemigo != E_OCULTO && *dist < 2.5f) dano += 60;
    return dano;
}

// update

static Estado JuegoActualizar(float dt) {
    Vector2 raton = GetMouseDelta();
    yaw += raton.x * 0.003f;
    pitch = Clamp(pitch - raton.y * 0.003f, -1.2f, 1.2f);

    Vector3 frente = { sinf(yaw), 0, -cosf(yaw) }, lado = { cosf(yaw), 0, sinf(yaw) };
    Vector3 dir = Vector3Add(Vector3Scale(frente, IsKeyDown(KEY_W) - IsKeyDown(KEY_S)),
                             Vector3Scale(lado, IsKeyDown(KEY_D) - IsKeyDown(KEY_A)));
    bool corre = IsKeyDown(KEY_LEFT_SHIFT) && energia > 1 && Vector3Length(dir) > 0;
    energia = Clamp(energia + (corre ? -25 : 12) * dt, 0, 100);
    jugador = Vector3Add(jugador, Vector3Scale(Vector3Normalize(dir), (corre ? 8 : 4) * dt));

    // choques con arboles y orillas
    for (int i = 0; i < ARBOLES; i++) {
        Vector2 d = { jugador.x - arbol[i].x, jugador.z - arbol[i].z };
        if (Vector2Length(d) < 0.8f) {
            d = Vector2Scale(Vector2Normalize(d), 0.8f);
            jugador.x = arbol[i].x + d.x; jugador.z = arbol[i].z + d.y;
        }
    }
    // el villano tambien es solido
    if (modoEnemigo != E_OCULTO) {
        Vector2 d = { jugador.x - enemigo.x, jugador.z - enemigo.z };
        if (Vector2Length(d) < 1.0f) {
            d = Vector2Scale(Vector2Normalize(d), 1.0f);
            jugador.x = enemigo.x + d.x; jugador.z = enemigo.z + d.y;
        }
    }
    jugador.x = Clamp(jugador.x, -MAPA, MAPA);
    jugador.z = Clamp(jugador.z, -MAPA, MAPA);

    if (IsKeyPressed(KEY_F)) linterna = !linterna;
    if (IsKeyPressed(KEY_L)) sol = !sol;
    int n = NotaCercana();
    if (n >= 0 && IsKeyPressed(KEY_E)) {
        recogida[n] = true; total++; exprForzada = 1.5f;
        InvAgregar(&inventario, NOTAS_INFO[n].nombre, NOTAS_INFO[n].texto, n);
    }
    if (IsKeyPressed(KEY_I)) invAbierto = !invAbierto;

    // la vida ya no se regenera sola
    float dist, dano = EnemigoActualizar(dt, &dist);
    vida = Clamp(vida - dano * dt, 0, 100);
    BotiquinesActualizar(dt);
    exprForzada = fmaxf(0, exprForzada - dt);
    exprObjetivo = ElegirExpresion(dist);
    if (vida <= 0) return DERROTA;

    // los niveles no se acaban
    if (total == NOTAS && fabsf(jugador.x) < 2 && jugador.z < -MAPA + 1.5f) JuegoNuevo(nivel + 1);
    return JUEGO;
}

// dibujo

// el "ojo" es donde esta la camara
static void MundoDibujar(Vector3 ojo) {
    Brillo(MAT_ENTORNO);
    Parte(&suelo, texPasto, (Vector3){ 0 }, Vector3One(), WHITE);
    for (int i = 0; i < ARBOLES; i++) DibujarArbol(arbol[i], 0.8f + (i % 5) * 0.15f, i);
    DibujarSalida(-MAPA, total == NOTAS ? GREEN : GRAY);
    if (rostroVisible) DibujarRostro(FlotaRostro(enemigo), giro, 0.8f);

    // luna, notas y botiquines van sin luz
    DrawSphere((Vector3){ ojo.x + 40, 45, ojo.z - 80 }, 4, (Color){ 220, 225, 240, 255 });
    for (int i = 0; i < NOTAS; i++) if (!recogida[i])
        DibujarNota((Vector3){ nota[i].x, 1.2f + sinf((float)GetTime() * 2 + i) * 0.1f, nota[i].z });
    for (int i = 0; i < BOTIQUINES; i++) {
        float t = botiquin[i].tiempo;
        if (t <= 0 || (t < 3 && fmodf(t * 6, 2) < 1)) continue;   // parpadea antes de irse
        DibujarBotiquin((Vector3){ botiquin[i].pos.x, 1.0f + sinf((float)GetTime() * 2 + i) * 0.1f, botiquin[i].pos.z });
    }
}

static void LinternaMano(void) {
    Vector3 f = Mirada(yaw, pitch), der = { cosf(yaw), 0, sinf(yaw) }, arr = Vector3CrossProduct(der, f);
    Vector3 b = Vector3Add(jugador, Vector3Add(Vector3Scale(f, 0.5f), Vector3Add(Vector3Scale(der, 0.24f), Vector3Scale(arr, -0.22f))));
    Vector3 punta = Vector3Add(b, Vector3Scale(f, 0.15f));
    DrawCylinderEx(b, punta, 0.014f, 0.022f, 12, (Color){ 55, 55, 62, 255 });
    DrawCylinderEx(punta, Vector3Add(punta, Vector3Scale(f, 0.012f)), 0.026f, 0.026f, 12, linterna ? (Color){ 255, 250, 205, 255 } : DARKGRAY);
}

// camara, luces y expresion segun el estado
static void JuegoPreparar(Estado e, Vista *v) {
    Vector3 dir = Mirada(yaw, pitch);
    v->cam = NuevaCamara(jugador, Vector3Add(jugador, dir), 70);
    giro = atan2f(jugador.x - enemigo.x, jugador.z - enemigo.z) * RAD2DEG;
    if (e == DERROTA) exprObjetivo = EXP_FELIZ;
   
    rostroVisible = (e == JUEGO || e == PAUSA) ? modoEnemigo != E_OCULTO : true;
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
    Txt(TextFormat("Nivel %d    Notas %d/%d", nivel, total, NOTAS), 20, 20, 24, RAYWHITE);
    Barra(660, vida, MAROON, "Vida");
    Barra(684, energia, DARKGREEN, "Energia");
    DrawCircle(cx, cy, 2, Fade(WHITE, 0.6f));
    if (NotaCercana() >= 0) Texto("[E] Recoger nota", cy + 40, 22, RAYWHITE);
    if (total == NOTAS) Texto("Busca la salida al norte", 20, 22, GREEN);
    for (int i = 0; i < BOTIQUINES; i++)
        if (botiquin[i].tiempo > 0) { Txt("Hay un botiquin en el mapa", 20, 52, 20, (Color){ 255, 120, 120, 255 }); break; }
    if (curado > 0) Texto("+ vida", cy + 80, 26, GREEN);
    Txt(TextFormat("[I] Inventario (%d)", inventario.n), 20, 84, 18, LIGHTGRAY);
    if (invAbierto) {
        DrawRectangle(20, 112, 330, 40 + inventario.n * 28, Fade(BLACK, 0.6f));
        Txt("Inventario", 32, 120, 20, GOLD);
        int y = 150;
        for (Objeto *o = inventario.ini; o; o = o->sig, y += 28) Txt(TextFormat("- %s", o->nombre), 32, y, 20, RAYWHITE);
    }
    if (vistoAhora)   // estatica cuando lo miras
        for (int i = 0; i < 40; i++)
            DrawRectangle(GetRandomValue(0, cx * 2), GetRandomValue(0, cy * 2), GetRandomValue(20, 200), 2, Fade(WHITE, 0.15f));
}

// pausa y derrota
static void JuegoPantalla(Estado e) {
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.65f));
    Texto(e == PAUSA ? "PAUSA" : "TE ATRAPO", 220, 70, RED);
    if (e == DERROTA) Texto(TextFormat("Llegaste al nivel %d", nivel), 310, 30, GOLD);
    Texto(e == PAUSA ? "P: continuar    ESC: menu" : "ENTER: reintentar    ESC: menu", 360, 26, RAYWHITE);
}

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

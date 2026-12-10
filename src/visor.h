// visor de modelos: enemigo, heroe, arbol, nota y salida
// Puede que sea mucho??? ehh cualquier cosa luego lo quito xd
#ifndef VISOR_H
#define VISOR_H

#include "modelos.h"

#define N_MODELOS 4
static const char *MODELOS[N_MODELOS] = { "ENEMIGO", "PERSONAJE", "ARBOL", "NOTA Y SALIDA" };
static const float OBJ_Y[N_MODELOS] = { 1.0f, 0.95f, 2.2f, 2.0f };   // altura a la que mira la camara
static const float OBJ_D[N_MODELOS] = { 3.4f, 4.6f, 9.0f, 9.5f };   // distancia inicial

static const char *INFO[N_MODELOS][5] = {
    { "Rostro en malla triangular (Delaunay)", "con relieve en Z y normales suaves.", "Textura procedural y morphing", "entre 7 expresiones.", NULL },
    { "Modelo con jerarquia usando", "rlPushMatrix / rlPopMatrix:", "torso, brazos y piernas.", "[G] caminar / reposo", NULL },
    { "Tronco (cilindro) y copa de 3 conos.", "Choca con el jugador.", NULL },
    { "Hay 5 notas por nivel.", "El arco se pone verde", "al juntarlas todas.", NULL },
};

static int modeloVisor, exprVisor;
static bool autoGiro = true, caminar = true, estudio = true, alambre;
static float yawV, pitchV, distV;

static void VisorElegir(int m) {
    modeloVisor = (m + N_MODELOS) % N_MODELOS;
    distV = OBJ_D[modeloVisor];
    yawV = 0; pitchV = 0.12f;
}

static Rectangle PestanaRect(int i) {
    float w = 180, g = 10, x0 = (GetScreenWidth() - (N_MODELOS * w + (N_MODELOS - 1) * g)) / 2;
    return (Rectangle){ x0 + i * (w + g), 18, w, 38 };
}

// regresa MENU con ESC
static Estado VisorActualizar(float dt) {
    if (IsKeyPressed(KEY_ESCAPE)) return MENU;
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) || IsKeyPressed(KEY_TAB)) VisorElegir(modeloVisor + 1);
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) VisorElegir(modeloVisor - 1);

    bool sobrePestana = false;
    for (int i = 0; i < N_MODELOS; i++)
        if (CheckCollisionPointRec(GetMousePosition(), PestanaRect(i))) {
            sobrePestana = true;
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) VisorElegir(i);
        }
    for (int k = KEY_ONE; k <= KEY_SEVEN; k++) if (IsKeyPressed(k)) exprVisor = k - KEY_ONE;
    if (IsKeyPressed(KEY_SPACE)) autoGiro = !autoGiro;
    if (IsKeyPressed(KEY_G)) caminar = !caminar;
    if (IsKeyPressed(KEY_L)) estudio = !estudio;
    if (IsKeyPressed(KEY_M)) alambre = !alambre;
    if (IsKeyPressed(KEY_R)) VisorElegir(modeloVisor);

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !sobrePestana) {
        Vector2 d = GetMouseDelta();
        yawV -= d.x * 0.008f;
        pitchV = Clamp(pitchV + d.y * 0.006f, -0.3f, 1.3f);
    } else if (autoGiro) yawV += dt * 0.5f;
    distV = Clamp(distV - GetMouseWheelMove() * 0.5f, 1.5f, 25.0f);
    return VISOR;
}

static void VisorPreparar(Vista *v) {
    Vector3 centro = { 0, OBJ_Y[modeloVisor], 0 };
    Vector3 pos = PosOrbita(centro, distV * cosf(pitchV), yawV, distV * sinf(pitchV));
    v->cam = NuevaCamara(pos, centro, 70);
    exprObjetivo = exprVisor;
    v->luces = (Luces){ pos, Vector3Normalize(Vector3Subtract(centro, pos)), LuzAzul((Vector3){ 0, 1, 0 }, pos), false, estudio, 0 };
    v->fondo = estudio ? (Color){ 38, 40, 52, 255 } : Fondo(false);
}

static void VisorDibujar3D(void) {
    // plataforma (sin iluminacion)
    DrawCylinderEx((Vector3){ 0, -0.08f, 0 }, (Vector3){ 0, 0, 0 }, 2.8f, 2.8f, 48, (Color){ 30, 30, 38, 255 });
    DrawCircle3D((Vector3){ 0, 0.01f, 0 }, 2.7f, (Vector3){ 1, 0, 0 }, 90, (Color){ 140, 35, 35, 255 });
    DrawCircle3D((Vector3){ 0, 0.01f, 0 }, 1.9f, (Vector3){ 1, 0, 0 }, 90, (Color){ 70, 70, 85, 255 });

    float t = (float)GetTime();
    if (alambre) rlEnableWireMode();
    Brillo(MAT_ENTORNO);
    switch (modeloVisor) {
        case 0: DibujarRostro((Vector3){ 0, 1.0f + sinf(t * 2) * 0.04f, 0 }, 0, 1); break;
        case 1: DibujarHeroe(Vector3Zero(), 0, (PoseHeroe){ t, caminar, 0, 0, true }); break;
        case 2: DibujarArbol(Vector3Zero(), 1.2f, 1); break;
        default:
            DibujarSalida(0, (((int)t) / 2) % 2 ? GREEN : GRAY);
            DibujarNota((Vector3){ 0, 1.2f + sinf(t * 2) * 0.1f, 1.8f });
    }
    if (alambre) rlDisableWireMode();
}

static void VisorUI(void) {
    int W = GetScreenWidth(), H = GetScreenHeight();
    for (int i = 0; i < N_MODELOS; i++) Boton(PestanaRect(i), MODELOS[i], 18, i == modeloVisor, false);

    // panel de informacion
    int x = 36, y = 96, alto = modeloVisor == 0 ? 430 : 250;
    DrawRectangle(20, 80, 390, alto, Fade(BLACK, 0.6f));
    DrawRectangleLines(20, 80, 390, alto, Fade(RED, 0.6f));
    Txt(MODELOS[modeloVisor], x, y, 30, RED);
    y += 44;
    for (int j = 0; INFO[modeloVisor][j]; j++) { Txt(INFO[modeloVisor][j], x, y, 18, RAYWHITE); y += 24; }
    if (modeloVisor == 0) {
        Txt(TextFormat("Nodos: %d   Triangulos: %d", totalNodos, totalTri), x, y + 6, 18, SKYBLUE);
        Txt("EXPRESION (teclas 1-7)", x, y + 44, 18, GRAY);
        y += 70;
        for (int e = 0; e < N_EXPR; e++, y += 24)
            Txt(TextFormat("[%d] %s", e + 1, nombreExpr[e]), x + 8, y, 20, e == exprVisor ? GOLD : LIGHTGRAY);
    }
    Txt(TextFormat("Luz: %s", estudio ? "estudio" : "noche"), W - 200, 80, 18, LIGHTGRAY);
    Txt(TextFormat("Malla: %s", alambre ? "alambre" : "solida"), W - 200, 104, 18, LIGHTGRAY);
    Txt(TextFormat("Auto-giro: %s", autoGiro ? "si" : "no"), W - 200, 128, 18, LIGHTGRAY);
    Texto("Mouse: orbitar y zoom | Flechas: modelo | ESPACIO: giro | L: luz | M: malla | R: camara | ESC: menu", H - 34, 16, GRAY);
}

#endif

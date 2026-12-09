// menu.h - Menu principal y pantalla de controles
#ifndef MENU_H
#define MENU_H

#include "juego.h"
#include "visor.h"
#include "cinematica.h"

static bool salir;
static int sel;

#define NOPC 5
static const char *OPC[NOPC] = { "JUGAR", "HISTORIA (CINEMATICA)", "VISOR DE MODELOS", "CONTROLES", "SALIR" };
static const char *DESC[NOPC] = {
    "Junta las 5 notas y escapa por el norte.",
    "Mira la historia: el heroe, la linterna y la nota.",
    "Inspecciona al enemigo, al personaje y los objetos en 3D.",
    "Consulta las teclas.",
    "Cerrar el juego.",
};

static Rectangle RectBoton(int i) { return (Rectangle){ 70, 320 + i * 60, 380, 50 }; }

static Estado MenuActualizar(void) {
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) sel = (sel + 1) % NOPC;
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) sel = (sel + NOPC - 1) % NOPC;
    bool activar = IsKeyPressed(KEY_ENTER);
    Vector2 mov = GetMouseDelta();
    for (int i = 0; i < NOPC; i++)
        if (CheckCollisionPointRec(GetMousePosition(), RectBoton(i))) {
            if (mov.x != 0 || mov.y != 0) sel = i;
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) { sel = i; activar = true; }
        }
    if (IsKeyPressed(KEY_ESCAPE)) salir = true;
    if (!activar) return MENU;
    switch (sel) {
        case 0: JuegoNuevo(1); return JUEGO;
        case 1: CineReiniciar(); return CINEMATICA;
        case 2: VisorElegir(0); return VISOR;
        case 3: return CONTROLES;
        default: salir = true; return MENU;
    }
}

static Estado ControlesActualizar(void) {
    return (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER)) ? MENU : CONTROLES;
}

// Fondo: el rostro cambia de expresion y la camara se balancea
static void MenuPreparar(Vista *v) {
    enemigo = Vector3Zero();
    giro = sinf((float)GetTime() * 0.7f) * 20;
    exprObjetivo = ((int)(GetTime() / 2.2)) % N_EXPR;
    rostroVisible = true;
    float a = sinf((float)GetTime() * 0.35f) * 0.8f;
    Vector3 pos = PosOrbita((Vector3){ 0, 1.9f, 0 }, 3.4f, a, 0);
    Vector3 obj = Vector3Subtract((Vector3){ 0, 1.8f, 0 }, Vector3Scale(Lado(a * RAD2DEG), 1.3f));   // rostro a la derecha
    v->cam = NuevaCamara(pos, obj, 70);
    v->luces = (Luces){ pos, Vector3Normalize(Vector3Subtract(obj, pos)), LuzAzul(FlotaRostro(enemigo), pos), false, false, 0 };
    v->fondo = Fondo(false);
}

static void MenuUI(void) {
    int W = GetScreenWidth(), H = GetScreenHeight();
    DrawRectangleGradientH(0, 0, 780, H, Fade(BLACK, 0.9f), Fade(BLACK, 0.0f));
    float parpadeo = (GetRandomValue(0, 100) < 3) ? 0.4f : 1.0f;
    DrawText("SLENDER", 70, 90, 96, Fade(RED, parpadeo));
    DrawText("PERSON", 74, 190, 54, Fade(RAYWHITE, 0.85f));
    DrawRectangle(74, 260, 300, 3, Fade(RED, 0.8f));
    for (int i = 0; i < NOPC; i++) Boton(RectBoton(i), OPC[i], 24, i == sel, true);
    DrawText(DESC[sel], 74, 630, 18, GRAY);
    DrawText("Flechas / W S + ENTER, o usa el mouse", 74, H - 40, 16, DARKGRAY);
    DrawText("Proyecto Final GC", W - 170, H - 40, 16, DARKGRAY);
}

static void ControlesUI(void) {
    static const char *tecla[] = { "W A S D", "MOUSE", "SHIFT", "E", "F", "L", "P", "ESC (pausa)" };
    static const char *accion[] = { "Moverse", "Mirar", "Correr (gasta energia)", "Recoger nota", "Linterna", "Dia / noche", "Pausar / continuar", "Volver al menu" };
    int W = GetScreenWidth(), H = GetScreenHeight();
    DrawRectangle(0, 0, W, H, Fade(BLACK, 0.75f));
    Texto("CONTROLES", 60, 60, RED);
    for (int i = 0; i < TAM(tecla); i++) {
        DrawText(tecla[i], W / 2 - 300, 170 + i * 50, 28, GOLD);
        DrawText(accion[i], W / 2 - 60, 170 + i * 50, 28, RAYWHITE);
    }
    Texto("ENTER / ESC: volver", H - 60, 22, GRAY);
}

#endif

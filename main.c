// Slender Person para evitar copyrighy xd
#include "menu.h"

// Logica de cada estado. Regresa el estado siguiente
static Estado Actualizar(Estado e, float dt) {
    switch (e) {
        case MENU: return MenuActualizar();
        case CONTROLES: return ControlesActualizar();
        case VISOR: return VisorActualizar(dt);
        case JUEGO: return IsKeyPressed(KEY_P) ? PAUSA : JuegoActualizar(dt);
        default: return JuegoTeclas(e);   // PAUSA, VICTORIA, DERROTA
    }
}

// Camara, luces y fondo de cada estado
static Vista Preparar(Estado e) {
    Vista v = { 0 };
    switch (e) {
        case MENU: case CONTROLES: MenuPreparar(&v); break;
        case VISOR: VisorPreparar(&v); break;
        default: JuegoPreparar(e, &v);
    }
    return v;
}

static void Dibujar3D(Estado e, Vista v) {
    switch (e) {
        case MENU: case CONTROLES: MundoDibujar(v.cam.position); break;
        case VISOR: VisorDibujar3D(); break;
        default: JuegoDibujar3D(e);
    }
}

static void DibujarUI(Estado e) {
    switch (e) {
        case MENU: MenuUI(); break;
        case CONTROLES: ControlesUI(); break;
        case VISOR: VisorUI(); break;
        case JUEGO: JuegoHUD(); break;
        default: JuegoPantalla(e);
    }
}

int main(void) {
    InitWindow(1280, 720, "Slender Person");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);
    RecursosCargar();
    JuegoNuevo(1);
    VisorElegir(0);

    Estado estado = MENU;
    while (!salir && !WindowShouldClose()) {
        float dt = GetFrameTime();
        Estado antes = estado;
        estado = Actualizar(estado, dt);
        if (estado != antes) { if (estado == JUEGO) DisableCursor(); else EnableCursor(); }

        Vista v = Preparar(estado);
        ActualizarExpresion(estado == PAUSA ? 0.0f : dt);
        LucesAplicar(v.luces);

        BeginDrawing();
        ClearBackground(v.fondo);
        BeginMode3D(v.cam);
        Proyeccion(v.cam.fovy, v.orto, Vector3Distance(v.cam.position, v.cam.target));
        Dibujar3D(estado, v);
        EndMode3D();
        DibujarUI(estado);
        EndDrawing();
    }

    RecursosLiberar();
    CloseWindow();
    return 0;
}

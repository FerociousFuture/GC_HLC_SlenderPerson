// sonido_juego.h - Decide que suena segun lo que pasa en el juego y en la cinematica
// Solo observa las variables del juego, asi los demas archivos no cambian.
#ifndef SONIDO_JUEGO_H
#define SONIDO_JUEGO_H

#include "menu.h"
#include "audio.h"

static void SonidoJuego(Estado e, float dt) {
    static Estado eAntes = MENU;
    static int selAntes, totalAntes;
    static bool lintAntes = true, tieneAntes;
    static Vector3 posAntes;
    static float recorrido, tAntes;

    if (IsKeyPressed(KEY_F8)) silencio = !silencio;
    bool entra = e != eAntes;
    bool jugando = e == JUEGO, cine = e == CINEMATICA, enJuego = e == JUEGO || e == PAUSA;
    Vector3 pos = cine ? cn.hero : jugador;
    if (entra) {   // al cambiar de pantalla se olvidan los valores anteriores
        posAntes = pos; recorrido = 0; tAntes = cn.t; tieneAntes = cn.tiene;
        totalAntes = total; lintAntes = linterna;
    }

    // ---- Musica y sonidos largos ----
    float v[CAPA_N] = { 0 };
    if (e == MENU || e == CONTROLES || e == VISOR) v[CAPA_MENU] = 1;
    if (enJuego) {
        float base = jugando ? 1.0f : 0.25f;                         // bajito en pausa
        v[CAPA_BOSQUE] = base;
        v[CAPA_PERSECUCION] = modoEnemigo == E_PERSIGUE ? base : 0;
        v[CAPA_ESTATICA] = jugando && vistoAhora ? 0.8f : 0;
    }
    if (cine) {
        float base = cn.pausa ? 0.25f : 1.0f;
        v[CAPA_BOSQUE] = base;
        v[CAPA_PERSECUCION] = (cn.t >= 20 && cn.t < 50) ? base : 0;   // durante la persecucion
        v[CAPA_ESTATICA] = cn.visE ? 0.5f * base : 0;                 // mientras se ve a Slender
    }
    for (int i = 0; i < CAPA_N; i++) CapaMeta(i, v[i]);

    // ---- Efectos del menu ----
    if (entra) {
        if (eAntes == MENU || eAntes == CONTROLES) Sonar(SFX_MENU_ACEPTAR);
        eAntes = e;
    }
    if (e == MENU && sel != selAntes) Sonar(SFX_MENU_MOVER);
    selAntes = sel;

    // ---- Efectos de la partida ----
    if (jugando) {
        if (total > totalAntes) Sonar(SFX_NOTA);
        if (linterna != lintAntes) Sonar(SFX_LINTERNA);
    }

    // ---- Efectos de la cinematica ----
    if (cine) {
        if (cn.tiene && !tieneAntes && cn.t >= tAntes && cn.t - tAntes < 0.5f) Sonar(SFX_LINTERNA);   // el heroe toma la linterna
        if (tAntes < 91 && cn.t >= 91 && cn.t - tAntes < 0.5f) Sonar(SFX_NOTA);   // lee la nota
        tieneAntes = cn.tiene; tAntes = cn.t;
    }

    // ---- Pasos: uno por cada cierto recorrido ----
    if (jugando || cine) {
        float d = DistPlano(pos, posAntes);
        if (d < 2) recorrido += d;
        bool corre = cine ? cn.vel > 1.8f : (dt > 0 && d / dt > 6);
        float zancada = cine ? 1.8f : corre ? 1.7f : 1.3f;
        if (recorrido > zancada) {
            recorrido = 0;
            SonarVol(corre ? SFX_CORRER : SFX_PASOS, 0.8f, 0.95f + GetRandomValue(0, 10) / 100.0f);
        }
    }
    totalAntes = total; lintAntes = linterna; posAntes = pos;
}

#endif

// audio.h - Sonidos y musica
#ifndef AUDIO_H
#define AUDIO_H

#include "utilidades.h"

// ---------- Lista de sonidos ----------

// Efectos cortos: carpeta assets/Audio/sfx/
typedef enum {
    SFX_PASOS, SFX_CORRER, SFX_NOTA, SFX_LINTERNA,
    SFX_MENU_MOVER, SFX_MENU_ACEPTAR, SFX_N
} Sfx;
static const char *NOMBRE_SFX[SFX_N] = {
    "sfx/pasos", "sfx/correr", "sfx/nota", "sfx/linterna",
    "sfx/menu_mover", "sfx/menu_aceptar"
};

// Capas de musica y sonidos largos: assets/Audio/musica/ y assets/Audio/sfx/
typedef enum {
    CAPA_MENU, CAPA_BOSQUE, CAPA_PERSECUCION, CAPA_ESTATICA, CAPA_N
} Capa;
static const char *NOMBRE_CAPA[CAPA_N] = {
    "musica/menu", "musica/bosque", "musica/persecucion", "sfx/estatica"
};

// ---------- Volumenes (se pueden cambiar) ----------
static float volMusica = 0.7f, volSfx = 1.0f;
static bool silencio;

// ---------- Estado ----------
#define VARIANTES 3                                  // pasos.ogg, pasos_2.ogg, pasos_3.ogg
static Sound sfx[SFX_N][VARIANTES];
static int nVariantes[SFX_N];
static Music capa[CAPA_N];
static bool capaLista[CAPA_N];
static float capaVol[CAPA_N], capaMeta[CAPA_N];      // volumen actual y deseado

// Cola de efectos pendientes (se reproducen en AudioActualizar)
typedef struct { Sfx id; float vol, tono; } EventoSonido;
#define COLA_MAX 32
static EventoSonido colaSfx[COLA_MAX];
static int colaIni, colaN;

// ---------- Buscar archivos ----------

// Busca el archivo dentro de assets/Audio/. Regresa NULL si no existe
static const char *BuscarAudio(const char *nombre) {
    static const char *ext[] = { ".ogg", ".wav", ".mp3", ".flac" };
    char completo[256];
    snprintf(completo, sizeof completo, "Audio/%s", nombre);
    return BuscarAsset(completo, ext, TAM(ext));
}

// ---------- Cargar y liberar ----------

static void AudioCargar(void) {
    int encontrados = 0;
    for (int i = 0; i < SFX_N; i++) {
        for (int v = 0; v < VARIANTES; v++) {
            const char *ruta = BuscarAudio(v == 0 ? NOMBRE_SFX[i] : TextFormat("%s_%d", NOMBRE_SFX[i], v + 1));
            if (!ruta) continue;
            sfx[i][nVariantes[i]++] = LoadSound(ruta);
            encontrados++;
        }
    }
    for (int i = 0; i < CAPA_N; i++) {
        const char *ruta = BuscarAudio(NOMBRE_CAPA[i]);
        if (!ruta) continue;
        capa[i] = LoadMusicStream(ruta);
        capa[i].looping = true;
        capaLista[i] = capa[i].frameCount > 0;
        encontrados += capaLista[i];
    }
    TraceLog(LOG_INFO, "AUDIO: %d archivos encontrados en assets/Audio/", encontrados);
}

static void AudioLiberar(void) {
    for (int i = 0; i < SFX_N; i++) for (int v = 0; v < nVariantes[i]; v++) UnloadSound(sfx[i][v]);
    for (int i = 0; i < CAPA_N; i++) if (capaLista[i]) UnloadMusicStream(capa[i]);
}

// ---------- Uso ----------

// Pide un efecto. vol y tono: 1 = normal
static void SonarVol(Sfx id, float vol, float tono) {
    if (colaN == COLA_MAX) return;
    colaSfx[(colaIni + colaN++) % COLA_MAX] = (EventoSonido){ id, vol, tono };
}
static void Sonar(Sfx id) { SonarVol(id, 1.0f, 1.0f); }

// Volumen deseado de una capa (0 a 1). Sube y baja poco a poco
static void CapaMeta(Capa c, float vol) { capaMeta[c] = vol; }

// Se llama una vez por cuadro
static void AudioActualizar(float dt) {
    // Efectos pendientes
    while (colaN > 0) {
        EventoSonido ev = colaSfx[colaIni];
        colaIni = (colaIni + 1) % COLA_MAX;
        colaN--;
        if (nVariantes[ev.id] == 0) continue;
        Sound s = sfx[ev.id][GetRandomValue(0, nVariantes[ev.id] - 1)];
        SetSoundVolume(s, silencio ? 0 : ev.vol * volSfx);
        SetSoundPitch(s, ev.tono);
        PlaySound(s);
    }

    // Capas de musica con fundido
    for (int i = 0; i < CAPA_N; i++) {
        if (!capaLista[i]) continue;
        capaVol[i] = Clamp(capaMeta[i], capaVol[i] - dt * 0.7f, capaVol[i] + dt * 0.7f);
        bool suena = IsMusicStreamPlaying(capa[i]);
        if (capaMeta[i] > 0 && !suena) PlayMusicStream(capa[i]);
        if (capaMeta[i] <= 0 && capaVol[i] <= 0.001f && suena) StopMusicStream(capa[i]);
        if (suena) {
            SetMusicVolume(capa[i], silencio ? 0 : capaVol[i] * (i == CAPA_ESTATICA ? volSfx : volMusica));
            UpdateMusicStream(capa[i]);
        }
    }
}

#endif

// utilidades.h - Funciones pequenas que usan varios archivos
#ifndef UTILIDADES_H
#define UTILIDADES_H

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define TAM(a) ((int)(sizeof(a) / sizeof((a)[0])))

typedef enum { MENU, JUEGO, PAUSA, VICTORIA, DERROTA, VISOR, CONTROLES, CINEMATICA } Estado;

// ---------- Matematicas ----------

// Numero al azar entre -r y r
static float Azar(float r) { return GetRandomValue(-1000, 1000) / 1000.0f * r; }

// Curva suave: 0 -> 1
static float Suave(float u) { u = Clamp(u, 0, 1); return u * u * (3 - 2 * u); }

// Diferencia entre dos angulos (grados), de -180 a 180
static float DifAngulo(float de, float a) { return fmodf(a - de + 540.0f, 360.0f) - 180.0f; }

// Direccion en el piso para un angulo (grados). 0 = +Z
static Vector3 Adelante(float grados) { float r = grados * DEG2RAD; return (Vector3){ sinf(r), 0, cosf(r) }; }
static Vector3 Lado(float grados) { float r = grados * DEG2RAD; return (Vector3){ cosf(r), 0, -sinf(r) }; }

// Hacia donde mira una camara con yaw y pitch (radianes)
static Vector3 Mirada(float yaw, float pitch) {
    return (Vector3){ sinf(yaw) * cosf(pitch), sinf(pitch), -cosf(yaw) * cosf(pitch) };
}

// Distancia entre dos puntos en el piso (ignora la altura)
static float DistPlano(Vector3 a, Vector3 b) {
    return Vector2Distance((Vector2){ a.x, a.z }, (Vector2){ b.x, b.z });
}

// Distancia de un punto a un segmento
static float DistSegmento(Vector2 p, Vector2 a, Vector2 b) {
    Vector2 ab = Vector2Subtract(b, a);
    float l2 = Vector2DotProduct(ab, ab);
    float t = l2 > 0 ? Clamp(Vector2DotProduct(Vector2Subtract(p, a), ab) / l2, 0, 1) : 0;
    return Vector2Distance(p, Vector2Add(a, Vector2Scale(ab, t)));
}

// ---------- Camara ----------

static Camera3D NuevaCamara(Vector3 pos, Vector3 objetivo, float fov) {
    return (Camera3D){ pos, objetivo, { 0, 1, 0 }, fov, CAMERA_PERSPECTIVE };
}

// Punto sobre un circulo alrededor de c (angulo en radianes)
static Vector3 PosOrbita(Vector3 c, float radio, float angulo, float alto) {
    return (Vector3){ c.x + radio * sinf(angulo), c.y + alto, c.z + radio * cosf(angulo) };
}

// Proyeccion en perspectiva u ortografica. Se llama dentro de BeginMode3D
static void Proyeccion(float fov, bool ortogonal, float dist) {
    double cerca = 0.1, lejos = 200.0, aspecto = GetScreenWidth() / (double)GetScreenHeight();
    double arriba = (ortogonal ? dist : cerca) * tan(fov * 0.5 * DEG2RAD), derecha = arriba * aspecto;
    rlMatrixMode(RL_PROJECTION);
    rlLoadIdentity();
    if (ortogonal) rlOrtho(-derecha, derecha, -arriba, arriba, cerca, lejos);
    else rlFrustum(-derecha, derecha, -arriba, arriba, cerca, lejos);
    rlMatrixMode(RL_MODELVIEW);
}

// ---------- Interfaz 2D ----------

// Texto centrado en la pantalla
static void Texto(const char *t, int y, int tam, Color c) {
    DrawText(t, (GetScreenWidth() - MeasureText(t, tam)) / 2, y, tam, c);
}

static void Barra(int y, float valor, Color c, const char *t) {
    DrawRectangle(20, y, 200, 14, Fade(BLACK, 0.6f));
    DrawRectangle(20, y, (int)(valor * 2), 14, c);
    DrawText(t, 230, y, 14, RAYWHITE);
}

// Dibuja un boton. Regresa true si el mouse esta encima
static bool Boton(Rectangle r, const char *t, int tam, bool activo, bool izquierda) {
    bool encima = CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRec(r, activo ? Fade(MAROON, 0.8f) : Fade(BLACK, encima ? 0.75f : 0.55f));
    DrawRectangleLinesEx(r, 2, activo ? RED : Fade(GRAY, 0.5f));
    int y = (int)(r.y + (r.height - tam) / 2);
    Color c = activo ? RAYWHITE : LIGHTGRAY;
    if (izquierda) {
        if (activo) DrawText(">", (int)r.x + 14, y, tam, RED);
        DrawText(t, (int)r.x + (activo ? 38 : 24), y, tam, c);
    } else DrawText(t, (int)(r.x + (r.width - MeasureText(t, tam)) / 2), y, tam, c);
    return encima;
}

// ---------- Archivos en assets ----------

// Busca assets/<nombre><extension> junto al programa o un nivel arriba. Regresa NULL si no existe
static const char *BuscarAsset(const char *nombre, const char **ext, int n) {
    static char ruta[1024];
    char dirApp[512], dirApp2[512];
    snprintf(dirApp, sizeof dirApp, "%sassets/", GetApplicationDirectory());
    snprintf(dirApp2, sizeof dirApp2, "%s../assets/", GetApplicationDirectory());
    const char *base[] = { "assets/", "../assets/", dirApp, dirApp2 };
    for (int b = 0; b < 4; b++)
        for (int e = 0; e < n; e++) {
            snprintf(ruta, sizeof ruta, "%s%s%s", base[b], nombre, ext[e]);
            if (FileExists(ruta)) return ruta;
        }
    return NULL;
}

// ---------- Texturas ----------

// Textura con ruido alrededor de un color
static Texture2D TexRuido(Color c, int variacion, int tam) {
    Image img = GenImageColor(tam, tam, c);
    for (int y = 0; y < tam; y++)
        for (int x = 0; x < tam; x++) {
            int d = GetRandomValue(-variacion, variacion);
            ImageDrawPixel(&img, x, y, (Color){ (unsigned char)Clamp(c.r + d, 0, 255), (unsigned char)Clamp(c.g + d, 0, 255), (unsigned char)Clamp(c.b + d, 0, 255), 255 });
        }
    Texture2D t = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureWrap(t, TEXTURE_WRAP_REPEAT);
    SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
    return t;
}

#endif

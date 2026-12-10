// funciones pequenas que usan varios archivos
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

// matematicas hijo

// numero al azar entre -r y r
static float Azar(float r) { return GetRandomValue(-1000, 1000) / 1000.0f * r; }

// curva suave: 0 a 1
static float Suave(float u) { u = Clamp(u, 0, 1); return u * u * (3 - 2 * u); }

// diferencia entre dos angulos (grados), de -180 a 180
static float DifAngulo(float de, float a) { return fmodf(a - de + 540.0f, 360.0f) - 180.0f; }

// direccion en el piso para un angulo (grados), 0 = +Z
static Vector3 Adelante(float grados) { float r = grados * DEG2RAD; return (Vector3){ sinf(r), 0, cosf(r) }; }
static Vector3 Lado(float grados) { float r = grados * DEG2RAD; return (Vector3){ cosf(r), 0, -sinf(r) }; }

// hacia donde mira una camara con yaw y pitch (radianes)
static Vector3 Mirada(float yaw, float pitch) {
    return (Vector3){ sinf(yaw) * cosf(pitch), sinf(pitch), -cosf(yaw) * cosf(pitch) };
}

// distancia entre dos puntos en el piso (ignora la altura)
static float DistPlano(Vector3 a, Vector3 b) {
    return Vector2Distance((Vector2){ a.x, a.z }, (Vector2){ b.x, b.z });
}

// distancia de un punto a un segmento
static float DistSegmento(Vector2 p, Vector2 a, Vector2 b) {
    Vector2 ab = Vector2Subtract(b, a);
    float l2 = Vector2DotProduct(ab, ab);
    float t = l2 > 0 ? Clamp(Vector2DotProduct(Vector2Subtract(p, a), ab) / l2, 0, 1) : 0;
    return Vector2Distance(p, Vector2Add(a, Vector2Scale(ab, t)));
}

// camara

static Camera3D NuevaCamara(Vector3 pos, Vector3 objetivo, float fov) {
    return (Camera3D){ pos, objetivo, { 0, 1, 0 }, fov, CAMERA_PERSPECTIVE };
}

// punto sobre un circulo alrededor de c (angulo en radianes)
static Vector3 PosOrbita(Vector3 c, float radio, float angulo, float alto) {
    return (Vector3){ c.x + radio * sinf(angulo), c.y + alto, c.z + radio * cosf(angulo) };
}

// proyeccion en perspectiva u ortografica, Se llama dentro de BeginMode3D
static void Proyeccion(float fov, bool ortogonal, float dist) {
    double cerca = 0.1, lejos = 200.0, aspecto = GetScreenWidth() / (double)GetScreenHeight();
    double arriba = (ortogonal ? dist : cerca) * tan(fov * 0.5 * DEG2RAD), derecha = arriba * aspecto;
    rlMatrixMode(RL_PROJECTION);
    rlLoadIdentity();
    if (ortogonal) rlOrtho(-derecha, derecha, -arriba, arriba, cerca, lejos);
    else rlFrustum(-derecha, derecha, -arriba, arriba, cerca, lejos);
    rlMatrixMode(RL_MODELVIEW);
}

// interfaz 2D

static const char *BuscarAsset(const char *nombre, const char **ext, int n);

// dos fuentes: una de titulo y otra para el resto, si no estan usa la de raylib
static Font fuenteTitulo, fuenteCuerpo;
static bool hayFuentes;

static void FuentesCargar(void) {
    static const char *ext[] = { ".ttf", ".otf" };
    int cp[224], n = 0;
    for (int c = 32; c < 127; c++) cp[n++] = c;
    for (int c = 160; c < 256; c++) cp[n++] = c;
    const char *a = BuscarAsset("Fuentes/titulo", ext, 2);
    if (a) fuenteTitulo = LoadFontEx(a, 96, cp, n);
    const char *b = BuscarAsset("Fuentes/cuerpo", ext, 2);
    if (b) fuenteCuerpo = LoadFontEx(b, 48, cp, n);
    hayFuentes = a && b;
    if (!hayFuentes) { TraceLog(LOG_WARNING, "faltan las fuentes en assets/Fuentes"); return; }
    SetTextureFilter(fuenteTitulo.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(fuenteCuerpo.texture, TEXTURE_FILTER_BILINEAR);
}
static void FuentesLiberar(void) {
    if (!hayFuentes) return;
    UnloadFont(fuenteTitulo); UnloadFont(fuenteCuerpo);
}

// tamanos grandes usan la fuente de titulo
static Font FuenteDe(int tam) { return tam >= 30 ? fuenteTitulo : fuenteCuerpo; }
static float EscalaFuente(int tam) { return tam >= 30 ? 1.0f : 1.12f; }

static void Txt(const char *t, int x, int y, int tam, Color c) {
    if (!hayFuentes) { DrawText(t, x, y, tam, c); return; }
    float s = tam * EscalaFuente(tam);
    DrawTextEx(FuenteDe(tam), t, (Vector2){ (float)x, (float)y }, s, s * 0.03f, c);
}
static int MideTxt(const char *t, int tam) {
    if (!hayFuentes) return MeasureText(t, tam);
    float s = tam * EscalaFuente(tam);
    return (int)MeasureTextEx(FuenteDe(tam), t, s, s * 0.03f).x;
}

// texto centrado en la pantalla
static void Texto(const char *t, int y, int tam, Color c) {
    Txt(t, (GetScreenWidth() - MideTxt(t, tam)) / 2, y, tam, c);
}

// barra fina con el nombre a la izquierda
static void Barra(int y, float valor, Color c, const char *t) {
    Txt(t, 20, y - 4, 16, RAYWHITE);
    DrawRectangle(90, y, 200, 8, Fade(BLACK, 0.55f));
    DrawRectangle(90, y, (int)(valor * 2), 8, c);
    DrawRectangleLines(90, y, 200, 8, Fade(WHITE, 0.25f));
}

// opcion de menu: sin caja, una linea roja a la izquierda cuando esta activa, regresa true si el mouse esta encima
static bool Boton(Rectangle r, const char *t, int tam, bool activo, bool izquierda) {
    bool encima = CheckCollisionPointRec(GetMousePosition(), r);
    if (activo) {
        DrawRectangleGradientH((int)r.x, (int)r.y, (int)r.width, (int)r.height, Fade(MAROON, 0.55f), Fade(MAROON, 0));
        DrawRectangle((int)r.x, (int)r.y, 4, (int)r.height, RED);
    } else if (encima) DrawRectangle((int)r.x, (int)r.y, 2, (int)r.height, Fade(GRAY, 0.6f));
    int y = (int)(r.y + (r.height - tam) / 2);
    Color c = activo ? RAYWHITE : (Color){ 170, 170, 175, 255 };
    if (izquierda) Txt(t, (int)r.x + 22, y, tam, c);
    else Txt(t, (int)(r.x + (r.width - MideTxt(t, tam)) / 2), y, tam, c);
    return encima;
}

// archivos en assets

// busca assets/<nombre><extension> junto al programa o un nivel arriba, Regresa NULL si no existe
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

// texturas

// carga assets/Texturas/<nombre>.png o .jpg, si no esta usa un color liso para que no truene
static Texture2D TexCargar(const char *nombre, Color respaldo) {
    static const char *ext[] = { ".png", ".jpg", ".jpeg", ".bmp" };
    char ruta[128];
    snprintf(ruta, sizeof ruta, "Texturas/%s", nombre);
    const char *archivo = BuscarAsset(ruta, ext, 4);
    Image img = archivo ? LoadImage(archivo) : (Image){ 0 };
    if (!img.data) {
        TraceLog(LOG_WARNING, "falta la textura %s", ruta);
        img = GenImageColor(4, 4, respaldo);
    }
    Texture2D t = LoadTextureFromImage(img);
    UnloadImage(img);
    GenTextureMipmaps(&t);
    SetTextureWrap(t, TEXTURE_WRAP_REPEAT);
    SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
    return t;
}

#endif

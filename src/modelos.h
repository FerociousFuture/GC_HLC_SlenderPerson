// dibujo de los objetos: rostro, arbol, nota, salida y heroe
#ifndef MODELOS_H
#define MODELOS_H

#include "recursos.h"

// el rostro flota un poco sobre el piso
static Vector3 FlotaRostro(Vector3 suelo) {
    return (Vector3){ suelo.x, 1.8f + sinf((float)GetTime() * 3) * 0.12f, suelo.z };
}

// posicion de la luz azul: al lado del rostro y abajo
static Vector3 LuzAzul(Vector3 centro, Vector3 haciaPunto) {
    float fx = haciaPunto.x - centro.x, fz = haciaPunto.z - centro.z, inv = 1 / (hypotf(fx, fz) + 0.01f);
    return Vector3Add(centro, (Vector3){ (fx - fz) * inv, -0.7f, (fz + fx) * inv });
}

// rostro visible por los dos lados, Escala 1 = 2 unidades de alto
static void DibujarRostro(Vector3 pos, float giro, float escala) {
    Brillo(MAT_PIEL);
    rlDisableBackfaceCulling();
    DrawModelEx(rostro, pos, (Vector3){ 0, 1, 0 }, giro, (Vector3){ escala, escala, escala }, WHITE);
    rlEnableBackfaceCulling();
}

static void DibujarArbol(Vector3 p, float h, int i) {
    Parte(&tronco, texCorteza, p, (Vector3){ 1, h, 1 }, WHITE);
    Color hoja = { 255, (unsigned char)(215 + (i % 4) * 13), 255, 255 };
    for (int k = 0; k < 3; k++)
        Parte(&cono, texHojas, (Vector3){ p.x, (1.5f + k) * h, p.z }, (Vector3){ 1 - k * 0.22f, h, 1 - k * 0.22f }, hoja);
}

// arco de salida
static void DibujarSalida(float z, Color arco) {
    for (int s = -1; s <= 1; s += 2) Parte(&cubo, texBlanca, (Vector3){ s * 2.0f, 2, z }, (Vector3){ 0.5f, 4, 0.5f }, arco);
    Parte(&cubo, texBlanca, (Vector3){ 0, 4.2f, z }, (Vector3){ 4.5f, 0.5f, 0.5f }, arco);
}

static void DibujarNota(Vector3 p) {
    DrawCube(p, 0.45f, 0.6f, 0.05f, (Color){ 235, 225, 180, 255 });
}

// cruz roja de botiquin
static void DibujarBotiquin(Vector3 p) {
    DrawCube(p, 0.7f, 0.22f, 0.12f, (Color){ 200, 20, 20, 255 });
    DrawCube(p, 0.22f, 0.7f, 0.12f, (Color){ 200, 20, 20, 255 });
    DrawCube(p, 0.14f, 0.14f, 0.14f, WHITE);
}

// pose del heroe: t es el tiempo de la animacion, cabeza y agacha son grados
typedef struct { float t; bool anda; float cabeza, agacha; bool linterna; } PoseHeroe;

// heroe sencillo con jerarquia: cada parte hereda el movimiento de su padre (pila de matrices)
static void DibujarHeroe(Vector3 pos, float rumbo, PoseHeroe p) {
    float fase = p.anda ? p.t * 5.0f : 0.0f, s = sinf(fase), c = cosf(fase);
    float rebote = p.anda ? fabsf(c) * 0.03f : 0;

    Brillo(MAT_HEROE);
    rlPushMatrix();
    rlTranslatef(pos.x, pos.y + rebote, pos.z);
    rlRotatef(rumbo, 0, 1, 0);

    // torso, se inclina desde la cadera
    rlPushMatrix();
    rlTranslatef(0, 0.7f, 0);
    rlRotatef(p.agacha, 1, 0, 0);
    Parte(&cubo, texRopa, (Vector3){ 0, 0.3f, 0 }, (Vector3){ 0.46f, 0.6f, 0.26f }, WHITE);

    // cabeza
    rlPushMatrix();
    rlTranslatef(0, 0.85f, 0);
    rlRotatef(p.cabeza, 0, 1, 0);
    Parte(&esfera, texPiel, (Vector3){ 0, 0, 0 }, (Vector3){ 0.2f, 0.22f, 0.2f }, WHITE);
    rlPopMatrix();

    // brazos, el derecho lleva la linterna
    for (int lado = -1; lado <= 1; lado += 2) {
        rlPushMatrix();
        rlTranslatef(lado * 0.3f, 0.55f, 0);
        rlRotatef(lado > 0 ? -60 + s * 5 : (p.anda ? -s * 30 : 0), 1, 0, 0);
        Parte(&cubo, texRopa, (Vector3){ 0, -0.22f, 0 }, (Vector3){ 0.12f, 0.46f, 0.12f }, WHITE);
        if (lado > 0 && p.linterna) {
            rlTranslatef(0, -0.46f, 0);
            rlRotatef(180, 1, 0, 0);
            Parte(&tronco, texBlanca, (Vector3){ 0, 0, 0 }, (Vector3){ 0.12f, 0.14f, 0.12f }, (Color){ 55, 55, 62, 255 });
            Parte(&tronco, texBlanca, (Vector3){ 0, 0.28f, 0 }, (Vector3){ 0.15f, 0.01f, 0.15f }, (Color){ 255, 250, 205, 255 });
        }
        rlPopMatrix();
    }
    rlPopMatrix();

    // piernas
    for (int lado = -1; lado <= 1; lado += 2) {
        rlPushMatrix();
        rlTranslatef(lado * 0.12f, 0.7f, 0);
        rlRotatef(p.anda ? lado * 30 * s : 0, 1, 0, 0);
        Parte(&cubo, texPantalon, (Vector3){ 0, -0.35f, 0 }, (Vector3){ 0.16f, 0.7f, 0.16f }, WHITE);
        rlPopMatrix();
    }
    rlPopMatrix();
}

#endif

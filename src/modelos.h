// modelos.h - Dibujo de los objetos: rostro, arbol, nota, salida y heroe
#ifndef MODELOS_H
#define MODELOS_H

#include "recursos.h"

// El rostro flota un poco sobre el piso
static Vector3 FlotaRostro(Vector3 suelo) {
    return (Vector3){ suelo.x, 1.8f + sinf((float)GetTime() * 3) * 0.12f, suelo.z };
}

// Posicion de la luz azul: al lado del rostro y abajo
static Vector3 LuzAzul(Vector3 centro, Vector3 haciaPunto) {
    float fx = haciaPunto.x - centro.x, fz = haciaPunto.z - centro.z, inv = 1 / (hypotf(fx, fz) + 0.01f);
    return Vector3Add(centro, (Vector3){ (fx - fz) * inv, -0.7f, (fz + fx) * inv });
}

// Rostro visible por los dos lados. Escala 1 = 2 unidades de alto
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

// Arco de salida
static void DibujarSalida(float z, Color arco) {
    for (int s = -1; s <= 1; s += 2) Parte(&cubo, texBlanca, (Vector3){ s * 2.0f, 2, z }, (Vector3){ 0.5f, 4, 0.5f }, arco);
    Parte(&cubo, texBlanca, (Vector3){ 0, 4.2f, z }, (Vector3){ 4.5f, 0.5f, 0.5f }, arco);
}

static void DibujarNota(Vector3 p) {
    DrawCube(p, 0.45f, 0.6f, 0.05f, (Color){ 235, 225, 180, 255 });
}

// Pose del heroe: t es el tiempo de la animacion, cabeza y agacha son grados
typedef struct { float t; bool anda; float cabeza, agacha; bool linterna; } PoseHeroe;

// Heroe con jerarquia: cada parte hereda el movimiento de su padre (pila de matrices)
static void DibujarHeroe(Vector3 pos, float rumbo, PoseHeroe p) {
    float fase = p.anda ? p.t * 5.0f : 0.0f, s = sinf(fase), c = cosf(fase);
    float rebote = p.anda ? fabsf(c) * 0.04f : sinf(p.t * 1.5f) * 0.01f;
    Color lente = { 255, 250, 205, 255 }, metal = { 55, 55, 62, 255 };

    Brillo(MAT_HEROE);
    rlPushMatrix();
    rlTranslatef(pos.x, pos.y + rebote, pos.z);
    rlRotatef(rumbo, 0, 1, 0);

    // Parte de arriba: se inclina desde la cadera
    rlPushMatrix();
    rlTranslatef(0, 0.86f, 0);
    rlRotatef(p.agacha, 1, 0, 0);
    rlTranslatef(0, -0.86f, 0);
    Parte(&cubo, texRopa, (Vector3){ 0, 1.15f, 0 }, (Vector3){ 0.50f, 0.70f, 0.28f }, WHITE);
    Parte(&cubo, texCorteza, (Vector3){ 0, 1.2f, -0.22f }, (Vector3){ 0.38f, 0.50f, 0.16f }, WHITE);

    // Cabeza
    rlPushMatrix();
    rlTranslatef(0, 1.62f, 0);
    rlRotatef((p.anda ? s * 4 : sinf(p.t * 0.8f) * 8) + p.cabeza, 0, 1, 0);
    Parte(&esfera, texPiel, (Vector3){ 0, 0, 0 }, (Vector3){ 0.19f, 0.21f, 0.19f }, WHITE);
    Parte(&cubo, texPelo, (Vector3){ 0, 0.15f, 0 }, (Vector3){ 0.38f, 0.10f, 0.38f }, WHITE);
    Parte(&cubo, texPelo, (Vector3){ 0, 0.12f, 0.22f }, (Vector3){ 0.30f, 0.03f, 0.16f }, WHITE);
    for (int o = -1; o <= 1; o += 2)
        Parte(&esfera, texPelo, (Vector3){ o * 0.07f, 0.03f, 0.175f }, (Vector3){ 0.035f, 0.035f, 0.035f }, WHITE);
    rlPopMatrix();

    // Brazos: hombro, codo y mano. El derecho lleva la linterna
    for (int lado = -1; lado <= 1; lado += 2) {
        rlPushMatrix();
        rlTranslatef(lado * 0.33f, 1.43f, 0);
        rlRotatef(lado > 0 ? -35 + s * 6 : -lado * 30 * s * (p.anda ? 1 : 0), 1, 0, 0);
        Parte(&cubo, texRopa, (Vector3){ 0, -0.17f, 0 }, (Vector3){ 0.14f, 0.34f, 0.14f }, WHITE);
        rlTranslatef(0, -0.34f, 0);
        rlRotatef(lado > 0 ? -55 : -12, 1, 0, 0);
        Parte(&cubo, texRopa, (Vector3){ 0, -0.16f, 0 }, (Vector3){ 0.12f, 0.32f, 0.12f }, WHITE);
        Parte(&esfera, texPiel, (Vector3){ 0, -0.34f, 0 }, (Vector3){ 0.07f, 0.07f, 0.07f }, WHITE);
        if (lado > 0 && p.linterna) {
            rlPushMatrix();
            rlTranslatef(0, -0.36f, 0);
            rlRotatef(180, 1, 0, 0);
            Parte(&tronco, texBlanca, (Vector3){ 0, 0, 0 }, (Vector3){ 0.12f, 0.14f, 0.12f }, metal);
            Parte(&tronco, texBlanca, (Vector3){ 0, 0.28f, 0 }, (Vector3){ 0.15f, 0.01f, 0.15f }, lente);
            rlPopMatrix();
        }
        rlPopMatrix();
    }
    rlPopMatrix();

    // Piernas: cadera, rodilla y pie
    for (int lado = -1; lado <= 1; lado += 2) {
        rlPushMatrix();
        rlTranslatef(lado * 0.13f, 0.86f, 0);
        rlRotatef(p.anda ? lado * 35 * s : 0, 1, 0, 0);
        Parte(&cubo, texPantalon, (Vector3){ 0, -0.2f, 0 }, (Vector3){ 0.17f, 0.40f, 0.17f }, WHITE);
        rlTranslatef(0, -0.4f, 0);
        rlRotatef(p.anda ? fmaxf(0, -lado * c) * 50 : 0, 1, 0, 0);
        Parte(&cubo, texPantalon, (Vector3){ 0, -0.2f, 0 }, (Vector3){ 0.15f, 0.40f, 0.15f }, WHITE);
        Parte(&cubo, texPelo, (Vector3){ 0, -0.43f, 0.06f }, (Vector3){ 0.16f, 0.08f, 0.28f }, WHITE);
        rlPopMatrix();
    }
    rlPopMatrix();
}

#endif

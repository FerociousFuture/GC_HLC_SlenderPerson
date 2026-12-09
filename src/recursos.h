// recursos.h - Modelos y texturas que se cargan una sola vez
#ifndef RECURSOS_H
#define RECURSOS_H

#include "luces.h"
#include "rostro.h"

#define MAPA 40.0f

static Model cono, tronco, cubo, suelo, esfera;
static Texture2D texBlanca, texCorteza, texHojas, texPasto, texRopa, texPantalon, texPiel, texPelo, texRostro;

static Model *todos[] = { &cono, &tronco, &cubo, &suelo, &rostro, &esfera };

static void RecursosCargar(void) {
    LucesCargar();

    texBlanca = TexRuido(WHITE, 0, 4);
    texCorteza = TexRuido((Color){ 110, 75, 50, 255 }, 22, 64);
    texHojas = TexRuido((Color){ 40, 120, 75, 255 }, 20, 64);
    texPasto = TexRuido((Color){ 60, 85, 55, 255 }, 16, 64);
    texRopa = TexRuido((Color){ 170, 75, 30, 255 }, 18, 64);
    texPantalon = TexRuido((Color){ 45, 60, 95, 255 }, 14, 64);
    texPiel = TexRuido((Color){ 225, 180, 150, 255 }, 10, 64);
    texPelo = TexRuido((Color){ 45, 38, 38, 255 }, 10, 32);
    texRostro = TexRuido((Color){ 230, 190, 160, 255 }, 10, 64);

    cono = LoadModelFromMesh(GenMeshCone(1.4f, 1.8f, 7));
    tronco = LoadModelFromMesh(GenMeshCylinder(0.25f, 2.0f, 6));
    cubo = LoadModelFromMesh(GenMeshCube(1, 1, 1));
    esfera = LoadModelFromMesh(GenMeshSphere(1.0f, 16, 16));

    Mesh plano = GenMeshPlane(MAPA * 4, MAPA * 4, 1, 1);
    for (int i = 0; i < plano.vertexCount * 2; i++) plano.texcoords[i] *= 40;   // textura repetida
    UpdateMeshBuffer(plano, 1, plano.texcoords, plano.vertexCount * 2 * (int)sizeof(float), 0);
    suelo = LoadModelFromMesh(plano);

    rostro = RostroCargar();
    rostro.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = texRostro;

    for (int i = 0; i < TAM(todos); i++) todos[i]->materials[0].shader = luz;
}

static void RecursosLiberar(void) {
    for (int i = 0; i < TAM(todos); i++) UnloadModel(*todos[i]);
    UnloadShader(luz);
}

// Dibuja un modelo con una textura
static void Parte(Model *m, Texture2D tex, Vector3 p, Vector3 escala, Color c) {
    m->materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = tex;
    DrawModelEx(*m, p, (Vector3){ 0, 1, 0 }, 0, escala, c);
}

#endif

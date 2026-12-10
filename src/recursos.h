// modelos y texturas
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

    texBlanca = TexCargar("blanca", WHITE);
    texCorteza = TexCargar("corteza", (Color){ 110, 75, 50, 255 });
    texHojas = TexCargar("hojas", (Color){ 40, 120, 75, 255 });
    texPasto = TexCargar("pasto", (Color){ 60, 85, 55, 255 });
    texRopa = TexCargar("ropa", (Color){ 170, 75, 30, 255 });
    texPantalon = TexCargar("pantalon", (Color){ 45, 60, 95, 255 });
    texPiel = TexCargar("piel", (Color){ 225, 180, 150, 255 });
    texPelo = TexCargar("pelo", (Color){ 45, 38, 38, 255 });
    texRostro = TexCargar("rostro", (Color){ 230, 190, 160, 255 });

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
    Texture2D *tex[] = { &texBlanca, &texCorteza, &texHojas, &texPasto, &texRopa, &texPantalon, &texPiel, &texPelo, &texRostro };
    for (int i = 0; i < TAM(tex); i++) UnloadTexture(*tex[i]);
    for (int i = 0; i < TAM(todos); i++) UnloadModel(*todos[i]);
    UnloadShader(luz);
}

// dibuja un modelo con una textura
static void Parte(Model *m, Texture2D tex, Vector3 p, Vector3 escala, Color c) {
    m->materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = tex;
    DrawModelEx(*m, p, (Vector3){ 0, 1, 0 }, 0, escala, c);
}

#endif

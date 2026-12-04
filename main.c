// Slender Person - Proyecto Final GC
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <stdio.h>
#include <string.h>

#define MAPA 40.0f
#define ARBOLES 220
#define NOTAS 5
#define NIVELES 2

typedef enum { MENU, JUEGO, PAUSA, VICTORIA, DERROTA } Estado;

static Vector3 arbol[ARBOLES], nota[NOTAS], jugador, enemigo;
static bool recogida[NOTAS], linterna, sol, detenido;
static float giro;  // hacia donde mira el rostro
static int nivel, total;
static float yaw, pitch, vida, energia, reloj;
static Model cono, tronco, cubo, suelo, rostro;

// Rostro de Slender Person: nodos -> Delaunay -> mallado
#define MAX_NODOS 500
#define MAX_TRI 2000

typedef struct { int v[3]; } Triangulo;

static Vector3 nodos[MAX_NODOS + 3];
static Triangulo malla[MAX_TRI];
static int totalNodos, totalTri;

// Lee los puntos x y z y los centra y escala a 1.6 unidades de alto
static void CargarNodos(const char *archivo) {
    FILE *f = fopen(archivo, "r");
    if (!f) { TraceLog(LOG_WARNING, "Falta el archivo %s", archivo); return; }
    Vector3 p, min = { 1e9f, 1e9f, 1e9f }, max = { -1e9f, -1e9f, -1e9f };
    while (totalNodos < MAX_NODOS && fscanf(f, "%f %f %f", &p.x, &p.y, &p.z) == 3) {
        p.z = -p.z;  // el relieve de nariz hacia el frente
        nodos[totalNodos++] = p;
        min = Vector3Min(min, p);
        max = Vector3Max(max, p);
    }
    fclose(f);
    Vector3 centro = Vector3Scale(Vector3Add(min, max), 0.5f);
    for (int i = 0; i < totalNodos; i++)
        nodos[i] = Vector3Scale(Vector3Subtract(nodos[i], centro), 1.6f / (max.y - min.y));
}

// Encontrar los circulos
static bool EnCircuncirculo(Vector3 p, Triangulo t) {
    Vector3 a = nodos[t.v[0]], b = nodos[t.v[1]], c = nodos[t.v[2]];
    float d = 2 * (a.x * (b.y - c.y) + b.x * (c.y - a.y) + c.x * (a.y - b.y));
    if (fabsf(d) < 1e-7f) return false;
    float a2 = a.x * a.x + a.y * a.y, b2 = b.x * b.x + b.y * b.y, c2 = c.x * c.x + c.y * c.y;
    Vector2 u = { (a2 * (b.y - c.y) + b2 * (c.y - a.y) + c2 * (a.y - b.y)) / d,
                  (a2 * (c.x - b.x) + b2 * (a.x - c.x) + c2 * (b.x - a.x)) / d };
    return Vector2Distance(u, (Vector2){ p.x, p.y }) <= Vector2Distance(u, (Vector2){ a.x, a.y }) + 1e-6f;
}

// Triangulacion de Delaunay (Bowyer-Watson)
static void Triangular(void) {
    int s = totalNodos;  // indices del super triangulo
    nodos[s] = (Vector3){ 0, 20, 0 };
    nodos[s + 1] = (Vector3){ -20, -20, 0 };
    nodos[s + 2] = (Vector3){ 20, -20, 0 };
    malla[0] = (Triangulo){ { s, s + 1, s + 2 } };
    totalTri = 1;

    for (int i = 0; i < totalNodos; i++) {
        static int arista[MAX_TRI * 3][2];
        int n = 0, buenos = 0;
        // Quita los triangulos invalidos y guarda sus aristas
        for (int j = 0; j < totalTri; j++) {
            if (!EnCircuncirculo(nodos[i], malla[j])) { malla[buenos++] = malla[j]; continue; }
            for (int k = 0; k < 3; k++, n++) {
                arista[n][0] = malla[j].v[k];
                arista[n][1] = malla[j].v[(k + 1) % 3];
            }
        }
        totalTri = buenos;
        // Une el punto nuevo con las aristas que no estan compartidas
        for (int a = 0; a < n; a++) {
            bool compartida = false;
            for (int b = 0; b < n; b++)
                if (a != b && ((arista[a][0] == arista[b][0] && arista[a][1] == arista[b][1]) ||
                               (arista[a][0] == arista[b][1] && arista[a][1] == arista[b][0]))) compartida = true;
            if (!compartida && totalTri < MAX_TRI) malla[totalTri++] = (Triangulo){ { arista[a][0], arista[a][1], i } };
        }
    }
    // Elimina todo lo que toque el super triangulo
    int finales = 0;
    for (int j = 0; j < totalTri; j++)
        if (malla[j].v[0] < s && malla[j].v[1] < s && malla[j].v[2] < s) malla[finales++] = malla[j];
    totalTri = finales;
}

// Textura procedural rojiza
static Texture2D CrearTextura(void) {
    Image img = GenImageColor(64, 64, BLACK);
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) {
            int r = GetRandomValue(0, 49);
            ImageDrawPixel(&img, x, y, (Color){ 150 + r, 50 + r, 50 + r, 255 });
        }
    Texture2D t = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureWrap(t, TEXTURE_WRAP_REPEAT);
    return t;
}

static Model CargarRostro(const char *archivo) {
    CargarNodos(archivo);
    if (totalNodos < 3) return LoadModelFromMesh(GenMeshSphere(0.7f, 8, 10));  // respaldo
    Triangular();

    // Normales unitarias suaves en suma de las caras que comparten cada nodo
    static Vector3 normal[MAX_NODOS];
    for (int i = 0; i < totalTri; i++) {
        int *v = malla[i].v;
        Vector3 n = Vector3CrossProduct(Vector3Subtract(nodos[v[1]], nodos[v[0]]), Vector3Subtract(nodos[v[2]], nodos[v[0]]));
        if (n.z < 0) {  // todas las caras miran al frente
            int tmp = v[1]; v[1] = v[2]; v[2] = tmp;
            n = Vector3Negate(n);
        }
        for (int k = 0; k < 3; k++) normal[v[k]] = Vector3Add(normal[v[k]], n);
    }

    Mesh m = { 0 };
    m.triangleCount = totalTri;
    m.vertexCount = totalTri * 3;
    m.vertices = MemAlloc(m.vertexCount * 3 * sizeof(float));
    m.normals = MemAlloc(m.vertexCount * 3 * sizeof(float));
    m.texcoords = MemAlloc(m.vertexCount * 2 * sizeof(float));
    for (int i = 0; i < m.vertexCount; i++) {
        int id = malla[i / 3].v[i % 3];
        Vector3 p = nodos[id], n = Vector3Normalize(normal[id]);
        memcpy(&m.vertices[i * 3], &p, sizeof p);
        memcpy(&m.normals[i * 3], &n, sizeof n);
        m.texcoords[i * 2] = p.x * 0.5f;
        m.texcoords[i * 2 + 1] = p.y * 0.5f;
    }
    UploadMesh(&m, false);
    Model modelo = LoadModelFromMesh(m);
    modelo.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = CrearTextura();
    return modelo;
}

// ---------- Juego ----------
// Shaders de iluminacion (Luego lo hago mas modular)
static const char *VERTICES =
    "#version 330\n"
    "in vec3 vertexPosition;\n"
    "in vec3 vertexNormal;\n"
    "in vec2 vertexTexCoord;\n"
    "uniform mat4 mvp, matModel, matNormal;\n"
    "out vec3 pos, normal;\n"
    "out vec2 uv;\n"
    "void main() {\n"
    "    pos = vec3(matModel * vec4(vertexPosition, 1.0));\n"
    "    normal = normalize(vec3(matNormal * vec4(vertexNormal, 0.0)));\n"
    "    uv = vertexTexCoord;\n"
    "    gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
    "}\n";

static const char *FRAGMENTOS =
    "#version 330\n"
    "in vec3 pos, normal;\n"
    "in vec2 uv;\n"
    "uniform sampler2D texture0;\n"
    "uniform vec4 colDiffuse;\n"
    "uniform vec3 viewPos, viewDir, azulPos;\n"
    "uniform int linterna, sol;\n"
    "out vec4 color;\n"
    "void main() {\n"
    "    vec3 n = normalize(normal);\n"
    "    vec3 l = viewPos - pos;\n"
    "    float d = length(l);\n"
    "    l /= d;\n"
    "    // Luz 1: luna tenue, o sol (tecla L)\n"
    "    float arriba = max(dot(n, normalize(vec3(0.3, 1.0, 0.2))), 0.0);\n"
    "    vec3 luz = sol == 1 ? vec3(0.3) + vec3(1.0, 1.0, 0.9) * arriba\n"
    "                        : vec3(0.10, 0.12, 0.20) + vec3(0.10, 0.13, 0.24) * arriba;\n"
    "    // Luz 2: linterna (spotlight concentrado desde la camara)\n"
    "    float cono = smoothstep(0.92, 0.975, dot(-l, viewDir));\n"
    "    float atenua = 1.0 / (1.0 + 0.005 * d + 0.006 * d * d);\n"
    "    vec3 foco = float(linterna) * 1.9 * cono * atenua * vec3(1.0, 0.95, 0.82);\n"
    "    luz += foco * max(dot(n, l), 0.0);\n"
    "    // Luz 3: resplandor azul fantasmal junto al rostro\n"
    "    vec3 a = azulPos - pos;\n"
    "    float da = length(a);\n"
    "    luz += vec3(0.2, 0.3, 0.8) * 2.5 * max(dot(n, a / da), 0.0) / (1.0 + 0.2 * da + 0.5 * da * da);\n"
    "    // Niebla (solo de noche)\n"
    "    vec3 base = texture(texture0, uv).rgb * colDiffuse.rgb * luz;\n"
    "    float niebla = sol == 1 ? 1.0 : exp(-d * d * 0.0016);\n"
    "    color = vec4(mix(vec3(0.02, 0.03, 0.06), base, niebla), 1.0);\n"
    "}\n";

static float Azar(float r) { return GetRandomValue(-1000, 1000) / 1000.0f * r; }

// Punto aleatorio a una distancia minima del centro (zona de inicio)
static Vector3 PuntoLibre(float minimo) {
    Vector3 p;
    do p = (Vector3){ Azar(MAPA - 3), 0, Azar(MAPA - 3) };
    while (Vector3Length(p) < minimo);
    return p;
}

// Coloca al enemigo alrededor del jugador pero dentro del mapa xd
static void Teletransportar(void) {
    do {
        float a = Azar(PI);
        enemigo = Vector3Add((Vector3){ jugador.x, 0, jugador.z }, (Vector3){ cosf(a) * 16, 0, sinf(a) * 16 });
    } while (fabsf(enemigo.x) > MAPA || fabsf(enemigo.z) > MAPA);
    reloj = 9.0f - nivel * 2;
}

static void NuevoNivel(int n) {
    nivel = n; total = 0; vida = energia = 100; yaw = pitch = 0; linterna = true; detenido = false;
    jugador = (Vector3){ 0, 1.7f, 0 };
    for (int i = 0; i < ARBOLES; i++) arbol[i] = PuntoLibre(4);
    for (int i = 0; i < NOTAS; i++) { nota[i] = PuntoLibre(10); recogida[i] = false; }
    // Despeja los arboles que tapen una nota o la salida
    for (int i = 0; i < ARBOLES; i++) {
        for (int j = 0; j < NOTAS; j++) if (Vector3Distance(arbol[i], nota[j]) < 2) arbol[i].x += 4;
        if (Vector3Distance(arbol[i], (Vector3){ 0, 0, -MAPA }) < 6) arbol[i].z += 8;
    }
    Teletransportar();
}

static Vector3 Mirada(void) {
    return (Vector3){ sinf(yaw) * cosf(pitch), sinf(pitch), -cosf(yaw) * cosf(pitch) };
}

static int NotaCercana(void) {
    for (int i = 0; i < NOTAS; i++)
        if (!recogida[i] && Vector2Distance((Vector2){ jugador.x, jugador.z }, (Vector2){ nota[i].x, nota[i].z }) < 2.2f) return i;
    return -1;
}

static Estado Actualizar(float dt) {
    // Camara en primera persona
    Vector2 raton = GetMouseDelta();
    yaw += raton.x * 0.003f;
    pitch = Clamp(pitch - raton.y * 0.003f, -1.2f, 1.2f);

    // Movimiento y carrera
    Vector3 frente = { sinf(yaw), 0, -cosf(yaw) }, lado = { cosf(yaw), 0, sinf(yaw) };
    Vector3 dir = Vector3Add(Vector3Scale(frente, IsKeyDown(KEY_W) - IsKeyDown(KEY_S)),
                             Vector3Scale(lado, IsKeyDown(KEY_D) - IsKeyDown(KEY_A)));
    bool corre = IsKeyDown(KEY_LEFT_SHIFT) && energia > 1 && Vector3Length(dir) > 0;
    energia = Clamp(energia + (corre ? -25 : 12) * dt, 0, 100);
    jugador = Vector3Add(jugador, Vector3Scale(Vector3Normalize(dir), (corre ? 8 : 4) * dt));

    // Colisiones para los arboles y los limites del mapa
    for (int i = 0; i < ARBOLES; i++) {
        Vector2 d = { jugador.x - arbol[i].x, jugador.z - arbol[i].z };
        if (Vector2Length(d) < 0.8f) {
            d = Vector2Scale(Vector2Normalize(d), 0.8f);
            jugador.x = arbol[i].x + d.x; jugador.z = arbol[i].z + d.y;
        }
    }
    jugador.x = Clamp(jugador.x, -MAPA, MAPA);
    jugador.z = Clamp(jugador.z, -MAPA, MAPA);

    // Interaccion
    if (IsKeyPressed(KEY_F)) linterna = !linterna;
    if (IsKeyPressed(KEY_L)) sol = !sol;
    if (IsKeyPressed(KEY_T)) {  // modo observacion: detiene al enemigo frente a ti
        detenido = !detenido;
        if (detenido) {
            enemigo = (Vector3){ jugador.x + frente.x * 3, 0, jugador.z + frente.z * 3 };
            giro = atan2f(-frente.x, -frente.z) * RAD2DEG;
        } else Teletransportar();
    }
    int n = NotaCercana();
    if (n >= 0 && IsKeyPressed(KEY_E)) { recogida[n] = true; total++; }

    // Antagonista que se hace tp, te sigue y te hace daño
    if (!detenido) {
        Vector3 hacia = { jugador.x - enemigo.x, 0, jugador.z - enemigo.z };
        float dist = Vector3Length(hacia);
        enemigo = Vector3Add(enemigo, Vector3Scale(Vector3Normalize(hacia), (1.6f + nivel * 0.6f + total * 0.25f) * dt));
        vida = Clamp(vida + (dist < 2.5f ? -60 : 4) * dt, 0, 100);
        if ((reloj -= dt) <= 0 && dist > 6) Teletransportar();
        if (vida <= 0) return DERROTA;
    }

    // Salida al norte del mapa
    if (total == NOTAS && fabsf(jugador.x) < 2 && jugador.z < -MAPA + 1.5f) {
        if (nivel == NIVELES) return VICTORIA;
        NuevoNivel(nivel + 1);
    }
    return JUEGO;
}

static void Pieza(Model m, Vector3 p, Vector3 escala, Color c) {
    DrawModelEx(m, p, (Vector3){ 0, 1, 0 }, 0, escala, c);
}

static Vector3 PosRostro(void) {
    return (Vector3){ enemigo.x, 1.8f + sinf(GetTime() * 3) * 0.12f, enemigo.z };
}

static void DibujarMundo(void) {
    Pieza(suelo, (Vector3){ 0 }, Vector3One(), (Color){ 60, 85, 55, 255 });
    for (int i = 0; i < ARBOLES; i++) {
        float h = 0.8f + (i % 5) * 0.15f;  // variacion de altura
        Vector3 p = arbol[i];
        Pieza(tronco, p, (Vector3){ 1, h, 1 }, (Color){ 110, 75, 50, 255 });
        for (int k = 0; k < 3; k++)
            Pieza(cono, (Vector3){ p.x, (1.5f + k) * h, p.z }, (Vector3){ 1 - k * 0.22f, h, 1 - k * 0.22f }, (Color){ 40, 110 + i % 4 * 12, 75, 255 });
    }
    // Salida: arco que cambia de color al juntar todas las notas
    Color arco = total == NOTAS ? GREEN : GRAY;
    for (int s = -1; s <= 1; s += 2) Pieza(cubo, (Vector3){ s * 2.0f, 2, -MAPA }, (Vector3){ 0.5f, 4, 0.5f }, arco);
    Pieza(cubo, (Vector3){ 0, 4.2f, -MAPA }, (Vector3){ 4.5f, 0.5f, 0.5f }, arco);

    // Antagonista: el rostro flota y mira al jugador
    if (!detenido) giro = atan2f(jugador.x - enemigo.x, jugador.z - enemigo.z) * RAD2DEG;
    DrawModelEx(rostro, PosRostro(), (Vector3){ 0, 1, 0 }, giro, Vector3One(), (Color){ 54, 156, 255, 255 });  // tono #123456 aclarado

    // Elementos que brillan sin iluminacion
    DrawSphere((Vector3){ jugador.x + 40, 45, jugador.z - 80 }, 4, (Color){ 220, 225, 240, 255 });
    for (int i = 0; i < NOTAS; i++) if (!recogida[i]) {
        Vector3 p = { nota[i].x, 1.2f + sinf(GetTime() * 2 + i) * 0.1f, nota[i].z };
        DrawCube(p, 0.45f, 0.6f, 0.05f, (Color){ 235, 225, 180, 255 });
    }
}

// Linterna en la mano abajo a la derecha
static void DibujarLinterna(void) {
    Vector3 f = Mirada(), der = { cosf(yaw), 0, sinf(yaw) }, arr = Vector3CrossProduct(der, f);
    Vector3 base = Vector3Add(jugador, Vector3Add(Vector3Scale(f, 0.5f), Vector3Add(Vector3Scale(der, 0.24f), Vector3Scale(arr, -0.22f))));
    Vector3 punta = Vector3Add(base, Vector3Scale(f, 0.15f));
    DrawCylinderEx(base, punta, 0.014f, 0.022f, 12, (Color){ 55, 55, 62, 255 });
    DrawCylinderEx(punta, Vector3Add(punta, Vector3Scale(f, 0.012f)), 0.026f, 0.026f, 12, linterna ? (Color){ 255, 250, 205, 255 } : DARKGRAY);
}

// frustum
static void AplicarFrustum(void) {
    double cerca = 0.1, lejos = 200.0;
    double arriba = cerca * tan(70.0 * 0.5 * DEG2RAD);
    double derecha = arriba * GetScreenWidth() / GetScreenHeight();
    rlMatrixMode(RL_PROJECTION);
    rlLoadIdentity();
    rlFrustum(-derecha, derecha, -arriba, arriba, cerca, lejos);
    rlMatrixMode(RL_MODELVIEW);
}

static void Texto(const char *t, int y, int tam, Color c) {
    DrawText(t, (GetScreenWidth() - MeasureText(t, tam)) / 2, y, tam, c);
}

static void Barra(int y, float valor, Color c, const char *t) {
    DrawRectangle(20, y, 200, 14, Fade(BLACK, 0.6f));
    DrawRectangle(20, y, (int)(valor * 2), 14, c);
    DrawText(t, 230, y, 14, RAYWHITE);
}

int main(void) {
    InitWindow(1280, 720, "Slender Person");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);

    Shader luz = LoadShaderFromMemory(VERTICES, FRAGMENTOS);
    cono = LoadModelFromMesh(GenMeshCone(1.4f, 1.8f, 7));
    tronco = LoadModelFromMesh(GenMeshCylinder(0.25f, 2.0f, 6));
    cubo = LoadModelFromMesh(GenMeshCube(1, 1, 1));
    rostro = CargarRostro("rostro_nodos.txt");
    suelo = LoadModelFromMesh(GenMeshPlane(MAPA * 4, MAPA * 4, 1, 1));
    Model *modelos[] = { &cono, &tronco, &cubo, &suelo, &rostro };
    for (int i = 0; i < 5; i++) modelos[i]->materials[0].shader = luz;
    int locPos = GetShaderLocation(luz, "viewPos"), locDir = GetShaderLocation(luz, "viewDir"), locOn = GetShaderLocation(luz, "linterna");
    int locSol = GetShaderLocation(luz, "sol"), locAzul = GetShaderLocation(luz, "azulPos");

    Estado estado = MENU;
    bool salir = false;
    NuevoNivel(1);

    while (!salir && !WindowShouldClose()) {
        // Estados del juego
        Estado antes = estado;
        if (estado == JUEGO) {
            estado = IsKeyPressed(KEY_P) ? PAUSA : Actualizar(GetFrameTime());
        } else if (estado == PAUSA) {
            if (IsKeyPressed(KEY_P)) estado = JUEGO;
            if (IsKeyPressed(KEY_ESCAPE)) estado = MENU;
        } else {
            if (IsKeyPressed(KEY_ENTER)) { NuevoNivel(1); estado = JUEGO; }
            if (IsKeyPressed(KEY_ESCAPE)) { salir = estado == MENU; estado = MENU; }
        }
        if (estado != antes) { if (estado == JUEGO) DisableCursor(); else EnableCursor(); }

        Camera3D cam = { jugador, Vector3Add(jugador, Mirada()), { 0, 1, 0 }, 70, CAMERA_PERSPECTIVE };
        Vector3 dir = Mirada();
        int encendida = linterna, dia = sol;
        // La luz azul acompana al rostro, de lado y desde abajo para marcar el relieve
        float frenteX = jugador.x - enemigo.x, frenteZ = jugador.z - enemigo.z, inv = 1 / (hypotf(frenteX, frenteZ) + 0.01f);
        Vector3 azul = Vector3Add(PosRostro(), (Vector3){ (frenteX - frenteZ) * inv, -0.7f, (frenteZ + frenteX) * inv });
        SetShaderValue(luz, locPos, &jugador, SHADER_UNIFORM_VEC3);
        SetShaderValue(luz, locDir, &dir, SHADER_UNIFORM_VEC3);
        SetShaderValue(luz, locOn, &encendida, SHADER_UNIFORM_INT);
        SetShaderValue(luz, locSol, &dia, SHADER_UNIFORM_INT);
        SetShaderValue(luz, locAzul, &azul, SHADER_UNIFORM_VEC3);

        BeginDrawing();
        ClearBackground(sol ? (Color){ 51, 102, 153, 255 } : (Color){ 5, 8, 15, 255 });
        BeginMode3D(cam);
        AplicarFrustum();
        DibujarMundo();
        if (estado == JUEGO) DibujarLinterna();
        EndMode3D();

        // HUD y menus
        int cx = GetScreenWidth() / 2, cy = GetScreenHeight() / 2;
        if (estado == JUEGO) {
            DrawText(TextFormat("Nivel %d    Notas %d/%d", nivel, total, NOTAS), 20, 20, 24, RAYWHITE);
            Barra(660, vida, MAROON, "Vida");
            Barra(684, energia, DARKGREEN, "Energia");
            if (detenido) Texto("ENEMIGO DETENIDO  [T] reanudar", 55, 20, SKYBLUE);
            DrawCircle(cx, cy, 2, Fade(WHITE, 0.6f));
            if (NotaCercana() >= 0) Texto("[E] Recoger nota", cy + 40, 22, RAYWHITE);
            if (total == NOTAS) Texto("Busca la salida al norte", 20, 22, GREEN);
            DrawRectangle(0, 0, cx * 2, cy * 2, Fade(RED, (100 - vida) / 220));
        } else {
            DrawRectangle(0, 0, cx * 2, cy * 2, Fade(BLACK, 0.65f));
            const char *titulo[] = { "SLENDER PERSON", "", "PAUSA", "ESCAPASTE", "TE ATRAPO" };
            Texto(titulo[estado], 220, 70, estado == VICTORIA ? GREEN : RED);
            Texto(estado == PAUSA ? "P: continuar    ESC: menu" : estado == MENU ? "ENTER: jugar    ESC: salir" : "ENTER: reintentar    ESC: menu", 360, 26, RAYWHITE);
            if (estado == MENU) Texto("WASD mover | SHIFT correr | E recoger | F linterna | L sol | T detener enemigo | P pausa", 440, 20, GRAY);
        }
        EndDrawing();
    }

    for (int i = 0; i < 5; i++) UnloadModel(*modelos[i]);
    UnloadShader(luz);
    CloseWindow();
    return 0;
}

//Primera parte, sencillo xd
// rostro.h - Rostro del enemigo: nodos -> Delaunay -> malla con 7 expresiones
#ifndef ROSTRO_H
#define ROSTRO_H

#include "utilidades.h"

static Model rostro;

// =====================================================================
#define MAX_NODOS 500
#define MAX_TRI 2000
#define N_EXPR 7

enum { EXP_NEUTRO, EXP_FELIZ, EXP_ENOJADO, EXP_TRISTE, EXP_LOCURA, EXP_MALICIA, EXP_SORPRESA };
static const char *nombreExpr[N_EXPR] = { "Neutro", "Feliz", "Enojado", "Triste", "Locura", "Malicia", "Sorpresa" };

typedef struct { int v[3]; } Triangulo;
// Mueve los nodos cercanos a un nodo ancla (modo 0: todos, 1: mandibula, 2: el resto)
typedef struct { int nodo, modo; float out, up, fwd, radio; } Influencia;

static Vector3 base[MAX_NODOS];               // reposo
static Vector3 actual[MAX_NODOS];             // con expresion
static Vector3 normalV[MAX_NODOS];            // normales
static Vector2 uvNodo[MAX_NODOS];
static Vector3 desp[N_EXPR][MAX_NODOS];       // movimiento de cada expresion
static Triangulo malla[MAX_TRI];
static int totalNodos, totalTri;
static char esMandibula[MAX_NODOS], esOjo[MAX_NODOS];
static float peso[N_EXPR];                    // peso de cada expresion
static int exprObjetivo = EXP_NEUTRO;
static bool caraLista;                        // false si se uso la esfera

static const int LAB_SUP_EXT[] = {61,185,40,39,37,0,267,269,270,409,291};
static const int LAB_INF_EXT[] = {146,91,181,84,17,314,405,321,375};
static const int LAB_SUP_INT[] = {191,80,81,82,13,312,311,310,415};
static const int LAB_INF_INT[] = {95,88,178,87,14,317,402,318,324};
static const int OJO_A[] = {33,7,163,144,145,153,154,155,133,173,157,158,159,160,161,246};
static const int OJO_B[] = {263,249,390,373,374,380,381,382,362,398,384,385,386,387,388,466};

static const Influencia INF_FELIZ[]    = {{ 61,0,0.10f,0.16f,0.02f,0.45f}, {291,0,0.10f,0.16f,0.02f,0.45f}, {205,0,0.00f,0.08f,0.05f,0.35f}, {425,0,0.00f,0.08f,0.05f,0.35f}, { 17,1,0.00f,-0.06f,0.00f,0.30f}};
static const Influencia INF_ENOJADO[]  = {{107,0,-0.03f,-0.10f,0.03f,0.30f}, {336,0,-0.03f,-0.10f,0.03f,0.30f}, { 61,0,-0.02f,-0.10f,0.00f,0.40f}, {291,0,-0.02f,-0.10f,0.00f,0.40f}};
static const Influencia INF_TRISTE[]   = {{107,0,-0.02f,0.11f,0.00f,0.30f}, {336,0,-0.02f,0.11f,0.00f,0.30f}, { 61,0,-0.02f,-0.13f,0.00f,0.40f}, {291,0,-0.02f,-0.13f,0.00f,0.40f}};
static const Influencia INF_LOCURA[]   = {{105,0,0.00f,0.16f,0.00f,0.30f}, {334,0,0.00f,-0.09f,0.02f,0.30f}, { 61,0,0.12f,0.15f,0.00f,0.45f}, {291,0,0.05f,-0.02f,0.00f,0.40f}, { 17,1,0.00f,-0.16f,0.00f,0.40f}};
static const Influencia INF_MALICIA[]  = {{ 61,0,0.10f,0.14f,0.00f,0.40f}, {334,0,0.00f,0.08f,0.00f,0.30f}, {107,0,-0.02f,-0.08f,0.02f,0.30f}, { 17,1,0.00f,-0.03f,0.00f,0.25f}};
static const Influencia INF_SORPRESA[] = {{105,0,0.00f,0.14f,0.00f,0.30f}, {334,0,0.00f,0.14f,0.00f,0.30f}, { 17,1,0.00f,-0.28f,0.00f,0.45f}, {152,1,0.00f,-0.26f,0.00f,0.50f}};

// Lee los puntos x y z, los centra y los escala a 2 de alto
static void CargarNodos(const char *archivo) {
    static float rx[MAX_NODOS], ry[MAX_NODOS], rz[MAX_NODOS];
    FILE *f = fopen(archivo, "r");
    if (!f) { TraceLog(LOG_WARNING, "Falta el archivo %s", archivo); return; }
    int n = 0;
    while (n < MAX_NODOS && fscanf(f, "%f %f %f", &rx[n], &ry[n], &rz[n]) == 3) n++;
    fclose(f);
    if (n < 3) return;
    totalNodos = n;

    float minx = rx[0], maxx = rx[0], miny = ry[0], maxy = ry[0], minz = rz[0], maxz = rz[0];
    for (int i = 1; i < n; i++) {
        if (rx[i] < minx) minx = rx[i];
        if (rx[i] > maxx) maxx = rx[i];
        if (ry[i] < miny) miny = ry[i];
        if (ry[i] > maxy) maxy = ry[i];
        if (rz[i] < minz) minz = rz[i];
        if (rz[i] > maxz) maxz = rz[i];
    }
    float s = 2.0f / (maxy - miny);
    float cx = 0.5f * (minx + maxx), cy = 0.5f * (miny + maxy), cz = 0.5f * (minz + maxz);
    for (int i = 0; i < n; i++) {
        base[i] = (Vector3){ -(rx[i] - cx) * s, (ry[i] - cy) * s, -(rz[i] - cz) * s };  // nariz al frente
        uvNodo[i] = (Vector2){ (rx[i] - minx) / (maxx - minx), (ry[i] - miny) / (maxy - miny) };
    }
}

// Marca ojos y mandibula
static void ClasificarRegiones(void) {
    memset(esMandibula, 0, sizeof(esMandibula));
    memset(esOjo, 0, sizeof(esOjo));
    for (int i = 0; i < TAM(OJO_A); i++) esOjo[OJO_A[i]] = 1;
    for (int i = 0; i < TAM(OJO_B); i++) esOjo[OJO_B[i]] = 1;
    float costura = 0.5f * (base[13].y + base[14].y);
    for (int i = 0; i < totalNodos; i++) esMandibula[i] = (base[i].y < costura);
    for (int i = 0; i < TAM(LAB_INF_EXT); i++) esMandibula[LAB_INF_EXT[i]] = 1;
    for (int i = 0; i < TAM(LAB_INF_INT); i++) esMandibula[LAB_INF_INT[i]] = 1;
    for (int i = 0; i < TAM(LAB_SUP_EXT); i++) esMandibula[LAB_SUP_EXT[i]] = 0;
    for (int i = 0; i < TAM(LAB_SUP_INT); i++) esMandibula[LAB_SUP_INT[i]] = 0;
    esMandibula[78] = esMandibula[308] = 0;
}

// Mueve cada nodo cercano al ancla, mas suave hacia el borde
static void Acumular(const Influencia *inf, int n, Vector3 *dest) {
    for (int k = 0; k < n; k++) {
        int a = inf[k].nodo;
        float ax = base[a].x, ay = base[a].y;
        float sg = (ax > 0.05f) ? 1.0f : ((ax < -0.05f) ? -1.0f : 0.0f);
        float r2 = inf[k].radio * inf[k].radio;
        for (int i = 0; i < totalNodos; i++) {
            if (inf[k].modo == 1 && !esMandibula[i]) continue;
            if (inf[k].modo == 2 && esMandibula[i]) continue;
            float dx = base[i].x - ax, dy = base[i].y - ay, d2 = dx * dx + dy * dy;
            if (d2 >= r2) continue;
            float f = 1.0f - d2 / r2;
            f *= f;
            dest[i].x += sg * inf[k].out * f;
            dest[i].y += inf[k].up * f;
            dest[i].z += inf[k].fwd * f;
        }
    }
}

static void ConstruirExpresiones(void) {
    memset(desp, 0, sizeof(desp));
    if (totalNodos < 468) return;  // las tablas usan una malla de 468 puntos
    Acumular(INF_FELIZ, TAM(INF_FELIZ), desp[EXP_FELIZ]);
    Acumular(INF_ENOJADO, TAM(INF_ENOJADO), desp[EXP_ENOJADO]);
    Acumular(INF_TRISTE, TAM(INF_TRISTE), desp[EXP_TRISTE]);
    Acumular(INF_LOCURA, TAM(INF_LOCURA), desp[EXP_LOCURA]);
    Acumular(INF_MALICIA, TAM(INF_MALICIA), desp[EXP_MALICIA]);
    Acumular(INF_SORPRESA, TAM(INF_SORPRESA), desp[EXP_SORPRESA]);
}

static double dpx[MAX_NODOS + 3], dpy[MAX_NODOS + 3];

// El punto esta dentro del circulo del triangulo?
static int EnCircuncirculo(int p, const Triangulo *t) {
    double x1 = dpx[t->v[0]], y1 = dpy[t->v[0]];
    double x2 = dpx[t->v[1]], y2 = dpy[t->v[1]];
    double x3 = dpx[t->v[2]], y3 = dpy[t->v[2]];
    double D = 2.0 * (x1 * (y2 - y3) + x2 * (y3 - y1) + x3 * (y1 - y2));
    if (fabs(D) < 1e-12) return 0;
    double a = x1 * x1 + y1 * y1, b = x2 * x2 + y2 * y2, c = x3 * x3 + y3 * y3;
    double Ux = (a * (y2 - y3) + b * (y3 - y1) + c * (y1 - y2)) / D;
    double Uy = (a * (x3 - x2) + b * (x1 - x3) + c * (x2 - x1)) / D;
    double r2 = (x1 - Ux) * (x1 - Ux) + (y1 - Uy) * (y1 - Uy);
    double d2 = (dpx[p] - Ux) * (dpx[p] - Ux) + (dpy[p] - Uy) * (dpy[p] - Uy);
    return d2 <= r2 * (1.0 + 1e-10);
}

// Triangulacion de Delaunay (Bowyer-Watson) en XY. Z es el relieve
static void Triangular(void) {
    static int malos[MAX_TRI];
    static char esMalo[MAX_TRI];
    static int poligono[MAX_TRI * 3][2];
    static Triangulo nueva[MAX_TRI];
    int n = totalNodos, s1 = n, s2 = n + 1, s3 = n + 2;

    for (int i = 0; i < n; i++) { dpx[i] = base[i].x; dpy[i] = base[i].y; }
    dpx[s1] = 0.0;   dpy[s1] = 60.0;
    dpx[s2] = -60.0; dpy[s2] = -60.0;
    dpx[s3] = 60.0;  dpy[s3] = -60.0;
    malla[0] = (Triangulo){ { s1, s2, s3 } };
    totalTri = 1;

    for (int i = 0; i < n; i++) {
        int nm = 0, na = 0;
        memset(esMalo, 0, (size_t)totalTri);
        for (int j = 0; j < totalTri; j++)
            if (EnCircuncirculo(i, &malla[j])) { malos[nm++] = j; esMalo[j] = 1; }

        // Aristas del borde del hueco
        for (int j = 0; j < nm; j++) {
            const Triangulo *t = &malla[malos[j]];
            int e[3][2] = { { t->v[0], t->v[1] }, { t->v[1], t->v[2] }, { t->v[2], t->v[0] } };
            for (int k = 0; k < 3; k++) {
                int compartida = 0;
                for (int m = 0; m < nm && !compartida; m++) {
                    if (m == j) continue;
                    const Triangulo *o = &malla[malos[m]];
                    int oe[3][2] = { { o->v[0], o->v[1] }, { o->v[1], o->v[2] }, { o->v[2], o->v[0] } };
                    for (int q = 0; q < 3; q++)
                        if ((e[k][0] == oe[q][0] && e[k][1] == oe[q][1]) || (e[k][0] == oe[q][1] && e[k][1] == oe[q][0])) { compartida = 1; break; }
                }
                if (!compartida) { poligono[na][0] = e[k][0]; poligono[na][1] = e[k][1]; na++; }
            }
        }
        int nt = 0;
        for (int j = 0; j < totalTri; j++) if (!esMalo[j]) nueva[nt++] = malla[j];
        for (int j = 0; j < na && nt < MAX_TRI; j++) nueva[nt++] = (Triangulo){ { poligono[j][0], poligono[j][1], i } };
        memcpy(malla, nueva, (size_t)nt * sizeof(Triangulo));
        totalTri = nt;
    }

    // Quita el super triangulo y ordena las caras hacia el frente
    int nf = 0;
    for (int i = 0; i < totalTri; i++) {
        Triangulo t = malla[i];
        if (t.v[0] >= n || t.v[1] >= n || t.v[2] >= n) continue;
        double area2 = (dpx[t.v[1]] - dpx[t.v[0]]) * (dpy[t.v[2]] - dpy[t.v[0]]) - (dpx[t.v[2]] - dpx[t.v[0]]) * (dpy[t.v[1]] - dpy[t.v[0]]);
        if (fabs(area2) < 1e-12) continue;
        if (area2 < 0.0) { int tmp = t.v[1]; t.v[1] = t.v[2]; t.v[2] = tmp; }
        malla[nf++] = t;
    }
    totalTri = nf;
}

// Aplica las expresiones, calcula normales y llena la malla
static void CalcularCara(Mesh *m) {
    double tt = GetTime();
    for (int i = 0; i < totalNodos; i++) {
        Vector3 p = base[i];
        for (int e = 1; e < N_EXPR; e++)
            if (peso[e] > 0.0005f) p = Vector3Add(p, Vector3Scale(desp[e][i], peso[e]));
        if (peso[EXP_LOCURA] > 0.01f && esOjo[i]) {  // ojos temblando
            float amp = 0.008f * peso[EXP_LOCURA];
            p.x += sinf((float)(tt * 45.0) + i * 1.7f) * amp;
            p.y += cosf((float)(tt * 52.0) + i * 2.3f) * amp;
        }
        actual[i] = p;
        normalV[i] = Vector3Zero();
    }
    for (int i = 0; i < totalTri; i++) {
        int *v = malla[i].v;
        Vector3 n = Vector3CrossProduct(Vector3Subtract(actual[v[1]], actual[v[0]]), Vector3Subtract(actual[v[2]], actual[v[0]]));
        float len = Vector3Length(n);
        if (len < 1e-12f) continue;
        n = Vector3Scale(n, 1.0f / len);
        for (int k = 0; k < 3; k++) normalV[v[k]] = Vector3Add(normalV[v[k]], n);
    }
    for (int i = 0; i < totalNodos; i++) {
        float len = Vector3Length(normalV[i]);
        normalV[i] = (len < 1e-12f) ? (Vector3){ 0, 0, 1 } : Vector3Scale(normalV[i], 1.0f / len);
    }
    for (int i = 0; i < m->vertexCount; i++) {
        int id = malla[i / 3].v[i % 3];
        m->vertices[i * 3] = actual[id].x;  m->vertices[i * 3 + 1] = actual[id].y;  m->vertices[i * 3 + 2] = actual[id].z;
        m->normals[i * 3] = normalV[id].x;  m->normals[i * 3 + 1] = normalV[id].y;  m->normals[i * 3 + 2] = normalV[id].z;
    }
}

static unsigned char Cl(int v) { return (unsigned char)(v < 0 ? 0 : v > 255 ? 255 : v); }

static Model CargarRostro(const char *archivo) {
    CargarNodos(archivo);
    if (totalNodos < 3) return LoadModelFromMesh(GenMeshSphere(0.9f, 8, 10));  // esfera de respaldo
    ClasificarRegiones();
    ConstruirExpresiones();
    Triangular();
    if (totalTri < 1) return LoadModelFromMesh(GenMeshSphere(0.9f, 8, 10));

    Mesh m = { 0 };
    m.triangleCount = totalTri;
    m.vertexCount = totalTri * 3;
    m.vertices = MemAlloc(m.vertexCount * 3 * sizeof(float));
    m.normals = MemAlloc(m.vertexCount * 3 * sizeof(float));
    m.texcoords = MemAlloc(m.vertexCount * 2 * sizeof(float));
    for (int i = 0; i < m.vertexCount; i++) {
        int id = malla[i / 3].v[i % 3];
        m.texcoords[i * 2] = uvNodo[id].x;
        m.texcoords[i * 2 + 1] = 1.0f - uvNodo[id].y;
    }
    CalcularCara(&m);
    UploadMesh(&m, true);  // dinamica
    caraLista = true;
    return LoadModelFromMesh(m);
}

static void ActualizarMallaRostro(void) {
    if (!caraLista) return;
    Mesh *m = &rostro.meshes[0];
    CalcularCara(m);
    UpdateMeshBuffer(*m, 0, m->vertices, m->vertexCount * 3 * (int)sizeof(float), 0);
    UpdateMeshBuffer(*m, 2, m->normals, m->vertexCount * 3 * (int)sizeof(float), 0);
}

// Morphing: cada peso se acerca a 1 (expresion elegida) o a 0
static void ActualizarExpresion(float dt) {
    bool cambio = false;
    float k = 1.0f - expf(-7.7f * dt);
    for (int e = 1; e < N_EXPR; e++) {
        float meta = (e == exprObjetivo) ? 1.0f : 0.0f, dif = meta - peso[e];
        if (fabsf(dif) > 0.001f) { peso[e] += dif * k; cambio = true; }
        else if (peso[e] != meta) { peso[e] = meta; cambio = true; }
    }
    if (cambio || peso[EXP_LOCURA] > 0.01f) ActualizarMallaRostro();
}
// Carga el rostro desde assets/Rostro/rostro_nodos.txt
static Model RostroCargar(void) {
    static const char *ext[] = { ".txt" };
    const char *ruta = BuscarAsset("Rostro/rostro_nodos", ext, 1);
    if (!ruta) { TraceLog(LOG_WARNING, "ROSTRO: no se encontro assets/Rostro/rostro_nodos.txt"); return CargarRostro(""); }
    TraceLog(LOG_INFO, "ROSTRO: %s", ruta);
    return CargarRostro(ruta);
}

#endif

// luces.h - Shader de iluminacion (3 luces + brillo) y su configuracion
#ifndef LUCES_H
#define LUCES_H

#include "utilidades.h"

static Shader luz;
static int locPos, locDir, locOn, locSol, locAzul, locAmb, locEsp, locBrillo;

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
    "uniform float espec, brillo, ambiente;\n"
    "out vec4 color;\n"
    "void main() {\n"
    "    vec3 n = normalize(normal);\n"
    "    if (!gl_FrontFacing) n = -n;\n"
    "    vec3 l = viewPos - pos;\n"
    "    float d = length(l);\n"
    "    l /= d;\n"
    "    float br = max(brillo, 1.0);\n"
    "    // Luz 1: luna o sol\n"
    "    vec3 L1 = normalize(vec3(0.3, 1.0, 0.2));\n"
    "    float arriba = max(dot(n, L1), 0.0);\n"
    "    vec3 luz = sol == 1 ? vec3(0.3) + vec3(1.0, 1.0, 0.9) * arriba\n"
    "                        : vec3(0.10, 0.12, 0.20) + vec3(0.10, 0.13, 0.24) * arriba;\n"
    "    vec3 esp = (sol == 1 ? 0.8 : 0.2) * vec3(0.8, 0.85, 1.0) * pow(max(dot(n, normalize(L1 + l)), 0.0), br);\n"
    "    luz += ambiente * vec3(0.10, 0.12, 0.20);   // luz extra de la cinematica\n"
    "    // Luz 2: linterna\n"
    "    float cono = smoothstep(0.92, 0.975, dot(-l, viewDir));\n"
    "    float atenua = 1.0 / (1.0 + 0.005 * d + 0.006 * d * d);\n"
    "    vec3 foco = float(linterna) * 1.9 * cono * atenua * vec3(1.0, 0.95, 0.82);\n"
    "    luz += foco * max(dot(n, l), 0.0);\n"
    "    esp += foco * pow(max(dot(n, l), 0.0), br);\n"
    "    // Luz 3: luz azul del rostro\n"
    "    vec3 a = azulPos - pos;\n"
    "    float da = max(length(a), 0.001);\n"
    "    vec3 az = vec3(0.2, 0.3, 0.8) * 2.5 / (1.0 + 0.2 * da + 0.5 * da * da);\n"
    "    luz += az * max(dot(n, a / da), 0.0);\n"
    "    esp += az * pow(max(dot(n, normalize(a / da + l)), 0.0), br);\n"
    "    // Color final. Hay niebla de noche\n"
    "    vec3 base = texture(texture0, uv).rgb * colDiffuse.rgb * luz + espec * esp;\n"
    "    float niebla = sol == 1 ? 1.0 : exp(-d * d * 0.0016);\n"
    "    color = vec4(mix(vec3(0.02, 0.03, 0.06), base, niebla), 1.0);\n"
    "}\n";

// Materiales: brillo especular y dureza del brillo
#define MAT_ENTORNO 0.05f, 8.0f
#define MAT_HEROE 0.2f, 24.0f
#define MAT_PIEL 0.35f, 40.0f

static void LucesCargar(void) {
    luz = LoadShaderFromMemory(VERTICES, FRAGMENTOS);
    locPos = GetShaderLocation(luz, "viewPos");
    locDir = GetShaderLocation(luz, "viewDir");
    locOn = GetShaderLocation(luz, "linterna");
    locSol = GetShaderLocation(luz, "sol");
    locAzul = GetShaderLocation(luz, "azulPos");
    locAmb = GetShaderLocation(luz, "ambiente");
    locEsp = GetShaderLocation(luz, "espec");
    locBrillo = GetShaderLocation(luz, "brillo");
}

// Brillo del siguiente grupo de objetos
static void Brillo(float espec, float dureza) {
    SetShaderValue(luz, locEsp, &espec, SHADER_UNIFORM_FLOAT);
    SetShaderValue(luz, locBrillo, &dureza, SHADER_UNIFORM_FLOAT);
}

// Datos de luz de un cuadro
typedef struct {
    Vector3 pos, dir, azul;   // origen de la linterna, hacia donde apunta, luz azul
    bool linterna, sol;
    float ambiente;
} Luces;

static void LucesAplicar(Luces l) {
    int on = l.linterna, dia = l.sol;
    SetShaderValue(luz, locPos, &l.pos, SHADER_UNIFORM_VEC3);
    SetShaderValue(luz, locDir, &l.dir, SHADER_UNIFORM_VEC3);
    SetShaderValue(luz, locOn, &on, SHADER_UNIFORM_INT);
    SetShaderValue(luz, locSol, &dia, SHADER_UNIFORM_INT);
    SetShaderValue(luz, locAzul, &l.azul, SHADER_UNIFORM_VEC3);
    SetShaderValue(luz, locAmb, &l.ambiente, SHADER_UNIFORM_FLOAT);
}

// Lo que cada pantalla prepara antes de dibujar
typedef struct { Camera3D cam; Luces luces; Color fondo; bool orto; } Vista;

// Color de fondo del cielo
static Color Fondo(bool dia) { return dia ? (Color){ 51, 102, 153, 255 } : (Color){ 5, 8, 15, 255 }; }

#endif
